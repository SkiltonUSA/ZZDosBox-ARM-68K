# ZZDosBox launcher navigation

The launcher follows ZZ8-Bit's compact MUI layout. Choose **All programs**,
**Games**, **Applications** or **OS** in the left column. The selected program
and its settings remain available when switching tabs.

| Tab | Contents |
| --- | --- |
| Library | Program list, screenshots, add, rename, delete and launch |
| DOS | Terminal, AUTOEXEC.BAT, CONFIG.SYS and CD-ROM |
| CPU | CPU model, guest memory, EMS/VCPI/UMB and cycle controls |
| Display | Window/fullscreen, adapter, rendering, scanlines and FPS |
| Sound | Sound cards, MIDI and driver checks |
| Ports | Network, serial I/O and joystick settings/tester |
| Disks | Boot images, creation and Workbench mounting/ejection |
| Tools | Developer diagnostics, dosbox.conf and compatibility reports |
| Settings | Optional ZZOverclock controls |

Use the compact page selector inside DOS, Disks, Network and Developer for
related controls and editors.

The **[i]** icon opens About, credits and the changelog. **Save settings** stays
beneath the library categories. Settings remain editable without switching
programs; navigation does not discard edits.

A scrolling **Status** panel records startup, program selection, launch/return,
file operations and errors. It retains the latest 200 messages; **Clear** empties
only this session's on-screen history. Detailed player logs remain accessible
through Tools / Developer / Open log. Normal gameplay still sleeps the launcher;
the new panel adds no continuous gameplay polling or disk logging.

Buttons and form spacing match ZZ8-Bit. Settings scrollbars appear only when
content exceeds the available space. The screen-aware compact layout retains
640×480 support without changing Workbench resolution or global preferences.
MUI 3.8 remains sufficient; no additional custom MUI classes are required.

During a live network/developer session, navigation is held until the session
ends; the existing Disconnect/Stop controls remain available.

Configuration files live in `Config/`; player logs live in `Logs/`.
[Installation drawer](installation-layout.md).

The sections below retain the history of earlier navigation and layout work.

## Program-list keyboard controls — 0.19.10-dev

In **Load program**, click the right-hand program list or use Tab to focus it.
The same controls work in **All**, **Games**, **Applications** and **OS**:

- **Up / Down:** select the previous or next entry and scroll it into view.
- **A–Z:** jump to the first visible-list title starting with that letter;
  for example, **G** selects the first G title. Matching ignores case.
- **0–9:** jump to the first title starting with that number.

If nothing matches, the selection stays unchanged. Arrow keys stop at the
first/last entry. A letter selects the first match each time; it does not
cycle through matches or launch a program. Text fields and the left sidebar
keep their normal keyboard behaviour. Switching program categories focuses
their program list. Use **Launch** to start the selected program.

The keyboard handler is built into the launcher and uses AmigaOS's keymap.
It adds no external MUI class or emulator runtime dependency.

The compact library column has no banner logo; the **[i]** icon opens About.

## About and version history

About includes a scrollable changelog beneath the credits, newest version
first. It contains every recorded numbered milestone from 0.1.0 onwards and
is generated from the project changelog during the build.

## Startup

The embedded ZZDosBox logo and launcher version appear for two seconds before
the main window opens. Click the panel to continue immediately. The panel
uses native MUI classes and needs no external image file.

Launching a game, application or DOS session keeps the **LOADING** card open
while the runtime starts. It closes when the DOSBox display window opens, or
if the player exits before opening a display. There is no four-second timeout
or click-to-skip. It lists Alt+Return for window/fullscreen, F10 to return,
Ctrl+= for faster cycles and Ctrl+- for slower cycles. Display readiness is
the handoff: individual DOS programs may still show their own loading screens.
The normal launcher sleeps after handoff and adds no gameplay polling loop.

## Library controls — 0.19.11-dev

**Rename** is available in All, Games, Applications and OS. It changes the
selected library title only, with Rename/Cancel and Enter to accept. Executable
names, disk images and save files stay unchanged when renaming. The revision
appears at the bottom right of every main page.

**Delete** removes a dedicated game/application installation folder, including
its files, subfolders and saves, and then removes the library entry. A
**Yes/No** confirmation shows the title and exact folder; **No** is the default.
Deletion cannot be undone. Category pages use a compact Launch/Edit/Rename/Delete
row. Hover over Delete to see its explanation in the bottom-left status bar;
the revision stays on the right. Moving away restores the previous status.

**The OS stays.** Delete is disabled for OS entries. DOS/Windows disk images,
shared installations, volume roots and the launcher installation are protected.
For an application inside a shared OS image, use its own uninstaller; the launcher
does not erase the image or remove the entry while its files remain installed.
This prevents one application's removal from destroying Windows or other apps.
Only files in the confirmed dedicated folder are deleted, not files elsewhere.

