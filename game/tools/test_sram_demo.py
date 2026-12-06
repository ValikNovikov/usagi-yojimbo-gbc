"""Exercise the standalone MBC5 battery SRAM demonstration in PyBoy."""
import argparse
from pathlib import Path

from pyboy import PyBoy


def start(rom):
    game = PyBoy(str(rom), window="null", sound_emulated=True)
    game.set_emulation_speed(0)
    game.tick(120, False)
    return game


def tap(game, button):
    game.button_press(button)
    game.tick(60, False)
    game.button_release(button)
    game.tick(10, False)


def sram_bytes(game):
    game.memory[0x0000] = 0x0A
    data = bytes(game.memory[0xA000:0xA038])
    game.memory[0x0000] = 0
    return data


def verify(rom):
    game = start(rom)
    assert game.memory[0x0147] == 0x1B
    assert game.memory[0x0149] == 2
    assert bytes(game.memory[0xA000:0xA038]) == bytes([0xFF] * 56)
    tap(game, "a")
    first = sram_bytes(game)
    assert first[:3] == bytes((0x55, 0x53, 2)) and first[27] == 0xA7
    tap(game, "a")
    records = sram_bytes(game)
    newest_marker = records[55]
    assert newest_marker == 0xA7
    game.stop(save=True)

    game = start(rom)
    assert sram_bytes(game)[55] == newest_marker
    tap(game, "b")
    assert sram_bytes(game)[0] == 0x55
    # Corrupt the newest slot marker and restart. The older committed record
    # must remain available through the module's two-record recovery logic.
    game.memory[0x0000] = 0x0A
    game.memory[0xA037] = 0
    game.memory[0x0000] = 0
    game.stop(save=True)
    game = start(rom)
    tap(game, "b")
    assert sram_bytes(game)[0] == 0x55
    game.stop(save=True)
    print("MBC5+RAM+BATTERY header, empty boot, save/load, emulator restart persistence, and older-record recovery passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    verify(parser.parse_args().rom)
