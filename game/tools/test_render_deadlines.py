"""Measure OAM DMA and world-ring deadlines on a controller-driven replay."""
import argparse
from collections import Counter
from pathlib import Path

from test_emulator import read_symbols
from test_presentation import boot


def measure(rom, baseline):
    symbols = read_symbols(rom)
    game = boot(rom)
    memory = game.memory
    dma = Counter()
    tiles = Counter()
    scroll = Counter()
    jumps = 0
    wraps = 0
    action = symbols["_action"]

    def hook(name, callback):
        address = symbols[name]
        game.hook_register(address >> 16, address & 65535, callback, None)

    def dma_entry(_):
        if memory[0xFF40] & 0x80:
            dma[(memory[0xFF44], memory[0xFF41] & 3)] += 1
        else:
            dma["LCD off"] += 1

    def bg_write(_):
        if not memory[0xFF40] & 0x80:
            tiles["LCD off"] += 1
            return
        # set_bkg_tiles uses the GBDK stack ABI. Column streaming writes
        # one tile per row and interleaves the two VRAM banks.
        sp = game.register_file.SP
        x = memory[sp + 2]
        scx = memory[0xFF43]
        visible = ((x - (scx >> 3)) & 31) < (20 + bool(scx & 7))
        tiles["visible slot" if visible else "guard slot"] += 1

    def walk(frames):
        nonlocal jumps, wraps
        for _ in range(frames):
            old = memory[0xFF43]
            game.tick(1, False)
            new = memory[0xFF43]
            delta = ((new - old + 128) & 255) - 128
            if delta:
                scroll["right" if delta > 0 else "left"] += 1
            if abs(new - old) > 128 and abs(delta) <= 16:
                wraps += 1
            if memory[action + 10] == 1:
                jumps += 1

    try:
        hook("__standard_VBL_handler" if baseline else "_refresh_OAM", dma_entry)
        hook("_set_bkg_tiles", bg_write)
        game.button_press("right")
        walk(1150)
        game.button_release("right")
        game.button_press("left")
        walk(360)
        game.button_release("left")
        game.button_press("right")
        game.button_press("up")
        walk(50)
        game.button_release("up")
        walk(400)
        assert scroll["right"] and scroll["left"] and wraps and jumps
        assert not memory[0xFFFF] & 2
        late = sum(n for state, n in dma.items()
                   if isinstance(state, tuple) and state[1] != 1)
        starts = [state[0] for state in dma if isinstance(state, tuple)]
        print(f"{rom}: DMA scanout entries {late}, latest VBlank line {max(starts)}, "
              f"world writes {dict(tiles)}, pan steps {dict(scroll)}, wraps {wraps}, jump frames {jumps}")
        if baseline:
            assert late and tiles["visible slot"]
        else:
            assert not late and max(starts) <= 151 and not tiles["visible slot"]
    finally:
        game.stop(save=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--baseline", action="store_true")
    args = parser.parse_args()
    measure(args.rom, args.baseline)
