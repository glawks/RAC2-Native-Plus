# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-24 — 0.1.0-dev.117 Menu cleanup

- Review of every overlay page in dev.115 renders. Panels on the Mods pages, Options and submenus drew their centre more see-through than their edges, a hard step inside the frame: Paint::skin now uses one opacity (91%, like the Weapons panels). Beta row links are their own picture, drawn only on the pause rows that have one below: no slivers in short lists, no stub under the last row.
- The notch above the prompt box is filled on Cheats, Random Stuff, First Person Mode and Controller. Specials lists: thinner selection lane, neighbouring rows 1.5 units further out at size 18. Monsterpedia: stat names raised off the bars, bars inset and in the icon colour where the border already has the light colour (all but Classic). Default Options, Help and Specials: icon boxes stay inside the panel border.
- One key spelling everywhere ([Enter], [Bksp]); "ONE NATIVE ENTRY" removed from the hub; build.ps1 names its ZIP from openrac-mod.json (was fixed at dev.97) and the load log prints the real version (was dev.84); unused outline, equipment_tint and under_registered removed.
- Tested: UBSan mock (new link, notch, opacity and bar asserts), real-SDK clang check, pages rendered at 1920x1080 with the real fonts. build.ps1 was not run (Windows only). glawks to check: all of the above in game, readability of the more solid panels, the ZIP name in dist.

## 2026-12-24 — 0.1.0-dev.116 One shade of fill, joins lined up

- glawks: parts of the overlay show two shades of blue and do not line up. Weapons had a dark inset (palette.shadow, 96%) touching the panel fill, ending in a straight line beside the title plate, and a slanted tooth at the header's lower-left corner. The inset is now fill, the footer inset uses the fill colour, and the preview rail, bottom edge and corners follow the outer rim.
- With the native underlay on, the fill's edges right of and below the grid (x 772..785, y 748..760) are drawn by Native+, where the inset was.
- Gadgets: same tooth removed, divider under the title in line with the top rim. Weapons/Gadgets Help: sloping top rim. Quick Select: hairlines and a saw-tooth around the gadget box. Ship Help: a corner outside the frame.
- Tested: UBSan mock (new: panel and shadow inks never touch on Weapons), real-SDK clang check, all pages rendered. glawks to check: those five pages, above all the Weapons grid's right and bottom edges.

## 2026-12-24 — 0.1.0-dev.115 Smooth diagonal lines

- glawks: diagonal lines are jagged on every overlay menu. Cause: the window masks were hard on/off pixels (768x672, 1649x928 for Weapons) stretched to the screen, and the small cut-corner boxes were stacked one-unit rectangles.
- classic_weapons::Mask now holds 4x4 samples per texture pixel; rgba/resolve turn them into coverage. Where two inks meet, the lower one fills what the upper leaves and runs one pixel under it, so no game picture shows in the seam. Equipment pages draw shadow, panel, trim, light in that order (equipment_layers). Paint::chamfer uses one white cut-corner image (128x128).
- Texture sizes are unchanged because of the 128 MB overlay picture limit (dev.110); the only new picture is the 64 KB chamfer one.
- Tested: UBSan mock (new coverage and seam asserts), real-SDK clang check, before/after of Gadgets, Help Log and Weapons simulated at 2560x1440. glawks to check: diagonals on Weapons, Gadgets, Items, Quick Select, Help and Specials sub-pages, Mods pages and the Beta and themed Pause rows; all page icons still there.

## 2026-12-17 — 0.1.0-dev.114 Weapons page icons for level-5 names

- glawks's dev.113 log: Ultra Megaturret, Ultra Mega Rocket and Mega Decoy were drawn with the game's small icons on the Weapons page (`result=unmatched name`), although their upscaled icons were preloaded (items 41, 27, 17). The page finds a weapon's slot by its shown name, and the name table only knew "Megaturret Glove", "Mega Rocket Cannon" and "Decoy Glove".
- hd_weapons::slot now also knows Megaturret, Mini-Turret, Mega Rocket, Mini-Rocket and Decoy; when a name is still unknown, hd_item_slot falls back to the preload's item-to-slot table.
- Tested: UBSan mock (new name asserts), real-SDK clang check. glawks to check: all 24 `Native+ Runtime icon:` lines say `preloaded cache`, and the three icons look upscaled.

## 2026-12-16 — 0.1.0-dev.113 Specials sub-pages themed

- glawks asked for the Specials sub-menus next. Cheats (DrawUnlockableOptionsMenu), Skill Points (DrawFiveRowProgressMenu + help text + preview) and Movies (menu_draw_extras_page_list + preview) are identified from glawks's dev.95 log; Random Stuff (extras_menu_*), First Person Mode (menu_handle_page_toggle_input / menu_toggle_option_draw), Short Cuts (menu_entry_list_draw) and the Cinematics movie list (movie_list_draw) by rac2-decomp level addresses only, not yet seen in a log.
- New src/specials_shell.h, traced from glawks's 2560x1440 captures. Cheats, Random Stuff and First Person Mode: the popup frame (sprites 0x8B-0x8D, all hidden) becomes a Native+ banner, box and prompt box; Random Stuff keeps its picture through an opening. Skill Points, Movies, Short Cuts: the light rims (0xD9 with 0xDA or 0xDD) are hidden, the dark fills stay under openings for the preview and the scroll arrows; an opaque selection lane covers the game's highlight box.
- Every text is the game's own, blanked by id (row lines and values through their sprintf formats, put back on leaving) and drawn in the Native+ font at the game's places: selected and earned rows in the theme's light colour, locked rows grey, the five-row lists fade their outer rows like the game.
- Tested: UBSan mock (all seven pages, sprites hidden and restored, formats restored, extra widget or missing label stays native), real-SDK clang check, masks previewed over glawks's captures. glawks to check: each sub-page and its frame edges, toggling cheats and First Person Mode, scrolling the lists, the Random Stuff picture, `Native+ Help page:` lines if a page stays native.
