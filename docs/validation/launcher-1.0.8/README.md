# ZZDosBox 1.0.8 Beta verification

[Home on Workbench](../../screenshots/launcher/home.png) · [Build record](build.json) · [Retained player hashes](../../installer-refresh-inputs.json)

## A4000TX upgrade

The Standard AmiPkg upgraded the installed 1.0.7 Beta on 29 December 2026.
The installer verified the signed catalogue and archive digest. The dependency
check found MUI, Picasso96, both ZZ9000 boards, CAMD and a working AHI unit 0.
AmiPkg doctor reported all 48 application files healthy. Workbench opened
the 940 × 640 launcher through the top-level ZZDosBox icon.

| File | Installed CRC32 |
| --- | --- |
| ZZDosBox | 5876C387 |
| Runtime/ZZDosDisk | 77388712 |
| readme.txt | F16CED85 |

Launcher.cfg and dosbox.conf matched their pre-upgrade checksums.
This was an upgrade on an existing installation. Fresh installation,
the With Demos upgrade and guest boot were outside this hardware check.

## Build and package checks

Both archives extracted successfully, with the same release launcher and
disk helper. All 11 player executables matched 1.0.7 Beta byte for byte.
The demo payload and default profiles were preserved. Release checks
verified the README, credits and licence in both editions and their components.

Native tests covered Home profile isolation, FAT header validation, boot
mode, short filenames, compact layout, Library search and selection, profile
migration and storage paths. The disk creation tests read back 32, 64, 128
and 256 MiB FAT16 images built with synthetic files. They also checked
invalid sources, cancellation and unsupported sizes.
