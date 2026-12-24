# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-24 — 0.1.0-dev.130 Save slot text in the Native+ font

- glawks asked for the text inside the save slots in the Native+ font, with the icons kept. Time, count, bolts, date and "EMPTY" on Save, Load and the overwrite question are now Native+'s, at the game's own places (layout words from 001ABBF0, rows from 00139410).
- The game still draws its slots, so its icons stay. Its texts are blanked through their five sprintf formats (001ABC28, 001ABAF0, 001ABB20, 001ABC38, 001ABC48) and the text id 0x2F14, and put back on leaving. If a format or value cannot be read, all four slots stay the game's ("slot texts kept" in the log).
- The "MODS" label is OpenRAC's own drawing and stays as it is.
- Tested: UBSan mock (each number range, empty slots, loading, restore, an unknown format), real-SDK clang check, rendered beside glawks's capture. glawks to check in game: the values match the game's, their place beside the icons, and Save and Load after leaving and coming back.

## 2026-12-24 — 0.1.0-dev.129 Yes and No on the overwrite question, clean slot corners

- glawks's dev.128 captures: the overwrite question had no buttons, and each save slot's frame stuck out at its top right corner. The rest of the page looked right.
- The game keeps the answers in a widget of their own (menu_draw_item_side_icons, 002C9B88: texts 4412 and 4408), not in the question's text as dev.128 assumed, so its fill covered them. Native+ now reads them there. If one cannot be read, the whole question stays the game's.
- The slot frame's picture ran on a few pixels under the line above the first slot, and is drawn four times. It now ends at the frame. Closed windows are painted under the rims, which removes a thin blue line at their left edge.
- Tested: UBSan mock (answers from the widget, an unreadable answer), real-SDK clang check, Default and Beta rendered. glawks to check in game: Yes and No with keyboard and controller, and the slots' corners on Save and Load.

## 2026-12-24 — 0.1.0-dev.128 The last blue parts of Save, Load and Specials

- glawks's dev.127 captures (Custom orange): the pages take the theme now, but the overwrite question was still wholly the game's, "Saving/Loading Data" and the list scroll boxes were blue, and Save's windows showed two shades. The overwrite question's slot list has no update function, so shell_page() did not know it; it now goes by the question box (002DBB78/002DBC10).
- Windows in a fixed native colour are closed by an opaque fill over the opening (Snapshot::fills), and Native+ draws what was in them: the question with its Yes/No buttons, the message, the place name, the scroll arrows. A Save window whose text cannot be read stays open. The memory card is cropped to its outline, without its blue square.
- An empty picture window (locked short cut or movie, skill point not earned) gets the theme's fill; a picture is never covered. The rule under the Specials title no longer pokes through the frame's corner.
- Tested: UBSan mock (question, message, names, unreadable texts, picture on and off), real-SDK clang check, Default and Beta rendered over the captures. glawks to check in game: overwrite (Yes and No), save and load messages, place names per slot, Skill Points and Short Cuts while scrolling. The slots' own text and the "MODS" label stay in the game's font.

## 2026-12-24 — 0.1.0-dev.127 Skill Points, Cheats, Save and Load get the theme

- glawks's dev.126 log and captures (Default, Custom colour): these four pages opened in the game's own frame. The log also shows Keyboard and mouse and Video refused for the same reason as Save and Load.
- Save, Load, Keyboard and mouse, Video: two hint switches of the game's prompt bar (+0x298, +0x29C) are never set and hold 0xCDCDCDCD. The game reads that as on; Native+ took it for a broken bar. It now reads them as the game does.
- Skill Points and Cheats: the shared text "Skill Points" (0x2E10) could not be read as plain ASCII, and one unreadable text refused the whole page. page_text() now skips such bytes, falls back to the English words, and logs the bytes once ("Native+ page text"). The exact bytes are not known yet.
- Tested: UBSan mock (unset switches, odd and unreadable texts, a skill point not earned), real-SDK clang check. glawks to check in game: all six pages take the theme and leave cleanly, the slot highlight on Save and Load, the preview and help text on Skill Points, and the "page text" and "menu window" log lines.

## 2026-12-24 — 0.1.0-dev.126 Works with Custom Weapon Framework's pages

- glawks: Native+ draws weapon icons over the framework's page 2 and its frame covers the page label. Native+ now reads the framework's service (copy of its header in src/openrac-weapons/service.h). On a custom page, page 1's icons are dropped and the framework's own show. Older frameworks are recognised by their borrowed item 33.
- With framework 0.63.0 or later, Native+ claims the page label and draws it in the title bar ("1/2 > RT", "LT < 2/2") on Weapons and Quick Select, in every pause theme. When Native+ does not draw that title, the framework keeps its label. The framework itself now puts the level in weapon names ("Blaster V3").
- Tested: UBSan mock (page 2, claim and release, native title), real-SDK clang check, both pages rendered. glawks to check with both new builds: paging back and forth on Weapons and Quick Select, icons on each page, the label in Default and Beta, and Native+ without the framework.
