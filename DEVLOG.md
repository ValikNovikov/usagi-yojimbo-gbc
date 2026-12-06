# From a cassette tape to a native Game Boy Color implementation

My older brother owned a Commodore 64. He loaded Usagi Yojimbo from cassette for me, and it became the first video game I ever played. I remembered that game throughout my life. This project is my way of revisiting that memory, not a commercial product.

## 1. Understanding the original

The research started from the C64 disk image, a saved execution state and RAM. I used AI-assisted analysis with VICE 3.10, Regenerator 2000 and Ghidra 12.2. Static disassembly and reconstructed pseudocode were compared against dynamic execution, joystick captures and memory changes. The work examined the 6510/6502 instruction model, VIC-II graphics, CIA and SID state, including carry, decimal arithmetic, dynamic control transfers and self-modifying code.

The merged joystick research recorded 3,825 instruction starts, 88 decompiled functions, 8,319 executed RAM bytes and instruction variants at 33 program-counter locations. Decompiled pseudocode was research evidence, not recovered original development source.

## 2. Why a native engine instead of a recompiler?

The initial experiment explored portable C translation and direct lowering to SM83, with cached guest state, mapped WRAM, decimal arithmetic and fallback execution. The portable harness recorded 1,812,756 gameplay observations and the native model matched 262,144 VICE decimal vectors.

The first native benchmark reportedly white-screened on hardware. A second made LCD, palette and font initialization explicit, added diagnostic stages, bounded timer batches and stack checks. The original white-screen cause was not reproduced. Physical benchmarks measured 250, 274, 224 and 268 target T-cycles per guest operation for binary, decimal, branch and leaf-call workloads respectively; the self-modifying-code workload measured 1,904. The memory workload mismatched on hardware.

The recorded C64 workload exceeded the bridge's throughput. This provided a practical reason to abandon a general translation approach in favor of a dedicated native GBC engine.

## 3. Early prototypes and scene iterations

Prototype V2 implemented a one-route playable slice with streamed columns and Window HUD; its largest sprite group peaked at nine 8×16 objects per scanline. Prototype V3 reused the renderer and adapted supplied graphics. These research versions and the later scene versions reused numbering; they are not a single unbroken sequence.

Scene V3 established damage, payment, packed BCD, contact predicates and frame decoding. Host tests covered 300,000 combat routine comparisons, 65,536 packed actor steps and 81,920 ordinary records. Two diagnostic replays covered 293 updates and 22 images.

V4 introduced bounded NPC command dispatch (10,070 matching cases and 200 live frame records). V5 integrated captured encounter initialization, attacks, RNG, damage and removal (20,000 attack routes including 851 contacts, and 65,536 RNG cases). V6 recovered dialogue selection and joystick normalization: 42 decoded entries and 2,048 input cases across both facings.

The surviving early records do not establish every individual V7, V8 or V10 change. V9 documents 18 area configurations, 4,993 columns, 117 spawn records and 126 graphics keys, plus banked audio playback derived from captured original requests.

## 4. V11–V14: growing the world and graphics

V11 introduced banked startup presentation, HUD and dialogue/death changes. V12 reduced column reads to one bank-switch pair; V12.1–V12.2 introduced audio cadence and queue tests, including 9,800 ticks of track/effect and loop testing. Maintenance and V13 addressed death coordinates, dialogue wrapping and a stalled NPC route command. Twenty-six host programs and seven selected PyBoy checks passed at that checkpoint; a controller path reached area 6 and an isolated ending fixture restarted.

V14 regenerated 126 normal frame keys byte-for-byte, added 81 alternate keys and verified 390 compressed pieces. The original log recorded 28/28 host programs; the restored checkout had fewer runnable legacy tests because of missing fixtures. The 207 total is a frame-key inventory, not a count of unique images.

## 5. V15–V17.3: timing, interrupts and boot recovery

V15 introduced a fractional scheduler targeting 50 Hz simulation against a 59.7275 Hz display and render-only interpolation. A 32,768-frame scheduler test and 80 portrait mood comparisons were among the host checks. Split-Window STAT/LYC experiments followed.

V16 ran the original world generator from a 64 KiB snapshot and compared 18 configurations, 4,993 columns and 117 spawns. Tests exercised 62,832 camera positions and 74,128 scrolling steps. V16.1 explored interrupt changes; V16.2 returned to one bottom Window and the earlier interrupt model. Owner feedback recorded flicker-free operation for V16.2.

