# Verification and limitations

The following are historical measurements from the private development logs and release audit. The repository includes the V22.4 buildable source package, native regression tests and emulator testing tools. Some historical tests require private reference fixtures that are not included in this source export. The exported source package has been independently compiled and verified to produce a byte-for-byte identical V22.4 ROM.

| Scope | Recorded result |
|---|---|
| Maintained host suite | 33 executable invocations plus world-fixture comparison |
| World and spawn | 18 area configurations, 2,808 spawn-state comparisons, 324 route-gate cases |
| Rendering tests | 10,000 randomized OAM frames; 62,832 camera positions; 74,128 scroll steps |
| Audio | 15 request streams; 54,808 PAL playback ticks |
| V22.4 release DMA probe | 7,285 starts; latest LCD-on start LY 151; zero interrupts within guarded Game Over store boundary |
| V22.4 motion probe | 252 guard-slot writes, zero visible-slot writes, zero DMA entries during scanout |
| V22.4 object verification | 3,466 sampled cells matched ROM; observed 40-object/10-per-line caps respected |
| SRAM | Host interruption/corruption/rollover tests; PyBoy cold boot, recovery and V22.3 compatibility |
| Builds | Two independent private GBDK builds matched byte-for-byte |

## Performance (emulator measurements)

| Metric | Before | After |
|---|---:|---:|
| V17.3 idle HUD mean T-cycles | 33,650 | 10,215 |
| V17.3 walking terrain mean T-cycles | 8,044 | 3,016 |
| V19.1 → V20 NPC contact sprite allocation T-cycles/call | 26,437 | 21,963 |
| V19.1 → V20 → V20.1 NPC contact logic ticks/s | 27.21 | 30.20 |
| V20 → V20.1 NPC contact OAM commits/s | 34.51 | 36.17 |

These are specific PyBoy workloads, not universal game FPS or physical latency measurements.

## Final candidate

V22.4 private ROM SHA-256:

`cd7f2a935ad1482fb9224010333e99052a5bc4d86193117fe03b713b9bc277d3`

| Resource | Measured result |
|---|---:|
| Fixed ROM free | 5,804 bytes |
| Bank 2 free | 53 bytes |
| Fixed WRAM (including OAM shadow) | 2,431 bytes |
| HRAM | 19 bytes |
| Peak observed stack watermark | 278 bytes |
| Save records | 56 bytes |

## Physical acceptance

The owner reported V17.5 OLED acceptance, V18 audio acceptance, V22.3 gameplay SAVE/LOAD on a physical flash cartridge, and successful V22.4 testing after UI fixes. These are manual observations; a detailed per-scenario V22.4 hardware checklist is not available in the audited record.

## Remaining gaps

- No documented uninterrupted title-to-ending controller run; isolated ending/restart fixtures passed.
- No documented second-emulator pass.
- Dialogue trigger coverage remains partial (14 of 42 selectors observed in emulator runs).
- Original score-table presentation differs.
- No physical interrupted-write recovery campaign or final-candidate physical throughput/latency measurement.
