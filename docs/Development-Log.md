# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-11 — 0.1.0-dev.98 Weapons Help and Gadgets Help themed

- glawks asked for the Help tab's sub-pages next. The dev.95 survey identified them by widget (level 2): Weapons Help and Gadgets Help are one page (update 002D3400, draw item_menu_draw at gui+0x3C108 via L00_0034C8E8, plus the second-text label 002CC6B0 and the help video 002DA9A8). Help Log (menu_draw_frame, 0x3C440), Controller (002D50F0/002DAE90), Ship Help (002D36A0/002D3FA0) and Monsterpedia (DrawItemStatsMenu 002CDD88, resident sprites 0xAE-0xB1) stay native for now; Moves has not been surveyed yet.
- On coloured Default these two pages get a Native+ window (src/help_shell.h, traced from glawks's captures) in the Gadgets style: window sprites recoloured through their colour words, native icon column (icons and selection box) and video in openings, title, Exit and paragraph in the Native+ font (paragraph hidden through its own visibility value, colour codes kept). The second text label uses the Items description path, now matched by level address. All or nothing: any unexpected widget or label keeps the page native (`Native+ Help page:` log line says why).
- Tested: UBSan mock (identity by level address, fields hidden and restored byte for byte, refusal on a wrong Exit label or extra widget, Default+Classic native), real-SDK clang check. glawks to check: both pages with several items, colour words in the paragraph (Thermanator), long paragraphs, the lower panel, video framing, Exit and back.

## 2026-12-11 — 0.1.0-dev.97 Specials icons read as icon ids

- glawks's dev.96 test: Help draws, Specials stayed native with `icons not ready 5/6`. One cause: `tab_menu_draw_icons` treats the records differently per tab. Help/Options records are frames of the tab's icon; Specials records are icon ids drawn at frame 0, and only the value 5 means icon 60062 frame 5. Native+ read every Specials record as a frame, so five keys were invalid: never preloaded, never found (the one ready icon was 60062/5). Preload and the page now read them as ids.
- The later `options probe: fallback: page identity ... linked=0` line is not a second fault: it is the generic line printed for any non-Options page that nothing claimed, after the tab-page refusal. `linked` is the Options table's parent check and is 0 for Help and Specials alike. The `tab page:` line is printed only when its text changes, which is why it did not repeat.
- Tested: UBSan mock (Specials ids preloaded, refused with the old reading, drawn with ids at frame 0), real-SDK clang check. glawks to check: `Native+ Runtime page icon:` lines for the Specials ids during gameplay, then `Native+ tab page: Specials Native+`.
