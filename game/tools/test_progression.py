"""Audit controller progression and isolated area entry on the native ROM."""
import argparse
import json
from pathlib import Path

from pyboy import PyBoy

from test_emulator import read_symbols

CONTROLLER_BUTTONS = frozenset(("a", "b", "start", "select", "up", "down", "left", "right"))


def load_movie(path):
    """Validate all display-frame input segments before starting the emulator."""
    segments = json.loads(path.read_text())
    if not isinstance(segments, list) or not segments:
        raise ValueError(f"{path}: expected a nonempty list of input segments")
    for index, segment in enumerate(segments, 1):
        if not isinstance(segment, list) or len(segment) != 2:
            raise ValueError(f"{path}: segment {index} must contain a frame count and buttons")
        frames, buttons = segment
        if type(frames) is not int or frames <= 0:
            raise ValueError(f"{path}: segment {index} needs a positive integer frame count")
        if not isinstance(buttons, list) or any(
                not isinstance(button, str) or button not in CONTROLLER_BUTTONS for button in buttons):
            raise ValueError(f"{path}: segment {index} contains invalid buttons")
        if len(set(buttons)) != len(buttons):
            raise ValueError(f"{path}: segment {index} repeats a button")
    return segments


def replay_death_details(display_frame, segment_index, segment_frame, buttons, state):
    return dict(reason="player died during replay", display_frame=display_frame,
                segment=segment_index, segment_frame=segment_frame,
                buttons=buttons, **state)


class Run:
    def __init__(self, rom, fixture_area=None):
        self.symbols = read_symbols(rom)
        self.game = PyBoy(str(rom), window="null", sound_emulated=True)
        self.game.set_emulation_speed(0)
        self.mem = self.game.memory
        self.world = self.symbols["_world"]
        self.action = self.symbols["_action"]
        self.stats = self.symbols["_stats"]
        self.battle = self.stats + 6
        self.held = set()
        self.speakers = set()
        self.actors = set()
        self.stops = set()
        self.fixture = fixture_area
        if fixture_area is not None:
            self.hook("_world_enter", self.enter_fixture)
        self.hook("_talk_open", self.dialogue)

    def hook(self, name, fn):
        address = self.symbols[name]
        self.game.hook_register(address >> 16, address & 65535, fn, None)

    def word(self, address):
        return self.mem[address] | (self.mem[address + 1] << 8)

    def enter_fixture(self, _):
        sp = self.game.register_file.SP
        # GBDK 4.5 banked ABI: four bytes of trampoline state precede
        # the two pointer arguments and the area byte in world_enter.
        assert self.word(sp + 6) == self.world and self.word(sp + 8) == self.battle
        if self.fixture is not None:
            self.mem[sp + 10] = self.fixture
            self.fixture = None

    def dialogue(self, _):
        selector = self.mem[self.game.register_file.SP + 6]
        assert selector < 42
        self.speakers.add(selector)

    @property
    def area(self):
        return self.mem[self.world + 7]

    @property
    def alive(self):
        return self.mem[self.stats] != 0

    def boot(self):
        self.game.tick(100, False)
        for _ in range(2):
            self.tap_start()
        assert self.mem[self.symbols["_title_phase"]] == 0

    def tap_start(self):
        self.game.button("start", delay=5)
        self.game.tick(24, False)

    def tick(self, buttons):
        buttons = set(buttons)
        for name in sorted(self.held - buttons):
            self.game.button_release(name)
        for name in sorted(buttons - self.held):
            self.game.button_press(name)
        self.held = buttons
        self.game.tick(1, False)
        for slot in range(3):
            npc = self.battle + 47 * slot
            if self.mem[npc + 9] & 64:
                self.actors.add(self.mem[npc + 34])
            if self.mem[npc + 26]:
                self.stops.add((self.area, self.mem[npc + 34], self.word(npc + 5)))

    def walk(self, buttons, limit, finish):
        for i in range(limit):
            if finish():
                return i
            self.tick(buttons)
        return limit

    def summary(self):
        return dict(area=self.area, x=self.word(self.action), column=self.word(self.world),
                    hp=self.mem[self.stats], karma=list(self.mem[self.stats + 3:self.stats + 6]),
                    finished=bool(self.mem[self.world + 9]), hold=self.mem[self.battle + 154],
                    actors=sorted(self.actors), dialogue=sorted(self.speakers), stops=sorted(self.stops))

    def close(self):
        self.game.stop(save=False)


