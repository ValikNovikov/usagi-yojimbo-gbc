"""Verify START pause/resume and SELECT restart on the application ROM."""
import argparse
from pathlib import Path

from test_progression import Run


def press(run, button, frames=8):
    run.walk((button,), frames, lambda: False)
    run.walk((), 8, lambda: False)


def verify(rom):
    run = Run(rom)
    try:
        run.boot()
        run.walk(("right",), 120, lambda: run.word(run.action) > 140)
        def window_snapshot():
            tiles = b"".join(bytes(run.mem[0, 0x9C00 + row * 32:0x9C00 + row * 32 + 20])
                              for row in range(10))
            attrs = b"".join(bytes(run.mem[1, 0x9C00 + row * 32:0x9C00 + row * 32 + 20])
                              for row in range(10))
            return tiles, attrs

        original_window = window_snapshot()
        original_lcd_config = tuple(run.mem[reg] for reg in (0xFF40, 0xFF4A, 0xFF4B, 0xFF4F))
        session_start = run.stats
        session_end = run.action + 12
        session_snapshot = bytes(run.mem[session_start:session_end]) + bytes(run.mem[run.world:run.world + 10])
        press(run, "start")
        paused = run.symbols["_game_paused"]
        assert run.mem[paused] == 1
        assert run.mem[0, 0x9C07] == 176  # P
        press(run, "down")
        assert run.mem[0, 0x9C00 + 4 * 32 + 4] == 202  # selection marker
        press(run, "a")
        assert run.mem[paused] == 1  # save action keeps the session paused
        press(run, "down")
        assert run.mem[0, 0x9C00 + 6 * 32 + 4] == 202
        press(run, "up")
        assert run.mem[0, 0x9C00 + 4 * 32 + 4] == 202
        for _ in range(180):
            run.tick(())
        current = bytes(run.mem[session_start:session_end]) + bytes(run.mem[run.world:run.world + 10])
        assert current == session_snapshot, run.summary()
        press(run, "start")
        restored_window = window_snapshot()
        assert restored_window == original_window
        assert tuple(run.mem[reg] for reg in (0xFF40, 0xFF4A, 0xFF4B, 0xFF4F)) == original_lcd_config
        assert run.mem[paused] == 0
        resumed_x = run.word(run.action)
        run.walk(("right",), 40, lambda: False)
        assert run.word(run.action) > resumed_x
        run.walk((), 8, lambda: False)
        for close_button in ("start", "b", "start"):
            press(run, "start", 1)
            assert run.mem[paused] == 1, (close_button, run.summary())
            press(run, close_button)
            assert run.mem[paused] == 0
            restored_window = window_snapshot()
            assert restored_window == original_window
            assert tuple(run.mem[reg] for reg in (0xFF40, 0xFF4A, 0xFF4B, 0xFF4F)) == original_lcd_config
        assert run.area == 1 and run.alive
        press(run, "select")
        assert run.mem[run.symbols["_title_phase"]] in (1, 2)
        print("Pause menu navigation/save action, frozen session state, restoration, repeated cycles, and SELECT restart passed")
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    verify(parser.parse_args().rom)
