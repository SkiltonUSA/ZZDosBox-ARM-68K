# Descent performance tuning

Descent shareware 1.4 was measured on the A4000TX/ZZ9000 using its actual
completed-3D-frame counter. S3/VESA emulation, adaptive presentation and 10,000
cycles substantially improve the starting-room result without reducing detail.
The normal 32-instruction ARM JIT block limit is retained.

## Installed profiles and current review

The inspected launcher library has two distinct entries. Both use DOS/32A,
16 MiB and EMS. The global configuration has only `core=auto` active.

| Library entry | Program | Graphics | Cycles | Presentation | Display | Sound card |
| --- | --- | --- | ---: | --- | --- | --- |
| Descent | DESCENT.EXE | S3/VESA | 10,000 | Adaptive | Fullscreen | Off |
| Descent (shareware) | DCNTSHR.EXE | VGA | 6,000 | Normal | Workbench window | Sound Blaster Pro 2 |

### A4000TX tests on 15 December 2026

The earlier exit 20 was an allocation failure. Exec could see the ZZ9000
RAM again during these tests. The Expanded player obtained its contiguous
64 MiB allocation and passed the mapping check. No firmware change was made.

For the [1.0.6-dev launcher](launcher-preview.md), start with **S3/VESA,
Adaptive, 12,000 fixed cycles** for this low-detail scene with sound off.
Use **10,000 with Sound Blaster Pro 2** for steadier game time. Check dosbox.conf for overrides first.
Existing profiles were left unchanged.

| Fixed cycles | Presentation | Sound | Renders | Game FPS | Guest time / wall time |
| ---: | --- | --- | ---: | ---: | ---: |
| 12,000 | Adaptive | Off | 314 | 10.47 | 97.54% |
| 15,000 | Adaptive | Off | 334 | 11.13 | 81.89% |
| 12,000 | Every second VGA frame | Off | 303 | 10.10 | 93.96% |
| 10,000 | Adaptive | SB Pro 2 | 239 | 7.97 | 98.86% |
| 12,000 | Adaptive | SB Pro 2 | 266 | 8.87 | 90.12% |

Each row is a single 30-second first-mine sample using DCNTSHR.EXE with
DOS/32A, a scratch pilot, detail `5,0,0,0,0,0,0`, 16 MiB, EMS and S3/VESA
fullscreen. The diagnostic player uses the 1.0.2 Expanded core with a 4 MiB
JIT cache and the calibrated 400 MHz timer at 800 MHz. The counter measures
completed renders after a five-second settling period. The end screenshot
was taken after the sample. The 15,000 setting advanced the guest clock by
only 24.57 seconds in 30 seconds. Combat and other levels remain unmeasured.
Clock and build differences prevent a direct comparison with October.

[Filtered hardware logs and diagnostic hashes](validation/descent-2026-12-15/)
include the per-interval counters and shutdown records. The PRESENT counts
cover the whole launch including menus. Use DESCENTPROFILE for mine timing.

The 32 kHz stereo AHI worker completed all submitted samples without device
errors. Its late-submission counter was 177 at 10,000 cycles and 633 at 12,000.
[The worker](../amiga/dosbox/pc/audio_host.c) increments this when the preceding
request has already completed before the next submission. That covers startup
and menus too. It cannot establish the number or duration of audible dropouts.
A useful follow-up is to record these events during gameplay alone, with
audio queue depth and display-grant wait times, before changing buffer size.

### Optimisation priorities

1. At 12,000 Adaptive, CPU execution including helpers consumed 85.55% of the
   sample. In a [separate block trace](validation/descent-2026-12-15/hot-12.txt),
   seven blocks between 0x1da1ac and 0x1da5b6 accounted for 9.65% of 40,152,051
   block entries. The trace had no drops. Measure helper time for indexed byte
   loads, immediate SHR/SHLD pairs and signed division. Only omit flag writes
   when they are overwritten before any read or possible fault. The top single
   block at 0x1ce814 combines comparison and MOVSW (2.28% of entries).
   Entry counts indicate frequency alone. Exclude this trace from FPS results.
2. VGA capture took 4.58%, display grants 3.06% and copies 3.81%. Fixed
   divisor two raised combined grant and copy time to 10.19%. Keep Adaptive.
   [video.cpp](../amiga/dosbox/pc/video.cpp) converts rows before
   [direct.cpp](../amiga/dosbox/pc/direct.cpp) skips a presentation. Test
   deferring conversion on predictable skips while preserving palette changes,
   cancellation, VGA timing and the 100 ms refresh rule.
3. The optional TinyGL path receives a completed VGA bitmap. The 16 MiB
   profile selects Expanded. A GPU polygon path would need game geometry
   before Descent rasterises it. Changing the display backend alone cannot
   remove the x86 texture and geometry work.

### ARMv7 arithmetic experiment, 15 December 2026

