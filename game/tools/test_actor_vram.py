"""Check native cached OBJ cells against the ROM after the frame is staged."""
import argparse
from pathlib import Path

from test_progression import Run, load_movie


def verify(rom, area, steps):
    run = Run(rom, fixture_area=area)
    image = rom.read_bytes()
    pending = {}
    checked = 0
    mismatches = []

    def upload(_):
        registers = run.game.register_file
        key, base = registers.A, registers.E  # SM83 call(1)
        assert key < 207 and base in (36, 60, 84, 108)
        pending[base] = key

    def publish(_):
        nonlocal checked
        for base, key in pending.items():
            group, index = divmod(key, 42)
            address = run.symbols[f"_graphics_blob_{group}"]
            start = (address >> 16)*16384 + (address & 0x3FFF) + index*384
            sprite = image[start:start+384]
            for cell in range(12):
                expected = sprite[cell*32:(cell+1)*32]
                if any(expected):
                    tile = 0x8000 + (base + cell*2)*16
                    actual = bytes(run.mem[1, tile:tile+32])
                    if actual != expected:
                        mismatches.append((base, key, cell, actual.hex(), expected.hex()))
                    checked += 1
        pending.clear()

    try:
        run.boot()
        run.hook("_area_upload_actor", upload)
        run.hook("_sprite_frame_end_at", publish)
        for frames, keys in steps:
            run.walk(keys, frames, lambda: False)
        assert not mismatches, f"{len(mismatches)} mismatches, first {mismatches[:3]}"
        assert checked > 100
        print(f"{checked} cached nontransparent OBJ cells match the ROM in area fixture {area}")
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--ending-replay", type=Path)
    args = parser.parse_args()
    verify(args.rom, None, [(1550, ("right",)), (160, ("right", "up"))])
    verify(args.rom, 16, [(650, ("right", "b")), (300, ("right", "a"))])
    if args.ending_replay:
        verify(args.rom, 16, load_movie(args.ending_replay))
