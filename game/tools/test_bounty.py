"""Run the title-to-bounty controller replay and check the hunter's committed OAM."""
import argparse
from pathlib import Path

from test_progression import Run, load_movie


def verify(rom, movie):
    segments = load_movie(movie)
    run = Run(rom)
    mem = run.mem
    path = [1]
    spawn = None
    audio_at_spawn = None
    staged = None
    approach = []
    shadow = run.symbols["_shadow_OAM"]
    pending_scroll = run.symbols["_hud_scroll_pending"]
    audio = run.symbols["_audio_timer_diagnostics"]

    def hunter():
        # Native BattleUnit layout, as sampled by the progression runner.
        for slot in range(3):
            unit = run.battle + slot * 47
            if mem[unit + 9] & 64 and mem[unit + 34] == 23:
                return slot, unit
        return None

    def logic(_):
        nonlocal spawn, audio_at_spawn
        if run.area == 2 and spawn is None and (actor := hunter()):
            _, unit = actor
            spawn = (run.word(run.world), run.word(run.world + 2),
                     run.word(unit), run.word(unit + 5))
            audio_at_spawn = (run.word(audio + 2), run.word(audio + 4))

    def stage(_):
        nonlocal staged
        staged = None
        if run.area == 2 and (actor := hunter()):
            slot, unit = actor
            staged = (slot, run.word(unit), mem[unit + 7], run.word(run.action) - 80)

    def dma(_):
        if staged is None:
            return
        slot, x, frame, view = staged
        view += ((mem[pending_scroll] - view + 128) & 255) - 128
        visible = any(mem[shadow + i] and 0 < mem[shadow + i + 1] < 168
                      and mem[shadow + i + 3] & 7 == slot + 2
                      for i in range(0, 160, 4))
        approach.append((x, x - view, frame, visible))

    try:
        run.boot()
        run.hook("_battle_tick_actors", logic)
        run.hook("_sprite_frame_end_at", stage)
        run.hook("_refresh_OAM", dma)
        for frames, buttons in segments:
            for _ in range(frames):
                run.tick(buttons)
                assert run.alive, run.summary()
                if run.area != path[-1]:
                    path.append(run.area)
        assert path == [1, 2] and not run.stops
        assert 31 in run.speakers, run.summary()
        assert spawn == (249, 1666, 2042, 0x70AE), spawn
        edge = next(row for row in approach if row[3])
        assert 143 <= edge[1] <= 176 and edge[2] in (27, 28), edge
        running = [(frame, visible) for _, relative, frame, visible in approach
                   if 24 <= relative <= 136 and frame in (27, 28)]
        assert len(running) >= 20 and {frame for frame, _ in running} == {27, 28}, running
        assert all(visible for _, visible in running), running
        left_view = next(i for i, (_, relative, _, visible) in enumerate(approach)
                         if relative < -48 and not visible)
        assert any(row[3] for row in approach[left_view + 1:])
        assert hunter() is not None
        assert (run.word(audio + 2), run.word(audio + 4)) == audio_at_spawn
        print(f"Controller route {path}: selector 31, spawn x={spawn[2]}, "
              f"first visible at screen-relative x={edge[1]}, "
              f"{len(running)} committed running poses in view, left and re-entered view")
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("movie", type=Path)
    args = parser.parse_args()
    verify(args.rom, args.movie)
