# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-11 — 0.1.0-dev.100 Help Log and Moves themed

- Help Log (simple page frame gui+0x3C440 + help text loader 002D8338) and Moves (popup box 002D4E48, label 002D4FF0, help video) now use traced Native+ windows (src/help_shell.h) on coloured Default, identified by level address from glawks's dev.98 survey. Title and Exit: Help Log through the frame's prompt bar labels (+0x1A0, +0x1E8); Moves blanks its immediate texts 0x2D62/0x2D4F in the text hook. The help text is the page label (now also with +0x30 flag 0x1000), drawn like the Items description; the video stays native through an opening.
- The text list (002D5EC0/002D89D8) keeps drawing, so selection, scroll and input stay native; its row texts are blanked and Native+ draws them at the game's positions (first row y + h/(rows+1) - 7, 22 HUD units apart, minus scroll +0x44), selected row in the theme's light colour. All or nothing: unexpected list flags, labels or texts keep the whole page native (`Native+ Help page: native: ...`).
- Tested: UBSan mock (both pages, blanking only while current, scroll follows the game, restore byte for byte, check-box lists and Classic stay native), real-SDK clang check. glawks to check: rows line up with the native selection while scrolling (`Native+ Help list:` line says `native` or `traced` geometry), help text, Exit, video opening.

## 2026-12-11 — 0.1.0-dev.99 Upscaled icons on Weapons Help and Gadgets Help

- glawks's dev.98 test: both pages work but kept the game's icons. The icon column is the item menu's list (+0x298, menu_list_draw_entries): each visible entry's record icon (+0x3C, frame 0) at position + rowHeight*i + scroll, iconSize 32, cut to g_menu_clip_rect rows 63..340. Native+ now zeroes iconSize (the selection box does not use it; restored on leaving) and draws the upscaled icons in the list's own colour, cropped at the clip rows while scrolling. If any visible icon is not ready the game's icons stay (`icons=native(missing ...)` on the `Native+ editor text: Help` line).
- Preload now also collects the owned entries of both help lists (g_menu_item_table_first/second, 00259F58/00259CE0). dev.98 log also surveyed Moves (popup 002D4E48, label 002D4FF0, text list 002D89D8, video): still native.
- Tested: UBSan mock (icons replaced only when all ready, crop at the clip, iconSize restored, page fields byte for byte), real-SDK clang check. glawks to check: icons on both pages, scrolling through a long Weapons list, the selection box, first visit after loading (icons may need one return to gameplay to generate).
