# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-28 — 0.3.1-dev.4 WASD moves through Keyboard and Mouse

- glawks: WASD does not move through the Keyboard and Mouse menu. The movement keys are the left stick, and OpenRAC's pages for mods only take the D-pad; the game's own pages take both.
- Native+ now turns the stick into D-pad presses there (`mod_page_stick`), on its own pages and on other mods' pages opened from the pause menu too. A controller's left stick gains the same. A key held as the page opens, or pressed to bind it, moves nothing until it is let go.
- Tested: UBSan mock (the four directions, repeat, binding a key, another mod's page, Camera left alone) and Windows cross-build. Never run in the game. glawks to check: WASD in Keyboard and Mouse and in Native+'s Mods pages, and binding W to an action without the cursor moving.

## 2026-12-28 — 0.3.1-dev.3 Other mods' own menus open from Native+

- glawks: picking Dead Aim in Native+ should open Dead Aim's own menu, not a copy of its settings, and closing it should come back to Native+. OpenRAC added the calls glawks asked for (`ui_pause_list_take`, `ui_pause_item_info`, `ui_pause_item_open`, interface 1.43).
- Native+ now takes the mods' list, so the pause menu's Mods row is always Native+'s, whatever the load order. A mod with a menu of its own opens it from the browser; closing it returns to the same page and row (`open_mod_menu`, `handoff`). Mods without one, and the title's browser, show the settings as before. A mod with several menus opens its first.
- On the stable OpenRAC, or when another mod has the list, all stays as in dev.2.
- Tested: UBSan mock (both themes, a refused menu, leaving the pause menu from the other mod's page, another mod holding the list), words and layout tests, compile check against SDK 1.42.0 and OpenRAC's develop. Never run in the game. glawks to check on the dev build with Dead Aim: open it from Mods, its tabs and Back, the way back in each theme, and quitting the pause menu from inside it.

## 2026-12-28 — 0.3.1-dev.2 OpenRAC's menu rows and mod settings switched on

- OpenRAC merged pull request 1533, and it is in their dev build 1.2.1-dev.1046121. The calls Native+ uses are the same as when 0.2.1-dev.1 was written, so src/port_menus.h is now compiled in: Native+ draws the rows of Video and Keyboard and mouse and the "MODS" save label, and the mod browser can change other mods' settings.
- sdk.lock pins that build's commit (interface 1.43), because there is no 1.43 SDK release yet. It has OpenRAC's new git form, so tools/fetch_sdk.py is their new copy and build.ps1 uses it (needs Git). The manifest stays "api" 1.42: the same ZIP loads on the stable OpenRAC, where those pages stay as before.
- The new OpenRAC gives several mods one shared "Mods" row in the pause Options. With Dead Aim beside Native+ that row opens OpenRAC's list, so Native+ no longer offers its own extra row under it. Native+ showing that list itself (ui_pause_list_take) is not built yet.
- Tested: UBSan mock (the shared row too), Windows cross-build against the new SDK with its layout, words and icon tests under Wine, and a compile check against SDK 1.42.0. build.ps1's new SDK step was not run (no Windows here). Never run in the game. glawks to check on the dev build: Video and Keyboard and mouse in each theme, the save label, changing another mod's setting and restarting, and Options with Dead Aim.
