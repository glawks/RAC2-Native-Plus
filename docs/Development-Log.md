# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2027-01-02 — 0.3.3-dev.12 Slim's wrench menu, and custom weapons' names in the shop

- Slim's wrench menu (Square at the ship, his 3.8.0 on) is on the page of his stations, so Native+ now claims it too: the Wrenches and Replacers tabs with their finishes (step 5) and Damage (step 8). The Damage page is from his source; glawks had no capture of it.
- glawks's log: the weapon shop had no name for any custom weapon (`name=""`), and once "THANK YOU". OpenRAC or the weapon's mod answers those text ids before Native+ sees them. Names now come from the weapon's record, as the game takes them; only an upgrade of a weapon the player has still uses the text looked up.
- Tested: UBSan mock (both pages, his 3.7.0 steps left alone, a name in OpenRAC's text slot), words and layout tests, renders, Windows tests. Never run in the game. glawks to check: the three wrench pages, and names on the RaC3 pages of the weapon shop.

## 2027-01-02 — 0.3.3-dev.11.1 The Weapons page's icons after changing planet

- glawks: no icons in the Weapons grid. The HUD (dev.9 to dev.11) blanks the game's "x%d" each tick but kept the address of the level it was first found in. Most levels have it elsewhere; on level 19 the address from level 3 is `g_item_grid_icon_x`, so the game drew every icon millions of pixels to the right and Native+ refused the positions ("origin outside expected grid").
- Both blanked texts ("x%d" and the bolt popup's "%d") now follow the level. Never keep a relocated address over a level change.
- Tested: UBSan mock with the texts moving between levels on all three discs (fails without the fix), words and layout tests, Windows build. Not run in the game. glawks to check: load a save, fly to another planet, open Weapons.

## 2027-01-02 — 0.3.3-dev.11 Slim's Model Swap Framework 4.0.0

- Slim added what glawks asked for: `highlight` in his service (his 3.8.0 on). The box behind the selected look is now a lighter shade of the theme in his stations too. Older versions keep his dark blue.
- His helmets have a grid of colours since 3.8.0; Native+ now draws it on the Helmet step, which showed none.
- An armour his mod adds, bought before any other, has a row of armour 0. Native+ left that row to the game; now it is drawn, and its description is not blanked. In the ship shop, paints his mod sells for bolts are checked against the bolts, not the raritanium.
- His wrench menu (Square at the ship) can be claimed too since 3.8.0. It stays his until glawks has sent captures.
- Tested: UBSan mock of each of these, struct layout against his 4.0.0 header, words and layout tests, Windows tests. Never run in the game or with his mod. glawks to check: the box in a station, the Helmet step's colours, an imported armour in a vendor, Browse Customs at the Ship Shack.

## 2027-01-02 — 0.3.3-dev.10 The HUD with all four vendors

- One test build of 0.3.3-dev.9 (the HUD) and 0.3.3-dev.8 (the three shops). The HUD is drawn before a vendor's page, so the banner lies over its lower edge where the two meet (4:3 and Centre). In the ship shop, where the game shows no HUD, Native+ draws none either.
- Tested: UBSan mock, words and layout tests, the HUD rendered with each vendor's frames at 16:9 and 4:3, Windows build. Never run in the game. glawks to check: what dev.8 and dev.9 list.

## 2027-01-02 — 0.3.3-dev.9 The HUD in play in Native+'s style

- glawks asked for the HUD redrawn: the ammo, health and bolts panels are Native+'s (`hud_shell.h`, `sync_hud`, `draw_hud`), in play and over the vendors. The game's pictures, texts and icons are made invisible by their sizes; its fading, hiding and counting go on and are read each tick. Drawn under the game's other 2D in play, on top in the vendors. Two settings: HUD, and HUD at the screen's edges (off for OpenRAC's Centre). Default with Classic stays native.
- An icon without a Native+ picture stays the game's. On PAL and v2.00 the small "+N bolts" panel stays the game's (its data is not located there), and so does the multiplier if its text is not found.
- This branch holds PR 35 and PR 36, with the three shops of dev.8.
- Tested: UBSan mock on all three discs (hide, restore, fades, sizes, low ammo, missing icon), layout and words tests, renders, Windows build. Never run in the game. glawks to check: a vendor, a scene, pausing, low ammo, spending bolts, a new health total, changing weapons, and 4:3.
