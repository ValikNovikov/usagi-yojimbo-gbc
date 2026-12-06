"""Capture the scrolling HUD and the bottom Window in PyBoy 2.9."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path

from pyboy import PyBoy

from test_emulator import read_symbols


def boot(rom):
    game = PyBoy(str(rom), window="null", sound_emulated=True)
    game.set_emulation_speed(0)
    game.tick(100)
    for _ in range(2):
        game.button("start", delay=5)
        game.tick(24)
    return game


def capture_stats(rom, symbols, baseline):
    game = boot(rom)
    memory = game.memory
    counts = Counter()
    pixel_hashes = defaultdict(Counter)
    max_scanline = 0
    try:
        game.button_press("right")
        for _ in range(8500):
            game.tick()
            if memory[symbols["_world"] + 7] != 1 or not memory[symbols["_stats"]]:
                break
            oam = bytes(memory[0xFE00:0xFEA0])
            # PyBoy can return all $FF when CPU access falls in mode 2/3.
            if oam == b"\xff" * 160:
                counts["OAM inaccessible"] += 1
            else:
                sprites = [oam[i:i + 4] for i in range(0, 160, 4) if oam[i]]
                count = sum(y == 16 and 32 <= x <= 72 and 230 <= tile <= 252
                            for y, x, tile, _ in sprites)
                counts[(count, len(sprites))] += 1
                for line in range(144):
                    max_scanline = max(max_scanline, sum(y <= line + 16 < y + 16
                                                         for y, _, _, _ in sprites))
            state = bytes(memory[symbols["_stats"] + 1:symbols["_stats"] + 6])
            pixels = game.screen.ndarray[:16, 24:72]
            pixel_hashes[state][sha256(pixels.tobytes()).hexdigest()] += 1
        partial = sum(n for key, n in counts.items() if isinstance(key, tuple) and key[0] < 6)
        saturated = sum(n for key, n in counts.items() if isinstance(key, tuple) and key == (6, 40))
        print("Readable OAM frames with incomplete RYO/KARMA:", partial, "full OAM frames with intact text:", saturated)
        print("Text-crop variants by stat state:", [len(hashes) for hashes in pixel_hashes.values()])
        if baseline:
            assert partial, "The checkpoint did not reproduce OAM text loss"
        else:
            print("Peak OAM entries per visible scanline:", max_scanline)
            assert max_scanline <= 10
            assert not partial and saturated, "HUD text vanished under OAM pressure"
            assert max(map(len, pixel_hashes.values())) <= 2, "Text crop flickered at unchanged stats"
    finally:
        game.stop(save=False)


def capture_dialogue(rom, symbols, passive, screenshots=None, movement="right"):
    game = boot(rom)
    memory = game.memory
    try:
        game.button_press("right")
        game.tick(490)
        if movement == "combat":
            for _ in range(3000):
                if memory[0, 0x9C0B] == 194 and memory[0, 0x9C0F] != 144:
                    break
                game.tick(1, False)
            else:
                raise AssertionError("No hostile encounter for dialogue test")
        # Layout verified against SDCC's scene and Battle structures. Inject
        # only a presentation event and the usual already-open cooldown.
        battle = symbols["_stats"] + 6
        memory[battle + 155] = 2
        memory[battle + 156] = 125
        memory[battle + 163] = 255
        memory[battle + 164] = 0
        memory[battle + 168] = int(passive)
        if movement == "up":
            game.button_press("up")
        pages = defaultdict(set)
        scrolls = set()
        seen = False
        saved = False
        airborne = hostile = False
        for _ in range(600):
            game.tick()
            wy = memory[0xFF4A]
            assert memory[0xFF4B] == 7 and not memory[0xFFFF] & 0x02
            if wy == 120:
                first_visible = not seen
                seen = True
                key = bytes(memory[0, 0x9C20:0x9C34]) + bytes(memory[0, 0x9C40:0x9C54])
                # A frame can end just after VBlank publishes the next page.
                # The raster may still describe the preceding complete page.
                if not first_visible:
                    pages[key].add(sha256(game.screen.ndarray[128:144, 16:].tobytes()).hexdigest())
                assert all(memory[0, addr] == 160 for addr in
                           (0x9C00, 0x9C01, 0x9C20, 0x9C21, 0x9C40, 0x9C41))
                if screenshots and not first_visible and not saved:
                    game.screen.image.save(screenshots / f"dialogue-{movement}-{passive}.png")
                    saved = True
                scrolls.add(memory[0xFF43])
                airborne |= memory[symbols["_action"] + 4] > 22
                hostile |= memory[0, 0x9C0B] == 194 and memory[0, 0x9C0F] != 144
            elif seen:
                break
        assert seen and wy == 136 and len(scrolls) >= 5, "Dialogue did not stay visible while scrolling"
        if movement == "up":
            assert airborne, "Dialogue did not overlap a jump"
        if movement == "combat":
            assert hostile, "Dialogue did not overlap an active hostile HUD"
        assert len(pages) >= 2, "Long dialogue never advanced its page"
        assert len(set().union(*pages.values())) == len(pages), "Scrolling changed the dialogue raster"
        cooldown = memory[battle + 156]
        if passive:
            assert 34 <= cooldown <= 39, "Passive dialogue did not close early while cooldown remained set"
        else:
            assert cooldown == 0, "Interactive dialogue closed before its cooldown completed"
        print(f"{'Passive' if passive else 'Interactive'}: {len(pages)} pages, "
              f"{len(scrolls)} scroll positions, scenario cooldown at close {cooldown}")
    finally:
        game.stop(save=False)


def capture_moods(rom, symbols, screenshots):
    game = boot(rom)
    memory = game.memory
    mood_addr = symbols["_stats"] + 6 + 166
    distinct = set()
    try:
        for mood in (33, 34, 35, 36, 33):
            memory[mood_addr] = mood  # Isolated rendering input.
            game.tick(18)
            pixels = game.screen.ndarray[:32, :24, :3].copy()
            colors = Counter(map(tuple, pixels.reshape(-1, 3)))
            assert colors[(0, 0, 0)] and colors[(248, 248, 248)], colors
            assert colors[(48, 56, 160)], colors
            digest = sha256(pixels.tobytes()).digest()
            if len(distinct) == 4:
                assert digest == neutral
            elif mood == 33:
                neutral = digest
            distinct.add(digest)
            if screenshots:
                game.screen.image.save(screenshots / f"mood-{mood}.png")
        assert len(distinct) == 4
        print("Four distinct blue/white/black mood renders and exact neutral restore")
    finally:
        game.stop(save=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--baseline", action="store_true", help="Reproduce the previous HUD allocation defect")
    parser.add_argument("--screenshots", type=Path)
    args = parser.parse_args()
    if args.screenshots:
        args.screenshots.mkdir(parents=True, exist_ok=True)
    symbols = read_symbols(args.rom)
    capture_stats(args.rom, symbols, args.baseline)
    if not args.baseline:
        capture_moods(args.rom, symbols, args.screenshots)
        capture_dialogue(args.rom, symbols, passive=True, screenshots=args.screenshots)
        capture_dialogue(args.rom, symbols, passive=False, screenshots=args.screenshots)
        capture_dialogue(args.rom, symbols, passive=True, screenshots=args.screenshots, movement="up")
        capture_dialogue(args.rom, symbols, passive=True, screenshots=args.screenshots, movement="combat")
