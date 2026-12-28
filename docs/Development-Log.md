# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-27 — 0.3.1-dev.1 Themes stay on when another mod has the pause row

- A player with Dead Aim saw no Native+ in the pause menu. OpenRAC has one Options row for mods beside its keyboard and mouse, and the first mod to load gets it. Native+ then also switched off every pause page it themes, Weapons and Gadgets included.
- The themes no longer depend on the row. Options shows the other mod's row under its own name; without a readable name the game's list stays. The separate Native+ row is only offered with Native+'s own row.
- Tested: UBSan mock (Native+ and Default themes, with and without the name) and words test. glawks to check in game with Dead Aim above Native+: pause menu, Options, opening Dead Aim and going back, Weapons, and the mouse on Options.

## 2026-12-27 — 0.3.0 Second public release

- glawks asked for the release and chose 0.3 because the update is big. The code is 0.2.1-dev.10's; only the version, the README (outline, mouse on Save and Load, framework 0.68.1) and docs/releases/v0.3.0.md are new.
- Confirmed in game by glawks: PAL in English, a first look at v2.00, and dev.10's mouse fixes. Not yet: French, German and Italian, dev.9's outline after a pick, Linux and macOS.
- Tested: UBSan mock, words and layout tests; the workflow builds and tests the five platforms.

## 2026-12-27 — 0.2.1-dev.10 One click is one click, hover sound, mouse on Save and Load

- glawks: a left click counted two or three times and ran through several pages. OpenRAC's keyboard and mouse mod also presses Cross while the button is down (and may queue steps and a Cross of its own); Native+ took that out only on the click's first tick, so motion or a page change made new presses of it. `ClickGuard` now keeps it out until the button is up and nothing has come for 6 ticks.
- The game's cursor sound (`snd_play_from_global_bank` 3) plays when the mouse moves to another row or slot. Native+ writes the cursor itself, which the game does not notice. New setting "Menu hover sound", on by default, in the launcher and in Native+ preferences.
- Save and Load had no mouse with Native+: OpenRAC goes by the slots' texts, which Native+ blanks. Native+ now does the slots, and Yes and No of the overwrite question. A click beside the slots does nothing.
- Tested: UBSan mock, words and layout tests, real-SDK clang check, Windows cross-build. glawks to check in game, on each disc: clicking through the pause menu while moving the mouse, the sound on every page and switched off, and saving, overwriting and loading by mouse.