Both players used the same 1.0.2 Expanded objects with the dynrec rebuilt
using Arm GNU 15.3.1, Cortex-A9, ARM mode and O2. The isolated candidate
adds two changes to the pinned core during staging.

- For a 16-bit SHLD with an immediate count of 1–16 after masking, replace
  the helper call with BFI, LSL and LSR when DOSBox has established that
  flags are dead. Keep the original implementation for live flags, CL and
  other counts.
- When EDX is the sign extension of EAX, use 32-bit signed division and
  remainder. Keep the wide path for other dividends. Guard divide-by-zero
  and minimum signed integer divided by −1 before writing either register.

The [linked arithmetic test](../scripts/test_dosbox_jit_math.py) runs DOS
code at two ARM relocation bases. It checks masked counts, preserved
upper bits, carry, quotient, remainder and #DE fault handling. The model
also checks for the three ARM instructions in the candidate JIT cache.
The [helper comparison](../scripts/compare_dosbox_jit_division.py) uses
512 synthetic inputs per range. Average ARM instructions for signed 32-bit
dividends fell from 200.69 to 105.77. For values drawn from the signed
36-bit range the means were 233.90 and 235.50. The game's operand mix is
unknown.

The A4000TX comparison held the ARM clock at 800 MHz and the guest at
12,000 fixed cycles with S3/VESA and Adaptive. Each row represents one
30-second starting-room sample in test order. The late counts cover the
whole session. The [records](validation/descent-2026-12-15/) use the
`jit-base` and `jit-math` prefixes and include SHA-256 hashes.

| Player | Sound | Renders | FPS | Guest speed | Late AHI submissions |
| --- | --- | ---: | ---: | ---: | ---: |
| Control | SB Pro 2 | 257 | 8.57 | 91.54% | 632 |
| Candidate | SB Pro 2 | 262 | 8.73 | 88.80% | 736 |
| Candidate | Off | 314 | 10.47 | 97.30% | — |
| Control | Off | 313 | 10.43 | 97.00% | — |

Keep the production player. With sound, the candidate gained five renders
while guest speed fell by 2.74 percentage points and the late count rose by
104. With sound off, the difference was one frame over 30 seconds. Each
configuration has one sample, so the measurements do not establish
a repeatable gain. All four runs passed the shutdown checks.

The optional `--pc-jit-math` switch requires `--pc-dynrec` and a separate
`--output` directory. To check a linked test build, run the commands below
with the ARM model Python environment and the two build directories.

```sh
python3 scripts/test_dosbox_jit_math.py "$candidate"
python3 scripts/test_dosbox_jit_speculation.py "$candidate"
python3 scripts/compare_dosbox_jit_division.py "$control" "$candidate"
python3 scripts/analyze_dosbox_descent.py docs/validation/descent-2026-12-15/jit-*.txt
```

### Reproducing diagnostic results

Use an isolated Expanded dynrec build with `--pc-descent-clock` and
`--pc-runtime-clock`. The gameplay clock uses the host-selected 333,333,333
or 400,000,000 Hz timer for both warmup and measurement. Keep the ARM clock
fixed throughout each run. Calibration happens at startup. For a separate
block-count run, add `--pc-jit-hot` and check the scoped flag and dropped counts.
The analyzer rejects instrumented runs, interrupted samples and failed teardown.

```sh
python3 scripts/test_dosbox_descent.py
python3 scripts/test_dosbox_jit_hot.py
python3 scripts/analyze_dosbox_descent.py docs/validation/descent-2026-12-15/{adaptive-12,adaptive-15,fixed2-12,sound-10,sound-12}.txt
python3 scripts/analyze_dosbox_descent.py --legacy-666 amiga/records/2026-10-18/descent-performance/low-new.log
```

Omit `--legacy-666` for calibrated builds. The option explicitly allows
historical logs that lack a timer report. Native and linked ARM model checks
cover timer logic, JIT execution and SIMD restoration. The installed player remains free of the diagnostic hooks.

## Historical controlled maximum-detail comparison

Thirty-second stationary samples in level 1, Trainee difficulty, default
cockpit, maximum detail, sound off, DOS/32A 7.35, 16 MiB guest RAM and EMS on.
The game executable, scene and detail settings are identical between rows.

| Configuration | Rendered FPS | Guest time / wall time |
| --- | ---: | ---: |
| VGA, 6,000 cycles, normal presentation, window | 3.10 | 72.0% |
| VGA, 6,000 cycles, normal presentation, fullscreen | 3.13 | 73.3% |
| S3/VESA, 6,000 cycles, normal presentation, fullscreen | 3.57 | 83.8% |
| S3/VESA, 10,000 cycles, adaptive presentation, fullscreen | 7.10 | 97.1% |
| Same settings, experimental 64-instruction JIT blocks | 7.17 | 97.7% |

The accepted tuning improves the fullscreen maximum-detail sample by **126.6%**.
Window versus fullscreen alone differed by only about 1% in the baseline.
The larger JIT blocks changed the result by under 1%; that is insufficient
benefit to promote a broader recompiler change. These are individual controlled
samples, not a whole-game average or a CPU-equivalence rating. Audio-on results
are not established by these sound-off measurements.