def controller(rom, alternate):
    run = Run(rom)
    path = []
    try:
        run.boot()
        path.append(run.area)
        if alternate:
            run.walk(("right",), 8000, lambda: run.word(run.action) >= 3050 or not run.alive)
            run.walk(("right", "up"), 600, lambda: run.area != 1 or not run.alive)
            if run.area != path[-1]:
                path.append(run.area)
        for _ in range(18):
            area = run.area
            run.walk(("right",), 12000,
                     lambda: run.area != area or not run.alive or run.mem[run.world + 9])
            if run.area == area:
                break
            path.append(run.area)
        assert path[:2] == [1, 2 if alternate else 5]
        result = run.summary()
        result["path"] = path
        result["scenario"] = "alternate input" if alternate else "held right"
        if not run.alive:
            check_game_over(run)
            result["death_restart"] = True
        print(json.dumps(result))
    finally:
        run.close()


def restart(run):
    restart_button = "select" if "_game_paused" in run.symbols else "start"
    run.game.button(restart_button, delay=5)
    run.game.tick(24, False)
    title_phase = run.symbols["_title_phase"]
    assert run.mem[title_phase] in (1, 2)
    if run.mem[title_phase] == 1:
        run.tap_start()
    run.tap_start()
    assert run.area == 1 and run.mem[run.stats] == 9


def check_game_over(run, screenshot=None):
    run.walk((), 900, lambda: run.mem[run.symbols["_death_tick"]] > 36)
    run.game.tick(8, bool(screenshot))
    if "_talk_game_over" not in run.symbols and screenshot is None:
        # Historical ROMs placed their status in the health row.
        assert run.mem[0, 0x9C02] == 167
        restart(run)
        return
    assert run.mem[0xFF40] & 0x60 == 0x60
    assert run.mem[0xFF4A] == 120 and run.mem[0xFF4B] == 7
    for address, line in ((0x9C22, "GAME OVER"), (0x9C42, "PRESS START")):
        tiles = bytes(160 if char == " " else 161 + ord(char) - ord("A") for char in line)
        assert bytes(run.mem[0, address:address + len(line)]) == tiles
        assert set(run.mem[1, address:address + len(line)]) == {0x81}
    if screenshot:
        run.game.screen.image.save(screenshot)
    restart(run)


def repeated_death(rom, screenshot):
    run = Run(rom)
    try:
        run.boot()
        for cycle in range(2):
            run.walk(("right",), 12000, lambda: not run.alive)
            assert not run.alive and run.area == 5, run.summary()
            check_game_over(run, screenshot if cycle == 1 else None)
        run.walk(("right",), 200, lambda: run.word(run.action) >= 200)
        assert run.area == 1 and run.alive and run.word(run.action) >= 200
        print(f"Two controller deaths, Game Over screens, restarts and resumed movement passed. Screenshot {screenshot}")
    finally:
        run.close()


def check_ending(run):
    assert run.mem[run.world + 9]
    run.game.tick(24, False)  # allow the terminal Window write to complete
    assert run.mem[0, 0x9C22] == 170 and run.mem[0, 0x9C42] == 176
    assert run.mem[0xFF4A] == 120
    restart(run)


