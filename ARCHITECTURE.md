# Architecture

The private implementation targets the CGB with GBDK. This is an architectural description, not build instructions for the full game.

## Simulation and presentation

A fractional scheduler targets 50 Hz logic against the approximately 59.7275 Hz display. Interpolation is presentation-only: it does not write back into simulation state. Dense encounters may run below the target logic rate.

```mermaid
flowchart TD
    A[Controller input] --> B[Simulation and actors]
    B --> C[Render preparation]
    C --> D[Staged OAM and scroll]
    D --> E[VBlank deadline check]
    E --> F[Publish paired state or retain previous pair]
    B --> G[Audio request queues]
    G --> H[Timer-driven playback]
```

## Banked memory

The cartridge has 64 ROM banks (1 MiB). Main entry, interrupt paths and manual switching remain in fixed ROM; readers restore the caller's bank. Foreground scene code occupies bank 56 in V22.4. Bank 2 has 53 free bytes, while fixed-ROM tail headroom is 5,804 bytes. Fixed WRAM includes an aligned 160-byte OAM shadow.

## Graphics

Object budgeting respects the 40-object frame limit and 10-object scanline limit. The renderer stages OAM and camera scroll together. A missed commit deadline retains the previous pair. Background streaming writes to offscreen guard slots rather than currently visible map columns. Dirty object uploads have interrupt guards.

The pause overlay acquires temporary Window ownership, snapshots affected tile and attribute entries and LCDC/WY/WX/VBK, prevents conflicting HUD writes, then restores the snapshot on resume. Status updates use bounded 18×2 tile uploads in early VBlank.

## Audio

Timer-driven playback uses separate music and effect queues and banked streams. The private implementation adapts original audio requests; no original music or extracted stream data is included here.

## Persistent checkpoints

The MBC5 cartridge configuration reserves 8 KiB SRAM. Format v2 occupies 56 bytes: two 28-byte records at offsets 0 and 28 in SRAM bank 0. The record contains version, sequence, persistent gameplay fields, checksum and commit marker. Transient actor state and HP are not serialized. Loading rebuilds the area and sets HP to 9.

```mermaid
flowchart TD
    A[Choose target record] --> B[Invalidate target marker]
    B --> C[Write record body and checksum]
    C --> D[Commit marker last]
    D --> E[Validated readback]
```

The loader selects the newest valid sequence with wraparound ordering. If the latest record is invalid, it can recover the older valid copy. This is recovery against tested failure cases, not a guarantee against arbitrary SRAM corruption. The checksum covers RNG bytes; application readback comparison checks selected fields and omits the RNG array.
