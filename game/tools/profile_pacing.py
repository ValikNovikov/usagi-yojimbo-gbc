"""Measure committed display frames and completed logic on native CGB ROMs."""
import argparse
from collections import Counter
import json
from pathlib import Path

from test_progression import Run, load_movie

DISPLAY_HZ = 4194304 / 70224


def measure(rom, label, frames, buttons=(), start_x=0, area=None, dialogue=False, warmup=()):
    run = Run(rom, fixture_area=area)
    samples = Counter()
    intervals = Counter()
    motion = {name: Counter() for name in ("player", "player_world", "npc", "camera")}
    previous = {}
    last_commit = None
    memory, game = run.mem, run.game

    def count(name):
        return lambda _: samples.update((name,))

    def dma(_):
        nonlocal last_commit
        if not memory[0xFF40] & 128:
            samples["lcd_off_commits"] += 1
            return
        line = memory[0xFF44]
        samples["commits"] += 1
        samples["late_dma"] += int(not 144 <= line <= 151)
        samples["max_dma_line"] = max(samples["max_dma_line"], line)
        vblank = samples["vblanks"]
        if last_commit is not None:
            intervals[vblank - last_commit] += 1
        last_commit = vblank
        oam = run.symbols["_shadow_OAM"]
        # Signed positions follow each actor's first eligible published cell.
        # A pose can change its leftmost nonempty cell, so this is OAM motion,
        # not a reconstruction of the actor's logical anchor.
        pending = memory[run.symbols["_hud_scroll_valid"]]
        camera_x = memory[run.symbols["_hud_scroll_pending"]] if pending else memory[0xFF43]
        positions = {"camera": camera_x}
        for offset in range(0, 160, 4):
            y, x, tile, attr = memory[oam + offset:oam + offset + 4]
            palette = attr & 7
            if y and 1 <= palette <= 4:
                name = "player" if palette == 1 else f"npc{palette}"
                positions.setdefault(name, x)
        samples["peak_npc_oam"] = max(samples["peak_npc_oam"],
                                      sum(name.startswith("npc") for name in positions))
        if "player" in positions:
            positions["player_world"] = (positions["player"] + camera_x) & 255
        if label == "walk" and "camera" in previous and previous["camera"] != camera_x:
            samples.setdefault("first_visible_scroll_vblank", vblank)
        for name, value in positions.items():
            if name in previous:
                delta = ((value - previous[name] + 128) & 255) - 128
                motion["npc" if name.startswith("npc") else name][delta] += 1
        previous.clear()
        previous.update(positions)

    def vram(_):
        samples["obj_upload_calls"] += 1
        samples["obj_upload_bytes"] += memory[game.register_file.SP + 3] * 16

    try:
        run.boot()
        if start_x:
            run.walk(("right",), 5000, lambda: run.word(run.action) >= start_x or not run.alive)
            assert run.alive and run.word(run.action) >= start_x
        for duration, held in warmup:
            run.walk(held, duration, lambda: False)
        if warmup and not run.alive:
            print(json.dumps(dict(scene=label, initial_area_fixture=area,
                                  skipped="player died during replay warmup",
                                  state=run.summary())))
            return
        if dialogue:
            memory[run.battle + 155] = 2
            memory[run.battle + 156] = 125
            memory[run.battle + 168] = 1
        run.hook("__standard_VBL_handler", count("vblanks"))
        run.hook("_battle_tick_actors", count("logic"))
        run.hook("_sprite_upload", count("cache_fills"))
        if "_area_upload_actor" in run.symbols:
            run.hook("_area_upload_actor", count("cache_fills"))
        run.hook("_refresh_OAM", dma)
        run.hook("_set_sprite_data", vram)
        run.hook("_set_bkg_tiles", count("bg_map_calls"))
        run.hook("_audio_timer_isr", count("audio_isr"))
        initial = dict(area=run.area, x=run.word(run.action), hp=memory[run.stats])
        game_cycles = game._cycles()
        run.walk(buttons, frames, lambda: False)
        cycles = game._cycles() - game_cycles
        stack_low = next((x for x in range(0xD000, 0xE000)
                          if memory[x] != ((x & 255) ^ 0xA5)), 0xE000)
        print(json.dumps(dict(scene=label, initial_area_fixture=area, frames=frames,
                              ticks_per_second=round(samples["logic"] * DISPLAY_HZ / frames, 2),
                              commits_per_second=round(samples["commits"] * DISPLAY_HZ / frames, 2),
                              vblanks_without_dma=max(0, samples["vblanks"]-samples["commits"]),
                              intervals=dict(intervals), motion=motion, cycles=cycles,
                              stack_bytes=0xE000-stack_low, initial=initial, final_hp=memory[run.stats], **samples)))
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--ending-replay", type=Path,
                        default=Path("tests/progression/area16-to-ending-fixture.json"))
    parser.add_argument("--ending-only", action="store_true")
    args = parser.parse_args()
    ending = load_movie(args.ending_replay)
    if args.ending_only:
        measure(args.rom, "late encounter replay segment", 120, ("right", "a"),
                area=16, warmup=ending[:9])
        raise SystemExit
    measure(args.rom, "idle", 600)
    measure(args.rom, "walk", 300, ("right",))
    measure(args.rom, "armed advance", 300, ("right", "b"))
    measure(args.rom, "jump", 240, ("right", "up"), 180)
    measure(args.rom, "contact", 180, ("right",), 1210)
    measure(args.rom, "dialogue", 180, ("right",), 400, dialogue=True)
    measure(args.rom, "crowded", 180, ("right", "a"), start_x=390, area=10)
    measure(args.rom, "final area approach", 600, ("right", "b"), area=16)
    measure(args.rom, "late encounter replay segment", 120, ("right", "a"),
            area=16, warmup=ending[:9])
    measure(args.rom, "right route and transition", 7200, ("right",))
