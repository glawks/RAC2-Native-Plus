# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-27 — 0.3.0 Second public release

- glawks asked for the release and chose 0.3 because the update is big. The code is 0.2.1-dev.10's; only the version, the README (outline, mouse on Save and Load, framework 0.68.1) and docs/releases/v0.3.0.md are new.
- Confirmed in game by glawks: PAL in English, a first look at v2.00, and dev.10's mouse fixes. Not yet: French, German and Italian, dev.9's outline after a pick, Linux and macOS.
- Tested: UBSan mock, words and layout tests; the workflow builds and tests the five platforms.

## 2026-12-27 — 0.2.1-dev.10 One click is one click, hover sound, mouse on Save and Load

- glawks: a left click counted two or three times and ran through several pages. OpenRAC's keyboard and mouse mod also presses Cross while the button is down (and may queue steps and a Cross of its own); Native+ took that out only on the click's first tick, so motion or a page change made new presses of it. `ClickGuard` now keeps it out until the button is up and nothing has come for 6 ticks.
- The game's cursor sound (`snd_play_from_global_bank` 3) plays when the mouse moves to another row or slot. Native+ writes the cursor itself, which the game does not notice. New setting "Menu hover sound", on by default, in the launcher and in Native+ preferences.
- Save and Load had no mouse with Native+: OpenRAC goes by the slots' texts, which Native+ blanks. Native+ now does the slots, and Yes and No of the overwrite question. A click beside the slots does nothing.
- Tested: UBSan mock, words and layout tests, real-SDK clang check, Windows cross-build. glawks to check in game, on each disc: clicking through the pause menu while moving the mouse, the sound on every page and switched off, and saving, overwriting and loading by mouse.

## 2026-12-27 — 0.2.1-dev.9 The outline follows a pick with a custom weapon in the hand

- glawks on dev.8: the outline moved only with a stock weapon in the hand; a custom one kept it. Their log has Native+ loaded before the framework, so its colour hook runs inside the framework's and sees each cell's item one cell late, and never the last cell's. Two cells then looked lit, and dev.8 fell back to the weapon in the hand.
- The last cell's item is now read at Native+'s frame callback, before the framework puts it back. Both load orders work. New log line on each change: "Native+ equipped custom weapon" (cell, held item, dark cells, and what the service says).
- Tested: UBSan mock in both load orders, and real-SDK clang check. glawks to check in game: with a custom weapon in the hand, pick others with X, the last one on the page too.

## 2026-12-27 — 0.2.1-dev.8 The custom weapon in the hand is marked too

- glawks: which custom weapon is equipped can be told, "I fixed that" (Custom Weapon Framework 0.68.1). The framework gives each custom cell another item while the game draws it, so that only the right one is lit.
- Native+ reads those items after the framework's Item_Colors (`watch_custom_glow`, `custom_weapon_cell`), so a weapon just picked with X counts as well. If they are not visible, the framework's service names the weapon in the hand, without a fresh pick. The framework's own files are unchanged.
- Tested: UBSan mock with a stand-in for the framework, and real-SDK clang check. glawks to check in game, with framework 0.68.1: the outline on a custom page, after a pick with X, and on the other pages.

## 2026-12-27 — 0.2.1-dev.7 The weapon in the hand is marked on Weapons

- glawks: Gadgets' Hand Items show the selected item, Weapons does not. The game marks it with a brighter slot frame, and Native+ hides that frame under its own slots.
- The slot of the weapon in the hand now has Gadgets' near white border (`equipped_weapon_cell`, from the menu's state +0x40). An upgraded weapon is also found by its record. On a custom weapon page the cells share one item, so nothing is marked when several match.
- Tested: UBSan mock, words and layout tests, real-SDK clang check, and the drawn page. glawks to check in game: pick another weapon with X and see the border move, with an upgraded weapon too.
