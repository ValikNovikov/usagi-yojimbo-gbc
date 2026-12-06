# Project status

V22.4 is the current UI fix candidate. It addresses the startup menu, Game Over START handling and pause status defects reported on the owner’s OLED GBC with V22.3. The owner verified V22.3 gameplay SAVE and LOAD on the flash cartridge. V22.4 has host and PyBoy evidence and awaits its own hardware test. [V22.4 verification](TESTING.md#v224-physical-gbc-ui-fixes)

V21.1 was the technical QA baseline. It fixes a Game Over Window upload race and an LY-wrap deadline race. PyBoy verified two controller routes to area 6 and repeated restarts. Final-encounter and physical GBC confirmation remain open. [Technical verification](TESTING.md#v211-technical-release-verification)

V19 provides the current gameplay implementation. V17.5 was accepted on physical OLED GBC as commit `f7ad469` and is tagged `v17.5-hardware-approved`. Its ROM and symbols are preserved in `checkpoints/`. V18 is closed with that audio implementation.

V19 adds recovered interpreter cases and a native results Window behind the existing terminal condition. The maintained host suite covers all area configurations and spawn records. PyBoy verified all 18 area entries in isolated fixtures, merchant payment, food recovery and ending restart. Title-driven routes reached area 11 via areas 5, 6, 15, 10 and 14, and area 2 through the first alternate exit. A separate area 16 controller fixture completed the final encounter, ending and restart. See [V19-COVERAGE.md](V19-COVERAGE.md).

V19 is open pending a title-to-ending controller run, remaining dialogue and event branches, and physical confirmation.
