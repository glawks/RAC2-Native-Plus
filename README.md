# RAC2 Native+ 0.1.0-dev.128

Experimental Windows x64 mod for RAC2 NTSC-U, pinned to SDK 1.42.0. Import the source ZIP into ForgeDock and build using `call build.cmd`. Replace the previous Native+ package rather than installing both. The release ZIP is produced under `dist/`.

## dev.90 - Upscaled icons on Gadgets, Items and Quick Select

With upscaled weapon icons on, the Gadgets, Items and Quick Select grids also use the generated icons (same method and cache; generated after the weapons on first run). A page switches to them only when every icon it shows is ready, otherwise it stays native. dev.91 centres them in their cells and also replaces the Quick Select wheel's eight icons.

## dev.88 - Glawks Adaptive v3 (PLKSR + Detail)

Ports Icon Lab 0.13's one new method, **PLKSR + Glawks Detail**. The neutral 8-bit mask of the native icon is enlarged 4x by PLKSR-Rep (team VIPSL's NTIRE 2026 network, run by plain C++ on the CPU in `src/plksr_rep.hpp`; no PyTorch, ONNX or other AI runtime), enlarged 2x bicubic to 256 px (Pillow's filter, so it matches the lab) and traced with the existing Glawks Detail preset. Raw PLKSR output is never shown.

- **Adaptive (upscaler 3)** is now v3 (`tools/glawks-adaptive-v3.json`): PLKSR + Detail for 22 weapons; Blitz Gun (item 26) and Visibomb Gun (item 14) stay Glawks Standard. This replaces the v2 mapping and the four dev.66 per-weapon overrides, which are removed.
- **Upscaler 8** forces PLKSR + Detail for every weapon. 4-7 are unchanged.
- **Cache**: PLKSR masks use the new tag `g3_plksr_detail`, so no v2 mask is reused. Blitz Gun and Visibomb Gun keep their `g1_standard` masks. Nothing needs deleting.
- **First run**: PLKSR runs on one low-priority background thread at about half of one core, one icon at a time, roughly a second per icon (dev.89 fixed a dev.88 bug that restarted it every frame and dropped the game to 10 fps), then the masks are cached on disk. Weapons stays native until the preload completes, as before. The log has a `Native+ PLKSR:` line per icon with the load and run times.
- **Fallback**: if PLKSR is not built in, or the weights or one icon are rejected, that icon uses xBRZ Detail (its own `g1_detail` cache key), then the existing xBRZ and native fallbacks.
- **Build**: CMake downloads `vipsl-plksr-rep.pth` (about 10 MB, MIT) from the NTIRE model zoo on Google Drive, checks its SHA-256, converts it with `tools/plksr_convert.py` (Python standard library) and embeds the result in the DLL. Offline: set `NATIVEPLUS_PLKSR_WEIGHTS` to a local copy (Icon Lab's `models\vipsl-plksr-rep.pth` works). If the weights cannot be had, the build continues without PLKSR and says so (`Native+ PLKSR + Detail: OFF`). `-DNATIVEPLUS_WITH_PLKSR=OFF` turns it off.
- `ctest` runs `nativeplus_plksr_test`: the C++ network against the PyTorch reference on a tiny fixture network, Pillow bicubic parity, and, with the real weights built in, a timed 32 px run.

## Settings

The launcher groups settings under Pause screens, Appearance, Weapon icons, Mod browser and Advanced layout. The last section holds the alternate weapon layouts, grid offset and native-panel controls. Existing profiles keep their saved values. In game, open Native+ Options > Appearance to change the menu colourway, font style or typeface.

## Default theme Options screens (dev.78)

With the Default pause theme and any colourway other than Classic, Native+ redraws the game's own Options layout in that colourway: the title banner with arrow caps, chevron rows with an icon box, the description panel and Exit, and the HelpDesk, Controller, Sound, Camera, Subtitles and Video (host bridge only) pages with their banner, body, link tabs and Toggle/Exit footer. All art is procedural (`src/native_menu.h`) and rendered at high resolution with smoothed edges, so it stays sharp at any output size. The game still owns navigation, values and sounds. Save, Load, Keyboard and mouse, and Video without the host bridge stay fully native (no tint). Default with Classic leaves every page untouched. The Native+ pause theme uses the same frames and pages in every colourway, Classic included, with its own pause list, a scrolling Options list and a Select/Back bar.

## Equipment colourways (dev.84)

Gadgets, Items and Quick Select use the same hybrid as Weapons. The game still draws the icons, cursor, 3D preview, bars and text. Native+ recolours the game's own window sprites through their colour words (as Weapons does with its background), hides the native slot frame, and draws a Native+ slot border in its place at the game's own cell positions (read from the RAC2 grid descriptors). Nothing is tinted with an overlay. The equipped item's border is white. Classic keeps the game's window colours. **Advanced layout → Recolour native menu windows** turns the window recolour off. Items and Quick Select draw their titles, names, prompts and Items counters in the Native+ font, and the mouse places the cursor from the game's grid layout. The Items description is drawn in the Native+ font too. The log line `Native+ equipment chrome:` records the grid layout, the colours changed and whether the native frame is hidden.

## Pause menu theme

Choose **Default**, **Beta** or **Native+** under **Native+ Options → Appearance → Pause menu theme** or in the launcher’s Appearance section. Default uses the game's menus. Beta recreates the preview's linked blue rows, pointed cyan ends and bright selected face, with room for Special. Options and its supported submenus use the same row treatment. Native+ keeps its framed layout. From dev.77, Beta also draws its own panel frames (thick trim, dark inset, long diagonal cuts) behind Options and its submenus, so they no longer mix Native+ frames with Beta rows. From dev.119, Beta has its own windows on every other page too: Weapons, Gadgets, Items, Quick Select, Help, Specials and their sub-pages, Keyboard and mouse, Video, Save and Load, in every colourway including Classic. The new three-way preference starts on Default, including when upgrading from dev.74.

**Menu colourway** applies the Classic, Blue, Violet, Amber, Grey or Custom palette across equipment, the pause menu, supported Options pages and the Native+ browser. The saved equipment colour is reused. Default + Classic uses the original game widgets. Other colours on Default use native-style overlay panels, with the game's selection and actions. Pages without a supported overlay use the game artwork.

**Custom** (dev.122) is your own colour. Choose it in game and Red, Green and Blue bars appear under it: step with Left and Right (hold to keep going), or click and drag with the mouse. In the launcher, set Menu colourway to 5 and enter Custom colour red, green and blue (0 to 255). The colour is used for borders; panels, shadows and icons are derived from it. Very dark colours are brightened so borders and text stay readable.

## Quick Select editor test

Enable **Pause screens → Quick Select** and choose Violet under Appearance > Menu colourway. Open Pause > Quick Select. Move through the weapon grid and gadgets, assign an item to a wheel slot, then reopen the editor to check the assignment. Check the selected rim, progress strips, wheel prompts and footer. With Expanded Quick Select installed, check both pages. Toggle the frame off for a native comparison.

## Items and Gadgets test

Enable **Items** and **Gadgets** under **Pause screens** in the launcher. Select Violet under Native+ hub > Appearance > Menu colourway. In Pause > Items, move between an inventory item and Platinum Bolt. Check the model, description, Found / Used / Remain counters and Exit prompt against the native screen. Toggle Items off for comparison. The game supplies the input and text on this first Items pass.

## Gadgets test

Enable Gadgets under Pause screens and open Pause > Gadgets. Change Menu colourway in Native+ hub > Appearance, then reopen Gadgets. The frame around Hand Items, Back Packs, Foot Items and the preview should take the same palette as Weapons. Compare the stepped borders beneath the Swingshot and around the two backpacks with the native page. Equipment panel opacity controls the fill, with lighter shading between categories. Exit and Equip use the same text size, with the current binding fitted beside each action. Switch between Swingshot, a backpack and a foot item. Check that the selected icon rim and model stay visible, that the name and Equip prompt follow the selection, and that equip and exit work with your usual input. Compare at 4:3 and widescreen. Disable Gadgets in the launcher to compare with the native screen.

## dev.67 testing

Fresh settings use OpenRAC’s pause root and Options panel. Weapons and Gadgets keep their own enhancement switches. Existing profiles keep their preferences. For the native layout on an existing profile, turn off Enhanced main pause menu and Enhanced Options screen. Native+ settings are inside Mods.

To exercise the row-order fix, enable Enhanced Options screen with Use native font off. On current OpenRAC, check Controller, Keyb. and Mouse, Mods, Sound, Camera and Video in order. Test entering and backing out with controller, keyboard and mouse on the level-6 save, then change planets. With Enhanced Options off, also check weapon selection, equip, gadget preview and generated icons.

## Licence

Copyright (c) 2026 glawks. Native+ project-authored code is licensed under the GNU General Public License, version 3 only (`GPL-3.0-only`). See `LICENSE` for the complete GPLv3 text and `NOTICE.md` for component-specific terms. Native+ is provided without warranty. When distributing binary packages, provide the complete corresponding source under the applicable GPL terms; the licence and notice accompany the Windows package. Third-party materials retain their original terms. No game artwork or generated game icon cache is distributed.

## Dev.19 — first actual Options-screen overhaul

The new **Enhanced Options screen** setting (default On) replaces the presentation of the real in-game pause Options list with a two-column textured overlay. The left panel follows the actual native cursor; the right panel shows the selected entry's description. This first experiment is restricted to the observed level-1 NTSC page and callback identities. It uses original native selection, sound, actions, and transitions, and does not simulate or directly invoke Save, Load, Quit or any vanilla setting. The original Options widget draw flags are set only after validating the page, both observed update callbacks, callable draw functions, active list fields, expected table IDs and known entry arrangement. The mod restores the flags on exit, changes in page or level, and unload. No new executable hooks, host patching, item-array writes, or cursor writes are used for the Options page. If a check fails, the original page remains visible. Native font mode uses the original Options page.

When Enhanced Options screen and Enhanced overlay hub are enabled, opening Mods in Overlay mode now goes straight to the mod browser. Native+ Options remains available there, alongside a Native+ hub shortcut. The old hub (appearance, runtime information, help) is still available, as is the classic native layout. One registration per menu is retained.

## Test

1. Build and install dev.19. In the launcher enable Enhanced Options screen, Enhanced overlay hub, Custom pause UI and Native panel suppression. Turn Use native font off. Restart the game.
2. Load the same level-1 save used for the prior experiments. Open pause > Options. Expect a custom two-column screen immediately, without opening Mods first. Navigate every row, verify the highlight follows the actual selection, then check HelpDesk, Controls, Sound, Camera, Video, Keyboard and mouse, Subtitles and Mods. Test returning from these pages, and Back to the pause menu. Test Save/Load/Quit separately only when convenient and safe for your progress.
3. Open Mods: expect the list immediately. Check Native+ Options and Native+ hub shortcuts and return navigation. Check title menu and classic font mode are unchanged.
4. If the original Options remains visible, provide the log, particularly `Native+ options probe: fallback` or `Native+ options probe: active`. The strict guard is intentional; do not disable it to force an unknown layout. Test other planets: original Options is the expected fallback.
5. Disable Enhanced Options screen and restart to restore the dev.18 navigation/presentation.

## Scope and limitations

This is a full visual replacement of one screen (pause Options), not an independently navigated replacement of every game menu. It deliberately preserves native actions and row count. No new top-level entries beyond the two-slot SDK limit are added; independent navigation, arbitrary additional entries, all-level support, and replacement of the pause root/title/other vanilla pages are subsequent work. The exact level-1 list offsets and row-table signature were derived from SDK/decomp source and the previous runtime logs; the actual draw callbacks and row table still require in-game confirmation. The known two-extra-row case assumes the built-in keyboard/mouse row precedes Native+ as in the test log. Other arrangements should use the original menu.

## Validation

`g++ -std=c++17 -pthread -fsanitize=undefined -Itests/mock tests/menu_test.cpp -o menu_test && ./menu_test`

Passed the previous mock integration suite and new cases for parent-page suppression/restoration, 11-row rendering at three aspect ratios, native cursor tracking, transition/level restoration, rejecting unfamiliar callbacks/row IDs/counts, direct Mods entry and hub navigation. The mock is not ABI-compatible with the SDK and does not execute original game actions or render the actual game. Windows compilation and in-game behavior are unverified.

Source references: OpenRAC SDK 1.42.0 `port/game/rac2/host/options.c`, `port/game/rac2/host/mod_pages.c`, RAC2 decomp `src/game/002C7748-panels-g8.c`, `src/game/002CAB00-g8.c`, `src/game/0033F030.c`, and `src/game/0029BCC8.c`.

## dev.20 — Custom overlay typography

The existing `Use native font` switch still chooses the original game renderer
where validated. With it off, `Overlay typeface` selects Pixel (0), Oxanium
(1, default) or Rajdhani (2). Change it in Native+ Options or Appearance, or
in the launcher. The selection is saved via the SDK integer settings API.
All overlay pages, including the experimental Options overhaul, share the
same proportional glyph renderer. Control glyphs still use the SDK's active
input-scheme renderer. Initial support is ASCII (non-ASCII falls back to `?`).

### Build requirements and fallback

ForgeDock's existing build.cmd still works. CMake detects Python 3 at configure
time. The generator obtains the official Google Fonts sources and OFL notices
from `google/fonts` over HTTPS, verifies Git blob hashes and caches them under
`%LOCALAPPDATA%\ForgeDock\nativeplus-font-cache`. If needed, it installs Pillow
into that cache (not the system Python installation). The generator rasterises
56-pixel semibold glyphs, encodes the alpha atlas into a generated C++ header,
and the DLL uploads the atlas with OpenRAC's smooth texture flag. No separate
font installation or runtime network connection is needed. The source archive
contains no font files. The build copies the downloaded notices into the
Windows mod ZIP. If Python, the download, Pillow or the image upload is
unavailable, the relevant typeface falls back to Pixel. Rebuild after fixing
the dependency if the log reports a fallback. CMake non-Windows packages must
include the generated `*-OFL.txt` notices when distributing the built atlases.

Font sources:
- https://github.com/google/fonts/tree/main/ofl/oxanium
- https://github.com/google/fonts/tree/main/ofl/rajdhani

Expected startup log: `Native+ font textures: Oxanium=... Rajdhani=...` (positive
IDs indicate uploaded textures). The generator logs `Native+ atlas ready:`
for each successful font. Both custom glyph rendering and no-atlas fallback
were tested using a local substitute font in the mock harness and UBSan.
Actual official font rasterisation, Windows SDK compile and in-game appearance
were not tested in the development environment. No new guest memory writes.

Run the existing mock tests with:
`c++ -std=c++17 -Itests/mock tests/menu_test.cpp -o menu_test && ./menu_test`.
To test the atlas renderer with a locally available font, use the generator's
`--local-test-font` option and add its output directory to the compiler's
include path; never distribute the test fixture as an official font.

## dev.21 — Consistent footer typography

All overlay pages resolve Select/Back control tokens via SDK 1.31+ `button_label`
when a custom atlas is available. Keyboard and lettered controller labels use
the active Oxanium/Rajdhani font, including remapped keys, with matching text
measurement. PlayStation icon tokens retain the SDK's icon renderer. Pixel
fallback and the entirely native mode are unchanged. No guest memory changes.

## dev.22 — First virtual Options entry and scrolling

Enable **Experimental separate Native+ entry** (default On), Enhanced Options
screen, Enhanced overlay hub, Custom pause UI and Native panel suppression,
with Use native font Off. This experimental feature is confined to the same
validated NTSC level-1 Options layout as dev.21. The overlay displays a new
Native+ row immediately after Mods. Use the D-pad (or keyboard mapped to pad
Up/Down) to select it. Press Select to open configuration directly. Native+
hub, help and runtime information remain available from that configuration.
Mods opens the installed-mod list without the two Native+ shortcuts when the
validated expanded parent was active. The original Mods entry and shortcuts
remain the fallback on other levels or if expansion is disabled.

The row is virtual: no new SDK registration or native menu table/cursor writes.
Vertical pad input is intercepted at the boundary between Mods and Native+;
the native Mods row acts as the carrier for both destinations. The real Select
button is passed through, and its pending intent chooses the destination in
our existing page's SHOW callback. The original game owns every vanilla row,
its navigation and actions. This is deliberately not yet an independent input
engine. Analog and direct mouse movement may skip the virtual row; D-pad or
mapped keyboard is the first test target. Back returns to the native Mods
cursor position. A pending selection expires after 90 frames and is cleared
on leaving menu phase or level. Native and Pixel rendering remain supported.

The Options list now has an 11-row scrolling viewport with constant row
height and a visible range indicator. Scroll down to Quit Game and back to
HelpDesk to test both ends. Do not select Quit or Load unless intended.

For other planets the original Options remains visible. Read-only diagnostics
log `Native+ planet probe: level=... source=... rows=... callbacks:...` when a
candidate Options layout can be found. Send logs from two other planets for
the next compatibility pass. No arbitrary relocated widgets are hidden.

Testing: both the fallback and local fixture-atlas UBSan mock suites pass,
including boundary navigation in both directions, held input suppression,
configuration routing through an intervening native transition, returning to
Options, pure Mods browser, scroll window, and level fallback. The mock does
not emulate actual game input, keyboard/mouse merge order or Windows SDK ABI.
Build and verify on the real game before relying on it. Disable Experimental
separate Native+ entry in the launcher if input is misrouted. The next steps
are independent navigation for all rows and broader planet support; the pause
root and title screen are not yet replaced.

## dev.23 — Analogue and mouse navigation

On the validated level-1 enhanced Options menu, left-stick vertical input is
translated to discrete D-pad pulses with a deadzone, initial 20-tick delay
and seven-tick repeats. D-pad and keyboard navigation remain unchanged.
Mouse hover selects visible rows, left click confirms and wheel steps the
Options selection. Coordinates are converted from the SDK's centred 4:3
pointer space to the actual overlay aspect and viewport. The native tab
cursor and its child cursor must agree before a mouse selection can write
both indices; an unvalidated click is discarded instead of confirming a
hidden row. No action IDs, menu tables, or page definitions are changed.
Native+ pages use ui_cursor for mouse selection; text-only rows are skipped.
Mouse interaction is experimental and limited to the enhanced pause Options
and Native+ overlay subpages, not vanilla submenus or the title screen.
Keep the built-in keyboard/mouse menu support enabled and test actual input
merge ordering on Windows. In-game behaviour has not been verified here.

## dev.24 — planet relocation and first vanilla submenu adapter

The enhanced pause Options screen is no longer restricted to level 1. Its
NTSC-U page identity is resolved from the original `g_menu_page_options`
symbol (D_00259328) with SDK `relocate_data`, retaining the observed level-1
address. The expected native table, Camera/Video IDs, SDK rows, count, selected
index, and two distinct callable widget identities are checked before hiding
anything. The virtual Native+ row, all four Options input methods and scroll
window are preserved. An unresolved/unexpected page remains native. The
Native+ Camera clone can additionally be validated by comparing its widget
slots against the original Camera page in the validated Options table.

The first actual vanilla submenu adapter is Camera. It checks the same-level,
same-load Options table's Camera destination and the original widget callback
pair before drawing our panels and the live native cursor and settings. The
native game still handles its actions. The speed is shown as a position in the
three available choices (1/3 etc.), rather than a guessed localized label.
Camera uses original input; custom mouse hit-testing is not yet added there.

Read-only `Native+ menu survey:` log lines identify other stable pause pages
and the front-end page descriptors for the next adapters. The title screen is
not suppressed: SDK 1.42 documents overlay phases for in-level frames, not a
front-end overlay phase. Other vanilla pages are unchanged, including the
pause root, equipment grids, Quick Select, Help, Special, Sound, Video, Save,
Load and confirmation screens. Classic native font mode remains limited to
the previously validated level-1 prompt layout.

Tests: Linux C++17 mock integration passed with pixel fallback and with a
locally generated substitute font atlas under UBSan. New tests simulate a
second level with a different relocated page and callback addresses, virtual
entry navigation, routing to Native+ configuration, Camera readout and
restoration, and rejection of an unknown page/callback. These are mocked
layouts, not verification of all real planet programs or Windows compilation.

In-game testing: keep Enhanced Options screen, Custom pause UI and Native
panel suppression on, Use native font off. Check Options, Mods, Native+ and
Camera on Aranos (level 1), then visit several other planets and open the same
pages. Visit the other pause screens and the title screen; send a session log
containing `Native+ menu survey:` and `Native+ options probe:` messages. Do not
rely on the experimental UI if the visible selection differs from the action.

## dev.25 — live Options parent discovery

Dev.24 on a second planet showed native Options and the opaque Mods fallback.
The executable-to-level relocation may not identify that planet's Options
page. This build adds an independent proof from the live native tab table:
Camera, Video and both SDK mod clones must share the same valid parent and
single Camera widget, with matching row IDs, action types, unique descriptors
and a terminating row. The parent must still pass existing Options list and
widget checks before the overlay takes over. This also allows the Mods page
and Camera adapter to validate the Camera widget without relying solely on
named host callback equality. No page pointers or action tables are modified.

The existing level-1 behaviour and relocation path are retained. If both
identification paths fail, the original Options remains visible and Mods uses
the opaque overlay fallback. `Native+ menu survey:` now includes the live
row table, child parent pointers and discovered parent; `Native+ options
probe:` reports explicit guard/identity failures. Send the log from any planet
that still falls back. Test Options, Mods (translucency), Camera and the
virtual Native+ entry on the same planet as the dev.24 report before expanding
other menus. No additional menus have been replaced in this corrective build.

Both C++17 mock suites passed with UBSan, including wrong relocation, matching
live parent links, refusal of an inconsistent link, Camera on a different
callback pair, Mods transparency without cached validation and flag restoration.
The atlas suite uses the existing local fixture atlas; these tests are not
actual Windows or game execution. All-planet support remains unverified.

## dev.26 — Sound adapter and submenu survey

The dev.25 cross-planet Options, Mods and Camera paths are unchanged. Sound is
now an experimental overlay when the previously validated Options table points
to its original Sound child page. The native audio cursor and resident volume
words are read directly, with the game's 0–1024 values displayed as percentages.
The playback flag is displayed as Stereo (0) or Mono (1); confirm these labels
against the vanilla menu during the first in-game test. Native input, sound
mixer updates and saving remain entirely game-controlled. No audio setting
writes are introduced. Only a single validated non-Camera widget may be hidden;
invalid values, page identities or callbacks leave the original page visible.

Video and Controls have targeted read-only `Native+ submenu survey:` diagnostics.
They are NOT replaced in dev.26: the Video cursor and settings rows are host
private, and Controls needs inspection of its actual content/draw structure.
The new Sound adapter uses native input, not the custom mouse hit testing yet.

Test: open Options, Sound; adjust both volumes left/right, switch playback mode
with confirm, and return to Options. Repeat on both known working planets. Visit
Video and Controls and provide their screenshots and the session log. If the
Sound overlay falls back, include the `Native+ submenu survey: Sound` line.

Linux C++17 mock integration with UBSan passed, including Sound rendering,
values/cursor tracking, input passthrough, invalid value and parent rejection,
restoration, Video/Controls survey and previous dev.25 regression tests. Font
atlas generation and Windows/game execution were not tested in this build.

## dev.27 — Controls overlay

The dev.26 level-19 runtime log and screenshots confirm Camera and Sound render and restore correctly. Controls is an original two-toggle page, not a controller diagram. The page is identified using the validated live Options table, row text ID 0x2D61, the child page link, and its distinct widget. The native cursor is at resident GUI + 0x3D310 + 0x2A8. The resident byte flags at 0x001A7B95 and 0x001A7B94 correspond to Vibration and Quick Select Pause in displayed order (two_toggle_a_update/draw). The adapter reads them, renders On/Off with the current typeface, and preserves native toggles, selection and persistence. It restores the original widget on exit or validation failure. No settings are written directly. As with Camera and Sound, input remains native; overlay mouse hit-testing is not yet implemented on these original subpages. Video remains native because its rows and cursor are host-private; its survey remains enabled. Windows/in-game validation is required.

## dev.28 — Controls live state correction

On level 19, dev.27 displayed the Controls page but the vibration label did not change after a native toggle. Resolve the vibration and Quick Select Pause byte symbols separately via the current program's relocation API, then refresh the overlay from the resolved bytes on each game tick. No direct writes to settings or changes to native input are made. Log `Native+ Controls state:` when the addresses, cursor or values change; the original fixed-address bytes are included for comparison. Regression tests simulate independent, unaligned relocation of each byte and changes while the menu stays open. This is a candidate fix; actual relocation and toggle display still require in-game confirmation.

## dev.29 — Controls live state correction

Controls uses the two_toggle_b object (GUI + 0x3CDB0, cursor + 0x2A8), not two_toggle_a. Read vibration at 0x001A7BB2 and Quick Select Pause at 0x001A7BB3 (resolved independently). Keep native actions untouched. Regression test holds the old two-toggle object and flags static while changing the actual ones. In-game verification pending.

## dev.30 — experimental Video adapter and companion host bridge

**Stock OpenRAC 1.42 does not expose the Video menu's live cursor or rows to mods.**
The Windows mod probes the exact optional `openrac_rac2_video_snapshot_v1` export.
If it is absent, the original Video menu stays visible and all dev.29 features work as before.
No executable offsets, INI polling, guessed cursor state or host-memory writes are used.

For an experimental local OpenRAC source build, apply
`host-patch/video-snapshot-sdk-1.42.0.patch` to the OpenRAC `sdk-v1.42.0` source
and rebuild the executable (not the SDK or just the mod DLL). The patch provides
an additive, read-only Windows export; the mod still builds against SDK 1.42.
From the OpenRAC checkout root:

```
git apply --check path/to/video-snapshot-sdk-1.42.0.patch
git apply path/to/video-snapshot-sdk-1.42.0.patch
```

Use a test executable, not your only installed copy. The patch does not change
native settings logic. The overlay fetches the host's actual labels, values,
and cursor every game tick and scrolls seven rows at a time. It suppresses only
the validated Video clone's widget, restoring it on any invalid sample or exit.
Native navigation, settings application and persistence remain in the host.
Mouse support is not added to this page yet. The companion patch is a prototype,
not an accepted upstream SDK change; a future public SDK API would be preferable.
Non-Windows builds retain the native Video page.

## dev.31 — remaining native toggle pages and submenu input

- Retain the optional dev.30 Video bridge; no patched host is required for the rest of this release.
- HelpDesk/Subtitles adapters require the live Options parent, actual child descriptor, exact native update/draw callback pair and native localized ASCII row labels. Unknown layouts remain native and are surveyed. The two-toggle and single-toggle objects/flags are distinct.
- Mouse hover, click-to-toggle and wheel row navigation for validated Camera, Sound, Controls and new toggle subpages. Sound volume rows are selected by mouse and adjusted by the native left/right input; click toggles playback mode only. No setting bytes are written by the mod.
- Extended diagnostic row table and Save/Load/HelpDesk/Subtitles/keyboard submenu survey. Equipment, save/load and unknown pages remain native.
- In-game verification required, especially callback identity and mouse handling on other levels.

## dev.32 — HelpDesk/Subtitles widget identity fix

Dev.31's executable callback comparison rejected both level-19 pages. Match the exact child row ID, verified parent and the observed level widget callback spacing relative to Camera (HelpDesk +0x170, Subtitles +0x228; both draw callbacks +0x88). This supports the same layout when relocated; unfamiliar callback layouts still fall back. HelpDesk shows Text and Voice, Subtitles shows one toggle; use English labels as the other native adapters do. Native actions remain untouched. No host patch required. Test actual in-game values and other planets.

## dev.33 — experimental main pause menu

Enable **Enhanced main pause menu (experimental)** (default on), together with the existing enhanced Options, custom renderer and native panel suppression settings. Use Overlay font mode. The full seven-row main pause menu gets a central PAUSED heading, translucent rows, selected/disabled styling and adaptive footer prompts. The game continues to own all navigation and actions: no cursor or setting writes are made by this adapter. Root-specific mouse hit-testing is not implemented yet; existing mouse support in other screens is unchanged.

Root detection uses the recorded level-1 and level-19 page/widget callback signatures or a verified Options-to-root parent link plus the observed relative Camera callback layout. It validates the resident choice list at GUI+0x39140, selected index (+0x43C), enable word (+0x440), row count (+0x444), Special flag (+0x448), presentation mode (+0x44C) and enabled rows (+0x418). Restricted 2/3/5-entry contexts and unrecognized layouts remain native. Only the original root widget's hidden bit is changed; the previous state is restored on exit/transition. Diagnostic lines begin `Native+ root state:` and `Native+ root overlay active`; normal restoration is logged as `Native+ options probe: restored`. On unrecognized planets, the existing `Native+ menu survey:` may identify the page even if the new root probe cannot identify it.

Tests: replayed both recorded root callback pairs, native pad passthrough, live cursor/disabled flags, invalid counts/cursors/callbacks, exit restoration, returning to enhanced Options, setting disable, and a simulated linked relocated layout in the mock integration suite under UBSan. Actual in-game behavior, Windows build, and all-planet coverage require verification. Video continues to use its original menu on an unmodified host.

## dev.34 — root relocation and mouse input

The dev.33 runtime log confirmed identical seven-entry object layouts and callback spacing (+0x138) on levels 1, 18, 19 and 20. Add the two new observed signatures and allow the relocated root page identity to validate a single slot-zero widget with the expected callback spacing and the full resident list, without first entering Options. The original linked-parent path remains available. Unknown or restricted layouts still fall back to native rendering; actual coverage beyond the four observed levels is not yet verified.

Root pointer hit-testing now shares the same coordinates as the renderer. Hover selects an enabled row, left click writes the validated native cursor and forwards the native confirm input, and wheel moves between enabled rows. Clicks in gaps or on disabled entries cannot activate a different row. Native D-pad, analogue and keyboard navigation remain unchanged. No game settings or save data are written. The title screen is not changed.

Tests: both mock integration variants (pixel fallback and generated atlas) under UBSan, including the two additional recorded level signatures, a simulated relocated page without an initialized Options table, invalid callback and page layouts, root mouse hover/click/gap/wheel/disabled handling, and prior restoration tests. Real Windows SDK build and in-game verification remain necessary.

## dev.35 — Weapons hybrid experiment

- Keeps the original 4×6 weapon grid, icons, upgrade bars, selection art, preview artwork, native Exit prompt, and native keyboard/controller input. No weapon assets are embedded or copied.
- Reads the actual `UpdateItemGridMenu` name and ammo buffers (`GUI+0x39590`, offsets `0x4A0`, `0x4B8`) and replaces the three text labels using the existing overlay fonts. The text widget's pointer at `+0x40` is zeroed only after validating the English title and both buffer pointers; native text drawing explicitly checks this field. Restore pointers on exit, same-load object identity permitting. Unrecognised layouts retain the native page. Other languages remain native in this initial build.
- Experimental mouse hover/click selects cells, never equips or changes ammo or ownership. Hitboxes and overlay label positions are calibrated against the supplied 16:9 screenshot; verify in-game, especially other aspect ratios and HUD scaling.
- Validates the root-to-Weapons relationship (observed page delta `0xA18`, grid callback delta `0x168`), two distinct widgets in slots 2/10, callback spacings `0x170`/`0x680`, cursor bounds and native text pointers. This is a hypothesis for cross-planet detection, not a claim of full compatibility.
- `Native+ Weapons state`, `Native+ Weapons hybrid active`, `Native+ Weapons fallback` and `Native+ Weapons: restored native labels` diagnostics. If the native text remains or positioning is off, capture the log and screenshots.
- Sources: RAC2 decomp `src/game/00346710-rc2.c`, `00345358-shop-g8.c`, `003478F0-grid-g8.c`, `00336A78.c`, and the dev.34 level 16 menu survey. No custom host executable required.

## dev.36 — Gadgets native-art hybrid

- Weapons: increase title, ammo and item name font from 16 to 20 overlay units, with vertical centring adjusted. Preserve the original Exit prompt: the game's Weapons footer draws the icon and text as a single localized string (002CD3C0.c), so this build does not replace that call.
- Gadgets: preserve every native panel, preview, icon, equipped indicator and prompt. Replace only the title and the three category headings (English NTSC). The live selected item label remains native because DrawItemGrid sets and draws it in the same render call (00337210.c); clearing its pointer during the frame update would not suppress it reliably.
- Gadget screen identity: linked root at page minus 0x820, slots 3/4, root-to-grid callback delta 0x3F8, grid update/draw delta 0x140, preview delta 0x680. Observed level 16 and 19 signatures share these properties. Validate resident object +0x39A98, enabled flag +0x488, mode/column/row bounds and original title/category label pointers before writing. Unknown layouts or localization stay native. Restore owned label pointers when leaving the page, disabling the feature or unloading.
- Mouse uses screenshot-calibrated hitboxes for five hand items (mode 0), two backpacks (mode 3), and three foot items (mode 1); clicking routes a normal Cross press into the native update handler. The mod never writes equipment ownership or equipped IDs. Empty grid cell and out-of-panel clicks do not confirm.
- Diagnostics: `Native+ Gadgets state`, `Native+ Gadgets hybrid active`, `Native+ Gadgets fallback`, `Native+ Gadgets: restored native headings`. Verify all category labels, hover and equip, controller navigation and planet transitions in game; test a save with missing gadgets too. Current validation uses mock integration tests, not actual Windows or native game execution.

## dev.37 — Gadgets single-owner mouse confirmation

Retains direct validated hover/click cursor placement. Does not inject Cross: OpenRAC keyboard/mouse can confirm on release after its grid seek, causing a second toggle if Native+ also confirms on press. Native pad reports (including controller, keyboard, prompt clicks and delayed mouse confirms) pass through unchanged on Gadgets. Requires the built-in mouse menu confirmation to be enabled for click-to-equip. No other menu changes.

## dev.38 — equipment text completion (experimental)

- Weapons: intercept the SDK 1.42 `Text_ById` hook for localized Exit ID `0x2D4F` only while the validated Weapons page is active; chain the previous lookup and substitute a persistent SDK guest whitespace string only after verifying the original English prompt. No shared string data is modified. Draw the SDK device-aware button glyph and the selected overlay typeface label in the original footer area.
- Gadgets: validate the two native prompt labels at object +0x2E0 (Exit) and +0x298 (Equip); suppress their text pointers individually and retain native visibility gates, button input, equipment actions and art. Unrecognized prompts stay native. Restore original pointers on leaving the page.
- Dynamic gadget name: read the selected item (+0x494), the game's item-to-record table (0x00139568), and the localized name ID in the record (0x00239BA0, stride 0xE0, name ID +8). Chain the native lookup, capture the actual localized name and substitute SDK whitespace only for the selected record while the validated Gadgets page is active. The item 7/49 alternate is covered; unrecognized special localized labels (e.g. incomplete Hypnomatic) remain native. Draw the captured name only when the original shared label (+0x250) actually received the replacement. Restore the original pointer when leaving the page, disabling or unloading, with the existing same-load identity guard.
- Uses the existing button glyph API, so the selected controller or keyboard scheme remains dynamic. No changes to the dev.37 mouse confirmation or cursor handling. No host patch required.
- Diagnostic lines: `Native+ equipment text hook`, `Native+ Weapons: Exit text hook active`, `Native+ Gadgets name hook`, and `Native+ Gadgets state` (validated prompts). If either prompt stays native, collect a screenshot and log.
- Verified against the SDK 1.42.0 header's Text_ById signature and guest_text declaration, and RAC2 decomp `00337210.c`, `00336A78.c`, `00345358-init.c`, `002CD3C0.c`. Mock tests exercise hook chaining, page scoping, prompt visibility, live names, restoration and dev.37 input regressions. Native Windows SDK build and in-game rendering are not yet verified.

## dev.39 — consistent equipment footer typography and fitting

- Resolve the current Exit/Equip binding through `button_label` before measuring or drawing it. Render keyboard bindings and Xbox-style letters with the same selected overlay typeface as the action label, rather than rendering the binding using the SDK's pixel font. Preserve the SDK's PlayStation symbol rendering. Standard `BACK SPACE`/`BACKSPACE` and `ENTER` labels become `[Bksp]` and `[Enter]` on every page; custom bindings remain live.
- Fit the entire prompt to a conservative width inside each native footer, with a margin for glyph bearings. Centre vertically as the line shrinks and move the Weapons prompt slightly up. No changes to localization hook, gadget names, native visibility checks, equipment selection or dev.37 input behavior.
- Mock regression tests check emitted text/glyph bounds on both equipment pages for three aspect ratios, both atlas choices and pixel fallback, keyboard, lettered and PlayStation schemes, and short/long remapped bindings. Both suites passed with UBSan (generated local test atlas fixture, not a real in-game rendering). Real Windows SDK build and actual game rendering remain to be checked.

## dev.40 — vertical alignment of Weapons and Gadgets text

- Centre visible atlas glyph extents around the native frame midpoint, rather than centring the nominal font line box. Applies to both equipment page titles, all three gadget group headings, live weapon/gadget names, ammo and Exit/Equip prompts. Controller symbols are centred separately at the same midpoint. Pixel fallback uses its line height.
- Native panel centres were estimated from the supplied 1649×928 screenshots. Existing horizontal anchors, prompt width fitting, input and native artwork are unchanged; actual in-game alignment and other native HUD layouts still need verification.
- Mock integration suites passed under UBSan with pixel fallback and generated local test atlas fixtures. Added tests measure emitted vertical bounds for titles, names, ammo and prompts, including different bindings, aspect ratios and both atlas selections. No real Windows build or game rendering tested here.

## dev.41 — stable equipment title and name baselines

- In dev.40 screenshots, the full text bounds were already centred; the perceived shift was caused by descenders moving the main letter body upwards. Titles and selected weapon/gadget names now share a stable cap-height reference for the chosen atlas, with a small allowance for descenders (0.7 overlay units at height 20). Changing names no longer changes the cap baseline.
- Keep the measured category heading, ammo and footer positions, font sizing, device labels, native visibility, input and artwork unchanged. Pixel fallback retains its existing line-box centring.
- Mock tests check that adding descenders does not move the first capital glyph at three aspect ratios and both atlas selections, and preserve previous footer bounds and restoration tests. In-game validation remains required.

## dev.42 — opt-in custom Weapons shell (first layout probe)

- Original: Enhanced Weapons off. Enhanced (dev.41): Enhanced Weapons on, Weapons: experimental custom layout off (default). Custom test: both on. Keep the existing Custom pause UI and Enhanced Options / native panel suppression settings on, and reload the game after changing mod settings.
- Native+ replaces the four static item-grid shell sprites at object offsets `0`, `0x4C`, `0x130`, `0x17C`. The native sprite renderer checks its resource pointer at `+0x40` before drawing; only these four fields are suppressed, all-or-nothing after page identity, pointer and finite-coordinate validation. Original resource pointers are restored on leaving the page, disabling the test or unloading when the same object is still valid. A changed resource from another owner aborts the custom shell. Unknown layouts fall back to dev.41 typography.
- A deliberately distinct teal rectangular shell draws title, grid and preview frames, ammo and name/Exit panels. Grid and preview centres remain clear: the overlay does not obscure the game's native icon or model rendering. Coordinates are calibrated to the dev.41 screenshot; native grid, cell frames, cursor, XP bars, preview widget, selection and input remain unchanged. This is the first stage of layout ownership, not yet a full recreation or a movable weapon grid. Native cell art and any preview-owned frame may still be visible. No assets copied and no host changes required.
- Look for `Native+ Weapons shell: active: four static sprites replaced; native grid, cursor and preview retained` or `Native+ Weapons shell: fallback:` in the game log. Check whether old shell art survives, whether preview and bars remain, and whether moving the cursor, exiting and reopening restore correctly. Compare the same page with the setting off. No changes to Gadgets or Quick Select.
- Verified decomp paths: `src/game/00346710-rc2.c`, `00345358-shop-g8.c`, `003478F0-grid-g8.c`, `0032EB28-g8.c`. Linux mock integration tests with UBSan pass for pixel fallback and locally generated test-font atlas, including disabled mode, suppression, restoration, incomplete layout, external resource changes, and draw bounds at three aspect ratios. Actual game rendering and Windows SDK build are not verified.

## dev.43 — custom cell frames, themes and grid movement probe

- Keep Enhanced Weapons and Weapons: experimental custom layout enabled. Custom slot frames are on by default within that opt-in layout. They suppress only the two native cell-frame/backdrop resource pointers (`0x98`, `0x3b4` + `0x40`) after validating them. Native icons, cursor and per-slot XP widgets remain in place. Native per-cell equipped/out-of-ammo background tints are not reproduced in this experiment; disable custom slot frames to retain them. Slot interiors are deliberately clear, so the top overlay cannot obscure native icons.
- Five selectable palettes (0 Teal, 1 Blue, 2 Violet, 3 Amber, 4 Grey) and panel opacity (0–100%) apply to the custom shell. The theme and opacity are sampled while the page is active. Grid/preview interiors remain transparent; opacity applies to the title, ammo, footer and decorative trough. Settings are in the OpenRAC mod configuration; reload after changing layout switches.
- Restores a custom decorative trough below the native preview. This is only the frame/empty track; no new XP value is generated. The native per-weapon XP meters are untouched.
- Optional Weapons: test grid shift (default off) requires both custom layout and slot frames. On the validated native origin `(250,207)`, shifts X by -12 game units. The matching overlay slot grid/title and Native+ mouse hitboxes shift by the equivalent amount. Preview and footer remain at the original positions. The original origin is restored on disable/page exit when the same pointer/value remains valid. Unknown/changed origins fall back; if native keyboard/mouse code uses unshifted geometry, disable this probe. No claim of in-game alignment yet.
- Mock integration tests (pixel fallback and local fixture atlas, UBSan) cover both slot resources, incomplete layouts, external resource replacement, preservation of cursor/preview, origin restoration, shifted hit testing, theme/opacity, aspect ratios and earlier regressions. Real Windows SDK build and in-game tests are still required.

## dev.44 — Weapons analogue navigation probe

- On the validated Enhanced Weapons page only, translate the left stick's X/Y axes to native D-pad pulses. Both axes are neutralized in that report so the game's independent analogue path cannot also move the cursor. A dominant-axis choice, deadzone with hysteresis, 20-tick initial repeat and 7-tick subsequent repeat reduce diagonal chatter and skipped cells. Native D-pad input and actual mouse hits take priority; confirm/exit and right stick remain unchanged. Repeat state is cleared when leaving the page or losing valid input.
- The translator works with original enhanced artwork, custom shell, or shifted custom grid. No changes to layout, slot rendering, Gadgets or other menus. The native cause of the analogue problem is not yet verified; this is a targeted workaround using the known working D-pad route.
- Mock tests cover both axes, repeats, same-tick polling, D-pad priority, unrelated buttons, deadzone, mouse priority, captured input and all three layout configurations. Windows SDK build and real game/controller behavior require verification.

## dev.45 — Classic Weapons recreation

- Enable Enhanced Weapons, experimental custom layout and Classic recreation (new, on by default within the opt-in custom layout). Set theme 0 and panel opacity 91 for the initial original-style blue comparison. Custom slot frames on uses reconstructed octagonal rings with native backdrops and animated cursor; off keeps the original slot sprites. Classic fixes the grid at its reference origin and ignores the test grid shift; turn Classic off to recover the dev.44 rectangle/shift experiment.
- Four native shell resources are suppressed using the existing validated/restore path. The new procedural masks in `src/classic_weapons.h` reconstruct the connected bevelled outer frame, title recess, preview rim, decorative trough and stepped ammo/name plates from the supplied 1649x928 reference. Separate colour masks are tinted by the renderer; no screenshot or original texture is embedded. The grid/preview have transparent content cut-outs because this is a top-layer overlay, not a native render hook. The optional custom slot rings replace only the native border resource in Classic; the original cell backdrop, XP meters, preview, and cursor remain native. The equipped tint of the replaced border is not reproduced. The preview trough remains decorative.
- If Classic texture creation fails, use native shell rather than suppressing it. Leaving the page and switching modes restore owned pointers and any previous rectangle shift. No change to the tested dev.44 analogue translation, D-pad, mouse, gadget or equipment logic. The native preview frame/art and selection animation are not independently replaced here.
- Pixel and local substitute-font mock suites with UBSan cover masks, transparent content areas, mode transitions, pointer restoration, simulated failed texture creation, controller navigation and 4:3/16:9/21:9 bounds. Real Windows SDK compilation and in-game visual matching are not verified. Geometry and colours are traced approximations, not pixel-exact native assets; inspect seams around the content cut-outs, slot borders and cursor first.

## dev.46 — Classic background and preview refinement

- New Classic native underlay test (on by default): for theme 0 only, keep the original underlying fill sprite at offset 0 while suppressing the other three shell sprites. The overlay skips its grid panel fill to avoid double tinting. This is a hybrid reference experiment, not a fully independent background; turn the switch off to test the fully custom shell. The native underlay opacity is fixed.
- Refined preview lip and trough, bottom seam, octagonal bevels and smaller cut-outs. Render masks at full reference resolution. Native icons, XP, previews, cursor and input remain unchanged.
- Test with custom layout, Classic, native underlay and custom slot frames on, theme 0, grid shift off. Compare with underlay off and optionally native slot frames to isolate the remaining visual differences. Actual game appearance and Windows build not verified.

## dev.47 — Classic slot and footer masks

Refines the fully custom Classic shell from the dev.46 underlay-off screenshot. The slot outline now extends to the original XP-tab depth and clears the native meter area independently of the icon aperture; shell openings follow the slot silhouettes more closely. The preview aperture has chamfered right corners, the ammo/footer plates are separated, and the all-custom panel fill is slightly stronger. Native cell backdrops, icons, selection, XP meters and all input handling are unchanged. This is still a top-layer overlay: native selection edges may be partly covered and cell-interior transparency depends on the retained native backdrop. The preview trough is decorative. Test with native underlay OFF, Classic and custom slots ON, grid shift OFF, theme 0. In-game visuals need verification.


## dev.49 — Classic top-layer refinement

Rebased on dev.47 (dev.48 under-HUD experiment removed: real pause screenshots showed it still covering the icons and preview). Refines the Classic preview right bevel, separate footer plates, reference-blue palette and XP-tab mask. The main custom panel now honours its configured opacity directly. A new margin-only mask shades the narrow sides of unselected cells, excluding the icon envelope and XP meter; skips the selected cell to avoid covering the cursor with the new tint. Native slot interiors remain dependent on their native backdrop, so this cannot fully darken behind icons using a top-only pass. No native gameplay/input changes. Test with Classic and custom slots ON, native underlay OFF, grid shift OFF, theme 0, opacity 91%. The preview track is decorative. Windows SDK build and actual in-game rendering are unverified.

## dev.50 — tinted native underlay experiment

Classic keeps the dev.49 top-layer artwork. Enable Classic tinted native underlay to retain only the native fill sprite under the grid and apply a theme and opacity to its validated private colour word. Theme 0 preserves native RGB; opacity maps 0–100 to PS2 alpha 0–128. Other colours are approximate. Off retains dev.49 cut-out rendering. The original colour is restored on page exit or mode change if still owned. The native fill geometry remains native; this is not a fully independent replacement. No input changes.

## dev.51 — preconfigured dev.50 test preset

No rendering or input changes. The custom layout and tinted native underlay default to On, with new persistent setting keys for those two switches so previous saved Off values do not carry over. Other preferences are unchanged; the existing defaults are Classic On, custom slots On, grid shift Off, theme 0 and opacity 91. The launcher may require Reset to defaults if it retains a cached manifest. Settings remain user-editable and are not forced on launch.

## dev.52 — Classic palette and native item colour experiment

- Central palette for Classic shell shadows, trim, fill, underlay and item tint.
- The hardcoded blue shadow now follows the selected theme; Theme 0 preserves dev.51 colours.
- SDK 1.42 `Item_Colors` hook chains to the original, then re-hues blue/cyan icon and XP colours only on the validated custom Weapons page. It changes only distinct, aligned guest-stack output words; other addresses fall back to native. Gold, orange, red and neutral colours and existing alpha are preserved.
- Violet (2) is the test default under a fresh theme setting key; the existing custom layout switches stay enabled by default. Set theme 0 to compare the original palette.
- Native cursor, per-cell backdrop, preview backdrop, and model rendering remain unchanged; they may retain blue. In-game hook availability and actual colour rendering need verification.

## dev.53 — in-game theme selector and live-settings diagnostic

Dev.52 already sampled the theme and opacity on each validated Weapons update, but the launcher did not update the running session in user testing. Add a five-choice Weapons theme row to Native+ hub > Appearance, writing the existing setting through SDK `setting_set_int`. Reopen Weapons without restarting the game to see the new palette. Register `on_settings` to log external changes and refresh the Appearance choices. The actual launcher-to-running-game delivery remains unverified; the callback cannot force a launcher to deliver a change. Keep dev.52 artwork, item colour hook, and navigation intact. No settings key changes; Violet remains the default for fresh installs. Fix stale version text and Windows package filename.

## dev.54 — Classic title seam

Restore the lower title bevel and fill the exposed chamfer at the top-left junction when the tinted native underlay is enabled. Keep the rest of dev.53 unchanged, including saved settings keys, Violet test default, and live theme switching. Native cursor, slot interiors and preview backdrop are not changed in this narrow visual fix.

## dev.55 — HD weapon icons experiment
All 24 supplied 256x256 PNGs are included and embedded as RGBA textures; no new build dependency. On the validated custom Weapons page, match the actual localized item name and current native icon position to the standard grid, then suppress only its native icon alpha through Item_Colors. Draw the supplied cyan artwork above the slot background; XP bars, native selection and preview stay unchanged. Unknown names, unexpected positions or unavailable textures remain native. New HD icons setting defaults on; turn it off for the native artwork. The in-game test must confirm the native alpha suppression and actual positions. No changes to the remaining frame seams or cursor tint in this build.

## dev.56 — all-row HD icon validation and centring
Use exact native grid spacing (53.5 x 47 guest units) and a bounded calibrated origin instead of per-row normalized screen estimates. Keep localized name and texture checks. Log each observed item, name, slot, coordinates and replacement result once per page. Re-centre the 24 icons from original artwork using the alpha>=100 content bounds, fit the main artwork within 224 pixels of a 256px transparent canvas. The faint fringes outside that canvas may be clipped. No other visual/input changes. Full-grid mock validates all 24 replacements including a shifted native origin, and native fallback for wrong position. Live result still needs checking.

## dev.57 — Synthenoid icon name fix
The dev.56 game log showed all 24 textures loaded, with 23 successful replacements and `Synthenoid` (item 31) rejected by the plural-only matcher. Accept singular and plural base and upgraded names (Synthenoid/Synthenoids, Kilonoid/Kilonoids), including existing Mega/Ultra prefixes. The all-slot mock now uses the observed singular name and checks the upgraded name through the item-colour hook. All other rendering and settings are unchanged.

## dev.58 — revised HD icon artwork
Replaces all 24 PNG assets with the user’s revised 256×256 RGBA set, preserving every pixel and the original filenames from the new pack. Regenerates embedded RGBA data in existing weapon grid order. No changes to theme defaults, rendering, input, or dev.57 name matching.


## dev.59 — experimental asset-free weapon icons

The embedded dev.58 weapon art and PNG files have been removed. The existing `weapons_hd_icons` toggle now enables Native+ runtime icons. The first implementation reads the player's extracted RAC2 data through `game_data_dir` and `sectors.tsv` (or a local `disc.iso` if present), locates the level's HUD banks, decodes indexed pixels and the PS2 CLUT, estimates the background, and creates a centered 256×256 straight-alpha silhouette. Native+ applies the native/themed version tint. The game data is read only; no image assets are written or redistributed. Cache invalidates on level/load change; individual lookup or mask failures keep the native icon.

**Test scope:** RAC2 NTSC-U, validated Weapons grid only. The HUD layout and 0xEA60 + item / frame 0 mapping are provisional until tested with real RAC2 data. Missing/malformed assets are rejected; a valid but wrong frame could still render the wrong silhouette, so verify all icons visually. The log records `Native+ Runtime HUD` and `Native+ Runtime icon` with level, item, candidate HUD ID, frame, dimensions and result. If the result is poor, disable `Weapons: runtime icons (test)` to restore native icons. No Promises implementation or game artwork is included. No extra library required.

Format references (not copied implementation): OpenRAC SDK 1.42.0 `extractor/wads.py`, `extractor/formats.py`, `tools/openrac_common/disc_files.py`, and `port/assets/world/hud.h`.

Windows: run `build.cmd` or use ForgeDock with SDK 1.42.0. Replace the existing Native+ package (do not load both). Tests: `g++ -std=c++17 -O2 tests/runtime_icon_test.cpp -o /tmp/runtime_icon_test && /tmp/runtime_icon_test`; `g++ -std=c++17 -O2 -pthread -Itests/mock tests/menu_test.cpp -o /tmp/menu_test && /tmp/menu_test`. These tests use synthetic textures and mocked SDK, not a running copy of RAC2.


## dev.60 — native weapon icon ID fix

The live dev.59 test confirmed HUD extraction but exposed the incorrect guessed ID formula. The weapon grid now reads the current item record's unsigned 16-bit icon ID at +0x3C (as in RAC2 DrawItemGrid, OpenRAC/rac2-decomp `src/game/00337210.c`), and requests animation step 0. The cache includes the actual HUD ID as well as item and level so upgrades cannot retain an obsolete icon. Missing, special and rejected icons remain native. No game artwork or third-party mod implementation is included. Synthetic tests deliberately use HUD IDs unrelated to item IDs, and test cache invalidation after an icon change. Live verification still required.

## dev.61 — faster runtime icon generation

Separable bicubic reconstruction caches the horizontal interpolation across all output rows. Output size, four-sample reconstruction, contrast, padding and tint are unchanged. Flat regions skip unnecessary interpolation. Native fallback and level-scoped cache are unchanged. First menu opening still reads the local HUD banks; this version does not move file I/O onto a background thread.


## dev.62 — preload before Weapons opens

On the first safe gameplay ticks for each level/load, read the 24 known NTSC-U weapon records and prepare up to four changed or missing icon textures per tick. No generation, WAD file reads, or texture uploads inside the Weapons item-colour hook. Replacements are enabled only on entry to a Weapons visit after preload has completed; an early visit remains native. Failed or changed cache entries retain native icons, including unknown modded weapons. The existing name, grid-position, and actual HUD ID validation stays in place. Cache remains memory-only, scoped to level/load; disk persistence is deferred to dev.63. The initial HUD read and first batches are synchronous on the game thread; there may be a short hitch after gaining control. No new background thread or artwork. Live Windows test required.


## dev.63 — outline default and persistent mask cache

Runtime weapon icons now default to a hollow outline, with an eight-pixel inner contour at 256×256. Turn off `Weapons: outline runtime icons` for the previous filled style. Style changes apply on returning to gameplay; normal native fallback remains available. The neutral alpha masks are saved under the mod's writable SDK `data_dir` in `runtime-icons/rac2-ntsc`. Each 64 KiB mask is keyed by generator revision, HUD ID, source dimensions and decoded RGBA fingerprint, output size and style. Cache files are checked for valid length, header and payload checksum; missing or invalid entries are regenerated. Increment the revision if the algorithm or generation parameters change. The current level HUD still needs to be decoded to validate source pixels and GPU textures must be uploaded each launch/level load; reconstruction is skipped on hits. No cache files ship with this ZIP. Logs report `disk saved`, `disk hit uploaded`, `disk miss generated`, or errors. No disk reads or generation in the menu hook.

The dev.62 preload and validated menu transition guards are retained; the remaining first-frame native-to-overlay transition has not yet been changed. Live Windows gameplay and rendering are not tested here.


## dev.63.2 — GPL-3.0-only licence transition

Changes project-authored source and build scripts, manifest and distribution notices to GPL-3.0-only. Retains dev.63 functionality and cache format. xBRZ is not included in this revision; its upstream GPLv3 terms must be respected separately if integrated. The version increment distinguishes this licence-only archive from the previous development build.


## dev.64 — xBRZ comparison build

The generator now supports three selectable methods under **Weapons: upscaler (0 Bicubic, 1 xBRZ, 2 Hybrid)**. Default is 1. The existing outline toggle still defaults to On. Return to gameplay after changing either setting, then reopen Weapons; the preload rebuilds the chosen style before the page opens. 0 is the dev.63 bicubic algorithm, 1 uses upstream xBRZ alpha-aware 6x scaling followed by linear resampling, and 2 adds a gentle binomial contour smoothing pass and bicubic reconstruction. All methods produce the same 256x256 neutral straight-alpha image format, with dynamic native upgrade/theme tinting and optional outline generated last. For unusually large source images the xBRZ factor is bounded to keep intermediate dimensions at most 1024. Unsupported images remain native. Disk cache filenames now separate methods; old untagged dev.63 masks are ignored. Existing cache integrity and source-pixel checks remain. The native-to-overlay first-frame swap is unchanged.

The first build requires network access to fetch the pinned xBRZ 1.8 source revision `a2d8dce723e8fab548bf8460b46eeebfc64abca6` from https://github.com/atheros/xbrzscale. For offline building, extract that archive and set the environment variable `NATIVEPLUS_XBRZ_SOURCE_DIR` to the folder containing the `xbrz` subfolder before running build.cmd (or pass the same CMake cache variable). The scaler is statically compiled into the mod; no extra runtime dependency or game art. GPL-3.0-only; see NOTICE.md. The Windows script runs the actual linked scaler smoke test via CTest before packaging. If distributing a binary, supply complete corresponding source including the pinned upstream source files, not just the binary.

Local development environment has no direct upstream download access. Classic generator and mock menu regression tests can be run without xBRZ using `c++ -std=c++17 -O2 tests/runtime_icon_test.cpp -o icon_test && ./icon_test` and `c++ -std=c++17 -O2 -Itests/mock tests/menu_test.cpp -o menu_test && ./menu_test`. The actual xBRZ path must be compiled and tested by the normal network-enabled build; it is not replaced with a simulated algorithm in the released mod. Live Windows rendering remains unverified.

## dev.65 — Glawks Adaptive v2 (experimental)
Defaults for new installs: upscaler 3 (Glawks Adaptive), filled icons. Existing installations may retain previous settings: set Weapons: upscaler to 3 and turn outline off, return to gameplay, then open Weapons. Values 0/1/2 retain bicubic/xBRZ/Hybrid; 4/5/6/7 force Standard/Detail/Thin/Precision respectively.

The 24 stock weapons use the Icon Lab 0.12 mapping (8 Standard, 8 Detail, 8 Precision). The generation pipeline is xBRZ at Icon Lab input settings (256px, 10% padding, neutral contrast), native pre-filtering (Gaussian, grayscale closing, contrast, unsharp mask, stroke), thresholding, statically linked Potrace 1.16 and CPU supersampled contour rasterization. There are no external runtime tools, AI models, or bundled game artwork. The Gaussian and raster stages are native implementations, not bit-for-bit Pillow/Potrace CLI reproductions; compare actual game visuals before release. Existing 24-slot native menu limitations and first-frame native/overlay transition remain unchanged; custom weapon slots are not added in this build. Unknown item profiles select Standard if passed to the generator.

Cache filenames include generator and profile tags (`g1_standard`, `g1_detail`, `g1_precision`, etc.) and source fingerprint. Failed traces fall back to plain xBRZ without storing a fallback under a Glawks cache key; native fallback remains available. Preloading remains on the game thread in four-icon batches and may cause a short cold-start hitch. No generation is done in the menu hook.

CMake fetches pinned xBRZ and Potrace at build time. Offline Potrace source override: `NATIVEPLUS_POTRACE_SOURCE_DIR` must point to extracted 1.16 source root. Build without tracing using `-DNATIVEPLUS_WITH_POTRACE=OFF` (Glawks falls back to xBRZ). The Windows build runs the icon tests before packaging. Cross-platform builds, actual xBRZ + Potrace combination, and live Windows visuals require verification.

## dev.65.1 — Windows build fix

Enable Potrace's `HAVE_INTTYPES_H` configuration macro in the direct CMake build, compile xBRZ itself as C++20, and use the modern FetchContent extraction timestamp policy where supported. Glawks profiles, generation and cache formats are unchanged.


## dev.66 — Glawks Adaptive individual overrides

Four xBRZ/Potrace profiles tuned in Icon Lab at 256x256; apply only in Adaptive (upscaler 3). Other 20 weapons and manually selected presets retain their dev.65.1 settings and cache names. The four overrides use `g2_clank_zapper`, `g2_miniturret_glove`, `g2_hoverbomb_gun`, `g2_zodiac` respectively. Old cache entries remain on disk but are not used for these overrides. No manual cache deletion is necessary.

| Weapon | Blur | Closing | Contrast | Sharpen % | Threshold | Stroke | Alphamax | Tolerance |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Clank Zapper | 0.60 | 1.0 | 3.00 | 200 | 198 | -1 | 1.34 | 1.00 |
| Miniturret Glove | 1.05 | 1.5 | 1.15 | 200 | 182 | -1 | 1.34 | 1.00 |
| Hoverbomb Gun | 1.10 | 0.0 | 2.65 | 150 | 254 | 0 | 0.05 | 0.03 |
| Zodiac | 0.40 | 0.0 | 1.95 | 0 | 230 | +1 | 0.79 | 0.62 |

All four use turdsize 0 and curve optimisation enabled. Native Gaussian and sharpening implementations remain unchanged; exact visual parity with Icon Lab is not guaranteed, especially at threshold 254. Empty/rejected traces retain the existing xBRZ/native fallback.
