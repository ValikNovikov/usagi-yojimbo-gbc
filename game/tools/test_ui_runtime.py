"""Verify V22.4 UI through controller input, rendered frames and legacy SRAM."""
import argparse
import shutil
import tempfile
from collections import Counter
from pathlib import Path

from test_checkpoint_runtime import assert_loaded, newest, pause, press, read_records
from test_progression import Run


def glyphs(text):
    return bytes(160 if char == " " else 197 if char == "?" else 161 + ord(char) - ord("A")
                 for char in text)


def copy_rom(source, target):
    shutil.copyfile(source, target)
    shutil.copyfile(source.with_suffix(".noi"), target.with_suffix(".noi"))


def startup(run, valid, selection, screenshot=None):
    assert run.mem[run.symbols["_title_phase"]] == 2
    assert run.mem[0xFF40] & 0xB8 == 0x80  # LCD on, BG map $9800, signed tiles, Window off.
    for row, label, palette in ((10, "CONTINUE", 1 if valid else 2), (12, "NEW GAME", 1)):
        address = 0x9800 + row * 32
        line = bytearray([160] * 20)
        line[5] = 202 if row == selection else 160
        line[7:15] = glyphs(label)
        assert bytes(run.mem[0, address:address + 20]) == line
        assert bytes(run.mem[1, address:address + 20]) == bytes([palette] * 20)
    for row in (9, 11, 13, 14):
        address = 0x9800 + row * 32
        assert bytes(run.mem[0, address:address + 20]) == bytes(20)
    for tile in (161, 163, 202):
        start = 0x8800 + (tile - 128) * 16
        pixels = bytes(run.mem[0, start:start + 16])
        assert set(pixels[1::2]) == {255} and any(pixels[::2])
    if screenshot:
        image = capture(run, screenshot)
        # The cursor and text share the new palette. The surrounding tile
        # background matches the original title art.
        assert image.getpixel((4, 84)) == image.getpixel((4, 76))
        assert len(image.crop((40, selection * 8, 48, selection * 8 + 8)).getcolors()) == 2


def status(run, first="", second=""):
    for row, line in ((8, first), (9, second)):
        address = 0x9C00 + row * 32
        left = (18 - len(line)) // 2
        expected = glyphs(" " * (1 + left) + line + " " * (19 - left - len(line)))
        assert bytes(run.mem[0, address:address + 20]) == expected, (row, line)
        assert bytes(run.mem[1, address:address + 20]) == bytes([0x81] * 20)


def capture(run, path):
    run.game.tick(2, True)
    image = run.game.screen.image.copy()
    image.save(path)
    return image


def watch_video(run, counts):
    def title_map(_):
        if run.mem[run.symbols["__current_bank"]] == 49:
            counts["title map"] += 1
            if run.mem[0xFF40] & 0x80:
                counts["unsafe title map"] += 1

    def pause_status(_):
        caller = run.word(run.game.register_file.SP)
        start = run.symbols["_pause_overlay_message"]
        end = run.symbols["_pause_overlay_acquire"]
        address = (run.mem[run.symbols["__current_bank"]] << 16) | caller
        if start <= address < end:
            counts["pause status"] += 1
            if not (run.mem[0xFF41] & 3 == 1 and 144 <= run.mem[0xFF44] <= 153
                    and not run.mem[0xFF4F] & 1):
                counts[f"unsafe pause status (LCDC={run.mem[0xFF40]:02X}, STAT={run.mem[0xFF41]:02X}, LY={run.mem[0xFF44]}, VBK={run.mem[0xFF4F]:02X})"] += 1

    def dma(_):
        counts["DMA"] += 1
        if ((run.mem[0xFF40] & 0x80 and
             not (run.mem[0xFF41] & 3 == 1 and 144 <= run.mem[0xFF44] <= 151))
                or run.mem[0xFFFF] & 2):
            counts["unsafe DMA"] += 1

    run.hook("_set_bkg_tiles", title_map)
    run.hook("_set_win_tiles", pause_status)
    run.hook("_refresh_OAM", dma)


