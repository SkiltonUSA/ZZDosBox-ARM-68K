# ZZDosBox — 1.0.8 Beta

<!-- current-release -->

**DOSBox for AmigaOS and the ZZ9000 Cortex-A9**. Open the built-in DOS prompt, boot your own MS-DOS 6.22 image or set up a hard drive from the new Home page.

[Standard installer](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/download/v1.0.8-beta/ZZDosBox-1.0.8-beta-standard-amipkg.lha) · [With Demos](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/download/v1.0.8-beta/ZZDosBox-1.0.8-beta-demos-amipkg.lha) · [Installation](docs/amipkg-installers.md) · [Changes](docs/release-notes.md) · [Library guide](docs/amiga-dosbox-launcher-navigation.md)

## Home

![ZZDosBox 1.0.8 Beta Home on the A4000TX](docs/screenshots/launcher/home.png)

- **Launch DOS** opens DOSBox DOS 5 with the Amiga drawer `Drives/C` as C:. You can start with an empty Library.
- **Boot MS-DOS** uses your own `Disks/DOS622.IMG`. Microsoft software is supplied separately.
- **Create drive…** makes a 32, 64, 128 or 256 MiB FAT16 image. **Attach drive…** adds an existing partitioned raw FAT image. Use an 8.3 name such as `GAMES.IMG`.
- Select **Library → OS** to launch a drive later. Use **Drives & media** for Workbench transfers.

[Home and disk setup](docs/amiga-dosbox-launcher-navigation.md) · [Shared drives](docs/amiga-dosbox-shared-drives.md)

## Corridor 7 on the A4000TX (1.0.7 profile tests)

| VGA · Normal | S3 / VESA · Adaptive |
| --- | --- |
| ![Corridor 7 mission with the previous VGA profile](docs/validation/corridor7-2026-12-15/vga-normal.png) | ![Corridor 7 mission with the new S3 profile](docs/validation/corridor7-2026-12-15/s3-adaptive.png) |
| 58.0% of real time | 89.8% and 90.1% of real time |

On the ZZ9000 at 800 MHz, ten seconds of scripted gameplay took **11.1 seconds** with the new profile, down from 17.2 seconds. That gives about **55% more emulated game time per second**. Late audio submissions dropped by about 80% across the test sessions. These results measure game speed. Audible quality still needs a listening check.

New demo installs use **S3 / VESA**, **Adaptive**, 6,000 fixed cycles, 8 MB, EMS, SB Pro 2 and a 640 × 480 window. Upgrades keep existing profiles. Select Corridor 7, open Display, change Video adapter and Presentation, then choose Save settings.

<details>
<summary>Lower cycle settings and gameplay captures</summary>

| S3 / VESA at 5,000 cycles | VGA at 3,000 cycles |
| --- | --- |
| ![Corridor 7 with S3 and 5000 cycles](docs/validation/corridor7-2026-12-15/s3-5000.png) | ![Corridor 7 with VGA and 3000 cycles](docs/validation/corridor7-2026-12-15/vga-3000.png) |

Both trials started at 6,000 cycles and switched in the mission. At 5,000, S3 reached 97.2% of real time with fewer display page changes. Try Ctrl + minus twice during play. The bundled profile keeps 6,000 because the display changed pages more often in that test.

</details>

[Measurements and limits](docs/validation/corridor7-2026-12-15/README.md) · [Test results](docs/validation/corridor7-2026-12-15/runs.csv) · [Remaining work](docs/remaining-work.md)

## Current release — 1.0.8 Beta

[Release and downloads](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/tag/v1.0.8-beta) · [Build identities](docs/installer-refresh-inputs.json) · [Release process](docs/release-process.md)

- **Home** opens first. Choose Games, Applications or OS to jump to the Library with the search cleared.
- **Installation:** open `ZZDosBox` at the top level; `Config/` holds launcher settings.
- **Settings → ZZOverclock:** 666.7 MHz or experimental 800 MHz, with Apply and Refresh.
- The clock service is optional; standard XACP installations can still run the emulator.
- Destination selection and dependency checks; existing settings and saves are preserved.
- Archives include the main README as `readme.txt`, plus `about.txt` and `licence.txt`.
- Launcher and release use the same version number. No automatic clock change or firmware installation.

Standard and with-demos editions are available. Compatibility, Expanded, memory-debug,
network JIT, software-OpenGL and Windows players calibrate presentation timing for
666.7/800 MHz at launch. Legacy silent/scanline and network-interpreter players retain
their earlier builds; use 666.7 MHz for their timing measurements.
[Runtime identities and release checks](docs/runtime-clock/release-1.0.2/README.md).

