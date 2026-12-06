"""Check the cartridge layout and exercise the Window upload interrupt boundary."""
import argparse
from collections import Counter
from pathlib import Path

from test_emulator import read_symbols
from test_progression import Run, check_game_over


def check_layout(rom):
    image = rom.read_bytes()
    symbols = read_symbols(rom)
    assert len(image) == 64 * 0x4000
    assert (image[0x143], image[0x147:0x14A]) == (0xC0, bytes((0x1B, 5, 2)))
    assert (-sum(image[0x134:0x14D]) - 25) & 255 == image[0x14D]
    checksum = (sum(image[:0x14E]) + sum(image[0x150:])) & 65535
    assert checksum == int.from_bytes(image[0x14E:0x150], "big")
    for name, size in symbols.items():
        if name.startswith("l__CODE_") and size:
            bank = int(name.rsplit("_", 1)[1])
            start = symbols["s" + name[1:]]
            assert 0 < bank < 64 and start >> 16 == bank, (name, hex(start))
            assert 0x4000 <= (start & 65535) <= 0x8000 - size, name
    end = 0
    for start, size, name in sorted(
            (symbols["s__" + name], symbols["l__" + name], name)
            for name in ("CODE", "HOME", "INITIALIZER", "GSINIT", "GSFINAL")):
        assert end <= start and start + size <= 0x4000, name
        end = start + size

    for name in ("_audio_timer_isr", "_hud_raster_vbl", "_hud_commit_frame",
                 "_refresh_OAM", "_area_read", "_area_read_column",
                 "_area_read_terrain", "_area_upload_actor", "_audio_stream_tick"):
        assert 0 <= symbols[name] < 0x4000, name

    assert symbols["_shadow_OAM"] == 0xC000 and symbols[".STACK"] == 0xE000
    assert 0xC0A0 <= symbols["s__DATA"]
    assert symbols["s__DATA"] + symbols["l__DATA"] <= symbols["s__INITIALIZED"]
    wram_end = symbols["s__INITIALIZED"] + symbols["l__INITIALIZED"]
    assert wram_end <= 0xD000
    hram_end = symbols["s__HRAM"] + symbols["l__HRAM"]
    assert 0xFF80 <= symbols["s__HRAM"] <= hram_end <= 0xFFFF
    print(f"Checksums and bank layout passed. Fixed WRAM through ${wram_end - 1:04X}, "
          f"mapped HRAM through ${hram_end - 1:04X}, stack top $E000.")


def check_window_interrupt(rom, baseline):
    run = Run(rom)
    image = rom.read_bytes()
    counts = Counter()
    store = None

    def request_timer(_):
        if not run.alive and run.mem[0xFF40] & 0x80 and not counts["requests"]:
            counts["requests"] += 1
            # Raise a timer IRQ after the successful STAT poll. Foreground
            # code must defer delivery until this Window fill has finished.
            run.mem[0xFF0F] |= 4

    def timer_entry(_):
        sp = run.game.register_file.SP
        if not 0xD000 <= sp < 0xE000 or run.mem[0xFF70] & 7 not in (0, 1):
            counts["invalid stack"] += 1
        elif store - 1 <= run.word(sp) <= store:
            counts["interrupted store"] += 1

    def dma(_):
        if run.mem[0xFF40] & 0x80:
            mode, line = run.mem[0xFF41] & 3, run.mem[0xFF44]
            counts["latest DMA line"] = max(counts["latest DMA line"], line)
            if mode != 1 or not 144 <= line <= 151:
                counts[f"unexpected DMA mode {mode} line {line}"] += 1
        if run.mem[0xFFFF] & 2:
            counts["STAT IRQ enabled"] += 1
        counts["DMA"] += 1

    try:
        # GBDK 4.5 fill loop: read STAT, mask bit 1, retry, load tile, store.
        start = run.symbols[".fill_rect_wtt"]
        signature = bytes.fromhex("f041e60220fa7c02")
        poll = image.index(signature, start, start + 100)
        store = poll + 7
        run.game.hook_register(0, store - 1, request_timer, None)
        run.hook("_audio_timer_isr", timer_entry)
        run.hook("_refresh_OAM", dma)
        run.boot()
        run.walk(("right",), 12000, lambda: not run.alive)
        assert not run.alive and run.area == 5, run.summary()
        check_game_over(run)
        assert counts["requests"] == 1 and counts["DMA"] > 100, counts
        assert counts["interrupted store"] == int(baseline), counts
        assert not any(key.startswith("unexpected") for key in counts), counts
        assert not counts["STAT IRQ enabled"] and not counts["invalid stack"], counts
        low = next(addr for addr in range(0xD000, 0xE000)
                   if run.mem[addr] != ((addr & 255) ^ 0xA5))
        assert low > 0xD000
        print(f"Game Over/restart, {counts['DMA']} DMA starts, "
              f"latest LCD-on start LY {counts['latest DMA line']}, "
              f"{0xE000 - low} bytes stack watermark, IRQ inside store boundary "
              f"{counts['interrupted store']}.")
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--baseline", action="store_true")
    args = parser.parse_args()
    check_layout(args.rom)
    check_window_interrupt(args.rom, args.baseline)
