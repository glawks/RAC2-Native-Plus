# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-16 — 0.1.0-dev.113 Specials sub-pages themed

- glawks asked for the Specials sub-menus next. Cheats (DrawUnlockableOptionsMenu), Skill Points (DrawFiveRowProgressMenu + help text + preview) and Movies (menu_draw_extras_page_list + preview) are identified from glawks's dev.95 log; Random Stuff (extras_menu_*), First Person Mode (menu_handle_page_toggle_input / menu_toggle_option_draw), Short Cuts (menu_entry_list_draw) and the Cinematics movie list (movie_list_draw) by rac2-decomp level addresses only, not yet seen in a log.
- New src/specials_shell.h, traced from glawks's 2560x1440 captures. Cheats, Random Stuff and First Person Mode: the popup frame (sprites 0x8B-0x8D, all hidden) becomes a Native+ banner, box and prompt box; Random Stuff keeps its picture through an opening. Skill Points, Movies, Short Cuts: the light rims (0xD9 with 0xDA or 0xDD) are hidden, the dark fills stay under openings for the preview and the scroll arrows; an opaque selection lane covers the game's highlight box.
- Every text is the game's own, blanked by id (row lines and values through their sprintf formats, put back on leaving) and drawn in the Native+ font at the game's places: selected and earned rows in the theme's light colour, locked rows grey, the five-row lists fade their outer rows like the game.
- Tested: UBSan mock (all seven pages, sprites hidden and restored, formats restored, extra widget or missing label stays native), real-SDK clang check, masks previewed over glawks's captures. glawks to check: each sub-page and its frame edges, toggling cheats and First Person Mode, scrolling the lists, the Random Stuff picture, `Native+ Help page:` lines if a page stays native.

## 2026-12-12 — 0.1.0-dev.112 Game frame hidden on Help sub-pages, Monsterpedia bars

- glawks (dev.111): the game's window still shows faintly through the Native+ panels. Cause: the resident sprites' scale (+12) is about 4e-4 in their own units, and hide_help_sprites refused anything under 0.01, so no sprite was ever hidden (the dev.107 "game frame kept" lines). Any finite scale above 0 is now accepted: Controller 0x8C and Ship Help 0xD2/0xD3 rims are hidden for the first time, and Monsterpedia hides all four of its sprites (0xAE/0xAF fills, 0xB0/0xB1 rims).
- With the fills gone the native bars would sit over the scene, so Monsterpedia's bar tracks are opaque (shadow ink) and Native+ draws the four bars on them in the theme's light colour, at the game's widths (stat * 2.44 HUD, at most 244, from g_item_menu_table +16).
- Tested: UBSan mock (all four sprites hidden and restored, small scale accepted, bar widths), real-SDK clang check. glawks to check: nothing of the game's frame behind Monsterpedia, Controller and Ship Help; bars match the stats when paging.

## 2026-12-11 — 0.1.0-dev.111 Monsterpedia bar openings and lower join

- glawks's dev.110 capture: the game's light track rims showed inside the stat bar openings (they sit within the bar's own rect: left x 43-45, right 410.5-414, a band at track top + 12..16 canvas), and its light backdrop showed in the gap under the stats column and the picture.
- The openings now cover only the bar and its dark track (x 45.5..410.5, top..top+12, tops 125.5/173.5/223.5/272.5 as measured); the trim hides the rims and the bar's bottom 4 units. A trim band (y 396..418) joins the upper windows to the help text box.
- Tested: UBSan mock, real-SDK clang check, mask previewed over the dev.110 capture. glawks to check: no light blue in or around the bars or under the stats column.

## 2026-12-11 — 0.1.0-dev.110 Help tab icons back (overlay picture budget)

- glawks's dev.109 log: `Help native: icons not ready 7/7`, and every page icon from slot 27 on logged `upload failed`. The SDK keeps at most 256 pictures or 128 MB of them a mod (OPENRAC_HOOK_FULL past that); dev.107's Monsterpedia window added 4 more 768x672 images (8 MB) and crossed it, so the Help tab's icons (and two Gadgets Help icons) could not upload.
- The six Help sub-page windows no longer each keep 4 images (48 MB): one set of 4 is made for the page on screen and replaced when another Help sub-page opens (ensure_help_images; the ids travel in the snapshot). Saves 40 MB.
- Tested: UBSan mock, real-SDK clang check. glawks to check: Help tab drawn by Native+ again with its icons, Gadgets Help icons upscaled, every Help sub-page still shows its window.

## 2026-12-11 — 0.1.0-dev.109 Help sub-page log spam, Help tab diagnostics

- glawks's dev.107 log: the frame sprite test failed on Controller, Ship Help and Monsterpedia every frame (record +12 holds ~3e-4, so it is not the scale; nothing was ever written). The failure path restored and re-logged each frame (2,400 lines) and also put the Monsterpedia formats back, so the game's "7 " was only hidden under the Native+ text. Now the game frame is simply kept (the Native+ trims cover its rims), logged once per page, and the formats stay blanked.
- glawks: the Help tab itself stopped being drawn by Native+ on dev.107. The log has no `Native+ tab page:` line at all, so sync_tab_page returned before any of its logged checks; those early checks (theme, text hook, HD icons setting) and a changed page now log why.
- Tested: UBSan mock, real-SDK clang check. glawks to check: the `Native+ tab page:` line on the Help tab.
