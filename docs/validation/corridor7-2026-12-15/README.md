# Corridor 7 demo on the A4000TX, 15 December 2026

For the bundled demo, open **Display**, set **Video adapter** to **S3 / VESA**
and **Presentation** to **Adaptive**. Keep Direct rendering, 8 MB, EMS,
6,000 fixed cycles, SB Pro 2 and a 640 × 480 window.
Adaptive can skip intermediate VGA updates. The game still executes the
same guest CPU cycles per millisecond. Tests used temporary profiles. Fresh 1.0.7 Beta demo installs use the recommended settings. Upgrades preserve existing entries.

## Results

On S3 / VESA with Adaptive the ten-second mission interval took 11.14 and
11.09 seconds in two runs. Compared with 17.24 seconds for the saved
VGA / Normal settings, the mean represents about 55% higher guest
throughput. The session late audio count fell by about 80%.

Changing only presentation on VGA took the same interval from 17.24
seconds to 13.63 seconds. This is a 26.4% gain in emulation throughput, or
20.9% less elapsed time. The separate profiled pair measured 17.74 and
14.20 seconds. These are individual measurements on this machine.
See [measured runs](runs.csv) for unrounded timer counts.

| Test | Seconds for 10 guest seconds | Guest speed | Late audio submissions, full run |
| --- | ---: | ---: | ---: |
| VGA, Normal | 17.24 | 58.0% | 701 |
| Present every second refresh, diagnostic only | 14.81 | 67.5% | 340 |
| VGA, Adaptive | 13.63 | 73.3% | 289 |
| VGA, Adaptive at 320 × 240 | 13.38 | 74.7% | 273 |
| S3 / VESA, Adaptive | 11.14 | 89.8% | 146 |
| S3 / VESA, Adaptive repeat | 11.09 | 90.1% | 136 |

With VGA and profiling enabled, display wait plus copy fell from 23.2% to 5.9%
of elapsed gameplay time. Under Adaptive, guest CPU execution took 60.9%
and event handling 22.4%. Prioritise CPU dispatch and event cost for
further profiling. A GPU conversion would address only part of the
remaining display work. The VGA-only path preserves individual scanlines for
software that changes scanline registers mid-frame. S3 can collapse doubled
lines in this mode. The traces show 320 × 400 for VGA and 320 × 200 for S3,
both displayed at 640 × 480. This is a per-game recommendation.
Other games may depend on the more detailed VGA timing.

## Measurement

The installed Compat player matched the retained 1.0.2 build (CRC32
`FA5A2CB2`). A separate diagnostic linked the same CPU, VGA, audio and
presentation objects and added a guest input sequence, timing counters,
a bounded stop and a final screenshot. Diagnostic SHA-256
`f98c31532ff737f7f386b480293ebc37ad40df603da74059239c64534bae6e51`.
The A9 ran at the existing 800 MHz setting with a calibrated 400 MHz timer.
The demo ran from a RAM copy. Disk startup latency is outside the comparison.

Space at 3 s, Escape at 5 s and Return at 7 and 9 s were held for 130 ms.
Measure guest ticks 12500 through 22500. Hold Up at 13000 for 1200 ms,
Ctrl at 14600 for 320 ms, Right at 15100 for 780 ms, Left at 16800 for
760 ms, Up at 18300 for 540 ms and Ctrl at 19600 for 400 ms.

The VGA counter counts completed refreshes. The diagnostic sampled the
CRTC start address once per guest millisecond and hashed a grid in the
view on each new VGA frame. The matched VGA Normal and Adaptive runs recorded
701 VGA refreshes, 56 address changes and 87 sampled image changes, with
the same final sample hash. Sampling was only enabled for 320 × 400.
The S3 rows have blank sample fields. The Normal and S3 captures show
the same corridor with small differences in shading and HUD details. These checks can miss updates and include
palette animation. None is an exact count of unique 3D frames seen by
the player. The CSV uses 0 for Normal, 1 for Adaptive and 2 for fixed half
rate. Blank timing shares mean detailed profiling was off.

Session counters include boot and menus. The AHI late counter increments
when the preceding audio request has already completed at submission.
It cannot measure the duration of audible gaps. No listening check was
performed. All accepted runs passed the mapping, register, context and
clean release checks.


## Cycle checks

At 3,000 cycles from boot, the early menu sequence reached the exit
prompt. Excluded both attempts. For the in-mission cycle checks, another
diagnostic (SHA-256
`da3bfc2abfbca063573ad74c4e6bca19edb3f0d6817abe465553a1717dff194c`)
held 6,000 cycles up to tick 12000 and then applied the requested value
before the timed interval. At 3,000 cycles on VGA (LowC), guest time
advanced at 97.2% but the display start address changed only 23 times,
down from 56. Fewer game updates can make movement less smooth even when
the guest clock is closer to real time. The two lower-cycle runs are
exploratory because guest simulation and the final scene can diverge.

At 5,000 cycles on S3 (S3Five) guest speed was 97.2% with 45 start
address changes in 10.29 seconds and 54 late AHI submissions across
the session. For a similar trade-off use **Ctrl + minus** twice after
entering the mission at 6,000 cycles. Each press subtracts 500. This
is a temporary in-game adjustment. Use **Ctrl + plus** twice to restore
6,000. No new launcher preset is needed.

## Mission screenshots

| VGA, Normal | S3 / VESA, Adaptive |
| --- | --- |
| ![VGA profile](vga-normal.png) | ![S3 profile](s3-adaptive.png) |

The VGA image comes from the profiled BaseA run. Its sample hash matches NormalA, the unprofiled timing baseline. The S3 image comes from the first S3 run.

| S3 at 5,000 cycles | VGA at 3,000 cycles |
| --- | --- |
| ![S3Five](s3-5000.png) | ![LowC](vga-3000.png) |
