# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-24 — 0.1.0-dev.121 Pass over every Beta page

- glawks asked for a quick pass over the remaining Beta pages. All were rendered over glawks's captures. Fixed doubled borders in the corners of Skill Points, Movies, Short Cuts and the movie list, Ship Help's lower window, and the Items and Quick Select titles.
- Items: the strip under the picture cut through its border; the border now runs below it. Specials lists: more room between the bottom line of text and the border. Submenu and Options rows: text sits higher, clear of the notch in the Beta bar.
- The mock uses logged text boxes for Weapons/Gadgets Help, Moves and Ship Help too. The Help Log and Skill Points boxes are not in a log yet; the pictures place them by eye.
- Tested: UBSan mock (openings still equal Default's), real-SDK clang check, pages rendered. glawks to check in Beta: the pages above, then the dev.119 list.

## 2026-12-24 — 0.1.0-dev.120 Clean join on Beta's Monsterpedia

- glawks: in the dev.119 picture, Gadgets had floating slot outlines and Monsterpedia overlapping text. Both came from made-up positions in the mock (Back Packs and Foot Items rows, help text box), not from the menu code. The mock now uses the values from glawks's game logs; with them the outlines sit on their slots and the text under the name bar.
- Beta's Monsterpedia had ragged ends on the bar between the upper and lower windows; it is one solid bar now.
- Tested: UBSan mock, real-SDK clang check, both pages rendered over glawks's captures. glawks to check: those two pages in Beta, with the dev.119 list.

## 2026-12-24 — 0.1.0-dev.119 Beta's own windows on every page

- glawks: the Beta theme should carry its style through all menus. New src/beta_shell.h has a Beta window for Weapons, Gadgets, Items, Quick Select, all Help and Specials pages, Keyboard and mouse, Video, Save and Load: thick rim, dark inner line, long top-left and bottom-right cuts with a light stripe, arrowheads beside titles. Chosen rows are a bright bar with dark text. Icons, pictures, bars and native text are untouched.
- Help, Specials, their sub-pages and the four prompt-bar menus were native in Beta; themed_pages() now turns them on, in Classic too. The Help and Specials tabs use the Beta Options layout with the game's icons beside the rows, and the hub uses Beta rows. The Native+ theme is unchanged.
- Only one set of page windows is uploaded (ensure_equipment_art), remade when the pause theme changes, to stay inside the 128 MB picture limit.
- Tested: UBSan mock (openings equal Default's on every page, switching themes), real-SDK clang check, all pages rendered. glawks to check in Beta: every page above in Classic and a colour, readability of bright rows, mouse on Help and Specials, a short pause after switching theme, and that the Default theme looks as before.

## 2026-12-24 — 0.1.0-dev.118 Keyboard and mouse, Video, Save and Load themed

- glawks: these four menus still showed the game's own window. All stand on the game's prompt bar (Camera object gui+0x3D060 for the first two, popup gui+0x3CAA8 for Save and Load). New src/save_shell.h, traced from glawks's captures, holds rims only; every window is an opening. The bar's dark sprites stay under them in the theme's fill colour, its light rims are not drawn, title and button hints are drawn in the Native+ font from the game's live strings. All of it is put back on leaving.
- The rows of Keyboard and mouse and Video stay in the game's font: the port prints them itself and SDK 1.42 gives mods no way to read rows or cursor. Slots, icons, picture, place name, MODS badge and memory card also stay native; the chosen slot's frame is near white (the game's highlight, sprite 0xD6, is hidden).
- Save and Load are found by the slot list widget (draw 002DDA10; update 002DCB58, 002DD400 or 002DCFE8, rac2-decomp addresses, not yet seen in a log). Sprites are sorted into fill and rim by their colour; if none is dark they all stay. Default + Classic and the title screen's Load stay native.
- Tested: UBSan mock (all pages, restore on leaving, bad bar and Native+'s own page untouched), real-SDK clang check, masks laid over the captures. glawks to check: the four pages in a coloured theme, rows readable, KB sub-pages and Yes/No questions, saving over a used slot, and the `Native+ menu window:` log lines.

## 2026-12-24 — 0.1.0-dev.117 Menu cleanup

- Review of every overlay page in dev.115 renders. Panels on the Mods pages, Options and submenus drew their centre more see-through than their edges, a hard step inside the frame: Paint::skin now uses one opacity (91%, like the Weapons panels). Beta row links are their own picture, drawn only on the pause rows that have one below: no slivers in short lists, no stub under the last row.
- The notch above the prompt box is filled on Cheats, Random Stuff, First Person Mode and Controller. Specials lists: thinner selection lane, neighbouring rows 1.5 units further out at size 18. Monsterpedia: stat names raised off the bars, bars inset and in the icon colour where the border already has the light colour (all but Classic). Default Options, Help and Specials: icon boxes stay inside the panel border.
- One key spelling everywhere ([Enter], [Bksp]); "ONE NATIVE ENTRY" removed from the hub; build.ps1 names its ZIP from openrac-mod.json (was fixed at dev.97) and the load log prints the real version (was dev.84); unused outline, equipment_tint and under_registered removed.
- Tested: UBSan mock (new link, notch, opacity and bar asserts), real-SDK clang check, pages rendered at 1920x1080 with the real fonts. build.ps1 was not run (Windows only). glawks to check: all of the above in game, readability of the more solid panels, the ZIP name in dist.