def fixtures(rom):
    for area in range(18):
        run = Run(rom, fixture_area=area)
        try:
            run.boot()
            assert run.area == area and run.alive
            steps = run.walk(() if area == 17 else ("right",), 900,
                             lambda: run.area != area or not run.alive or run.mem[run.world + 9])
            result = run.summary()
            result.update(fixture=area, frames=steps)
            assert not run.stops, result
            if area == 17:
                check_ending(run)
                result["terminal_restart"] = True
            print(json.dumps(result))
        finally:
            run.close()


def replay(rom, input_log, expected_area, fixture_area=None,
           expected_path=None, expect_ending=False):
    segments = load_movie(input_log)
    run = Run(rom, fixture_area=fixture_area)
    try:
        run.boot()
        path = [run.area]
        display_frame = 0
        for segment_index, (frames, buttons) in enumerate(segments, 1):
            for segment_frame in range(1, frames + 1):
                display_frame += 1
                run.tick(buttons)
                if run.area != path[-1]:
                    path.append(run.area)
                if not run.alive:
                    raise AssertionError(replay_death_details(
                        display_frame, segment_index, segment_frame, buttons, run.summary()))
            if not run.alive:
                break
        if expected_area is not None:
            assert run.area == expected_area and run.alive, dict(path=path, **run.summary())
            # The transition may be observed while the next map is loading.
            for _ in range(24):
                run.tick(())
            assert run.area == expected_area and run.alive, dict(path=path, **run.summary())
            assert run.mem[0xFF40] & 0x80
        result = run.summary()
        result["path"] = path
        if expected_path is not None:
            assert path == expected_path, path
            assert not run.stops, result
        if expect_ending:
            check_ending(run)
            result["terminal_restart"] = True
        print(json.dumps(result))
    finally:
        run.close()


def transactions(rom, food_approach=695):
    merchant = Run(rom)
    try:
        merchant.boot()
        assert merchant.walk(("right",), 900, lambda: merchant.word(merchant.action) >= 350) < 900
        merchant.walk(("right", "a"), 6, lambda: False)
        merchant.walk((), 200, lambda: merchant.mem[merchant.stats + 3] > 2 and merchant.mem[merchant.stats + 1] < 3)
        assert merchant.mem[merchant.stats + 1] == 2 and merchant.mem[merchant.stats + 3] == 0x12
        print(json.dumps(dict(offer=merchant.summary(), ryo=merchant.mem[merchant.stats + 1])))
    finally:
        merchant.close()

    food = Run(rom, fixture_area=7)
    try:
        food.boot()
        # Approach the same interaction point across builds with different
        # display pacing. Display frames are not completed simulation ticks.
        reached = food.walk(("right",), 2400, lambda: food.word(food.action) >= food_approach)
        assert reached < 2400 and food.alive
        food.walk(("right", "a"), 6, lambda: False)
        food.walk((), 1800, lambda: not food.alive or food.mem[food.stats] > 9)
        assert food.mem[food.stats + 1] == 2 and 12 <= food.mem[food.stats] <= 15
        print(json.dumps(dict(food_fixture=food.summary(), ryo=food.mem[food.stats + 1])))
    finally:
        food.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--fixtures", action="store_true")
    parser.add_argument("--transactions", action="store_true")
    parser.add_argument("--food-approach", type=int, default=695)
    parser.add_argument("--death-screenshot", type=Path)
    parser.add_argument("--replay", type=Path)
    parser.add_argument("--expect-area", type=int)
    parser.add_argument("--expect-path", type=int, nargs="+")
    parser.add_argument("--expect-ending", action="store_true")
    parser.add_argument("--start-area", type=int, choices=range(18))
    args = parser.parse_args()
    if args.replay:
        replay(args.rom, args.replay, args.expect_area, args.start_area,
               args.expect_path, args.expect_ending)
    elif args.fixtures:
        fixtures(args.rom)
    elif args.transactions:
        transactions(args.rom, args.food_approach)
    elif args.death_screenshot:
        repeated_death(args.rom, args.death_screenshot)
    else:
        controller(args.rom, alternate=False)
        controller(args.rom, alternate=True)
