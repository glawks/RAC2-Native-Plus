# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-11 — 0.1.0-dev.107 Monsterpedia themed

- Monsterpedia (menu_handle_item_list_input 002CDB30 / DrawItemStatsMenu 002CDD88 + help text label 002CC490 + picture) now uses a traced Native+ window (help_shell::help_monsterpedia) on coloured Default. The picture, the four stat bars and the prev/next arrows stay the game's, through openings; the light rim sprites 0xB0/0xB1 are hidden by scale as on Ship Help.
- DrawItemStatsMenu prints its texts itself: Native+ blanks their ids (title, stat names, prev/next/exit, the monster's name/size/planet from g_item_menu_table 00264630 at g_item_list_cursor 001AB9B0) and draws them at the game's places (x 64+.75x, centre y*448/416+8.5). Size, planet and "N enemies killed" go through sprintf formats (001AB9C0/C8/D8), so their first byte is zeroed while Native+ draws the page and put back on leaving. Name, values and kill count only when the monster has been met, as the game does.
- Tested: UBSan mock (page found, texts, unmet monster, last entry without next, formats and rims restored, unknown format stays native), real-SDK clang check. glawks to check: texts line up, bars and arrows visible and not tinted, picture rim, prev/next, no leftover native text (log `Native+ Help page:` says why if it stays native).

## 2026-12-11 — 0.1.0-dev.106 Controller and Ship Help edge fixes

- glawks's dev.104 screenshots: both pages right, with small leftovers. Controller: the game's light-blue backdrop showed beside the title plate tab and between the picture and the Exit box. The title tab is now a full rectangle down to the picture rim, and a trim connector joins the picture rim to the Exit box.
- Ship Help: a line of the game's frame showed above the window's top-right edge; the outer trim and panel there now start 6 units higher (y 40/46).
- Tested: UBSan mock, real-SDK clang check, masks previewed over glawks's dev.104 screenshots. glawks to check: no blue at the Controller title/Exit joins, no line above Ship Help's top-right edge. Monsterpedia is next.

## 2026-12-11 — 0.1.0-dev.105 Left stick moves like the D-pad on Gadgets, Items and Quick Select

- glawks: the controller stick did nothing on Gadgets, Items and Quick Select. These pages now use the Weapons stick translator (weapon_stick_input): the left stick gives discrete D-pad pulses in all four directions with the same deadzone, axis hysteresis and repeat (20 ticks, then every 7), and the raw stick axes are neutralised. A held D-pad or a pointer hit on a cell owns the input that frame.
- Items and Quick Select: the stick now works on the grids and on the Quick Select wheel; the mouse hit test is still grid-only. Previously the whole input branch was skipped unless the pointer was inside the window.
- Tested: UBSan mock (Weapons stick sequence on Gadgets, Items, Quick Select grid and wheel; fails on dev.104), real-SDK clang check. glawks to check: stick moves one cell per push in every direction on all three pages, holding repeats, Quick Select wheel still selects sensibly.

## 2026-12-11 — 0.1.0-dev.104 Game frame rims hidden on Controller and Ship Help

- glawks's dev.103 test: both pages render, but the game's frame showed through the translucent Native+ panels, and a faint "Controller" sat behind the Native+ "Controls" title. That word is part of the streamed controller picture (menu_texture_pair_draw), not a text the hook can blank.
- The rim sprites are now hidden while the page is current by zeroing their record scale (+12) in the resident sprite table (gui+0x8710): Controller 0x8C, Ship Help 0xD2/0xD3; restored on leaving. Dark fills (0x8B, 0xD0, 0xD1) and Controller's picture backdrop 0x8D stay: openings and the picture need them. If a sprite is missing or its scale is implausible, nothing is hidden (`Native+ Help page: game frame kept: ...`).
- Controller: a Native+ rim around the picture in the theme colour, and a solid title plate (shadow ink drawn opaque on this page) over the picture's own title.
- Tested: UBSan mock (only the listed sprites hidden and restored, missing sprite keeps the frame), real-SDK clang check. glawks to check: no old rims on either page, picture rim position, title plate hides "Controller".

## 2026-12-11 — 0.1.0-dev.103 Controller and Ship Help themed

- glawks confirmed Help Log (dev.102) and Moves (dev.101) in game. Controller (popup 002D5048/002D50F0 + picture 002DAD18/002DAE90) and Ship Help (options_menu_draw 002D36A0/002D3FA0 + text label 002CC490/002CC6B0) now use traced Native+ windows on coloured Default (src/help_shell.h). Controller keeps the game's controller picture whole (it carries its own frame and labels); Native+ draws the title plate and Exit box. Ship Help keeps the model, grid, controller icon and the part choice row with its selection box through openings.
- Texts the pages print themselves are blanked in the text hook only while the page is current and drawn by Native+: Controller 0x2D61, Ship Help 0x3213+0x2D55 (title), 0x3212/0x3213 (Rotate Ship), all Exit 0x2D4F. The Ship Help text is the page label like Moves; if its mode is unexpected the page stays native (`Native+ Help page: native: help text native ...`).
- Tested: UBSan mock (both pages, blanking only while current, unknown label mode native), real-SDK clang check. glawks to check: title/Exit positions, openings line up with the model, icon and part row; Ship Help text scrolls. Monsterpedia still native.