def verify(rom, baseline, screenshots):
    screenshots.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="usagi-ui-") as temp:
        old_rom = Path(temp) / "legacy.gbc"
        new_rom = Path(temp) / "candidate.gbc"
        copy_rom(baseline, old_rom)
        copy_rom(rom, new_rom)
        run = Run(old_rom)
        run.boot()
        run.walk(("right",), 24, lambda: False)
        pause(run)
        press(run, "down")
        press(run, "a")
        legacy_records = read_records(run)
        legacy = newest(legacy_records)
        run.game.stop(save=True)
        legacy_file, candidate_file = (image.with_suffix(".gbc.ram") for image in (old_rom, new_rom))

        video = Counter()
        run = Run(new_rom)
        watch_video(run, video)
        try:
            run.game.tick(100, False)
            run.walk(("start",), 30, lambda: False)
            startup(run, False, 12, screenshots / "startup-empty.png")
            run.walk((), 8, lambda: False)
            press(run, "up")
            startup(run, False, 12)
            press(run, "a")
            assert run.word(run.action) == 96
            pause(run)
            status(run, "NO VALID SAVE")
            press(run, "up")
            press(run, "a")
            status(run, "NO VALID SAVE")
            run.close()
            shutil.copyfile(legacy_file, candidate_file)

            run = Run(new_rom)
            watch_video(run, video)
            run.game.tick(100, False)
            run.tap_start()
            startup(run, True, 10, screenshots / "startup.png")
            press(run, "down")
            startup(run, True, 12)
            press(run, "up")
            startup(run, True, 10)
            press(run, "right")
            startup(run, True, 12)
            press(run, "start")
            assert run.word(run.action) == 96 and read_records(run) == legacy_records
            run.close()

            run = Run(new_rom)
            watch_video(run, video)
            run.boot()
            assert_loaded(run, legacy)
            pause(run)
            capture(run, screenshots / "pause.png")
            press(run, "down")
            # Set each existing eligibility flag while the simulation is frozen.
            cases = (
                (run.battle + 9, 64, "ACTIVE ENCOUNTER", "CLEAR AREA TO SAVE"),
                (run.battle + 155, 0, "FINISH DIALOGUE", "BEFORE SAVING"),
                (run.battle + 160, 1, "WAIT FOR AREA", "TRANSITION"),
                (run.battle + 154, 1, "WAIT FOR CAMERA", "TO UNLOCK"),
            )
            for address, blocked, first, second in cases:
                old = run.mem[address]
                run.mem[address] = blocked
                press(run, "a")
                status(run, first, second)
                assert read_records(run) == legacy_records
                if address == cases[0][0]:
                    capture(run, screenshots / "save-rejection.png")
                run.mem[address] = old
            press(run, "a")
            status(run, "GAME SAVED")
            capture(run, screenshots / "save-success.png")
            first = newest(read_records(run))
            assert first[3] == (legacy[3] + 1) & 255

            # Invalid BCD causes the actual checkpoint store to reject the write.
            old_karma = run.mem[run.stats + 3]
            run.mem[run.stats + 3] = 0xFA
            press(run, "a")
            status(run, "SAVE WRITE FAILED")
            assert newest(read_records(run)) == first
            run.mem[run.stats + 3] = old_karma
            for _ in range(2):
                press(run, "a")
                status(run, "GAME SAVED")
            records = read_records(run)
            last = newest(records)
            assert last[3] == (first[3] + 2) & 255

            press(run, "down")
            press(run, "a")
            status(run, "LOAD CHECKPOINT?", "A YES  B CANCEL")
            press(run, "b")
            status(run, "", "A SELECT  B BACK")
            press(run, "start")

            # A real controller death. Keep START and A held across the
            # blackout, then release them separately before confirming.
            run.walk(("right",), 12000, lambda: not run.alive)
            assert not run.alive, run.summary()
            run.walk((), 900, lambda: run.mem[run.symbols["_death_tick"]] > 36)
            capture(run, screenshots / "game-over.png")
            for address, text in ((0x9C22, "GAME OVER"), (0x9C42, "PRESS START")):
                assert bytes(run.mem[0, address:address + len(text)]) == glyphs(text)
                assert set(run.mem[1, address:address + len(text)]) == {0x81}
            run.walk(("start", "a"), 40, lambda: False)
            startup(run, True, 10)
            run.walk(("a",), 12, lambda: False)
            startup(run, True, 10)
            run.walk((), 8, lambda: False)
            press(run, "a")
            assert_loaded(run, last)
            assert read_records(run) == records
            low = next(addr for addr in range(0xD000, 0xE000)
                       if run.mem[addr] != ((addr & 255) ^ 0xA5))
            assert low > 0xD000
            print(f"UI path stack watermark: {0xE000 - low} bytes.")

            run.game.stop(save=True)
            run = Run(new_rom)
            watch_video(run, video)
            run.boot()
            assert_loaded(run, last)
        finally:
            run.close()

    assert video["title map"] > 0 and video["pause status"] > 0 and video["DMA"] > 100
    assert not any(name.startswith("unsafe") for name in video), video
    print(f"Observed {video['title map']} LCD-off title map calls, "
          f"{video['pause status']} VBlank pause status calls and {video['DMA']} safe DMA starts.")
    print("Cold boots with empty and V22.3 SRAM, startup VRAM and screenshots, NEW GAME preservation,")
    print("all reachable save rejection flags, bounded status replacement, cancel and repeated saves,")
    print("controller death, START release gate, CONTINUE and 9 HP restoration passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("screenshots", type=Path)
    args = parser.parse_args()
    verify(args.rom, args.baseline, args.screenshots)
