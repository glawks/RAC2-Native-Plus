# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-27 — 0.2.1-dev.6 The game's frame lines are gone, and even gaps

- glawks (v1.01 shots of Weapons, Gadgets, Quick Select and Items): the game's lines show behind the panels, in other menus too; doubled lines and odd spacing on Quick Select; lines pushing into each other on Weapons. The light rim sprites on Gadgets, Items, Quick Select and Weapons/Gadgets Help were only recoloured. They are now hidden (`NativeLayout::rims`), as are Help Log's and Moves'. The fills, icons, previews, bars and cursor stay the game's; without Native+'s pictures the rims come back.
- The game's page fill is as solid as the panel in the slots and windows, and the slot openings follow the game's own grid (`cell_openings`), so no strips of another shade lie between slots.
- Redrawn with one gap between lines: Weapons (one outline round grid, ammo and name), Quick Select, Items, Weapons/Gadgets Help, Help Log, Moves, Ship, and Monsterpedia's picture. The empty slots under the previews are gone, and the line above Remain takes the colourway.
- Tested: UBSan mock, words and layout tests, real-SDK clang check, and the pages drawn over glawks's PAL captures. glawks to check in game: every page named here, on each disc, with the selected slot's cursor and the previews.

## 2026-12-27 — 0.2.1-dev.5 French, German, Spanish and Italian on PAL

- glawks asked for the PAL disc's other languages. Text inside Native+ is now in the game's bytes, with OpenRAC's codes for the accents (0x80 to 0xAF); both fonts have those 48 places, and the text size still comes from ASCII alone. `src/words.hpp` has the conversions and the translations.
- `sync_words` reads the game's own words (Exit, Equip, Weapons, Camera's rows and so on) once a level is loaded; Native+'s draft translations stand in for the rest. A native speaker should check them. Prompts and titles are no longer compared with English there. English, v1.01 and v2.00 read and draw as before.
- Longer words get smaller to fit their place (`Paint::fitted`, and the rooms in `EditorDraw::maxw`). A letter byte Native+ does not know leaves that text to the game and is logged once ("unknown letter byte").
- Tested: UBSan mock with and without the fonts, words and layout tests, real-SDK clang check, and all pages of the mock drawn with invented words of each language. No page has run on the real disc in these languages. glawks to check in game: every pause page in each language, and English once more.
