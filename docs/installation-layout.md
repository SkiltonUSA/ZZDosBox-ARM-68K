# Installation drawer

Open **ZZDosBox**. The other visible top-level files are **readme.txt** and
**licence.txt**. Supporting files belong in these drawers:

| Drawer | Contents |
| --- | --- |
| Config | Launcher.cfg, dosbox.conf and their backups |
| Runtime | Emulation players, helper programs and compatibility database |
| Games | Game installations; existing library and packaged demos have separate subfolders |
| Applications | DOS/Windows installations and application disk images |
| Disks | Boot/floppy images and Workbench image-mount support |
| Drives | Directory-backed DOS hard drives |
| Shared | Files shared with DOS |
| Snapshots | Program screenshots |
| Docs | Guides, changelog, credits and build identities |
| Licenses | Component licence notices |
| Logs | Last session, boot, image and network logs |
| Cache | Temporary launch and network session files |
| PackageManager | AmiPkg, installation receipts and demo source files |
| Backup | Previous configuration and migration recovery files |

Guest configuration files such as a game's SETUP.CFG remain with that game.
The Config drawer contains the launcher's own configuration.

## Updating an existing installation

Close the launcher and emulator, then run the installer and select the existing
ZZDosBox drawer. The organiser checks for destination conflicts before moving
files. It renames folders on the same volume, updates saved profile paths and
screenshot keys, and retains the original library in
`Backup/Layout-v1/Launcher.cfg`. It does not copy entire hard-disk images.

If a move fails, the organiser attempts to restore completed moves and reports
any path needing manual recovery. A conflict is never resolved by deleting a
user file. Existing external-drive paths remain unchanged. Unrecognised files
in an old PC or Shell drawer are retained for manual review.

Do not restore the old library alone after migration: its paths refer to the
old layout. Restore the matching folders too, or edit the affected profiles.

New installations create configuration folders automatically. The standard
edition contains no games; the demo edition adds the three packaged demos.
