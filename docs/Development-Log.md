# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-30 — 0.3.2-dev.2 No flash of the game's menu when a page opens

- glawks: some menus are hidden quicker than others. In the code every page had one tick of the game's own art: the game draws a page the tick it is entered, before `on_frame` runs. The Help and Specials sub-pages, Keyboard and Mouse, Video, Save and Load took longer, because they share one picture set that was redrawn on opening (16 to 19 ms).
- `hide_first_draw` now hides a page's widgets the tick before it is entered, and behind a question or message, and the page's own code takes over after that. A page that stays native is remembered and only blank for its first tick once per load. The Help Log's text loader is left alone, as it hides itself. The quit question is taken in the pad read, before its first draw.
- A thread draws the 13 window picture sets once at load, as runs in memory; opening a page only uploads them (`start_window_art`).
- Tested: UBSan mock (17 page openings tick by tick, memory the same afterwards, the question, the picture sets), words and layout tests, Windows cross-build. Never run in the game. glawks to check: every menu for a flash on opening, going back and after the quit question, and that no page stays blank.

## 2026-12-29 — 0.3.2-dev.1 Mouse and WASD on the title's Mods pages

- glawks got stuck in the title's Mods page on 0.3.1, and the menus were wrong after leaving it until a restart. Found by reading: with the rows drawn by Native+, OpenRAC's mouse finds none, so a click anywhere pressed Cross on the selected row (in a mod's settings, its first setting). Native+'s own page there also ignored WASD and the left stick.
- `page_rows_mouse` takes the mouse on every page whose rows Native+ draws for OpenRAC, in a level too (Video, Keyboard and Mouse). Native+'s own page takes the cursor at once; the others only take the D-pad, so the selection walks to the row, then a click confirms it. A click beside the rows does nothing.
- Not found yet: what left the menus wrong afterwards. It needs a log or a picture.
- Tested: UBSan mock (click, hover, text rows, binding a key, giving up), words and layout tests, Windows cross-build. Never run in the game. glawks to check: mouse, WASD and stick in the title's Mods pages, Video, and Keyboard and Mouse in a level.

## 2026-12-29 — 0.3.1 Third public release

- glawks asked for the release ("works great"). The code is 0.3.1-dev.7's; only the version, the README (what needs OpenRAC's dev build) and docs/releases/v0.3.1.md are new.
- The stable OpenRAC is still 1.2.0, interface 1.42. Checked in the source, not in the game: every 1.43 call goes through the size checks of src/port_menus.h, and the title phase falls back to the pause menu's alone.
- Confirmed in game by glawks on v1.01 with the dev build: Video, Keyboard and Mouse, Dead Aim's menu, the title screen. Not yet: v2.00 and PAL, the stable OpenRAC, Linux and macOS.
- Tested: UBSan mock, words and layout tests; the workflow builds the five platforms. GitHub had no Arm Mac free, so both Mac builds now run on Intel Macs, where the Arm build's tests cannot run.

## 2026-12-28 — 0.3.1-dev.7 Enter and clicks open the title's menus

- glawks on dev.6: on the title's main menu, Enter and a click went back to "Press START"; the controller worked. OpenRAC's keyboard and mouse presses Start with Cross at the title when the game prints fewer than three texts (`confirm_presses_start`), and Native+ blanks them. Start closes the menu.
- `title_start_press` leaves out a Start that comes with Cross on the title's themed pages and while the next one comes in, until it is let go. A controller's Start alone, and "Press START" itself, are as before.
- Tested: UBSan mock (Enter, a click, a page change, Start alone, "Press START"), words and layout tests, Windows cross-build. glawks to check: each title page by Enter and by click, and "Press START" with both.

## 2026-12-28 — 0.3.1-dev.6 The title's main menu, Options and Save hints

- glawks's log of dev.5: the main menu and Options stayed native because of one row each (Mods 0x7E80, Planets 0x7F01). OpenRAC answers for its own rows above the text hook, so the hook's original does not know them. `shown_game_text` asks the game's lookup itself (00288FB8 by address), which also gives "Video" instead of the disc's "16:9".
- Save after New Game: its three hints are not in a text label ("labels none"). Their buttons are known from the page's update function (002DD400), so Native+ writes them itself. The log no longer repeats two lines each frame there.
- The mock now keeps OpenRAC's own rows out of the hook's original, as the game does; dev.5's did not, which hid the fault.
- Tested: UBSan mock, words and layout tests, Windows cross-build. Confirmed by glawks's log of dev.5: Video, Planets, Mods, Load, Progressive Scan, Vibration and Subtitles are found and drawn. glawks to check: main menu, Options, Save after New Game, and quitting from the pause menu.
