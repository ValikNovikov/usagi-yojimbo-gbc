"""Exercise persistent application saves through controller input and cold boots."""
import argparse
import shutil
import tempfile
from pathlib import Path

from test_progression import Run


RECORD_SIZE = 28
RECORD_COUNT = 2


def press(run, button, frames=8):
    run.walk((button,), frames, lambda: False)
    run.walk((), 8, lambda: False)


def boot_default(run):
    run.boot()
    assert run.area == 1 and run.alive


def pause(run):
    press(run, "start")
    assert run.mem[run.symbols["_game_paused"]] == 1


def read_records(run):
    run.mem[0x0000] = 0x0A
    data = bytes(run.mem[0xA000:0xA000 + RECORD_SIZE * RECORD_COUNT])
    run.mem[0x0000] = 0
    return [data[i * RECORD_SIZE:(i + 1) * RECORD_SIZE] for i in range(RECORD_COUNT)]


def checksum(record):
    value = 0x6D
    for byte in record[:24]:
        value = (((value << 1) | (value >> 7)) & 255) ^ byte
    return value


def newest(records):
    valid = [record for record in records
             if record[:3] == bytes((0x55, 0x53, 2)) and record[27] == 0xA7
             and record[24] == checksum(record)]
    assert valid
    if len(valid) == 1:
        return valid[0]
    return valid[1] if ((valid[1][3] - valid[0][3]) & 255) < 128 else valid[0]


def assert_loaded(run, record):
    assert run.area == record[4]
    assert run.word(run.action) == (record[5] | (record[6] << 8))
    assert run.word(run.world + 2) == (record[7] | (record[8] << 8))
    assert run.mem[run.action + 9] & 1 == record[10]
    assert run.mem[run.stats] == 9
    assert run.mem[run.stats + 1] == record[11]
    assert run.mem[run.stats + 2] == record[12]
    assert bytes(run.mem[run.stats + 3:run.stats + 6]) == record[13:16]
    assert bytes(run.mem[run.battle + 141:run.battle + 144]) == record[18:21]


def verify(rom):
    with tempfile.TemporaryDirectory(prefix="usagi-save-test-") as temp:
        image = Path(temp) / "candidate.gbc"
        shutil.copyfile(rom, image)
        shutil.copyfile(rom.with_suffix(".noi"), image.with_suffix(".noi"))
        run = Run(image)
        try:
            boot_default(run)  # Empty SRAM defaults to NEW GAME.
            run.walk(("right",), 24, lambda: False)
            first_x = run.word(run.action)
            pause(run)
            press(run, "down")
            press(run, "a")
            assert run.mem[run.symbols["_game_paused"]] == 1
            first = newest(read_records(run))
            assert first[4] == 1 and (first[5] | (first[6] << 8)) == first_x
            assert first[9] == run.mem[run.battle + 157]
            assert first[10] in (0, 1)
            assert first[11] == run.mem[run.stats + 1]
            assert first[12] == run.mem[run.stats + 2]
            assert first[13:16] == bytes(run.mem[run.stats + 3:run.stats + 6])

            press(run, "start")
            run.walk(("left",), 18, lambda: False)
            second_x = run.word(run.action)
            pause(run)
            press(run, "down")
            press(run, "a")
            assert run.mem[run.symbols["_game_paused"]] == 1
            records = read_records(run)
            second = newest(records)
            assert (second[5] | (second[6] << 8)) == second_x != first_x

            # Move away, then confirm a LOAD through the pause-menu controls.
            press(run, "start")
            run.walk(("right",), 30, lambda: False)
            pause(run)
            press(run, "down")
            press(run, "down")
            press(run, "a")
            press(run, "a")
            assert run.mem[run.symbols["_game_paused"]] == 0
            assert_loaded(run, second)

            run.game.stop(save=True)
            run = Run(image)
            boot_default(run)  # Valid CONTINUE is the startup default.
            assert_loaded(run, second)

            # Corrupt the newest marker; cold boot must continue from the older record.
            run.mem[0x0000] = 0x0A
            newest_slot = 0 if records[0][3] == second[3] else 1
            run.mem[0xA000 + newest_slot * RECORD_SIZE + 27] = 0
            run.mem[0x0000] = 0
            run.game.stop(save=True)
            run = Run(image)
            boot_default(run)
            assert_loaded(run, first)
            print("Controller save/load, two locations, cold-boot Continue, max-health restoration, and newest-record corruption recovery passed")
        finally:
            run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    verify(parser.parse_args().rom)