The folder is inspected before deletion. Protected/unreadable files or links
stop that inspection without deleting anything. If a filesystem error occurs
during deletion, the entry remains and the launcher reports incomplete deletion.

Successfully mounted hard disk images appear under OS, reusing an existing
image profile where possible. Eject bootable images from Workbench before
launching. See [IMG versus VHD](amiga-dosbox-disk-images.md) for supported formats
and the difference between DOSBox DOS 5 storage and bootable MS-DOS images.

## Design basis

The supplied MUI Preferences screenshots inspired the sidebar and selected
page layout. The design uses visible, left-aligned labels, a persistent location
indicator, grouped settings and a stable save action. Developer tools remain
separate from common launch/display tasks. The application inherits the user's
MUI theme rather than imposing colours or copying artwork from the references.

References: [NN/g: vertical navigation](https://www.nngroup.com/articles/vertical-nav/),
[NN/g: progressive disclosure](https://www.nngroup.com/articles/progressive-disclosure/),
and [MUI Group documentation](https://github.com/amiga-mui/muidev/wiki/MUI_Group).

Version 0.19.1 adds native menu icons in a separate column so all captions
align, framed page headings and consistent
button/panel spacing. Screen and Rendering share panel and label widths; the
FPS checkbox aligns with their controls. App-local Helvetica (13 px body,
18 px heading) and Courier (13 px editor) fall back to MUI fonts if unavailable.
Workbench font and colour preferences are not modified.

## Validation

The m68k launcher builds with warnings treated as errors. Existing native
profile/session/developer checks pass. On the A4000TX, all ten sections were
reviewed, and Tab followed by Up/Down operated the sidebar. A fresh copy of
all 21 profiles remained byte-identical after a full navigation-and-save pass.
The IPX terminal selected Network, disabled navigation while active, then
Disconnected cooperatively and restored navigation. Its host log confirms
zero network drops/errors, restored SIMD/MMU/cache witnesses and released
owned memory. No emulator runtime changes were needed.

Screenshots and checks are recorded in `.context/amiga/dosbox-sidebar/`.
Physical mouse resizing remains unverified. A bridge-injected size gesture
stalled remote UI control during the initial review; the bridge subsequently
recovered, and no emulator/Core1 session was active at the time. Do not inject
Workbench drag or size gestures.

Installed on the A4000TX with `.pre019` launcher/settings backups. Installed
profiles and dosbox.conf remained byte-identical; emulator runtimes were unchanged.

Presentation update 0.19.1 was reviewed across all ten sections and the nested
Memory, dosbox.conf and AUTOEXEC.BAT pages. Screen/Rendering alignment and
Audio caption alignment were verified on the A4000TX. The staged save retained
configuration checksums; installation preserved both configuration files
byte-for-byte. Previous launcher/settings have `.pre0191` backups. Records:
`amiga/records/2026-10-15/dosbox-polish/`.

## Screenshots — 0.19.12-dev

The library shows a screenshot beside the selected game, application or OS.
Click **Capture...** to launch it, press **Ctrl+F5** at the desired screen, then
**F10** to return. The picture appears in the library. Ctrl+F5 also works during
a normal launch; capturing again replaces that entry's previous picture.

Pictures are saved locally as PPM files in the launcher's `Snapshots` drawer.
The program path identifies the picture, so Rename keeps it. Different programs
in the same installation have separate pictures. Deleting a dedicated game/app
also deletes its library picture. OS deletion remains disabled.

Capture briefly pauses presentation while the completed display frame is read
and saved. It has no continuous readback or screenshot polling. Fullscreen and
Workbench-window captures use the owned player bitmap, without desktop windows
or the Workbench pointer. The preview is 240 × 180; the file retains the player's
rendered dimensions (640 × 480 in fullscreen, up to 960 × 720 in a window).

The DOS welcome screen uses a yellow ASCII ZZDOSBox title, red shortcut keys
and white descriptions. It lists Ctrl+F5
for screenshots, Alt+Return for display mode, CPU speed controls and F10 to exit.
Its version follows the launcher.

## I/O and Joystick (0.21.1)

I/O contains COM1 connection mode, server IPv4 and TCP port. The guest
16550 uses 3F8h / IRQ 4; baud, data bits, parity and stop bits are set by the
DOS application. Raw TCP and the basic modem use Roadshow. Physical serial
is available as Experimental from 0.22.0; concurrent NE2000/IPX is unsupported.

Joystick contains the per-program gameport switch and a live direction and
button tester for physical Amiga port 2 (lowlevel index 1). Green indicators
show held directions, Fire and Button 2, with an X/Y readout. Testing needs
no DOS session and stops when leaving the page.

### Controller buttons (0.21.2)

Select 1-6 buttons on Joystick. The aligned tester displays that many buttons.
Gameport buttons 1/2 use Red/Blue; buttons 3-6 use Green/Yellow/Forward/Reverse
from a compatible gamepad, mapped to the DOS keys selected below the tester.
The count and bindings are saved per program. Previous libraries migrate to
format 18 with their two-button behavior retained.

### Physical serial (0.22.0, Experimental)

I/O offers a physical COM1 connection with a driver name and unit for built-in,
USB or expansion serial ports. Built-in selects serial.device unit 0. Enter
an expansion driver manually. USB is greyed out without Poseidon and a known
registered serial driver; Detect USB refreshes that check. Baud 0 follows DOS
settings; a nonzero baud enables physical data/parity/stop overrides.
[Driver requirements and control-line limitations](amiga-dosbox-expanded-hardware.md#physical-com1-experimental).


## Smaller Workbench screens — 0.22.7-dev

The launcher measures the public screen when it starts and chooses an initial
window size that leaves space for the screen bar and window borders. Smaller
screens use compact typography, reduced spacing and 128×96 previews. Larger
screens retain the existing typography and 240×180 previews.

Each section has its own horizontal and vertical scrollbars. The sidebar,
Save settings and footer remain outside the scrolling area. Use the normal
Workbench sizing gadget to resize the launcher; settings remain accessible by
scrolling. Page contents and unsaved edits are retained when changing sections.
The compact display guide and compatibility details stack vertically; network
fields use one label/value pair per row. Startup and loading cards use reduced
padding. No Workbench resolution or global MUI preferences are changed.

Compact and regular windows use separate remembered geometry, so a large-desktop
window size is not reused as the compact default.

The compact layout is selected at startup; resizing adjusts the viewport without
recreating controls or changing font sizes mid-edit. Large fonts or especially
wide developer panels can still require horizontal scrolling. This changes the
launcher only, not the game's display mode or rendering resolution.


### Scalable layout verification

The m68k build and native screen-budget/profile tests pass. On the Amiga,
all 12 pages passed with simulated 640×480, 800×600 and 1024×768 window
budgets on the existing desktop. The 640 budget opened at 608×420; actual
Intuition resizing to 480×360, 608×360 and 768×360 passed. The compact loading
card measured 315×157. This verifies the window layout, not a Workbench
screen-mode change. No game/ARM worker was started by these checks.

The viewport uses an embedded subclass of MUI's built-in Virtgroup to keep
short pages from capping the maximum window size. No extra installed class
is needed. [MUI scrollgroup reference](https://github.com/amiga-mui/muidev/wiki/MUI_Scrollgroup).

## 2026-11-12 launcher verification

The launcher and both layout probes compile with warnings treated as errors.
Native screen-budget checks pass. On the A4000TX, constrained 640×480 and
1024×768 layouts visited all 12 settings pages, all four library categories,
exercised scrolling and resizing, and checked the loading card. Both report
`LAYOUT PASS errors=0 pages=12`. The status test inserts 220 messages, verifies
that only 200 remain, clears the history, and verifies one new message.

Intuition enforces a 501-pixel minimum width with the full-size font; the compact
layout accepts 480 pixels. The resize check respects that native minimum and
requires it to fit a 640-pixel screen. Initial diagnostics incorrectly expected
480 pixels with both font sizes. Library controls now fit the normal window
without an outer scrollbar; oversized pages remain scrollable.

The installed launcher was captured at 940×580. Launcher.cfg and dosbox.conf
checksums remained unchanged. The previous executable and library configuration
were retained as backups. This is UI validation; no new emulator-performance or
gameplay results are claimed. Released installers have not been replaced.

### Full-page correction

Settings use the full content area. Fixed-size checkmarks sit in flexible form
cells, so they no longer limit an entire CPU, Sound or Developer column.
The joystick panel uses a minimum width rather than a fixed page width.

The native MUI page selector handles active-page visibility. The virtual
viewport paints its full background when selected, clearing space left by a
previous page. Scrollbar visibility is tracked locally: MUI 3.8 returned TRUE
for `MUIA_ShowMe` even after the diagnostic hid a wrapper, so querying that
attribute is not used to decide whether to change the bars.

The layout probe checks the native active-page number, CPU form width,
scrolling, resizing and bounded status history. The read-only gallery build
(`test_dosbox_launcher_layout.py --build-probe 1024x768 --gallery`) captures
pages from a scratch installation on the Amiga without saving profiles or
starting an ARM worker. It uses `Gallery.page` / `Gallery.ready` to select
pages 0–11; 12/13 show the high-cycle choices, and 99 closes the gallery.

[MUI virtual groups](https://github.com/amiga-mui/muidev/wiki/MUI_Virtgroup)
and [background drawing](https://github.com/amiga-mui/muidev/wiki/MUI_Area)
describe the underlying layout and drawing interfaces.

Both constrained 640×480 and 1024×768 hardware layout runs pass all 12 pages,
CPU form-width checks, resizing, scrolling and status-history checks. Fourteen
launcher images document the interface and the two high-cycle selections;
these are UI captures, not additional gameplay benchmarks.
