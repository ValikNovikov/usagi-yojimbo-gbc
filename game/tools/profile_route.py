"""Compare presentation cadence and gameplay traces under a held-Right replay."""
import argparse
from hashlib import sha256
from pathlib import Path

from pyboy import PyBoy

from test_emulator import read_symbols


def measure(rom):
    symbols = read_symbols(rom)
    game = PyBoy(str(rom), window="null", sound_emulated=True)
    game.set_emulation_speed(0)

    def word(address):
        return game.memory[address] | (game.memory[address + 1] << 8)

    def audio():
        base = symbols["_audio_timer_diagnostics"]
        return [word(base + offset) for offset in (0, 2, 4)]

    world = symbols["_world"]
    stats = symbols["_stats"]
    action = symbols["_action"]
    ticks = 0
    trace = sha256()
    trace_updates = 0

    def world_update(_):
        nonlocal ticks, trace_updates
        ticks += 1
        # Align the replay by the first position change instead of idle phase.
        if trace_updates or word(action) != 96:
            trace.update(bytes(game.memory[action:action + 4]))
            trace.update(bytes(game.memory[world:world + 10]))
            trace.update(bytes(game.memory[stats:stats + 6]))
            trace_updates += 1

    try:
        game.tick(100, False)
        for _ in range(2):
            game.button("start", delay=5)
            game.tick(24, False)
        assert game.memory[symbols["_title_phase"]] == 0
        follow = symbols["_world_follow"]
        game.hook_register(follow >> 16, follow & 0xFFFF, world_update, None)
        game.tick(600, False)
        idle_ticks = ticks
        ticks = 0
        before = audio()
        game.button_press("right")
        for frames in range(1, 12001):
            game.tick(1, False)
            if game.memory[world + 7] != 1 or not game.memory[stats]:
                break
        area, hp = game.memory[world + 7], game.memory[stats]
        assert area == 5 and hp
        delta = [(end - start) & 0xFFFF for start, end in zip(before, audio())]
        print(f"{rom}: {idle_ticks} updates/600 idle frames, area {area} in {frames} frames, "
              f"{ticks} world updates, {hp} HP, audio ticks/overruns/underruns {delta}")
        print(f"Moving trace: {trace_updates} updates, SHA-256 {trace.hexdigest()}")
    finally:
        game.stop(save=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("roms", nargs="+", type=Path)
    for rom in parser.parse_args().roms:
        measure(rom)
