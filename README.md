# Usagi Yojimbo — Game Boy Color

**The game that started it all.**

An unofficial, non-commercial fan-port development showcase for *Samurai Warrior: The Battles of Usagi Yojimbo* (1988).

> From a cassette tape in my older brother's Commodore 64 to a cartridge in my own Game Boy Color, decades later.

## Quick facts

- Native Game Boy Color implementation in C with GBDK
- Based on reverse engineering and technical reconstruction research
- 18 area configurations
- 207 recovered frame keys
- 117 spawn records
- 42 decoded dialogue selectors
- Tested in PyBoy and on a physical OLED-modded Game Boy Color
- Includes pause, SRAM save/load and Continue support


## A childhood memory

When I was a little kid, my older brother had a Commodore 64. One day, he loaded a game from a cassette tape for me. That game was Samurai Warrior: The Battles of Usagi Yojimbo — the very first video game I ever played.

That moment made me fall in love with video games. Gaming has been part of my life ever since, and through all those years I never forgot that first game.

Decades later, I decided to bring that memory to another console I love: the Game Boy Color. What started as an experiment became a journey through reverse engineering, native game development, hardware limitations and many rounds of debugging.

From a cassette tape in my older brother's Commodore 64 to a cartridge in my own Game Boy Color, decades later.

**Some games stay with us forever. This is mine.**

## The project

The private V22.4 candidate is a native CGB implementation built with C and GBDK, not a C64 emulator. It has been tested by me on an OLED-modded Game Boy Color, including pause, save and load functionality.

| Feature | Result |
|---|---|
| Target | Game Boy Color, 160 × 144 |
| Toolchain | GBDK 4.5.0 / SDCC 4.5.1 |
| Cartridge | 1 MiB MBC5 ROM, 8 KiB SRAM |
| World | 18 area configurations, 4,993 generated columns |
| Graphics | 207 recovered frame keys (126 normal, 81 alternate) |
| Actors | 117 spawn records |
| Dialogue | 42 decoded selectors |
| Portraits | Four mood expressions |
| Audio | 15 verified request streams |
| Saves | Two alternating 28-byte checkpoint records |
| Verification | Host tests, PyBoy, physical GBC testing |

## Beyond the original — a brand-new save system

The original Commodore 64 game did not offer persistent save functionality. For the Game Boy Color version, I wanted to make the experience more suitable for handheld gaming.

A completely new checkpoint and save system was designed and implemented from scratch specifically for this project.

The new functionality includes:

- A dedicated pause menu.
- Persistent SAVE GAME and LOAD GAME functionality.
- CONTINUE directly from the startup screen.
- Restoration of player position, currency, karma and progression state.
- Full health restoration when loading a checkpoint.
- Protection against incomplete or corrupted save records.
- Automatic recovery of the previous valid checkpoint.

The entire checkpoint storage structure occupies just 56 bytes of cartridge SRAM, using two alternating 28-byte records with checksums and commit markers.

The system was verified through automated recovery tests, emulator restart tests and manual testing on a physical Game Boy Color.

This is an original addition to the project, designed to preserve the spirit of the original game while making it more convenient to play on a handheld console.

## Read the engineering story

- [Development diary](DEVLOG.md) — from C64 reverse engineering to the final hardware-tested candidate.
- [Architecture](ARCHITECTURE.md) — timing, banked memory, rendering and saves.
- [Testing](TESTING.md) — measured results and remaining verification gaps.
- [Changelog](CHANGELOG.md) — development milestones.
- [Credits](CREDITS.md) and [third-party material](THIRD_PARTY.md).

## Scope of this repository

This is a documentation-first technical showcase, not a downloadable game or a complete buildable source distribution. The private implementation depends on recovered third-party game content. No game ROM, original assets, extracted data or private research files are included. Standalone engineering examples may be added only after provenance and licensing review.

All 18 area entries have been tested in fixtures, but a complete uninterrupted title-to-ending run and a second-emulator pass are not yet documented. Physical hardware testing is an owner-reported acceptance result, not a claim of exhaustive verification.

The project used ChatGPT and Codex for AI-assisted engineering, alongside manual testing, debugging, test design and evaluation of results.

This is an unofficial tribute. No affiliation with or endorsement by the original creators or rights holders is claimed.
