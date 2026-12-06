"""Profile the menu ROM with PyBoy 2.9 symbol hooks and CPU T-cycle counts."""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
from statistics import mean

from pyboy import PyBoy

from test_emulator import read_symbols


FUNCTIONS = {
    "_wait_vbl_done": "VBlank wait",
    "_player_action_tick": "Player simulation",
    "_battle_tick_actors": "NPC simulation",
    "_world_follow": "World simulation",
    "_world_view_camera_for": "World simulation",
    "_world_transition": "World simulation",
    "_battle_render_snapshot": "NPC interpolation snapshot",
    "_world_render_tick": "Background scrolling",
    "_talk_open": "Dialogue",
    "_hud_draw": "HUD",
    "_battle_render_smooth": "NPC presentation",
    "_player_action_render_at": "Player presentation",
    "_sprite_hud_emit": "HUD sprites",
    "_sprite_emit": "Sprite allocation",
    "_sprite_upload": "Sprite cache fill",
    "_area_upload_actor": "Actor tile cache",
    "_sprite_frame_end_at": "OAM publication",
    "_area_read_terrain": "Terrain reads",
    "_set_bkg_tiles": "BG map writes",
    "_set_win_tiles": "Window map writes",
    "_set_sprite_data": "OBJ tile writes",
    "_set_bkg_data": "BG tile writes",
    "_audio_service": "Audio producer",
    "_audio_timer_isr": "Audio ISR",
}


class Profiler:
    def __init__(self, game, symbols):
        self.game = game
        self.symbols = symbols
        self.entry = {}
        self.hooks = set()
        self.active = []
        self.samples = defaultdict(list)
        self.exclusive = Counter()
        self.vblanks = 0
        self.previous_publish = None
        self.publish_intervals = Counter()
        for name in FUNCTIONS:
            if name not in symbols:
                continue
            address = symbols[name]
            location = address >> 16, address & 0xFFFF
            self.entry[location] = name
            self.hook(location)
        self.vblank = (0, symbols["__standard_VBL_handler"])
        self.hook(self.vblank)
        # The timer vector jumps directly to this SDCC-generated handler.
        # Sample RETI itself so an arbitrary interrupted PC needs no hook.
        self.audio_return = (0, symbols["_audio_timer_start"] - 1)
        assert game.memory[self.audio_return] == 0xD9
        self.hook(self.audio_return)

    def hook(self, location):
        if location not in self.hooks:
            self.game.hook_register(*location, self.sample, location)
            self.hooks.add(location)

    def sample(self, location):
        game = self.game
        now = game._cycles()
        sp = game.register_file.SP
        # SDCC callees can also pop stack-passed arguments before returning.
        while self.active and self.active[-1][0] == location and sp >= self.active[-1][1]:
            _, _, label, start, children = self.active.pop()
            elapsed = now - start
            self.samples[label].append(elapsed)
            self.exclusive[label] += elapsed - children
            if self.active:
                self.active[-1][4] += elapsed
        if location == self.vblank:
            self.vblanks += 1
        name = self.entry.get(location)
        if name is None:
            return
        if name == "_sprite_frame_end_at":
            if self.previous_publish is not None:
                self.publish_intervals[self.vblanks - self.previous_publish] += 1
            self.previous_publish = self.vblanks
        if name == "_audio_timer_isr":
            self.active.append([self.audio_return, sp, FUNCTIONS[name], now, 0])
            return
        pc = game.memory[sp] | (game.memory[sp + 1] << 8)
        bank = game.memory[self.symbols["__current_bank"]] if pc >= 0x4000 else 0
        target = (bank, pc)
        self.hook(target)
        self.active.append([target, sp + 2, FUNCTIONS[name], now, 0])

    def report(self, label, cycles):
        print(f"\n{label}: {self.vblanks} VBlanks, {cycles} CPU T-cycles")
        print(f"Publication intervals in VBlanks: {dict(sorted(self.publish_intervals.items()))}")
        print("Function                         Calls      Mean       P95       Max    Exclusive/frame")
        for name, cost in self.exclusive.most_common():
            times = sorted(self.samples[name])
            print(f"{name:31} {len(times):6} {mean(times):9.0f} {times[(len(times)-1)*95//100]:9}"
                  f" {times[-1]:9} {cost / self.vblanks:18.0f}")
        self.samples.clear()
        self.exclusive.clear()
        # In-flight calls are excluded from both windows' function accounting.
        self.active.clear()
        self.vblanks = 0
        self.previous_publish = None
        self.publish_intervals.clear()


def run(rom, frames):
    symbols = read_symbols(rom)
    for label, start_x in (("Idle", 0), ("Walking", 180), ("NPC contact", 1210)):
        game = PyBoy(str(rom), window="null", sound_emulated=True)
        game.set_emulation_speed(0)
        try:
            game.tick(100, False)
            for _ in range(2):
                game.button("start", delay=5)
                game.tick(24, False)
            assert game.memory[symbols["_title_phase"]] == 0
            assert game.memory[symbols["_world"] + 7] == 1 and game.memory[symbols["_stats"]] == 9
            if start_x:
                action = symbols["_action"]
                game.button_press("right")
                for _ in range(4000):
                    if (game.memory[action] | (game.memory[action + 1] << 8)) >= start_x:
                        break
                    game.tick(1, False)
                else:
                    raise RuntimeError(f"Could not reach X={start_x}")
            profiler = Profiler(game, symbols)
            start = game._cycles()
            game.tick(frames, False)
            profiler.report(label, game._cycles() - start)
            low = next((addr for addr in range(0xD000, 0xE000)
                        if game.memory[addr] != ((addr & 255) ^ 0xA5)), 0xE000)
            print(f"Stack watermark: {0xE000-low} bytes")
        finally:
            game.stop(save=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--frames", type=int, default=180)
    args = parser.parse_args()
    run(args.rom, args.frames)