V17 moved the upper HUD to objects and removed normal STAT IRQ use. V17.1 added HUD double buffering, NPC interpolation and a deliberate sword-reach adaptation; V17.2 staged OAM and scroll publication. Some builds failed to boot. V17.3 restored a bootable candidate, moved spawn and simulation into bank 7, and enforced linker bounds. Idle updates rose from 425 to 502 per 600 display frames; a held-Right route to area 5 fell from 8,596 to 6,914 frames. Aligned movement retained an identical simulation hash over 3,532 updates.

## 6. V17.4–V18: display and sound

V17.4 limited enemy HUD visibility to combat-ready actors and paged dialogue in the Window. V17.5 synchronized OAM and camera scroll commits, deferred late DMA and protected visible background slots with guard columns. A matched trace reduced DMA entries during scanout from 13 to zero and visible-slot writes from 208 to zero. V17.5 was accepted on the OLED GBC.

V18 audited the existing audio path rather than claiming a new sound engine at that milestone. Fifteen streams and 54,808 PAL playback ticks were verified. The cited route showed 502 timer ticks per 600 display frames with no queue overrun or underrun. Music and effects were accepted by listening on physical hardware; no physical frequency measurement was recorded.

## 7. V19–V20.2: gameplay and performance

V19 expanded actor commands, reactions, signaling and ending presentation. Controller routes reached area 11; all 18 area entries passed fixtures, and a separate final-encounter fixture reached the ending and restarted. V19.1 corrected portrait color with a dedicated palette and preserved four expressions.

V20 cached terrain, reused identical object cells, reduced staging work and avoided offscreen processing. NPC contact simulation improved from 27.21 to 29.20 ticks/s; guarded V20.1 reached 30.20. Its graphics upload guard prevented interrupt preemption during dirty-cell transfers. Crowded combat remained expensive. V20.2 corrected Game Over VRAM bank selection and bounty-hunter presentation/behavior after hardware feedback.

## 8. V21–V22: quality assurance

V21 corrected the general zero-mask RNG branch for NPCs. Two controller routes reached area 6; an older ending replay no longer completed. Rather than treating every changed replay as an engine defect, diagnostics identified the earliest sampled state divergence.

V21.1 corrected a Window write race and an LY-wrap deadline race. The release probe recorded 7,296 DMA starts with none late while LCD was on. V22 produced byte-identical builds matching the V21.1 ROM. Full uninterrupted campaign verification remained open.

## 9. V22.1–V22.3: pause and persistent saves

A generic pause state machine and standalone SRAM demo preceded integration. START became pause, SELECT remained gameplay restart. The graphical overlay temporarily owns the Window, blocks conflicting HUD updates, snapshots tiles and color attributes and restores display registers on resume. The runtime test verified an unchanged gameplay state over 180 paused frames.

V22.3 added two alternating 28-byte checkpoint records, title Continue and confirmed Load. A checkpoint saves location, player and camera coordinates, facing, currency, karma, route, payment gate and RNG state. Load rebuilds transient state and restores 9 HP. The commit marker is written last, so an incomplete newer record can leave the previous record available. Host tests simulate interrupted writes; emulator tests cover corruption and persistence. I confirmed SAVE and LOAD on the physical console.

## 10. V22.4: the hardware feedback loop

Manual GBC testing revealed a corrupted-looking title menu, stale text, overlapping save messages and a Game Over screen that ignored START. The problems were traced to palette/attribute selection, stale tilemap content, reading past string terminators and input dispatch ordering. V22.4 corrected these, added explicit save rejection reasons and limited status uploads to early VBlank.

Relocating the foreground scene to bank 56 recovered fixed-ROM headroom from 5 to 5,804 bytes. The two private archived builds match byte-for-byte; V22.4 loaded real SRAM data written by V22.3 in PyBoy. My subsequent physical test confirmed the corrected version worked. No exhaustive hardware power-cut test or second-emulator pass is documented.

## 11. How I worked

The development cycle was research, implementation planning, AI-assisted coding, GBDK compilation, host/emulator tests, manual play on a real OLED-modded Game Boy Color, bug reporting and another iteration. Photographs of defects helped communicate actual display problems. ChatGPT and Codex supported investigation, implementation, testing and documentation; I directed the project and evaluated the builds on real hardware.

This was not an exercise in generating a game with one prompt. Failed experiments and measurements informed architectural decisions, and working checkpoints were preserved before further changes.

## Coming full circle

The game that my older brother loaded for me from a cassette tape stayed with me for decades. Being able to play this native implementation on my own Game Boy Color means far more to me than the technical numbers alone.

Some games stay with us forever. This is mine.

*This account is based on the surviving private development records and release audit. Missing early chronology is intentionally left unresolved. The repository includes the complete V22.4 source package, reconstructed game resources, reproducible build instructions and a compiled ROM available through GitHub Releases. Third-party content remains subject to the rights of its respective owners.*
