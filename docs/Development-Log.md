# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-11 — 0.1.0-dev.108 Monsterpedia backdrop and text sizes

- glawks's dev.107 screenshot: Monsterpedia works in game (texts, bars, arrows, picture, help text). Left over: a light-blue backdrop around the picture (not one of the page's sprites; it comes with the picture panel) and light bits left of the gap between the stats column and the help text box.
- The Native+ picture block now covers that backdrop (x 434..756, y 22..412, picture opening unchanged) and the help text box starts at x 16; texts are drawn at size 16 (title 20) to sit closer to the game's medium font, and Exit moves in from the box's corner.
- Tested: UBSan mock, real-SDK clang check, mask previewed over the dev.107 screenshot. glawks to check: no light blue left around the picture or on the left, labels clear of the bar tracks.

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
