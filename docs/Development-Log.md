# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-12 — 0.1.0-dev.112 Game frame hidden on Help sub-pages, Monsterpedia bars

- glawks (dev.111): the game's window still shows faintly through the Native+ panels. Cause: the resident sprites' scale (+12) is about 4e-4 in their own units, and hide_help_sprites refused anything under 0.01, so no sprite was ever hidden (the dev.107 "game frame kept" lines). Any finite scale above 0 is now accepted: Controller 0x8C and Ship Help 0xD2/0xD3 rims are hidden for the first time, and Monsterpedia hides all four of its sprites (0xAE/0xAF fills, 0xB0/0xB1 rims).
- With the fills gone the native bars would sit over the scene, so Monsterpedia's bar tracks are opaque (shadow ink) and Native+ draws the four bars on them in the theme's light colour, at the game's widths (stat * 2.44 HUD, at most 244, from g_item_menu_table +16).
- Tested: UBSan mock (all four sprites hidden and restored, small scale accepted, bar widths), real-SDK clang check. glawks to check: nothing of the game's frame behind Monsterpedia, Controller and Ship Help; bars match the stats when paging.
