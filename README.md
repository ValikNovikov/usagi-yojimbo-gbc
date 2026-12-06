# Usagi Yojimbo — Game Boy Color

[![Native C Tests](https://github.com/ValikNovikov/usagi-yojimbo-gbc/actions/workflows/tests.yml/badge.svg)](https://github.com/ValikNovikov/usagi-yojimbo-gbc/actions/workflows/tests.yml)
[![Code License](https://img.shields.io/badge/Code%20License-MIT-blue.svg)](LICENSES/MIT.txt)
![Platform](https://img.shields.io/badge/Platform-Game%20Boy%20Color-purple)
![Language](https://img.shields.io/badge/Language-C-blue)
![Toolchain](https://img.shields.io/badge/GBDK-4.5.0-orange)
![Candidate](https://img.shields.io/badge/Candidate-V22.4-green)


**The game that started it all.**

An unofficial, non-commercial native Game Boy Color fan adaptation of *Samurai Warrior: The Battles of Usagi Yojimbo* (1988).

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


## Visual showcase

*AI-assisted presentation images based on photographs of my physical Game Boy Color. These illustrations are not unmodified hardware captures.*

<p align="center">
  <img src="docs/figures/gbc-title.png" width="24%" alt="Title screen">
  <img src="docs/figures/gbc-gameplay.png" width="24%" alt="Gameplay">
  <img src="docs/figures/gbc-pause-save.png" width="24%" alt="Pause menu">
  <img src="docs/figures/gbc-bridge.png" width="24%" alt="Bridge">
</p>

<p align="center">
  <img src="docs/figures/gbc-encounter.png" width="24%" alt="Encounter">
  <img src="docs/figures/gbc-combat.png" width="24%" alt="Combat">
  <img src="docs/figures/gbc-river.png" width="24%" alt="River">
  <img src="docs/figures/gbc-forest.png" width="24%" alt="Forest">
</p>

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

The original 1988 Commodore 64 game did not provide
persistent save functionality.

For this Game Boy Color adaptation, an entirely new
save and checkpoint module was designed and developed
from scratch.

### New gameplay features

- Dedicated pause menu.
- SAVE GAME and LOAD GAME.
- CONTINUE directly from the startup screen.
- Persistent progress after powering off the console.
- Restoration of player position, RYO, KARMA and progression.
- Full health restoration (9 HP) when loading a checkpoint.
- Clear feedback when saving is temporarily unavailable.
- Starting a new game without deleting existing saves.

### Technical implementation

| Component | Implementation |
|---|---|
| Cartridge controller | MBC5 + RAM + BATTERY |
| Available SRAM | 8 KiB |
| Checkpoint records | Two alternating 28-byte records |
| Total storage | 56 bytes |
| SRAM utilization | 0.68% |
| Data integrity | Checksums and commit markers |
| Recovery | Previous valid checkpoint |
| Hardware testing | Physical OLED-modded Game Boy Color |

The storage module uses an alternating-record architecture.
If the newest save becomes incomplete or corrupted,
the previous valid checkpoint remains available.

Interrupted-write recovery was verified through automated
tests. Persistent save and load functionality was also
tested in PyBoy and on physical Game Boy Color hardware.

This is not a feature inherited from the original game.
It is an entirely new addition developed specifically
for this project.

The goal was to preserve the spirit of the original
while making the experience more convenient for
handheld gaming.


## Standalone engineering components

Selected independently developed components are
available with source code and automated tests.

| Component | Description |
|---|---|
| [Frame Phase Scheduler](examples/frame-phase/) | Simulation timing and integer interpolation |
| [Pause State Machine](examples/pause-state/) | Independent input and menu prototype |
| [Checkpoint Storage](examples/checkpoint-storage/) | Original persistent save system and corruption recovery |

Run all host-side tests:

    ./run-tests.sh

The examples do not require the original game assets
or the private game ROM.

All three modules passed native C tests with
AddressSanitizer and UndefinedBehaviorSanitizer.

The standalone SRAM demonstration also compiled
successfully with GBDK 4.5.0.


## Full game source and reproducible build

The complete V22.4 buildable source package is
located in the [game directory](game/).

- 122 C source files.
- 74 header files.
- 44 banked resource files.
- Native Game Boy Color engine.
- GBDK 4.5.0 and SDCC 4.5.1.
- Byte-for-byte reproducible 1 MiB ROM.
- Persistent SRAM save system.

Build instructions are available in
[game/README.md](game/README.md).

## Read the engineering story

- [Development diary](DEVLOG.md) — from C64 reverse engineering to the final hardware-tested candidate.
- [Architecture](ARCHITECTURE.md) — timing, banked memory, rendering and saves.
- [Testing](TESTING.md) — measured results and remaining verification gaps.
- [Changelog](CHANGELOG.md) — development milestones.
- [Credits](CREDITS.md) and [third-party material](THIRD_PARTY.md).

## Scope of this repository

This repository contains the V22.4 buildable source
package, technical documentation, development history,
standalone engineering examples and automated tests.

The original Commodore 64 executable, raw memory dumps
and private research archives are excluded.

This is an unofficial, non-commercial fan adaptation.
Third-party game content remains subject to the rights
of its respective owners.

The MIT license applies only to the explicitly licensed
independent engineering examples and host test runner.

Public distribution of the complete ROM and recovered
game resources remains pending rights clearance.


## Licensing

The independently developed engineering examples in
`examples/frame-phase`, `examples/pause-state`, and
`examples/checkpoint-storage`, together with the original
host test runner, are available under the MIT License.

See [MIT License](LICENSES/MIT.txt).

This license applies only to the independently developed
code and its associated example documentation.

It does not grant rights to the original Samurai Warrior
game, Usagi Yojimbo characters, trademarks, graphics,
music, dialogue, or other third-party intellectual property.

The complete source package contains recovered game resources.
These resources are not covered by the MIT License.

This is an unofficial, non-commercial fan project.
