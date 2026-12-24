# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-24 — 0.1.0-dev.127 Skill Points, Cheats, Save and Load get the theme

- glawks's dev.126 log and captures (Default, Custom colour): these four pages opened in the game's own frame. The log also shows Keyboard and mouse and Video refused for the same reason as Save and Load.
- Save, Load, Keyboard and mouse, Video: two hint switches of the game's prompt bar (+0x298, +0x29C) are never set and hold 0xCDCDCDCD. The game reads that as on; Native+ took it for a broken bar. It now reads them as the game does.
- Skill Points and Cheats: the shared text "Skill Points" (0x2E10) could not be read as plain ASCII, and one unreadable text refused the whole page. page_text() now skips such bytes, falls back to the English words, and logs the bytes once ("Native+ page text"). The exact bytes are not known yet.
- Tested: UBSan mock (unset switches, odd and unreadable texts, a skill point not earned), real-SDK clang check. glawks to check in game: all six pages take the theme and leave cleanly, the slot highlight on Save and Load, the preview and help text on Skill Points, and the "page text" and "menu window" log lines.

## 2026-12-24 — 0.1.0-dev.126 Works with Custom Weapon Framework's pages

- glawks: Native+ draws weapon icons over the framework's page 2 and its frame covers the page label. Native+ now reads the framework's service (copy of its header in src/openrac-weapons/service.h). On a custom page, page 1's icons are dropped and the framework's own show. Older frameworks are recognised by their borrowed item 33.
- With framework 0.63.0 or later, Native+ claims the page label and draws it in the title bar ("1/2 > RT", "LT < 2/2") on Weapons and Quick Select, in every pause theme. When Native+ does not draw that title, the framework keeps its label. The framework itself now puts the level in weapon names ("Blaster V3").
- Tested: UBSan mock (page 2, claim and release, native title), real-SDK clang check, both pages rendered. glawks to check with both new builds: paging back and forth on Weapons and Quick Select, icons on each page, the label in Default and Beta, and Native+ without the framework.

## 2026-12-24 — 0.1.0-dev.125 Upscaled icons on the Quick Select wheel

- glawks sent a dev.124 capture: wheel icons blurry beside the sharp grid, icons not central, full bars on empty slots. The wheel was replaced all or nothing, so one custom weapon (its icon key, 61520 up, is not on the disc) left all eight native. Each icon is now hidden by its own colour's alpha, which the game keeps; a custom weapon's stays the game's by itself.
- Wheel icons sit in the middle of their slots at the grid's size (30 HUD px). Grid icons on Quick Select, Gadgets and Items are centred across on their slot frame (about 1 px left). A grid with one item in several cells (Custom Weapon Framework's page 2) keeps the game's icons.
- The bars are XP bars; the game sets an empty wheel slot's to 100 of 100. Its fill is now see-through on the Quick Select page. The "Page 1/2" label is Custom Weapon Framework's overlay text (menu_pages.hpp, draw, centre 256, y 18), not ours.
- Tested: UBSan mock (mixed wheel, restore on leaving, setting off, shared colour, empty bars), real-SDK clang check. glawks to check in game: the wheel with and without a custom weapon, assigning and clearing slots, empty slots' bars, the framework's page 2, and leaving Quick Select.

## 2026-12-24 — 0.1.0-dev.124 The Native+ pause theme in the same frames

- glawks asked for one angled design on every page. The Native+ pause theme still had its own small boxes, and left Help, Specials, their sub-pages, Keyboard and mouse, Video, Save and Load to the game. It now uses Default's frames, pointed rows and page windows everywhere, in Classic too (themed_pages()).
- It keeps its own pause list, its scrolling Options list with the extra Native+ entry, and a Select/Back bar along the bottom (plus_footer). Help and Specials show the game's icons beside the rows. Camera, Sound, Controller, HelpDesk and Subtitles use the game's wording and row positions, as in Default; pointer_row follows. Custom's frames are made for it as well.
- Tested: UBSan mock (mouse rows on Help, Specials, Options and submenus), real-SDK clang check, every page rendered in Classic and Violet, the pause list and four pages in Custom. Default and Beta renders match dev.123 pixel for pixel. glawks to check with the Native+ theme: Help, Specials, Save and Load open and close cleanly (Classic first), the mouse on every list, and switching between the three themes in game.

## 2026-12-24 — 0.1.0-dev.123 One frame design across the Default theme

- glawks asked for a last look at Default: every page should share the first pause menu's angled design. Renders of all pages showed three kinds of pop-up frame, see-through square panels on Options, plain boxes on the Mods pages, and solid slabs on Movies, Skill Points, Save, Gadgets and Quick Select.
- classic_weapons.h now has one Frame: twin (outer rim, dark line, inner line, 45-degree cuts) for windows that stand alone, rim and view for windows inside a page. New src/popup_shell.h gives Camera, Sound, Controller, HelpDesk, Subtitles, Keyboard and mouse, Video, Cheats, Random Stuff, First Person Mode and the Controller help page the same banner, body and notched prompt box. Options, Help and Specials panels use the same rim and are as solid as the rest.
- The Mods pages and the Native+ hub use those frames and pointed rows in Default (any colourway, Custom's art is made for them too). Rows moved a little; pointer_row follows. Frames' dark line is the palette's shadow colour. The Beta and Native+ pause themes are unchanged.
- Tested: UBSan mock, real-SDK clang check, every page rendered over glawks's captures. glawks to check in game with Default and a colour: the game's old frame showing at a corner or through a panel (Gadgets, Quick Select, Movies, Skill Points, Save), mouse on the Mods and Options rows, and the pictures' edges on the Controller page, Gadgets and Ship Help.
