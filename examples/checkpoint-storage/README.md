# Persistent Checkpoint Storage

## Build the standalone Game Boy Color demo

Requirements:
- GBDK 4.5.0
- Game Boy Color emulator or compatible hardware

From the repository root:

    mkdir -p build
    "$HOME/toolchains/gbdk/bin/lcc" -Wm-yC -Wm-yt0x1B -Wm-yo64 -Wm-ya1 -DUSAGI_GBC -o build/sram-checkpoint-demo.gbc examples/checkpoint-storage/save_checkpoint.c examples/checkpoint-storage/sram_checkpoint_demo.c

### Demo controls

- A: Save synthetic checkpoint data.
- B: Load the latest valid checkpoint.
- Restart the emulator to verify SRAM persistence.

### Verified build configuration

| Property | Value |
|---|---|
| Platform | Game Boy Color |
| Cartridge | MBC5 + RAM + BATTERY |
| ROM size | 1 MiB |
| SRAM size | 8 KiB |
| Checkpoint footprint | 56 bytes |
| Build result | Passed |

The demo contains no original game graphics,
music, maps or dialogue data.

Host-side tests and standalone GBDK compilation passed.
Physical power-loss recovery testing remains unverified.

## License

MIT License. See [LICENSE](LICENSE).
