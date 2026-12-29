# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-28 — 0.3.1-dev.5 The title screen's menus and the quit question

- glawks: replace the extra screens too, now that the game supports it. OpenRAC's `OPENRAC_OVERLAY_TITLE` lets Native+ draw there: the title's main menu, Options, Vibration, Subtitles, Progressive Scan, Video, mods' pages, Save and Load use the frames of the pause menu (`sync_title`). On a stable OpenRAC without it, the title stays native.
- "Are you sure you want to quit your current game?" is a Native+ window (`sync_question`). The game's box is held back by its own timer (g_modal_state +0x7C), which runs out by itself.
- Mouse and WASD work on the new pages. Still the game's font: the names on Planets and another mod's footer or question, which OpenRAC prints itself. The memory card messages stay native.
- Tested: UBSan mock (every page, mouse, stick, refusals, an OpenRAC without the title phase), words and layout tests, Windows cross-build. Never run in the game. glawks to check: each title page by keyboard, mouse and controller, Save after New Game with its three hints, starting and loading a game, and quitting from the pause menu.
