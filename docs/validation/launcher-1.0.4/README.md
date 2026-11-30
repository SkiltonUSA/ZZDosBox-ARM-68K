# Launcher and installation layout — 1.0.4 Beta

This release changes the launcher, path handling and installer. The emulation
players are retained byte-for-byte; no FPS or audio improvement is claimed.

## UI checks

Native layout-budget, profile/session, configuration-parser and storage-mapping
tests pass. The launcher and helpers compile with warnings treated as errors.

Physical MUI checks cover all 13 pages, all five subsection selectors in both
directions, category changes, bounded status history, real window resizing and
the loading panel. The compact build uses a 608×420 window within a 640×480
budget; no page requires horizontal scrolling. Larger forms retain vertical
scrolling. This tests the compact layout on Workbench without changing its
screen mode. [Compact measurements](layout-640.txt) · [Normal window](layout-normal.txt).

The [screenshots](../../screenshots/launcher/README.md) are captured from an
isolated gallery using a copy of the installed library. They do not establish
that every hardware-dependent setting or attached device has been tested.

## Migration checks

A physical fixture containing 138 profiles passes migration and a second,
idempotent invocation. Updated configuration matches the native expected result
byte-for-byte. Disk-image and save sentinels remain intact. Existing DOSBox path
overrides are updated and their original file retained.

A destination conflict is rejected before any move. A forced failure after the
first successful move rolls it back, preserving the source files.
[Migration record](migration-fixture2.log) · [Failure recovery](recovery-test.log).

Build input and output hashes are recorded in [build.json](build.json).

## Installation checks

The standard package installs into an empty drawer, seeds a DOS prompt and
passes `amipkg doctor` (48 application files). The root contains the application,
README, licence and their three icons. Opening the application through Workbench
succeeds; closing it writes settings beneath Config and releases the launcher
port. No emulator or Core1 task is started by this check.

The installer drawer name is kept short enough to leave space for `.info` on
short-name filesystems. The signed package content uses the same application
builds in both standard and demo editions.

The existing production installation also upgrades successfully and passes
`amipkg doctor` with all 48 application files healthy. All 138
profiles match the expected relocated configuration byte-for-byte; the two
screenshots retain their contents under updated keys. Large media files are
renamed on the same volume. The installed launcher SHA-256 matches build.json.
Existing floppy-mount and Windows shortcut scripts had stale development paths; their originals
were backed up and the paths corrected for this installation.

A bounded `VER`/`exit` session from Runtime passes with result 0, no register
mismatches, a restored MMU/cache witness and released owned memory. This is a
launch/cleanup check, not game, audio or performance acceptance. The runtime
continues to identify its recorded 1.0.2 build separately from launcher 1.0.4.
