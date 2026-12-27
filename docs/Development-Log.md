# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-27 — 0.2.1-dev.3 PAL support joins dev

- glawks: "okay pal looks good now", after pal.3. pal.1 to pal.3 are merged with dev.1 (OpenRAC's menu rows) and dev.2 (Proto).
- On PAL, Proto's pages take PAL's height as Default's do, apart from its own pause menu. OpenRAC's rows come with places on the real picture, so they are set back into the NTSC layout before drawing. The README names the PAL disc.
- Tested: UBSan mock (NTSC, PAL height and mouse under Proto), PAL layout test, real-SDK clang check, and the replayed PAL log in all three themes. glawks to check in game: Proto on PAL, and once more NTSC. OpenRAC's rows on PAL wait for its new SDK.

## 2026-12-27 — 0.2.1-pal.3 PAL menus back to full speed (own branch, not dev)

- glawks: PAL runs at 144 fps, but under 20 in every menu with Native+ (pal.2's log). Native+ checks each menu widget by its NTSC function name when its address does not match. PAL has none of those names, and OpenRAC walks its whole function table for a name it lacks: 6 to 34 times a frame.
- PAL now goes by the address table alone (`game_function`). NTSC is unchanged.
- Tested: the replayed PAL log with a function table about as large as OpenRAC's took 4 to 24 ms a frame before and under 0.05 ms after, with the same pages in all three themes; UBSan mock with a check that PAL asks for no name. glawks to check in game: the frame rate in every menu.

## 2026-12-27 — 0.2.1-pal.2 PAL pages at PAL's height (own branch, not dev)

- glawks: many pal.1 pages looked slightly off, with captures of the game's own PAL pages. Measured against their NTSC captures of 16 pages, PAL has the same layout but 92.3% as tall (its picture is 448 lines, NTSC's 416). Pages over the game's art, and all of the Default theme, are now drawn through `pal_down()`; the mouse uses `pal_pointer()`, and grids use the 448-line picture. Native+ and Beta's own list pages keep their size.
- PAL's Ship page is titled "Ship", not "Ship Help".
- Tested: UBSan mock (NTSC, and the PAL height), and the replayed PAL log drawn over glawks's captures: the frames lie on the game's on every page shown. glawks to check in game: every page again, mouse on Weapons, Gadgets, Items and Quick Select, and the pages without a capture (first pause menu, Special, Options and its pages).

## 2026-12-26 — 0.2.1-pal.1 English PAL test build (own branch, not dev)

- glawks chose to start PAL now, English only. The code keeps the NTSC v1.01 addresses, menu offsets and text numbers; on the PAL disc `src/pal_layout.hpp` translates them (`exe_address`, `relocate`, `menu_object`, `disc_text`, `level_function`). NTSC takes the old path. Another PAL language leaves the menus the game's own.
- PAL differences handled: Options has no Subtitles row, Movies shows three rows, save slots right-align one bolt number and put the day first.
- PAL's sound mode was shown the wrong way round, so it is corrected there. The NTSC decomp has the same logic, so NTSC's Mono/Stereo is probably swapped too; left alone until glawks checks it.
- Tested: UBSan mock on NTSC, tests/pal_layout_test.cpp, and a replay of glawks's PAL menu log (Oozla, not committed: game data) in which every pause page takes the theme and is restored on leaving. That replay does not show positions on screen. glawks to check in game: every pause page, on several planets.

## 2026-12-26 — 0.2.1-dev.2 Beta is now Proto, and only its pause menu differs

- glawks: the prototype's pages match the final game except the main pause menu, so Beta's other pages should be Default's; and Proto is the more accurate name. This replaces the per-page Beta design of dev.119 to dev.121 (src/beta_shell.h, its slot borders and panel frame are removed).
- Under Proto every page but the pause menu goes through Default's code (default_pages()): frames, rows, mouse areas, colour bars. With Classic those pages are the game's own, and the Mods row opens the Native+ hub; the extra Native+ row in Options is only in the Native+ theme.
- The saved setting is still "beta", so an existing choice is kept. The page windows are one set again, made once at load.
- Tested: UBSan mock (Proto and Default draw the same Options and Camera pages, Classic leaves them to the game, pause menu rows and mouse), real-SDK clang check. glawks to check in game: Proto in Classic and in a colour, the way from the pause menu into each page and back, switching themes on the Appearance page.