## Existing custom-detail profile

![Descent first mine on the A4000TX / ZZ9000, tuned custom-detail profile](screenshots/descent-gameplay.png)

Captured from the installed player after tuning; the FPS below comes from
separate timed samples, not an overlaid display-refresh counter.

The original installed Descent profile already used adaptive presentation and
custom detail `5,0,0,0,0,0,0`. This needs a separate comparison; the 126.6% figure
above is not presented as its before/after improvement.

| Configuration, fullscreen and adaptive | Rendered FPS | Guest time / wall time |
| --- | ---: | ---: |
| Existing VGA and 6,000 cycles | 4.47 | 87.1% |
| S3/VESA and 10,000 cycles | 8.63 | 97.8% |

This is **93.3% higher rendered FPS** at the existing detail level. Only the
original Descent profile’s adapter and saved cycles were changed; its fullscreen,
adaptive presentation, sound and game-detail choices were retained.

## Where the improvement comes from

- **S3/VESA graphics emulation:** this core's plain VGA path captures Descent
  as 320×400; S3 captures 320×200 with vertical scaling. Its batched VGA drawing
  reduces event dispatch and duplicate scanline work. At 6,000 cycles, measured
  gameplay event time fell from 23.2% to 1.6%. This is the emulated PC graphics
  adapter, not a new ZZ9000 GPU driver or a game modification.
- **Adaptive presentation:** reduces intermediate VGA presentations while
  continuing guest execution. Descent renders far fewer 3D frames than its VGA
  refresh rate. Reducing display handoffs frees time for x86 execution; the
  final adaptive divisor was two in the tuned maximum-detail sample.
- **10,000 guest cycles:** uses the recovered execution headroom. Measuring guest
  milliseconds alongside wall time prevents interpreting slow-motion emulation
  as a successful FPS improvement. The tuned maximum-detail sample advanced
  29.128 guest seconds in 30.000 wall seconds.
- **JIT block experiment:** 32 versus 64 instructions retained the same 4 MiB
  code cache and paging guard. Correctness tests passed, but the observed gain
  was too small to warrant changing the normal runtime.

No new NEON kernel, TinyGL transformation, x87 optimisation, firmware or game
patch is responsible for these results. They use the existing accelerated core
and graphics paths more effectively.

## Measurement and validation

The [original Descent renderer](https://github.com/videogamepreservation/descent/blob/master/MAIN/RENDER.C)
increments `FrameCount` after `render_mine()` and `g3_end_frame()`. Its debug FPS
display is absent in release builds. Native guest-RAM snapshots and x86
disassembly identified the corresponding function in the supplied executable.
Both installed EXE filenames have the same MD5: `d1de6a993724d7b2ab4939a66f15f1e5`.

The isolated `--pc-descent-clock` build recognizes the render function's code,
reads its relocated counter operand and never writes guest RAM or registers.
It settles for five wall seconds, samples for thirty, then requests normal
shutdown. The October runs used a fixed 333,333,333 Hz A9 timer.
The profiler samples exclusive gameplay CPU, event, capture, grant and copy
costs across that same interval. The on-screen VGA-refresh FPS counter is not
used as the game's FPS measurement.

Native tests cover recognition, relocation, counter resets, altered code,
ambiguous matches and memory bounds. Linked ARM tests cover self-modifying JIT
lookahead, EGA/PIT output, two allocation addresses across the test set, profile
publication and SIMD restoration. Accepted physical logs require intact JIT and
SIMD reports, zero register/cache-witness mismatches and released owned memory.

An intermediate expanded-profile build overlapped its timing fields with the
JIT diagnostic report. Its fullscreen/12,000-cycle attempts are excluded. The
corrected report uses exclusive space at `PC_VIDEO + 0xe00`; ARM tests caught
and then verified the correction. The original 48-byte windowed baseline was
unaffected. Diagnostic builds do not replace the normal player.

## Historical launcher changes

Launcher **0.22.4-dev** adds 10,000 to the per-program CPU-cycle choices while
retaining the previous 1,000/3,000/6,000 values. A global `dosbox.conf` cycles
override still takes precedence. The live ZZ9000 temperature remains beside
the version. Game data and private pilot/configuration files are not included
in this repository.

## Historical evidence

[Accepted hardware logs, build hashes and test records](../amiga/records/2026-10-18/descent-performance/)
include the original-detail and maximum-detail comparisons. The standalone
launcher build passes warnings-as-errors and profile/session round-trip tests.
The installed launcher and library were checksum-verified, with rollback copies
retained. Runtime executables, other game profiles and game files were unchanged.

The installed production player was launched from the updated MUI library,
reached the first mine and exited with F10. Its log confirmed S3/10,000 cycles,
intact JIT/SIMD diagnostics, restored registers/cache and released owned memory.
The launcher returned normally.
