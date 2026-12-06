"""Exercise the menu-enabled ROM using controller input and read-only probes."""
import argparse
from pathlib import Path

from pyboy import PyBoy


def read_symbols(rom):
    symbols = {}
    for line in rom.with_suffix(".noi").read_text().splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[0] == "DEF":
            symbols[fields[1]] = int(fields[2], 16)
    return symbols


def run(rom, enemy_hud=False):
    symbols = read_symbols(rom)
    game = PyBoy(str(rom), window="null", sound_emulated=True)
    game.set_emulation_speed(0)
    memory = game.memory

    def read(name, offset=0):
        return memory[symbols[name] + offset]

    def word(name):
        return read(name) | (read(name, 1) << 8)

    def tap(button):
        game.button(button, delay=5)
        game.tick(24)

    try:
        game.tick(100)
        assert read("_title_phase") == 1, "Splash did not start"
        assert memory[0xFF40] & 0x80, "LCD stayed disabled"
        assert len({tuple(pixel) for pixel in game.screen.ndarray[::4, ::4].reshape(-1, 4)}) > 1, (
            "Splash is a flat color"
        )
        tap("start")
        assert read("_title_phase") == 2, "Start did not open the menu"
        tap("start")
        assert read("_title_phase") == 0, "Start did not enter gameplay"
        assert (read("_world", 7), read("_stats")) == (1, 9), "New game state differs"
        assert memory[0xFF4D] & 0x80, "CGB double speed did not engage"
        assert not memory[0xFFFF] & 0x02, "Unexpected STAT interrupt enabled"
        print("Splash, menu and CGB gameplay passed")

        start_x = word("_action")
        initial_scroll = memory[0xFF43]
        game.button_press("right")
        game.tick(120)
        assert word("_action") > start_x, "Player failed to move"
        assert memory[0xFF43] != initial_scroll, "Scroll failed to follow the player"
        assert any(memory[0xFE00:0xFEA0:4]), "OAM did not publish visible sprites"
        spawned = False
        peaceful_seen = hostile_seen = False
        for _ in range(12000):
            if read("_world", 7) != 1 or not read("_stats"):
                break
            spawned |= bool(read("_world", 5))
            if enemy_hud:
                x = word("_action")
                # Original route fixtures place the traveler near X=434
                # and the first fighter near X=832. Read the bottom window
                # tile IDs from VRAM bank 0, using only controller input.
                if 365 <= x <= 410:
                    assert memory[0, 0x9C0B] == memory[0, 0x9C0F] == 144, (
                        "Peaceful traveler displayed enemy health"
                    )
                    peaceful_seen = True
                if 770 <= x < 1100 and read("_stats") == 9:
                    hostile_seen |= memory[0, 0x9C0B] == 194 and memory[0, 0x9C0F] == 184
            game.tick(1, False)
        assert read("_world", 7) == 5 and read("_stats"), "Main-route entry to area 5 failed"
        assert spawned, "No NPCs spawned along the route"
        if enemy_hud:
            assert peaceful_seen and hostile_seen, "Enemy HUD did not distinguish the traveler and first fighter"
            print("Peaceful traveler hidden and hostile fighter shown before the first hit")
        game.button_release("right")
        game.tick(10)
        print("Movement, scroll, OAM and main route to area 5 passed")

        tap("select" if "_game_paused" in symbols else "start")
        assert read("_title_phase") == 1, "Restart did not return to splash"
        tap("start")
        assert read("_title_phase") == 2
        tap("start")
        assert read("_title_phase") == 0
        assert (read("_world", 7), read("_stats")) == (1, 9), "Restart state differs"
        print("Restart through title to a fresh area 1 passed")
    finally:
        game.stop(save=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", nargs="?", type=Path, default=Path("build/usagi-v20.gbc"))
    parser.add_argument("--enemy-hud", action="store_true", help="Check V17.4 enemy HUD on the main route")
    args = parser.parse_args()
    run(args.rom, args.enemy_hud)