ZZDosBox is based on
[dosbox-libretro](https://github.com/libretro/dosbox-libretro).
The ARM runs the emulated PC; the 68K handles the MUI interface, AmigaOS services
and display coordination through [Xanxi's XACP platform](https://github.com/Xanxi-Amiga/XACP-ZZ9000).

[Development builds](#development-builds) · [Changelog](CHANGELOG.md) · [Features](#features) ·
[Technical specifications](#technical-specifications) · [Research](#research-and-academic-references) ·
[Dependencies](#dependencies) · [Networking](#networking) · [Build instructions](#build-instructions) ·
[Benchmarks](#benchmark-results) · [Screenshots](#launcher-screenshots) ·
[Performance](#optimisation-history) · [Credits](#credits-and-licences)

## Windows for Workgroups 3.11

![Windows for Workgroups 3.11 Program Manager running in ZZDosBox on the A4000TX and ZZ9000](docs/runtime-clock/remaining-variants/windows-interpreter.png)

Program Manager on the Windows interpreter build recorded for the 1.0.2 release. The overlay
shows presentation FPS, not an application benchmark. [Build and test details](docs/runtime-clock/remaining-variants/README.md).

## Development builds

**Runtime timing calibration:** packaged in 1.0.2 for the players listed above.
Historical candidate measurements retain their tested build identities.
[Validation and limits](docs/runtime-clock/README.md).

[JIT/x87 compatibility checks](docs/validation/smc-fpu/README.md): page-crossing
aliased code writes and rounding/state restoration pass in the ARM instruction
model and on physical hardware at 800 MHz, with clean teardown.

[Quake paging experiments](docs/validation/quake-paging/README.md) cover interpreter fetch and register blocks. The published installers retain the previous players.

**Paged JIT and save states:** bounded register-block candidates and coordinated real-mode
CPU/x87 checkpoints are under test, including atomic malformed-state rejection.
Full game save/load is not available;
no paged-JIT speed gain has been established for the released player.
[Implementation, tests and remaining work](docs/paged-jit-and-save-states.md).

**Parked experiment — [Glide-to-RasterIX translator](amiga/dosbox/glide/README.md):**
The following records describe the experimental firmware, not the released
player or an active development priority. The matching FPGA/firmware completes
physical GPU batches with pixel
verification and clean shutdown. At 800 MHz ARM, the 1,000-frame test measured
**9,302 offscreen FPS** for a **64 × 72 RGB565 solid triangle**, including Core0
preparation, submission and completion polling. This is a small rendering test;
this synthetic result does not predict GTA performance.
[Results and raw logs](amiga/dosbox/glide/validation/measure/hardware/README.md).

- Clear, solid, additive, textured and alpha-blended correctness scenes pass.
- Batches of 1, 10, 100 and 1,000 frames complete and release the GPU cleanly.
- The carry-free texture-address build meets declared routed setup/hold timing,
  including the current 1920×800 Workbench mode. Timing-coverage gaps remain.
- The live GTA ECTS candidate now renders a captured street scene through
  RasterIX, including textures and framebuffer edits. General Glide compatibility
  and comprehensive visual validation remain unfinished.
- [Guest triangle batching](amiga/dosbox/glide/experimental/guest-draw.md) now passes
  native, firmware-validator and Cortex-A9 model checks, including packet rollover
  and failed-submission handling. Live guest transport now runs on hardware.
- The [larger workload test](amiga/dosbox/glide/validation/workload/README.md)
  renders 320 textured triangles at **54.47 FPS (320×240)** and **45.57 FPS
  (640×480)**, averaged across three 100-frame runs at each resolution. Pixel
  checks and clean shutdown pass. These are offscreen synthetic results, not GTA FPS.
- [Paired draw submissions](amiga/dosbox/glide/validation/paired-submission/README.md)
  reduce completion waits from 65 to 33 per frame while retaining all colour
  commits: **56.88 FPS at 320×240 (+4.56%)** and **47.24 FPS at 640×480 (+3.79%)**
  in matched hardware tests. A longer VGA run confirms the gain. These remain
  synthetic offscreen results; the released player is unchanged.
- The current 1.0.8 Beta release does not include this experimental firmware.

**Retained GTA baseline: 7.59 FPS** in the experimental Glide-to-RasterIX build.
NEON copying from the completed readback channel reduced readback time by
**55.9%**; gameplay measured **6.28 → 7.59 FPS (+21.0%)**. Earlier improvements
used checked guest-memory page copies, framebuffer reuse, NEON pixel conversion
and dirty-span scanning. Tested at 800 MHz, 3,000 cycles, 640×480 windowed and
sound off. Run lengths and player/camera positions differ; these are opening-street
samples, not a fixed-replay benchmark.
[Measurements, screenshot and limits](amiga/dosbox/glide/validation/gta-live/readback-copy/README.md).
[Cycle-budget testing](amiga/dosbox/glide/validation/gta-live/cycle-budget/README.md)
compares FPS with guest timer progression: 6,000 cycles measured 7.61 FPS
with the closest guest-clock match. Movement/audio validation remains pending;
the default is unchanged.

![GTA ECTS gameplay through RasterIX](amiga/dosbox/glide/validation/gta-live/readback-copy/candidate.png)

[Measurement contract](amiga/dosbox/glide/experimental/measurement.md) ·
[Remaining integration](amiga/dosbox/glide/experimental/fps-readiness.md) ·
[FPGA build evidence](amiga/dosbox/glide/validation/texture-address/README.md) ·
[XACP rebuild guide](docs/xacp-firmware-rebuild.md).

**Launcher — shared drives and Workbench CDs.**
[Download the current installers](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/tag/v1.0.8-beta) ·
[Navigation guide](docs/amiga-dosbox-launcher-navigation.md).

- Library filters across the top and settings pages in the sidebar.
- Advanced groups Network, Serial I/O and Developer. Joystick and Compatibility have separate pages.
- **[i] About** opens credits and the changelog.
- Scrolling status history keeps the latest 200 messages, with **Clear**.
- Full-page settings forms; scrollbars appear when needed and compact layouts support 640×480.
- **USB/SD shared drives:** choose a mounted Amiga volume or folder as DOS `C:`, add it under OS, and transfer files through Workbench. [Guide](docs/amiga-dosbox-shared-drives.md).

Both [1.0.8 Beta installers](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/tag/v1.0.8-beta) include this launcher.
Existing profiles are preserved. The seven calibrated players retain their 1.0.2 builds. See the
[retained runtime identities](docs/runtime-clock/release-1.0.2/payload-identities.json).
**Workbench CDs:** Drives & media → CD-ROM → Use Workbench CD selects a mounted ISO9660 data disc as read-only DOS D:, including IDE/ATAPI, SCSI and USB drives through their installed AmigaOS drivers.

**Descent startup fix:** corrected DOS temporary-file errors and an ARM JIT
lookahead bug. DOS/32A provides the working Descent launch path; first-level
rendering and controls were verified on the Amiga.
[Updated runtimes](artifacts/development/descent-startup) ·
[Fix details and tests](docs/amiga-dosbox-shooter-startup-review.md).

**Descent on the A4000TX / ZZ9000**

| Gameplay screenshot | Measured game FPS |
| --- | --- |
| ![Descent running fullscreen on the A4000TX and ZZ9000](docs/screenshots/descent-gameplay.png) | **Before: 4.47 FPS** — VGA, 6,000 cycles<br><br>**After: 8.63 FPS** — S3/VESA, 10,000 cycles<br><br>**+93.3%** at unchanged custom detail<br><br>Both fullscreen with adaptive presentation. |

The table shows the October 2026 comparison with sound off. In December,
a separate 800 MHz diagnostic build reached **10.47 FPS at 12,000 cycles**
with 97.54% guest speed. At 15,000 cycles it reached 11.13 FPS but guest
speed fell to 81.89%. With SB Pro 2, **10,000 cycles** kept game time closer to real
time (98.86%, 7.97 FPS) than 12,000 (90.12%, 8.87 FPS).
Each December sample covered 30 seconds in the starting room.
[Measurements and settings](docs/amiga-dosbox-descent-performance.md).

**Duke Nukem 3D on the A4000TX / ZZ9000**

| Gameplay screenshot | Measured game FPS |
| --- | --- |
| ![Duke Nukem 3D running in a Workbench window](docs/screenshots/duke-gameplay.png) | **Before: 1.17 FPS** — VGA, 6,000 cycles, Normal<br><br>**S3 only: 1.63 FPS** — S3/VESA, 6,000 cycles, Normal<br><br>**Tuned: 4.53 FPS (+288.6%)** — S3/VESA, 10,000 cycles, Adaptive |

Thirty-second opening-level samples, unchanged detail, SB16 sound/music enabled.
Timed samples use a private copy with the game's FPS counter enabled; the screenshot
shows the original game in the updated player after movement and shooting checks.
The earlier tuned baseline advanced game time at 84.8% of real time;
performance remains below smooth gameplay.
[Method and evidence](docs/amiga-dosbox-duke-performance.md).

**CPU cycle settings:** open **CPU & memory**, choose **Fixed** cycle control,
then select **1,000, 3,000, 6,000, 10,000, 12,000, 15,000, 20,000, 60,000 or 100,000** cycles and save
settings for the selected program. Choices above 10,000 automatically use
the Expanded runtime. A `cycles=` override in **Developer → dosbox.conf** takes
precedence. Auto and Max remain available for automatic cycle adjustment.
These values control the emulated CPU budget, not the ARM clock frequency.

**Latest Duke measurements — Expanded 0.22.5-dev with guarded ARM inline reads:**

| Fixed cycles | Window FPS | Fullscreen FPS | Game-clock progress vs real time (window / fullscreen) |
| ---: | ---: | ---: | ---: |
| 10,000 | 4.67 | — | 87.3% / — |
| 20,000 | 6.77 | — | 54.1% / — |
| 60,000 | 7.97 | 8.13 | 22.0% / 22.3% |
| 80,000 | 8.10 | 8.23 | 17.6% / 17.9% |
| 100,000 | 8.26 | 8.43 | 14.9% / 15.2% |

Thirty-second opening-level samples at 320×200, S3/VESA, Adaptive presentation
and SB16 sound/music enabled. These are rendered game frames, not display refresh
rates. 20,000 is now a launcher preset. 80,000 remains a benchmark setting.

**More cycles do not mean faster gameplay:** at 100,000, the game clock runs at
about 15% of real time and approximately 99.5% of audio-buffer links are late.
Keep the high choices for experimentation; the normal tested profile remains
at **10,000**. Guarded inline reads improved its windowed result from 4.53 to
4.67 FPS (**+2.9%**). All listed runs exited cleanly; audible quality at the high
settings has not been verified.
[Full comparison, earlier baselines and audio findings](docs/amiga-dosbox-duke-arm-optimisation.md).

[Earlier runtime update](artifacts/development/runtime-0.22.2) ·
[I/O and joystick specifications](docs/amiga-dosbox-io.md) ·
[Optimisation measurements](docs/amiga-dosbox-file-read-optimisation.md).
Expanded supports up to 32 MiB guest RAM in a 64 MiB owned allocation;
Compat and Net-JIT use 32 MiB allocations. Paging JIT remains off by default.

### Historical builds and experiments

Use the installers above for 1.0.8 Beta. These earlier builds document specific tests.

- [Launcher 0.19.12-dev candidate](artifacts/development/launcher-0.19.12): keeps the loading
  panel visible until the player display opens; adds Rename/Delete, mounted images in OS,
  footer hover help and per-program screenshot previews. Ctrl+F5 captures during play. Includes keyboard navigation and the About changelog.
  Screenshot capture and footer hover still need physical validation; see the [validation record](artifacts/development/launcher-0.19.12/validation.md).
  The DOS welcome title is yellow and lists Ctrl+F5.
  The included screenshot-enabled runtimes are test candidates. Requires the existing [0.19.7 support files](artifacts/development/launcher-0.19.7).
- [Interpreter network fallback](artifacts/development/network-0.18.0):
  optional guest networking through the existing Amiga connection.
- [Console synchronization candidate](artifacts/experiments/console-sync):
  tested in Amiga RAM; not a replacement for the measured default runtime.
- [Earlier measured Direct runtime](artifacts/development/pic-vfp): ARMv7 JIT,
  4 MiB code cache, NEON pixels and VFP event scheduling.
- [Windows/mouse development build](artifacts/development/mouse): Windows for
  Workgroups 3.11, DOS mouse and PS/2 input validation.
- [Recovery artifacts](artifacts/0.10.1-dev) and
  [build/restore instructions](docs/build-and-restore.md).
- [TinyGL diagnostic builds and measurements](amiga/records/2026-10-14/tinygl-compiler):
  experiments, not replacements for the normal runtime.

Disk formats: [IMG versus VHD](docs/amiga-dosbox-disk-images.md).

## Features

Features below span the **1.0.8 Beta launcher** and its separate DOS,
Windows, network and developer runtimes. Experimental features are labelled;
not every combination is supported.

| Area | Features |
|---|---|
| Home | DOS prompt, installed MS-DOS 6.22, FAT16 disk creation and raw IMG attachment with automatic or manual boot mode. Convert VHD containers first. |
| Native launcher | MUI 3.8+ navigation sidebar and compact settings tabs, screen-aware layout with scrollbars only when needed, 200-message status history, persistent settings, About/credits and scrollable changelog, ZZDosBox branding, startup logo, loading screen held until display handoff, shortcut reminders and footer revision. |
| Program library | Memory-limited profiles, search, favourites, recent plays and manual folder scanning. All, Games, Applications and OS lists; add/rename entries, confirmed deletion of dedicated game/app folders, protected OS/shared disks, category tags and per-program settings. Up/Down selection and letter/number jump in the focused list. |
| DOS environments | Embedded DOSBox DOS 5 without installation disks; optional booted MS-DOS 6.22 from the user's installation. |
| Execution | 386-class, 32-bit x86 emulation; ARMv7 dynamic recompiler with 4 MiB code cache for DOS; separate interpreter and paging-guarded Windows builds. |
| Guest FPU — experimental | [Portable x87](docs/amiga-dosbox-x87.md) in the EMS/Sound Blaster Compat runtime; A9 VFP double-precision helpers, no 68k FPU requirement. Not full 80-bit precision. |
| CPU and memory | 386/486/Pentium models; 1–32 MiB guest RAM; fixed (1,000/3,000/6,000/10,000/12,000/15,000/20,000/60,000/100,000), Auto or Max cycles; live adjustment and timed/normal sessions. Expanded runtime required for the new options; limits are not hardware-speed claims. |
| Windows/protected mode | Windows for Workgroups 3.11 tested; 386 paging, nested page-fault recovery, sparse mappings, A20 handling and BIOS/VGA ROM write protection. |
| DOS terminal | Open terminal, run a command or batch file, text/background colours and a versioned welcome screen. |
| Startup files | AUTOEXEC.BAT and CONFIG.SYS editors; Default/Edited/File selection, import/export and recovery of temporary booted-DOS edits. |
| Compatibility helper | Per-profile LOADFIX for programs needing a different conventional-memory load address. |
| Display modes | Fullscreen or resizable Workbench window; 320×240, 640×480 and 960×720 presets; centred 4:3 output and black margins. |
| PC graphics | CGA, EGA, VGA, S3/VESA, Tandy, PCjr and Hercules; S3 exposes 1 MiB VRAM and modes bounded to 1024×768, scaled to the selected output. |
| Rendering | Direct ARM-to-ZZ9000 bitmap output; optional experimental TinyGL software OpenGL. |
| Presentation | Normal or Adaptive frame presentation; optional ARM-drawn FPS counter. |
| Scanlines and colour | Built-in ZZDosBox ARM software scanlines: Off/Classic/Soft/Gradient in fullscreen. **Scanlines and Show FPS cannot be used together**; turn Show FPS off to enable the selector. No external scanline utility required; Hercules White/Amber/Green/Paperwhite palettes; contextual settings help. |
| Keyboard and mouse | DOS INT33/BIOS PS/2 mouse, three buttons, scaled coordinates and button release on focus loss; Alt+Return display switching, Ctrl+minus/plus cycles, F10 exit. |
| Shared files | Writable Amiga drawer as C:, nested directories, DOS 8.3 names, synchronous writes and bounded ARM read-ahead for small read-only file requests. |
| Disk images | BIOS floppy/hard-disk boot; select, mount, open and eject raw FAT images in Workbench. |
| Create hard disk | 32/64/128/256 MiB raw FAT16 `.IMG`; startup files and OS library entry; DOSBox DOS 5 by default, optional MS-DOS 6.22 from installed files. |
| Image-backed DOS 5 | Automatically mount the selected image as C: and eject after the session. |
| CD-ROM | Read-only ISO9660 or mounted Amiga data CD; original ZZDOSCD.SYS gateway for booted DOS with the user's MSCDEX. |
| External MIDI | MT-32 intelligent MPU-401 or General MIDI UART through CAMD; output selection and SysEx transport. |
| Sound Blaster — development build | Selectable 8-bit SB Pro 2 or 16-bit SB16, OPL3 and independent PC speaker; 32 kHz stereo through AHI unit 0. |
| EMS/XMS — development build | Shared guest-memory allocation, EMS 4.0 board mode and XMS for embedded DOS; per-program settings. |
| Expanded devices — candidate | Optional VCPI/UMB, two-axis joystick, GUS/CMS/Tandy audio and outbound COM1 TCP/basic modem. Experimental physical COM1 adds built-in/USB/expansion driver selection, baud/framing and hardware flow control. [Constraints and validation](docs/amiga-dosbox-expanded-hardware.md). |
| I/O — COM1 | Raw TCP, basic outbound modem, or experimental physical serial; built-in/USB/expansion device and unit, baud, framing and driver-managed flow control. [I/O specifications](docs/amiga-dosbox-io.md). |
| Joystick | Amiga port 2; DOS two-axis/two-button gameport, 1–6 physical buttons, extra-button key bindings and live direction/button tester. |
| Driver discovery | CAMD, AHI, ZZ9000AX and Poseidon/registered USB serial-driver detection. Driver availability does not prove a connected device. |
| TCP/IP networking — experimental | NE2000/libslirp IPv4 NAT over Roadshow; DHCP/manual addressing, subnet, gateway, DNS, MTU, hostname, ping, DNS lookup, lease controls, counters, logs and cooperative disconnect. |
| IPX networking — experimental | DOSBox-compatible IPX-over-UDP client; relay address/port, connect/status/ping/disconnect. Transport verified on hardware; multiplayer game compatibility remains untested. |
| Compatibility browser | Offline searchable DOSBox community reports, version/result tables and game details/comments in a reading pane. These are upstream reports, not ZZDosBox certification. |
| Configuration | Developer → dosbox.conf editor with validated supported overrides, import/export and defaults; unsupported keys/combinations are reported. |
| Developer tools — experimental | Trace logs, cooperative frame checkpoints, profiling and handoff/poll controls; guest-RAM hex/ASCII monitor, 8/16/32-bit edits with undo, value scanner/refinement and 16/32-bit x86 disassembly. Separate diagnostic runtimes required. |

**Current limits:** Sound Blaster playback in booted DOS/Windows, verified HDMI
audio, emulator save states and 64-bit x86 guests are not implemented. Embedded DOS does
not load CONFIG.SYS drivers. Windows networking, guest OpenGL/Direct3D drivers,
GLSL and FPGA 3D acceleration are not provided. Physical drag-resizing and
higher-resolution Windows display drivers still need testing.

[EMS and Sound Blaster setup](docs/amiga-dosbox-memory-audio.md) ·
[Full feature and compatibility notes](docs/features.md) ·
[I/O and joystick](docs/amiga-dosbox-io.md) ·
[Configuration reference](docs/amiga-dosbox-conf.md) ·
[Developer memory tools](docs/amiga-dosbox-memory-tools.md)

![ZZDosBox 0.19.12 welcome screen with yellow title and red shortcut keys](docs/screenshots/dos-welcome.png)

## Software scanlines

The scanline effect is built into the emulator and rendered by the ZZ9000
Cortex-A9. **Xanxi’s separate ZZScanlines utility is not required**, and the
effect does not require additional FPGA scanline support. XACP remains required
for the emulator itself.

- **Off:** unfiltered output.
- **Classic:** alternating black rows.
- **Soft:** alternating dimmed rows, retaining more fine detail.
- **Gradient:** a repeating four-row brightness pattern.

Select **Display → Scanlines**. Requires **Fullscreen**, with **Show FPS off**;
the selector is disabled in a Workbench window or while Show FPS is enabled.

If Workbench’s global scanline effect is enabled, turn it off to avoid applying
both effects together. Software scanlines affect this emulator’s image only.

## Launcher screenshots

Library and Manage on the A4000TX, captured during 1.0.7-dev testing.

| Library | Manage program |
| --- | --- |
| ![Searchable Library and game preview](docs/validation/launcher-1.0.7-dev/library.png) | ![Manage program with separate removal and uninstall actions](docs/validation/launcher-1.0.7-dev/manage.png) |

### Earlier interface

The following **1.0.4 Beta** captures show the earlier navigation.

<details>
<summary>Library</summary>

![ZZDosBox — Load program](docs/screenshots/launcher/library.png)

</details>

<details>
<summary>DOS</summary>

![ZZDosBox — DOS terminal](docs/screenshots/launcher/terminal.png)

</details>

<details>
<summary>CPU & memory</summary>

![ZZDosBox — CPU & memory](docs/screenshots/launcher/cpu.png)

The 60,000 and 100,000 cycle choices are shown below for illustration; these captures do not change saved profiles.

![ZZDosBox — 60,000 fixed cycles](docs/screenshots/launcher/cpu-60000.png)

![ZZDosBox — 100,000 fixed cycles](docs/screenshots/launcher/cpu-100000.png)

</details>

<details>
<summary>Display</summary>

![ZZDosBox — Display](docs/screenshots/launcher/display.png)

</details>

<details>
<summary>Sound</summary>

![ZZDosBox — Audio](docs/screenshots/launcher/audio.png)

</details>

<details>
<summary>Ports — Network</summary>

![ZZDosBox — Network](docs/screenshots/launcher/network.png)

</details>

<details>
<summary>Ports — Serial I/O</summary>

![ZZDosBox — COM1 and experimental physical serial](docs/screenshots/launcher/io.png)

</details>

<details>
<summary>Ports — Joystick</summary>

![ZZDosBox — joystick configuration and live tester](docs/screenshots/launcher/joystick.png)

</details>

<details>
<summary>Disks</summary>

![ZZDosBox — Disks](docs/screenshots/launcher/disks.png)

</details>

<details>
<summary>Tools — Developer</summary>

![ZZDosBox — Developer](docs/screenshots/launcher/developer.png)

</details>

<details>
<summary>Tools — Compatibility</summary>

![ZZDosBox — Compatibility](docs/screenshots/launcher/compatibility.png)

</details>

<details>
<summary>[i] About</summary>

![ZZDosBox — About](docs/screenshots/launcher/about.png)

</details>

## Technical specifications

| Component | Implementation and scope |
|---|---|
| Platform | AmigaOS 3.x / Zorro III ZZ9000; physical development on A4000TX, TF4060/68060, AmigaOS 3.2.3, XX19c / XACP 1.7. Other configurations require validation. |
| Processor split | One application-owned 32-bit Cortex-A9 Core1 worker, nominal 666 MHz; 68K provides AmigaOS files, input, MUI, CAMD, sockets and display coordination. |
| Memory | Compat/Net-JIT: 32 MiB owned ZZ9000 allocation, 1–8 MiB guest RAM. Expanded: 64 MiB allocation, up to 32 MiB guest RAM. ARM JIT cache: 4 MiB. File read-ahead: up to 64 KiB inside the private heap. |
| Execution protocol | Xanxi's XACP/PicoDrive-style application model, runtime address mapping, cache/MMU ownership checks and processor-state restoration. |
| JIT | x86-to-ARMv7 translation, cached blocks and instruction-cache synchronization; interpreter fallback where required, including paging in the guarded Windows build. |
| Direct display | ARM writes owned ZZ9000 bitmaps; fullscreen uses acknowledged buffer handoffs, Workbench uses a clipped P96 blit. Frame pixels need not be read back to the 68K. |
| SIMD / NEON | RGB565 conversion, 32-bit copies, 1×/2× scaling, byte swaps, black-row clearing and dimming; exact-output scalar fallbacks. These accelerate host routines, not arbitrary emulated x86 instructions. |
| VFP | Hardware floating-point PIC event scheduling; SIMD/VFP permission checks and preservation of D registers/FPSCR across worker execution. |
| Matrix math | Specialised ARMv7 NEON 4×4 products and batched vertex transforms; ARM CMSIS-DSP and hlsl++ comparisons. These are native research kernels, not production DOSBox dependencies. |
| Software OpenGL | Pinned jserv TinyGL, partial fixed-function API compiled into an optional ARM payload; research covers transforms, clipping, colour/depth spans and per-triangle dispatch. |
| Storage optimization | Read-ahead, redundant-seek avoidance and bounded write-through sector caching; measured Windows builds use a 1 MiB cache. Writes stay synchronous. |
| Host servicing | Timer-based polling, bounded MIDI batches, single-producer/single-consumer queues and occupied-span console synchronization. Latest console cleanup remains a candidate with no measured speed gain. |
| Implementation | C/C++, ARM/68K assembly and Python; pinned upstream sources, compiler metadata, native sanitizers, ARM instruction-model tests and physical target checks. |

### Techniques demonstrated in development

| Technique / theory | What the experiments established |
|---|---|
| Work partitioning and data locality | Keep CPU emulation and pixel work on A9; use XACP handoffs for control. Direct display avoids a framebuffer round trip through Zorro. |
| Specialization and lookup tables | Fast 1×/2× copies, division-free generic horizontal scaling and RGB565 tables improved relevant workloads. |
| Dynamic translation and code reuse | ARMv7 JIT raised measured Doom Demo3 from 3.10 to 6.94 FPS; larger code cache and overlap alone showed no clear additional gain. |
| SIMD versus scalar arithmetic | NEON pixel routines gave about +4.6% Doom throughput; VFP event scheduling about +4.7%, each against its own baseline. |
| Fewer final pixel writes | Adaptive presentation and black scanline preservation can improve speed with a visual trade-off; guest execution remains unchanged. |
| Register reuse and batched matrix work | Specialised NEON reached 2.71× scalar-VFP 4×4-product throughput and 1.59× for 1024 vertex transforms. Whole-scene gains were only 0.2–0.5% in the initial offscreen test. |
| General versus specialised math libraries | CMSIS-DSP improved the 1024-vertex batch by 28.38% but lost on the small 4×4 product; hlsl++ gave only 0.19% whole-scene geometry gain over scalar TinyGL. Neither became a production dependency. |
| Early rejection before SIMD packing | TinyGL scalar rejection plus NEON packing/triangle dispatch gained 28.59% visible fill, 49.00% hidden fill and 5.20% mixed textured throughput in native offscreen scenes. |
| Compiler choices and bottleneck analysis | O3/automatic vectorization, palette unrolling and row dispatch did not consistently improve the relevant application tests. Optimize measured stages rather than assume vector code wins. |
| Cache locality and fewer host requests | A 1 MiB Windows disk cache reduced the measured startup workload's elapsed time by 14.29%. This is not a universal disk or Windows speedup. |
| Correctness before throughput | Exact pixels/bytes, counter-wrap and ownership tests, bounded cancellation, ABBA comparisons and restoration checks accompany optimizations. Console cache-maintenance reduction has no demonstrated FPS gain. |

Figures use different workloads and baselines and must not be added together.
Native matrix/TinyGL results are not DOS-game speedups. See the linked
[optimisation history](#optimisation-history) and reports for conditions.

## Networking

TCP/IP and IPX share the Amiga's existing Roadshow route; they do not take over
its Ethernet hardware or change its address. TCP/IP uses NE2000/libslirp NAT;
IPX uses a compatible UDP relay. In the current development build, auto/dynamic core selects
`ZZDosBox-Net-JIT`, combining networking with ARM JIT, EMS and Sound Blaster.
Explicit normal core retains the interpreter fallback with EMS/audio off.
Both require embedded DOS with Direct/Normal presentation and up to 8 MiB
guest RAM. Expanded devices and Windows networking remain separate.
DHCP/HTTP and IPX exchanges with audio passed bounded physical tests;
multiplayer games remain untested. [Integration results](docs/amiga-dosbox-runtime-integration.md).
Release clears saved guest lease configuration; it does not release the Amiga's
IP address or send an on-wire DHCP release.

PCAP/raw Ethernet bridging is not implemented. Configure networking in the
MUI sidebar; DOSBox-X network configuration blocks are not accepted.
Click **Network guide** at the bottom of that page for the bundled offline help.

[Networking setup: DHCP, manual IPv4 and IPX](docs/amiga-dosbox-network-setup.md) ·
[Detailed settings and test scope](docs/amiga-dosbox-network-ui.md)

## Dependencies

### Amiga runtime

**A TF4060 or 68060 accelerator is not required.** The host executables target
the **68020 instruction set**; the ZZ9000 Cortex-A9 runs the DOSBox CPU engine.
A faster 68k helps file and disk-image access, input, networking and window
updates. It does not increase the ARM clock speed.

The A4000TX/TF4060 is the **tested configuration**, not a mandatory accelerator.
These builds have not yet been validated on a 68030; the compiler target alone
does not establish a minimum usable CPU speed or equivalent benchmark results.

| Dependency | Version / configuration | Provides | Required? |
|---|---|---|---|
| Zorro III Amiga + ZZ9000 | 68020 instruction target; physically validated with a 68060 | 68K host and Cortex-A9 worker | Yes |
| AmigaOS | Tested on 3.2.3; `workbench.library` v44+, `asl.library` v38+, `graphics.library` v39+, `keymap.library` v37+ | Workbench, requesters, graphics, Exec/DOS/Intuition/Expansion and timer.device | Yes |
| ZZ9000 firmware / XACP | Tested XX19c / XACP 1.7 | ARM execution and display handoff | Yes |
| ZZ9000 Fast RAM | Card's 256 MB Zorro III RAM enabled; 32 MiB contiguous free worker block, or 64 MiB for Expanded, plus OS/display memory | Worker code, guest RAM and buffers | Yes |
| Picasso96 and ZZ9000 RTG driver | `Picasso96API.library` v2+; supported 32-bit Workbench and 640×480 fullscreen mode | Window and fullscreen display | Yes |
| MUI | 3.8+; standard classes only | Native launcher | Launcher only |
| Writable application storage | Space for profiles, programs and disk images; 64 KiB application stack | Settings and persistent files | Yes |

Guest PC RAM is **1–8 MiB**, or up to **32 MiB with Expanded**, included in
the allocation above. Other 68K configurations and firmware versions remain unverified.

### Optional runtime components

| Dependency | Version / configuration | Provides | Required when |
|---|---|---|---|
| MultiView / AmigaGuide datatype | Standard AmigaOS viewer | Offline Network guide and log viewing | Opening help/logs only |
| Roadshow | Running TCP/IP stack with `bsdsocket.library` and a working route | IPv4 NAT, IPX UDP and COM1 TCP/modem sockets | Network or TCP serial mode |
| NE2000 packet driver + mTCP | Pinned guest utilities, staged separately | DOS packet driver, DHCP, ping and DNS tools | TCP/IP networking only |
| CAMD | `camd.library` v37+, working output driver and external MIDI instrument | MT-32 / General MIDI output | External MIDI is selected |
| AHI | v4+ with unit 0 configured | Optional audio | Required for compatibility-runtime Sound Blaster/OPL and PC speaker playback |
| ZZ9000AX | Installed AHI modes | Optional audio output selected through AHI preferences | Not required; no direct HDMI-audio path |
| lowlevel.library | V40+ | Amiga port 2 joystick and live tester | Joystick input/test |
| Serial device | Installed IOExtSer-compatible device and unit | Built-in, USB or expansion COM1 transport | Experimental physical serial |
| Poseidon + USB serial driver | Detected registration; adapter/unit still needs testing | Enables the USB shortcut | USB serial selection |
| diskimage.device + DiskImageCtrl + fat95 | Tested device 37.7; `L:fat95` | Workbench mounting and booted-DOS startup-file editing | Using those disk-image tools; direct BIOS image boot does not need them |
| MS-DOS 6.22 | User-supplied media | Booted Microsoft DOS | Choosing MS-DOS instead of embedded DOS |
| MSCDEX.EXE | User-supplied; paired with included `ZZDOSCD.SYS` | CD access from booted MS-DOS | Using that DOS CD driver |
| Windows for Workgroups 3.11 | User-supplied media | Windows applications | Running Windows |

SDL/SDL2, RetroArch, a development Mac and Amiga-Bridge are not runtime
requirements. The experimental TinyGL renderer is compiled into its ARM payload;
no separate Amiga OpenGL library is required. FluidSynth, Munt and desktop
DOSBox Staging audio/network libraries are not dependencies of this port.

[Detailed Amiga requirements](docs/requirements.md)

### Source and build dependencies

| Dependency | Version / source | Purpose | Required? |
|---|---|---|---|
| Git, Make, Python 3 | Tested with Python 3.14; archive scripts use extraction filters | Source preparation, builds and verification | Yes for building |
| Clang / Clang++ + LLVM + lld | Host tools, including `llvm-nm` and `ld.lld` | Native tests and original x86 diagnostic fixtures | Yes for the supplied workflow |
| Podman or Docker | Configurable container commands | Cross-compiler containers | Yes for the supplied workflow |
| ARM GCC/G++ + binutils | Tested GCC 15.3.1, `arm-none-eabi-*` | Cortex-A9 worker | Yes for ARM builds |
| Amiga m68k GCC + SDK headers | Digest-pinned `amigadev/crosstools` in [toolchain metadata](amiga/upstream.json); AmigaOS, MUI and Picasso96 APIs | 68K launcher and host | Yes for 68K builds |
| Picolibc | 1.8.12; archived PIC libc/source and retained notices | Freestanding ARM C runtime | Yes for ARM builds |
| DOSBox / libretro | Pinned [`a563bb5`](https://github.com/libretro/dosbox-libretro/tree/a563bb5e9753f207d74e9d8c417d793b784fa4be); source bundle included | Emulation engine | Yes |
| ImageMagick | `magick` command | Workbench icon conversion | Launcher/icon builds |
| jserv TinyGL | Pinned [`c2e4859`](https://github.com/jserv/tinygl/tree/c2e48591a6bfba1a85f1b87a78dcf1abf7dff57a); source archive included | Experimental software OpenGL and native scene tests | Optional |
| hlsl++ | Pinned [`3d9af2e`](https://github.com/redorav/hlslpp/tree/3d9af2e77a89ddd645928f1600a0688dc898dedc), with recorded ARM32 compatibility patch | Matrix/TinyGL comparison | Research only |
| ARM CMSIS-DSP | Pinned [`83a2d7b`](https://github.com/ARM-software/CMSIS-DSP/tree/83a2d7bc98c81b4bbe4a6f48b1f2ecf179868a0b) | Standalone matrix comparison | Matrix experiment only |
| libslirp + DOSBox-X NE2000 | libslirp 4.9.5 and pinned Bochs-derived NIC; [source pins](amiga/dosbox/network/upstream.json) | IPv4 NAT and emulated Ethernet | Network build only |
| Unicorn | Python package `unicorn==2.1.4` | Linked ARM instruction-model tests | Model tests only |
| Python MCP SDK + Amiga-Bridge MCP | Working bridge connection and Roadshow or compatible Amiga TCP stack | Scripted hardware transfer and measurements | Remote development only |

The x86 memory-viewer disassembler is adapted from pinned DOSBox source in
[the vendor directory](amiga/dosbox/developer/vendor); no Capstone runtime is needed.
The current host scripts were exercised on macOS and retain some Homebrew paths.

## Developer toolchain

| Area | Implementation |
|---|---|
| Languages | C99/C11, C++17, ARM and 68K assembly, Python |
| Build system | Python preparation/cross-build scripts with Make targets |
| Dependency tracking | Pinned revisions, source archives, compiler metadata and SHA256 manifests |
| Native validation | Exact-output fixtures, bounds tests, AddressSanitizer and UndefinedBehaviorSanitizer |
| ARM validation | Unicorn lifecycle and processor-state restoration tests |
| Hardware validation | Recorded A9 measurements through Amiga-Bridge MCP |

## Get the sources

```sh
git clone https://github.com/SkiltonUSA/ZZDosBox-ARM-68K.git
cd ZZDosBox-ARM-68K
make verify
```

## Build instructions

Shared ARM and libc support lives in `amiga/common/`; this repository contains
ZZDosBox and its dependencies.

Start with [Build and restore](docs/build-and-restore.md). The repository preserves
our development toolchain layout; it is not a turnkey SDK installer.

After configuring the ARM and Amiga cross-toolchains and mounting this checkout
at `/work` in the ARM container:

```sh
python3 scripts/restore_build_inputs.py --pic-vfp-build
make test-host
make build-current       # Compat: DOS, EMS and Sound Blaster
make build-expanded      # Extended devices/RAM and optional paged JIT
make build-network-jit   # TCP/IP or IPX with JIT and audio
python3 scripts/build_dosbox_launcher.py
```

For instruction-model checks, use a Python environment containing Unicorn:

```sh
/path/to/python-with-unicorn tests/amiga/dosbox/check_dynrec_arm.py \
  --out .context/amiga/dosbox-dynrec-4m-neon-pipe-scan-present-adapters-pic-vfp-compat-x87-read-ahead
```

See [TinyGL experiment reproduction](docs/amiga-tinygl-compiler-experiment.md#reproduction)
for the separate rendering tests. Builds and host/model checks do not install
or launch anything on the Amiga.

## Experimental OpenGL / TinyGL

The A9 software renderer uses [jserv's TinyGL](https://github.com/jserv/tinygl),
pinned to [`c2e4859`](https://github.com/jserv/tinygl/commit/c2e48591a6bfba1a85f1b87a78dcf1abf7dff57a).
Thanks to **jserv**, **Fabrice Bellard**, **C-Chads** and the TinyGL contributors.
It provides a partial fixed-function OpenGL API, with specialised depth-test/write
raster paths. Our integration adds bounded memory allocation, pixel presentation
and experimental A9 NEON routines. It is software rendering, not FPGA 3D acceleration.
Direct remains the default renderer.

The latest native TinyGL experiment measured **+28.59% visible fill**,
**+49.00% hidden fill** and **+33.37% mixed colour fill** using
scalar rejection, unguarded NEON packing and per-triangle dispatch. Small triangles
and clipping stay within 1% of scalar speed. Mixed textured scenes gain
**5.20%**; pure texture paths are unchanged. These are offscreen
native-rendering results, not DOS game FPS gains; the changes remain experimental.

[Packing, dispatch and textured results](docs/amiga-tinygl-packing-experiment.md) ·
[Hidden-pixel rejection](docs/amiga-tinygl-rejection-experiment.md)

[Raster results](docs/amiga-tinygl-raster-experiment.md) ·
[Compiler comparison and C-Chads review](docs/amiga-tinygl-compiler-experiment.md) ·
[Matrix/transform research](docs/amiga-tinygl-internal-transforms.md)

## Research and academic references

These informed the experiments; published speedups are not claimed as ZZDosBox
results. Paper PDFs are linked rather than bundled.

| Reference | Connection to this project |
|---|---|
| Kun Feng, Cheng Xu, Wei Wang, Zhibang Yang and Zheng Tian, **An Optimized Matrix Multiplication on ARMv7 Architecture**, *Journal of Convergence Information Technology* 7(10), 2012. [DOI: 10.4156/jcit.vol7.issue10.5](https://doi.org/10.4156/jcit.vol7.issue10.5) | Register reuse, independent accumulators, contiguous data and cache blocking informed the [matrix benchmark](docs/amiga-dosbox-matrix-benchmark.md). No paper implementation was copied. |
| Gaurav Mitra, Beau Johnston, Alistair P. Rendell, Eric McCreath and Jun Zhou, **Use of SIMD Vector Operations to Accelerate Application Code Performance on Low-Powered ARM and Intel Platforms**, IPDPSW 2013, pp. 1107–1116. [DOI](https://doi.org/10.1109/IPDPSW.2013.207) · [Author PDF](https://users.cecs.anu.edu.au/~Eric.McCreath/papers/Use_of_SIMD_Vector_Operations_To_Accelerate_Application_Code_Performance_on_Low_Power_ARM_and_Intel_Platforms.pdf) | Intrinsics versus compiler vectorization and data-movement costs informed [pixel and stage profiling](docs/amiga-tinygl-rasterisation.md#simd-reference). The paper's older compiler results do not predict our GCC 15 build. |
| Arm, **Cortex-A9 NEON Media Processing Engine Technical Reference Manual**, DDI0409I; [Arm documentation](https://support.arm.com/documentation/ddi0409/i/) | Architectural reference for ARMv7 SIMD/VFP work and context handling. A9 NEON vector floating-point arithmetic is single precision; it does not supply x87 emulation. |
| [Xanxi's XACP framework](https://github.com/Xanxi-Amiga/XACP-ZZ9000) and [ZZPicoDrive](https://github.com/Xanxi-Amiga/XACP-ZZ9000/tree/main/applications/emulators/ZZPicodrive/ZZPicodriveMD) | Basis for the 68K/ARM split, application-owned Core1 and framebuffer execution model. |
| [ARM CMSIS-DSP](https://github.com/ARM-software/CMSIS-DSP/tree/83a2d7bc98c81b4bbe4a6f48b1f2ecf179868a0b), [hlsl++](https://github.com/redorav/hlslpp/tree/3d9af2e77a89ddd645928f1600a0688dc898dedc) | Pinned math-library comparisons: [CMSIS/specialised NEON](docs/amiga-dosbox-matrix-benchmark.md), [hlsl++ results](docs/amiga-hlslpp-benchmark.md). |
| [jserv TinyGL](https://github.com/jserv/tinygl/tree/c2e48591a6bfba1a85f1b87a78dcf1abf7dff57a) | Actual software-renderer dependency; [internal transforms](docs/amiga-tinygl-internal-transforms.md), [rasterization](docs/amiga-tinygl-raster-experiment.md) and [packing/dispatch](docs/amiga-tinygl-packing-experiment.md) experiments. |
| [ermig1979/Simd](https://github.com/ermig1979/Simd/tree/69a630c5569e13a3fed3533f80e323186c904a64) | Reference review for NEON layout/dispatch ideas, not an imported runtime library. [Review](docs/amiga-dosbox-simd-review.md). |

## Optimisation history

Oldest to newest. Percentages compare each change with its own measured
baseline; they are **not cumulative**. Keen/Vette figures are startup
throughput, while Doom figures are real Demo3 game FPS. Most earlier comparisons
are single runs; the latest VFP result uses two runs per build.

- **Direct — ARM-to-ZZ9000 framebuffer output:** pixels are written directly into the display card's framebuffer. **Standalone percentage gain not isolated**; this is the rendering foundation for the comparisons below. [Architecture](amiga/dosbox/pc/direct.cpp)
- **Host scheduling — 1 ms timer polling:** replace tick-based waits with a 1 ms timer — **+116.2% Keen / +66.7% Vette** startup throughput. [Results](amiga/records/2026-10-12/dosbox-scheduling/comparison.json)
- **Scalar pixel scaling — specialised 1×/2× row copies:** **+14.4% Keen / +10.0% Vette**. [Results](amiga/records/2026-10-12/dosbox-scaler/README.md)
- **Framebuffer pipelining — copy/PAN overlap prototype:** **+0.1–0.4% observed; no established gain** in the startup tests. [Results](amiga/records/2026-10-12/dosbox-pipeline/README.md)
- **Compiler optimisation — x86 interpreter `-O2`:** **+7.7% Keen / +4.2% Vette**. [Results](amiga/records/2026-10-12/dosbox-cpu-o2/README.md)
- **Lookup tables — RGB565 colour conversion:** **+16.3% Keen / +14.3% Vette**; exact colours preserved. [Results](amiga/records/2026-10-12/dosbox-profile/README.md)
- **Compiler optimisation — PIC/VGA handlers `-O2`:** **+2.3% Keen / +6.2% Vette**. [Results](amiga/records/2026-10-12/dosbox-events/README.md)
- **Division-free generic scaling and BIOS disk read-ahead:** **hardware gain not isolated**; retained as research, not a measured speed claim. [Evidence](amiga/records/2026-10-13/dosbox-optimisation/artifacts.json)
- **JIT / dynrec — x86-to-ARMv7 dynamic recompilation:** **+124% Doom**, 3.10 → 6.94 FPS, replacing repeated x86 interpretation with cached ARM code. [Results](amiga/records/2026-10-13/dosbox-dynrec/method.md)
- **Framebuffer pipelining — bounded overlap with dynrec:** **+0.24% observed; no established gain**, 6.944 → 6.961 FPS. [Results](amiga/records/2026-10-13/dosbox-tuning/results.json)
- **JIT code caching — increase from 1 to 4 MiB:** **+0.10% observed; no established gain**, 6.961 → 6.967 FPS. [Results](amiga/records/2026-10-13/dosbox-tuning/results.json)
- **SIMD / NEON — vectorised pixel processing:** **+4.6% Doom**, 6.97 → 7.29 FPS versus the same 4 MiB/overlap build. [Results](amiga/records/2026-10-13/dosbox-tuning/method.md)
- **Scanline masking — skip black-row framebuffer writes:** **+3.7% Doom**, 7.33 → 7.60 FPS; optional visual trade-off, not a general rendering gain. [Results](amiga/records/2026-10-13/dosbox-scanlines/method.md)
- **Adaptive — reduce frame presentation frequency:** **+13.5% Doom**, 7.27 → 8.25 FPS; optional, achieved by presenting fewer frames. Normal remains the default. [Results](amiga/records/2026-10-13/dosbox-presentation/results.json)
- **OpenGL — experimental TinyGL software rendering on the A9:** **−32.5% Doom versus Direct**, 7.00 → 4.72 FPS in one matched pair with profiling enabled. This adds a software rendering stage; it is not FPGA 3D acceleration. Direct remains the default. [Results](amiga/records/2026-10-13/dosbox-opengl/method.md)
- **VFP — hardware floating-point PIC event scheduling:** **+4.7% Doom**, 7.29 → 7.64 FPS averaged across two runs per build, with no skipped frames. [Report](docs/performance-pic-vfp.md)
- **TinyGL SIMD / NEON — exact integer colour spans and zero clearing:** **+22.93% visible fill / +7.75% zero clear**, but **−18.66% mostly hidden fill**. Native offscreen scenes, not DOS game FPS; experimental. [Report](docs/amiga-tinygl-raster-experiment.md)
- **Compiler selection — retain O2:** O3 and automatic vectorisation gave **about 14% lower original-fill throughput**. Native TinyGL, three runs per build. [Report](docs/amiga-tinygl-compiler-experiment.md)
- **Scalar rejection + NEON — skip hidden span prefixes:** **+47.30% mostly hidden fill / +12.79% mixed fill / +2.89% visible fill**, with about **3% lower small-triangle throughput**. Dedicated native builds, three runs each; experimental. [Report](docs/amiga-tinygl-rejection-experiment.md)
- **Scalar/NEON triangle dispatch + unguarded packing:** **+28.59% visible fill / +49.00% hidden fill / +33.37% mixed colour fill**; small geometry/clipping within 1% of scalar. Mixed textured scenes **+5.20%**, pure textures unchanged. Native research only, three runs per build. [Report](docs/amiga-tinygl-packing-experiment.md)

- **Filesystem mailbox reduction:** handle operations skip unused path publication and cache maintenance. **No isolated FPS gain claimed**. [Report](docs/amiga-dosbox-runtime-integration.md)
- **ARM file read-ahead — batch small DOS reads:** **98.2% less diagnostic wall time** on SD032G: 18,671 → 336 ms; read RPCs 8,198 → 8 (**99.90% fewer**). Original small-read/coherence test, not game FPS. Pinball Fantasies startup used **4.4% less wall time**; Vette/Gods showed no meaningful gain. [Measurements](docs/amiga-dosbox-file-read-optimisation.md) · [Game comparisons](docs/amiga-dosbox-load-profile.md) · [Descent, Doom, Duke and Quake startup fixes](docs/amiga-dosbox-shooter-startup-review.md)
- **Mouse motion coalescing:** combine consecutive movement samples while preserving clicks/focus transitions. **Latency/FPS gain not measured**; model and native checks passed. [Details](docs/amiga-dosbox-file-read-optimisation.md)
- **Paged-JIT interpreter batching:** up to 32-cycle fallback bursts remove the earlier Windows test-budget failure. Still **12.4% slower than normal paging** in the matched startup run; remains opt-in. [Comparison](docs/amiga-dosbox-file-read-optimisation.md)

- **S3/VESA event batching + adaptive presentation + cycle tuning:** Descent **+93.3%**, 4.47 → 8.63 rendered FPS at unchanged custom detail; maximum detail 3.13 → 7.10 FPS (**+126.6%**). Starting-room, sound-off samples. A 64-instruction JIT-block experiment gained under 1% and was not promoted. [Method and evidence](docs/amiga-dosbox-descent-performance.md)

- **S3/VESA + adaptive presentation + cycle tuning — Duke Nukem 3D:** **+288.6%**, 1.17 → 4.53 rendered game FPS with SB16 sound/music enabled. S3 alone gave **+40.0%**. Single opening-level samples using the same counter instrumentation. [Results](docs/amiga-dosbox-duke-performance.md)
- **Guarded inline ARM memory reads — Duke Nukem 3D:** **+2.9%**, 4.53 → 4.67 game FPS at unchanged 10,000 cycles. Linked reads avoid a helper call; device, unaligned and high-bank accesses retain checked fallback. Register-forwarding experiments showed no gain and remain research-only. [Tests and audio limits](docs/amiga-dosbox-duke-arm-optimisation.md)

These techniques use the existing XACP application/host execution model;
none required a firmware change. Future firmware work should preserve the
Core1, framebuffer-handoff and processor-state restoration contracts.

CPU cycles are a fixed workload budget; see the [CPU settings review](docs/amiga-dosbox-cpu-settings-review.md) for supported controls and the next measurement plan.

Latest follow-ups: [matrix results](docs/amiga-dosbox-matrix-benchmark.md),
[hlsl++ comparison](docs/amiga-hlslpp-benchmark.md),
[NEON row dispatch](docs/amiga-dosbox-pixel-dispatch.md), and
[disk/cache, MIDI batching and console synchronization](docs/amiga-dosbox-optimisation-round2.md).

## Benchmark results

### Doom Demo3 — 386DX-class performance

Doom 1.9 shareware, 2,134 game tics and 10,000 cycles. ZZDosBox scores use
measured A9 elapsed time; the display FPS overlay is a different counter.

| Run / system | Doom Demo3 FPS |
|---|---:|
| ZZDosBox original interpreter | 3.10 |
| ZZDosBox ARMv7 JIT | 6.94 |
| ZZDosBox JIT + NEON pixels | 7.29 |
| **ZZDosBox accepted VFP build, two-run mean** | **7.64** |
| **ZZDosBox latest baseline check, two-run mean** | **7.49** |
| Reference Intel 386DX-25 / OPTi | 4.58 |
| Reference AMD 386DX-33 / ETEQ configurations | 6.89–7.47 |

This places ZZDosBox broadly in the **386DX-25/33 class for Doom**, closest
to the **386DX-33** results. PC scores come from [Thandor's benchmark](https://thandor.net/benchmark/32);
graphics hardware and timing differ, so this is a workload comparison rather
than a general CPU rating. [Run history and evidence](docs/amiga-dosbox-benchmarks.md#doom-19-shareware-demo3).

### Ziff-Davis WinBench 3.11

Latest completed recorded run: **1,923,752 pixels/sec Graphics WinMark**
(13 October 2026), Windows for Workgroups 3.11, VGA 640×480 / 16 colours,
8 MiB guest RAM and 3,000 cycles. WinBench uses the emulated clock; its
“37 MHz 80386” label does not establish physical CPU equivalence. Later disk
optimizations have not been remeasured with WinBench.

![WinBench running on the ZZ9000](docs/screenshots/windows311/winbench-results.png)

[WinBench subtests and run details](docs/amiga-dosbox-benchmarks.md#ziff-davis-winbench-311) ·
[Windows screenshots](docs/screenshots/windows311/README.md)

## Documentation and contributions

[Changelog](CHANGELOG.md) · [Features](docs/features.md) ·
[Requirements](docs/requirements.md) · [Build and restore](docs/build-and-restore.md) ·
[Research records](amiga/records) ·
[Report an issue](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/issues)

For bug reports, include the build, firmware, display mode and reproduction
steps. Performance changes should include matching output checks and physical
A9 timings; instruction-model timing is not hardware performance evidence.

## Offline installers

[**Download ZZDosBox 1.0.8 Beta**](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/tag/v1.0.8-beta).

| Installer | Download | Contents | AHI audio |
| --- | --- | --- | --- |
| [Standard](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/download/v1.0.8-beta/ZZDosBox-1.0.8-beta-standard-amipkg.lha) | 7.4 MiB | DOS prompt and tools for your own programs | Optional; sound-off use allowed |
| [With Demos](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K/releases/download/v1.0.8-beta/ZZDosBox-1.0.8-beta-demos-amipkg.lha) | 23.1 MiB | Same ZZDosBox plus Corridor 7, Doom 1.9 shareware and King's Quest VII Demo | Required for supplied audio profiles |

King's Quest VII is a non-interactive promotional demo. Both installers check
MUI, AmigaOS libraries, Picasso96, ZZ9000 hardware and AHI. System libraries and
firmware are supplied separately. Existing profiles, settings and saves are preserved.

Extract the LHA, close ZZDosBox and open **Install** to choose a destination.
[Installation and updates](docs/amipkg-installers.md) · [Demo details](docs/demo-edition.md).

## Credits and licences

- [DOSBox team and libretro contributors](https://github.com/libretro/dosbox-libretro): emulation engine.
- [Xanxi](https://github.com/Xanxi-Amiga/XACP-ZZ9000): XACP platform and application execution model.
- [jserv](https://github.com/jserv/tinygl), Fabrice Bellard, C-Chads and TinyGL contributors: software OpenGL renderer.
- [libslirp contributors](https://gitlab.freedesktop.org/slirp/libslirp), DOSBox-X/Bochs, Crynwr and Michael B. Brutman (mTCP): networking components and guest tools.
- Stefan Stuntz: MUI.
- [AmiPkg contributors](https://github.com/thomas-luebker/amipkg): offline package installer client.
- ARM CMSIS-DSP, hlsl++ contributors, Picolibc and GCC contributors: retained component acknowledgements in [licence notices](licenses/README.md).

Development: **Codex assisted, Amiga-Bridge MCP**.

DOSBox upstream is GPL-2.0-or-later; the combined project includes GPL-3.0-or-later
components. See [LICENSE](LICENSE) and [component notices](licenses/README.md).
Bundled demos retain their publishers' copyrights and original notices;
the emulator's GPL does not license game data.

Optional [shareware starter builds](docs/shareware-build.md) include Doom 1.9 and
Duke Nukem 3D 1.3D with their original notices. Descent is retained in personal
builds only. Other games, Microsoft software and WinBench are supplied separately.

## Cache development

[32 MiB translation cache and converted-row experiment](docs/32mib-cache-experiment.md):
physical cache/x87 checks pass. This optional 64 MiB runtime limits guest RAM to
8 MiB; the released player is unchanged. Hardware DMA remains gated on channel
ownership and cancellation support.

[Guarded ARM writes and audio batching](docs/guarded-writes-audio.md): opt-in
JIT memory helpers and earlier AHI servicing, with matched hardware comparisons
and separate correctness checks.

[Bounded ARM register reuse](docs/bounded-register-reuse.md): correctness checks pass, but the Duke repeat pair shows no useful speed gain. It remains experimental.

### Development validation

[XACP 1.8 regression results and fullscreen foreground handling](amiga/records/2026-11-15/README.md): CPU/memory/audio fixtures and bounded Doom checks, including the remaining fullscreen limitation. These development results do not change the published beta.

**Optional clock control:** Settings includes ZZOverclock: 666.7 MHz or experimental 800 MHz. Standard-speed operation does not require the custom clock service. [Clock settings](docs/clock-settings.md).

[Release documentation and verification checklist](docs/release-process.md).
