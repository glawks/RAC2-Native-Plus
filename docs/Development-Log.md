# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-11 — 0.1.0-dev.97 Specials icons read as icon ids

- glawks's dev.96 test: Help draws, Specials stayed native with `icons not ready 5/6`. One cause: `tab_menu_draw_icons` treats the records differently per tab. Help/Options records are frames of the tab's icon; Specials records are icon ids drawn at frame 0, and only the value 5 means icon 60062 frame 5. Native+ read every Specials record as a frame, so five keys were invalid: never preloaded, never found (the one ready icon was 60062/5). Preload and the page now read them as ids.
- The later `options probe: fallback: page identity ... linked=0` line is not a second fault: it is the generic line printed for any non-Options page that nothing claimed, after the tab-page refusal. `linked` is the Options table's parent check and is 0 for Help and Specials alike. The `tab page:` line is printed only when its text changes, which is why it did not repeat.
- Tested: UBSan mock (Specials ids preloaded, refused with the old reading, drawn with ids at frame 0), real-SDK clang check. glawks to check: `Native+ Runtime page icon:` lines for the Specials ids during gameplay, then `Native+ tab page: Specials Native+`.

## 2026-12-11 — 0.1.0-dev.96 Help and Specials: correct update callbacks

- glawks's dev.95 log (level 2): the draw callbacks matched (Help 0034DDF8 = 002CDA20, Specials 0034F690 = 002CF2B8) and the description label too (0034CA88), but the updates did not: dev.94/95 guessed the input handlers. The pages really use `pad_update_input_callback_with_request` (func_L00_00346DB0, 0034DD28) for Help and `menu_handle_input_send_selection_or_refuse` (func_002CF1D0, 0034F5A8) for Specials. The table now uses those. Icons were ready (`page icons: complete wanted=32 ready=32`, incl. 60061/60066/60055/60062); the label widget is `menu_init_list_object` + 002CC6B0 as expected.
- The same wrong name kept the native-fallback stick mapping off in dev.95; it uses the corrected identity too.
- The dev.95 log shows Help rows opening native sub-pages (sources 2657672, 2644704 with tab still 0); these are refused by identity, so they stay native. Tested: UBSan mock with glawks's level-2 addresses, real-SDK clang check. glawks to check: `Native+ tab page: Help Native+` / `Specials Native+`, look of both pages, stick, rows opening, left/right, back.

## 2026-12-11 — 0.1.0-dev.95 Help and Specials identified by level address

- glawks's dev.94 log: Help and Specials refused with `unknown widget slot=0`. Identification bug, not an unsupported widget or icons: the page widget calls the level program's own copy of each menu function (Help update/draw on level 1 at 0033D368/0033D258, not 002CDB30/002CDA20), and the SDK's `function(name)` does not name those copies, so the symbol match always failed. Now matched by a per-level address table from rac2-decomp `config/levels/functions.tsv` (also for the 002CC6B0 description label); executable address and symbol stay as fallbacks. A refusal now logs the found and expected addresses.
- The stick-as-D-pad mapping also applies while Help or Specials stays native.
- dev.94 changed nothing on these pages in game (it refused before hiding or writing anything), so row opening, left/right and back were native there. Tested: UBSan mock (SDK naming no level copies, wrong-level address refused with expected addresses logged, native-fallback stick), real-SDK clang check. glawks to check: `Native+ tab page: Help Native+` / `Specials Native+` lines; if `icons not ready`, return to gameplay for the preload and reopen; every row opens, left/right and back as native.

## 2026-12-11 — 0.1.0-dev.94 Help and Specials redrawn like Options

- glawks: Options has the Default-theme redraw, Help and Specials did not. They are tabs 0 and 2 of the same tab menu as Options (rac2-decomp `tab_menu_switch_tab`, list at gui+0x3BE08: tab +0x2FC, rows +0x1CC, per-tab cursor +0x1B8+4*tab). On the coloured Default theme each page is now drawn with the Options banner, rows, icon boxes and description panel. Labels, title and description are the game's own text (row text ids, 0x2D55/0x31FE, `g_tab_menu_values`), so locked Specials rows still read `????`. Row icons are the game's own HUD icons (`tab_menu_draw_icons`: icon +0x1C4, frames at +0x1C8, Ship 60055, Specials frame 5 60062) upscaled by the runtime pipeline and drawn in their native colours; preload collects them. Identity: the page widget must be Help 002CDB30/002CDA20 or Specials 002CF5B0/002CF2B8 by symbol, plus at most the 002CC6B0 description label. If anything differs or any icon is not ready the page stays native (`Native+ tab page:` log line says why).
- Left stick on Help and Specials gives D-pad pulses in all four directions (Weapons deadzone and repeat); mouse hover, click and wheel follow the redrawn rows.
- Tested: UBSan menu mock (native until icons ready, labels/description/icons, hide and restore, stick up/left/right, mouse row, tab switch, Specials), real-SDK clang check. glawks to check: Help and Specials look like Options with their native icons; stick moves like the D-pad; selecting each row still opens it; left/right and back behave as before; the `Native+ tab page:` line in the log if a page stays native.

## 2026-12-10 — 0.1.0-dev.93 PLKSR icons saved to the disk cache

- glawks: icons regenerated after every return to menu or restart. Since dev.88 a finished PLKSR icon went straight to the GPU; the disk save sat in the non-PLKSR branch only, so every load ran the network again. Every fresh result is now saved (`disk saved` on the `Native+ Runtime` line) and later loads read it back (`disk hit uploaded`).
- Tested: new mock round trip built with PLKSR on (fixture weights; fails on dev.92, passes now), UBSan menu mock, real-SDK clang check. glawks to check: first load generates once, the next load or restart shows the icons at once with no `Native+ PLKSR:` lines. Icons generated by dev.88-92 were never saved, so the first dev.93 run generates them one more time.
