# ZZDosBox 1.0.7 Beta launcher

## Start a program

Choose Library and a category. Use Find to search names, commands or images.
When a filter hides the selection the first matching title becomes active.
Clear keeps the category. Double-click, press Return or choose the red Launch
button. An empty program command offers a DOS prompt or disk boot as appropriate.

Use the order selector below the list to see Title A-Z, Library order,
Favourites or Recently played. Favourite toggles the selected entry.
Recent plays are recorded when a player returns successfully.

**Add program** selects one file. **Scan** looks at the chosen drawer and
one level of subdrawers, then offers Add, Skip or Stop for each candidate.
It looks for short DOS EXE, BAT and COM names and skips common setup tools.
Choose Applications before scanning to add applications. Otherwise it adds games.
Stop keeps entries already accepted. No background scanning takes place.

## Change a program

The right panel shows the selected command, screenshot and settings.
An asterisk marks an override from dosbox.conf. Open Advanced, then Developer
to review those overrides.

- **Quick settings** changes the selected program's CPU preset, cycle mode,
  fixed speed, display and sound. Apply saves. Cancel discards staged changes.
  Restore defaults requires confirmation and retains paths and startup scripts.
- **Compatibility reports** searches the local database and prefers an exact
  title. Check the tested DOSBox version when using community reports.
- **Manage** edits category, C: drawer, command and LOADFIX. Use Rename to
  change the title. Remove from library keeps files and saves. Uninstall
  deletes the installation and saves after confirmation. OS entries are protected.
- **Drives & media** groups hard disks, shared folders, floppies and CD-ROM.
  DOS prompt holds startup files and scripts. Advanced groups Network,
  Serial I/O and Developer. Log opens the last 200 messages.

XT and 286 presets approximate speed with a 386 instruction set. They cannot
reproduce all hardware behaviour. The 386, 486 and Pentium presets select those
CPU models. For Descent shareware with DOS/32A, Adaptive and S3/VESA, start
at 10,000 cycles with SB Pro 2 or try 12,000 without sound.

## Screenshots

Ctrl+F5 saves the current frame in Snapshots. The Library displays the saved picture when you select that title.

## Compatibility and verification

Launcher.cfg retains format 19. Config/Launcher.picks stores favourites and
recent plays separately. Older launchers may reject libraries over 256 entries
or the 12,000, 15,000 and 20,000 speed choices. Keep a copy of Config before
upgrading. Restore the matching Config copy if you switch back.

The launcher grows the profile array as needed. RAM and MUI still limit
library size. It loads startup editors on demand, waits 120 ms after navigation
before reading a screenshot and caches up to four thumbnails. It skips unchanged
configuration writes.

On the A4000TX, the 1.0.7-dev MUI test used copies of 138 profiles and simulated screen
budgets on the current Workbench. The [608 × 420 window](validation/launcher-1.0.7-dev/layout-640.txt)
gave the Library 480 × 333 pixels. Only Network, Joystick and Developer needed
vertical page scrolling. In a [940 × 640 window](validation/launcher-1.0.7-dev/layout-1024.txt)
all 16 pages fit. The tests exercised filters, subpage selectors, resizing
and the loading panel. The compact test also checked the Pentium preset,
Cancel, Manage and scan exclusions. No game or uninstaller ran in the probe.
The screenshot uses a previously saved Descent frame.
