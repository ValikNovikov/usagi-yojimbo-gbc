# Known issues

- V22.4 awaits physical OLED GBC and second-emulator confirmation. The owner confirmed gameplay SAVE and LOAD on the V22.3 flash cartridge and reported startup menu, Game Over START and pause status defects. The V22.4 fixes have PyBoy coverage.
- The V20.2 final-encounter movie dies in area 16 on V21 and V21.1. Area 17 ending and restart pass through an entry fixture. A matching controller movie from area 16 remains open.

- V20.2 still misses display deadlines during dialogue and dense combat. OLED timing and visual stability await hardware testing.

- V19.1 uses the bottom dialogue Window. The GBC Window covers all scanlines beneath its starting line, and a sprite text overlay would share the per-line actor budget. The upper dialogue placement remains unverified.

- V19 has not yet completed an uninterrupted title-to-ending controller run. The title replay reaches area 11. A separate area 16 fixture reaches the ending under normal controller input.
- Fourteen dialogue selectors were observed across the current emulator runs. All 42 decode, but later dialogue, encounter and special-event branches still need controller evidence.
- The native results Window preserves final KARMA/RYO and restarts through the title. The original score-table presentation is outside the implemented sequence.
- The script engine limits native-call operands to identified handlers and retains presentation adaptations for C64-specific commands.
- Audio timbre is a native approximation. The V18 audit found no change in timer cadence related to the earlier pitch report. Request 16 has no extracted stream.
- V17.5 is OLED approved. V19 awaits its own physical run. Busy scenes may still miss VBlank deadlines.
