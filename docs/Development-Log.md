# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-11 — 0.1.0-dev.108 Monsterpedia backdrop and text sizes

- glawks's dev.107 screenshot: Monsterpedia works in game (texts, bars, arrows, picture, help text). Left over: a light-blue backdrop around the picture (not one of the page's sprites; it comes with the picture panel) and light bits left of the gap between the stats column and the help text box.
- The Native+ picture block now covers that backdrop (x 434..756, y 22..412, picture opening unchanged) and the help text box starts at x 16; texts are drawn at size 16 (title 20) to sit closer to the game's medium font, and Exit moves in from the box's corner.
- Tested: UBSan mock, real-SDK clang check, mask previewed over the dev.107 screenshot. glawks to check: no light blue left around the picture or on the left, labels clear of the bar tracks.

## 2026-12-11 — 0.1.0-dev.107 Monsterpedia themed

- Monsterpedia (menu_handle_item_list_input 002CDB30 / DrawItemStatsMenu 002CDD88 + help text label 002CC490 + picture) now uses a traced Native+ window (help_shell::help_monsterpedia) on coloured Default. The picture, the four stat bars and the prev/next arrows stay the game's, through openings; the light rim sprites 0xB0/0xB1 are hidden by scale as on Ship Help.
- DrawItemStatsMenu prints its texts itself: Native+ blanks their ids (title, stat names, prev/next/exit, the monster's name/size/planet from g_item_menu_table 00264630 at g_item_list_cursor 001AB9B0) and draws them at the game's places (x 64+.75x, centre y*448/416+8.5). Size, planet and "N enemies killed" go through sprintf formats (001AB9C0/C8/D8), so their first byte is zeroed while Native+ draws the page and put back on leaving. Name, values and kill count only when the monster has been met, as the game does.
- Tested: UBSan mock (page found, texts, unmet monster, last entry without next, formats and rims restored, unknown format stays native), real-SDK clang check. glawks to check: texts line up, bars and arrows visible and not tinted, picture rim, prev/next, no leftover native text (log `Native+ Help page:` says why if it stays native).
