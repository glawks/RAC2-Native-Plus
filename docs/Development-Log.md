# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-11 — 0.1.0-dev.102 Help Log text follows the selection

- glawks's dev.101 test: Moves works; Help Log's list works but its help text stayed on the entry selected when the page opened. Cause: that label (+0x30 flag 0x1000) gets its text in its own draw (render_configured_text_label: selected row's id looked up in g_text_pair_table 00254EC8, written to +0x34), and the draw never runs while Native+ hides the label. Native+ now does the same lookup each frame and writes +0x34 as the game would.
- Tested: UBSan mock (text changes with the selection, 0xFFFF for a row with no pair), real-SDK clang check. glawks to check: Help Log text changes with every entry.

## 2026-12-11 — 0.1.0-dev.101 Help Log and Moves: small-font lists

- glawks's dev.100 log: both pages were found and their title, Exit and help text taken over, but the list was refused (`list flags=1040`): both lists use the small font with fixed spacing (0x410), not the large font dev.100 assumed. Now any font size is accepted (height 12/14, +2 with 0x40000; rows height + 10 apart; first row y + spacing - height/2).
- The logged rects (Help Log 0,62,276,310; Moves -35,65,270,310) put the rows exactly where glawks's captures show them: across, the game centres rows on w / 2, not x + w / 2. Help Log's help text label uses flag 0x1000 and stays hidden until its text block has loaded.
- Tested: UBSan mock with the logged flags and rects (rows within 2 units of the captures), real-SDK clang check. glawks to check as for dev.100.
