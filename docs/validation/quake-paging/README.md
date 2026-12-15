# Quake 1.06 paging experiment

On 15 December 2026 the ZZ9000 ran the same short shareware demo at **1.79 FPS** with the reference player and **1.89 FPS** with inline lookup of allocated high TLB banks. This is a 5.8% increase for this sample. [Paired fetch](#decoder-and-x87-follow-up) later reached 1.98 FPS. [Grouped paged JIT](#paged-jit-follow-up) still needs hardware timing. Both players kept the normal guard that runs paged code in the interpreter.

## What changed

A native instrumented Quake run at 3,000 cycles with sound disabled counted 25,937,125 of 25,953,415 paged opcode and prefix fetches in the linear address range `0x10000000–0x10ffffff` between guest milliseconds 34,000 and 42,500. This is a virtual address range even with 8 MiB of guest RAM.

The isolated build option `--pc-inline-tlb-banks` lets the normal interpreter find an already allocated high bank without a function call. The existing helper still handles allocation. All page handlers, faults, invalidations and write checks remain in place. The player grew by 80,368 bytes. The switch requires `--pc` and a separate output directory and defaults to off.

## Physical comparison

A4000TX, ZZ9000 at 800 MHz, Compat 1.0.2 objects, 4 MiB JIT cache, 8 MiB guest RAM, EMS, 6,000 cycles, S3, 320 × 200 guest video, adaptive presentation in a 640 × 480 window. Both diagnostic players rebuilt core_normal.cpp at -O2 and included the same host timer. Each launch used a fresh process and temporary RAM files. SB16 was enabled with 32 kHz stereo AHI output.

The first 32 packets of demo1 (The Necropolis) ran with CD audio disabled and the normal viewport. The guest ran `QUAKE.EXE -nocdaudio -condebug +exec zzbench.cfg`. The config starts `timedemo zzbench`, waits one frame and echoes `ZZBENCH_BEGIN`. The host timed console writes from that marker to the report of 27 frames. Each build's rate is 54 divided by total elapsed seconds across its two runs.

| Order | Build | Elapsed seconds | Real FPS | Paged fallbacks over session |
|---|---|---:|---:|---:|
| 1 | Reference | 15.138382 | 1.784 | 42,705 |
| 2 | Inline | 14.248742 | 1.895 | 42,713 |
| 3 | Inline | 14.298902 | 1.888 | 42,706 |
| 4 | Reference | 15.065507 | 1.792 | 42,713 |

Quake reported 8.1 guest seconds and 3.3 guest FPS every time. The host timer includes console write latency. This short sample cannot predict full-level performance. Whole-session CPU time fell from about 41.1 to 38.8 seconds. Audio delivery still recorded 819–823 gaps per session.

## Control workload

Doom 1.9 shareware used `DOOM.EXE -nosound -timedemo demo1` with the same emulator settings and a 10,000 ms guest time limit. This measures startup and early demo throughput only. All four samples completed at 698 emulated video frames and zero paged fallbacks. Reference wall times were 21.996 and 22.175 seconds. Inline times were 21.793 and 21.822 seconds. The 1.3% throughput difference lacks a corresponding CPU time reduction. No Doom gameplay benefit has been established.

[Measurements](runs.csv) use the same reference, inline, inline, reference order for each program. CPU ticks use the 400 MHz global timer and include startup. The audio counter measures late submissions and cannot establish which were audible. All eight processes exited with status zero, released their allocations and restored register state. The clock stayed at its existing setting and the launcher configuration CRC32 remained B1978AC9.

## Separate experimental JIT checks

The Expanded player with `--pc-paged-blocks` now admits additional register-only integer operations, including multiplies, shifts and sign or zero extension. It still stops at memory operands, control transfers, prefixes and page boundaries. This path was tested in the ARM instruction model only. The Quake timings above use the Compat interpreter for paged code.

- Both reference and inline ARM payloads passed seven paging fixtures at each of two simulated timer rates using `scripts/test_dosbox_paging_cases.py`. These include remapping and self-modification in bank 16, a cross-page fetch fault in bank 255 and a read-modify-write fault in bank 1.
- The Expanded test payload with a fallback budget of 256 passed seven fixtures at two load addresses using `scripts/test_dosbox_expanded.py --paging-only`. The arithmetic case recorded 24 paged dispatches per run.
- The native expanded and paged_blocks tests passed with address and undefined-behaviour sanitizers.

### Diagnostic player SHA-256

| Player | SHA-256 |
|---|---|
| Reference | `191d787eac52fc12fae71f3dd573a4367692f43fdbd74d3bf314272a4fc30789` |
| Inline | `8096803175645f36b32b6d9c3ba9e6208f9a3538a7d1656c24ca832c24138266` |

## Decoder and x87 follow-up

[All follow-up runs](follow-up.csv) used temporary copies on the A4000TX. Quake used the same timing markers, workload and settings as above. Rates are total game frames divided by total wall time for each pair.

| Quake diagnostic | Runs | FPS | Relative to inline |
|---|---|---:|---:|
| Inline banks | refA, refB | 1.881 | baseline |
| Inline banks plus x87 changes | floatA, floatB | 1.886 | +0.25% |
| Inline banks plus paired fetch | fetchA, fetchB | 1.984 | +5.45% |

The native trace counted 876,363 FXCH instructions among 4,074,302 x87 opcode bytes. Specialising FXCH and inlining the existing 32-bit float and integer memory helpers gave inconsistent changes across runs. That experiment was dropped.

The retained experiment uses `--pc-inline-tlb-banks --pc-paired-fetch` with an isolated PC build. It reuses the opcode's direct read mapping for the immediately following ModR/M byte only. It fetches the byte on demand, refreshes the mapping on prefixes and takes the original path at a page boundary or on handler-backed code. The default stays unchanged. The two short samples do not establish full-game speed or audio quality.

### Other games

A separate pair of Expanded players compared the original interpreter (Norm) with inline banks plus the experimental x87 changes (Fast). Neither included paired fetch. Both games logged zero paged fallbacks. These are single 30-second samples after five seconds of settling. The S3 window used 320 × 200 guest video with Adaptive presentation, 486 CPU settings, EMS and SB16.

| Workload | Settings | Norm | Fast |
|---|---|---:|---:|
| Descent shareware, first mine | DOS/32A, 16 MiB, 12,000 cycles, low detail | 254 frames, 8.47 FPS | 263 frames, 8.77 FPS |
| Duke Nukem 3D shareware, E1L1 | 8 MiB, 10,000 cycles, DNRATE | 162 frames, 5.40 FPS | 161 frames, 5.37 FPS |

The observers read Descent's render count and Duke's render history index. DNRATE was entered through the guest keyboard. Both counters used the 400 MHz timer at the existing 800 MHz ARM setting. The Duke build path now uses the runtime timer calibration when enabled. Its synthetic tests check both rates and reject mid-sample rate changes. These results do not establish a shared speedup.

### Verification

Five native Quake images matched byte for byte with and without paired fetch at 35,500, 37,500, 39,500, 41,500 and 42,500 guest ms (3,000 cycles, sound off). The diagnostic ARM payload and a separate Compat 1.0.5 Beta build both passed 18 paging runs, including a fault on a ModR/M byte across a page boundary, plus four alias and x87 state tests. The separate build reused the recorded picolibc setjmp and srandom objects and matched the measured decoder object exactly. Only diagnostic players ran on the physical Amiga.

| Diagnostic binary | SHA-256 |
|---|---|
| QBank | `8096803175645f36b32b6d9c3ba9e6208f9a3538a7d1656c24ca832c24138266` |
| QFloat | `99e12a651ebdde57a20bed45cfd08298d14ddd36df6269ee0b899b42049e2aa0` |
| QFetch | `d2ce4b5620b2c10adc81770a8a0f38aa9c008745635f37f813d6f957a2411f2a` |
| Norm | `64a8e9a14793ae100f464810c6f2433befc176132b3459b8754c756129d6ecf8` |
| Fast | `2851aece68c6467acf2c9ff4e9404edaa3fe62ee7c0e6a2f38e205995e79f5c6` |

## Paged JIT follow-up

One repeat with QFetch on the 800 MHz ZZ9000 completed 27 game frames in 13.532866 wall seconds (1.995 FPS), with 42,713 paged fallbacks and 821 late audio submissions over the session. It exited cleanly. The bridge lost contact during the subsequent QAddr launch. QAddr was an interpreter address-fetch experiment. Its completion and cleanup are unverified. The Expanded paged JIT comparison did not start on hardware. Keep normal paging as the default.

### Where the JIT runs out of work

A separate native trace used 3,000 cycles with sound off, between 35,500 and 42,500 guest milliseconds. The trace counted paged opcode dispatches, including prefixes. It applied the register-only classifier to directly mapped, unprefixed 32-bit opcodes, stopping runs at ineligible bytes, page ends or 32 instructions. This estimates opportunities before scheduler and cache checks. It does not count actual ARM translations.

- 6,959,110 of 21,374,348 dispatches (32.6%) passed the classifier.
- 2,790,533 of 3,929,202 [eligible runs](register-runs.csv) (71.0%) contained just one instruction. The average was 1.77. Entering the translator for every short run has little room to pay for the dispatch and page checks.
- The QAddr experiment reused the direct mapping for 3,204,666 absolute 32-bit displacements. It required 32-bit addressing, ModR/M matching `(rm & 0xc7) == 5`, the expected fetch position and all six bytes on the same page. All five native frames matched the paired-fetch reference. Hardware speed remains unknown.

### Guard and validation

The grouped path now declines a run that exceeds the available cycle budget. A 16-bit segment that ends before the current page also falls back. Truncating the newly classified run could still select a longer cached translation at the same physical offset. The fallback keeps page permission checks, invalidation and the interpreter's scheduled events in place.

The timed Expanded diagnostic passed 20 paged-JIT fixture runs across two ARM load addresses. QAddr passed 20 interpreter paging runs at two simulated timer frequencies. Both passed two alias-code and two x87 state checks. These checks use the ARM instruction model. The new fixtures include remapping and modifying a high-bank block through its physical alias, a fault fetching the ModR/M or displacement and a fault on a read-modify-write operation.

| Isolated binary | SHA-256 |
|---|---|
| QAddr/QAddr | `843622a4a6e300485e044722c1acc88db87389d42857619e5ee485a442e0ffe5` |
| Paged/Paged | `26dd12191a401c602306a8a50479d656f36b47d8df2b19fb40798216f34f05df` |
| PlayerPaged/ZZDosBox-Expanded | `7320d8d1306094587bcb89e009c1a55b3a7272a671cba9a2739d27cc4a3f3183` |

### Rebuild check

An isolated 1.0.5 Beta Expanded rebuild produced a 1,433,924-byte player. It reused the recorded picolibc setjmp and srandom objects. Its interpreter object matched the timing diagnostic byte for byte. The rebuild excludes the diagnostic counters and automatic timedemo stop. No installed player changed.

Use the Expanded profile with a separate output directory, a 4 MiB JIT cache, runtime clock calibration, inline JIT reads and these experimental switches.

```sh
--pc-inline-tlb-banks --pc-paired-fetch --pc-paged-blocks --pc-paged-burst 256
```

The rebuilt player passed 52 ARM model runs. The normal paging runs observed zero JIT dispatches while paging was enabled. The grouped runs verified opt-in, a positive dispatch budget and execution of paged code.

| Test script | Runs |
|---|---:|
| `scripts/test_dosbox_expanded.py BUILD` | 8 capability and 20 paged JIT |
| `scripts/test_dosbox_paging_cases.py BUILD` | 20 normal paging |
| `scripts/test_dosbox_smc_fpu.py BUILD --output SCRATCH` | 4 code alias and x87 |

The next physical comparison should use the same instrumented Expanded executable with `--paged-jit off` and `--paged-jit on`, in both orders. Compare the timedemo markers and log paged group entries, new translations, fallback calls and cleanup for each run. Avoid comparing the Expanded player directly with the Compat reference to infer JIT speed.
