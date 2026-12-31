# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-31 — 0.3.2-dev.9 Endgame's names can be read

- glawks on dev.8: still no border; the log said "tier borders: 0". A mod's own texts (`guest_text`) lie in the port's string literals (0xE0100000 to 0xE01FFFFF). Native+ only read text from the game's memory and the port's statics, so Endgame's "Platinum Hyper Heavy Lancer" came back empty. `text_range` allows reading text there, for every page.
- The mock kept such texts in the game's memory, which hid this in dev.6 and dev.8. They now lie where OpenRAC puts them: with dev.8's reading the border test fails, with this one it passes.
- glawks's Endgame is the release v1.1.0-EARLY, which calls itself 1.0.20; its code was read for this. The log line "tier borders" now lists the name Native+ gets for each weapon, or the address it could not read.
- Tested: UBSan mock, words and layout tests, Windows cross-build. dev.8's steady name is confirmed by glawks's log. The border has never been seen in the game. glawks to check: Hyper on Weapons and Quick Select.

## 2026-12-31 — 0.3.2-dev.8 The Hyper border, and a weapon name that stays in place

- glawks on dev.7 with Endgame 1.0.20: no orange border on Hyper. dev.6 asked for the weapons' names by the text lookup's address, but inside a level other code is there, so it got the game's names without Endgame's tier. It now asks `api->function("Text_ById")`, which runs every mod's hook. The log says "Native+ tier borders: N" with the names.
- The weapon name moved left and shrank each time the page was opened: Native+ hid the labels by clearing their text pointers, by which Endgame knows the page, so Endgame forgot that it had moved the name. The labels are now hidden by their own visibility float (`hide_label`).
- A long name ran into "[Bksp] Exit". `weapon_name` keeps it centred while it fits, then moves it left, and shrinks it only when it is wider than the space.
- Tested: UBSan mock (names only the outer hook knows, three visits, five name lengths), words and layout tests, Windows cross-build. Never run in the game. glawks to check: Hyper on Weapons and Quick Select, opening Weapons several times, a long name.

## 2026-12-31 — 0.3.2-dev.7 A readable Challenge Mode question

- glawks: the question after the last boss was "so hard to see". It shared the quit question's small window: the text went down to size 10 and the second answer's key shrank to a dot.
- A question with a long text or a long answer now has a wide window, text up to size 18 and one answer under the other, as in the game's own layout. The rows can be clicked. Short questions (quit) are unchanged.
- Tested: UBSan mock (the full text at 4:3, 16:9 and 21:9, a click on each answer), renders with the real fonts, words and layout tests, Windows cross-build. Never run in the game. glawks to check: the question after Qwark by keyboard, mouse and controller, and the quit question.

## 2026-12-31 — 0.3.2-dev.6 The tier borders of Slim's Endgame

- glawks on dev.5: Endgame's Platinum colour is right in the Weapons menu, Hyper is not. Endgame (1.0.25, `outlines.h`) keeps the icon's colour and draws a 1.5 pixel border round it in the tier's colour for Hyper, Seraph, Quantum and Experimental, with the game's own sprites. Native+ hides the native icon, and the border went with it.
- `draw_icon` draws that border from the upscaled icon's shape, on Weapons, the Quick Select grid and the wheel. Endgame gives no other mod the tier, so it is read from the weapon's name ("Platinum Hyper Tetrabomb Gun"), only with Endgame loaded. Its four colours are copied from its source and must follow if Slim changes them.
- dev.5's question for the colours could make Endgame draw outside the game's own drawing; `NoWeaponsIcon` prevents that.
- Tested: UBSan mock (the four tiers, later tiers, no Endgame, both load orders, the wheel and grid), words and layout tests, Windows cross-build. Never run in the game. glawks to check: a Hyper weapon on Weapons and Quick Select, and a Carbonox one, which has a solid colour and no border.

## 2026-12-31 — 0.3.2-dev.5 Weapon icons keep their own colours

- glawks: Native+'s recolour of the icons clashes with Slim's Endgame and NG++, and the game colours its own (blue, gold). On the Weapons page Native+ turned every blue icon and name into the theme's colour, Platinum Weapons' pale blue too. Now icons and names are never recoloured, only upscaled. The XP bars still follow the theme.
- A second fault, found in the source of NG++ and Slim's Platinum Weapons (Endgame's was not read): with Native+, all three take `Item_Colors`, and the mod loaded last has the last word. With NG++ or Platinum Weapons after Native+, the upscaled icon had the game's colour instead of theirs. `refresh_item_colours` asks the game's function through every mod's hook, once a tick, for Weapons and the Quick Select grid. The wheel already read the final colour.
- Tested: UBSan mock (every theme, a colour mod loaded before and after Native+, a cycling colour, no OpenRAC entry), words and layout tests, Windows cross-build. Never run in the game or with the real mods. glawks to check: Weapons and Quick Select with each mod, in both load orders; the log says "icon colours: asked with every mod's hook".
