# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2027-01-02 — 0.3.3-dev.10 The HUD with all four vendors

- One test build of 0.3.3-dev.9 (the HUD) and 0.3.3-dev.8 (the three shops). The HUD is drawn before a vendor's page, so the banner lies over its lower edge where the two meet (4:3 and Centre). In the ship shop, where the game shows no HUD, Native+ draws none either.
- Tested: UBSan mock, words and layout tests, the HUD rendered with each vendor's frames at 16:9 and 4:3, Windows build. Never run in the game. glawks to check: what dev.8 and dev.9 list.

## 2027-01-02 — 0.3.3-dev.9 The HUD in play in Native+'s style

- glawks asked for the HUD redrawn: the ammo, health and bolts panels are Native+'s (`hud_shell.h`, `sync_hud`, `draw_hud`), in play and over the vendors. The game's pictures, texts and icons are made invisible by their sizes; its fading, hiding and counting go on and are read each tick. Drawn under the game's other 2D in play, on top in the vendors. Two settings: HUD, and HUD at the screen's edges (off for OpenRAC's Centre). Default with Classic stays native.
- An icon without a Native+ picture stays the game's. On PAL and v2.00 the small "+N bolts" panel stays the game's (its data is not located there), and so does the multiplier if its text is not found.
- This branch holds PR 35 and PR 36, with the three shops of dev.8.
- Tested: UBSan mock on all three discs (hide, restore, fades, sizes, low ammo, missing icon), layout and words tests, renders, Windows build. Never run in the game. glawks to check: a vendor, a scene, pausing, low ammo, spending bolts, a new health total, changing weapons, and 4:3.

## 2027-01-02 — 0.3.3-dev.8 The weapon shop, the mod vendor and the ship shop

- glawks asked for the other three vendors like the armour vendor. Their shell sprites (0x67-0x6A, 0x79-0x7B, 0x7C-0x7F) are hidden; Native+ draws the frames and every text (`vendor_shell.h`, `sync_shop`, `draw_shop`). Icons, models, bolts, raritanium and the controller stay the game's. Default with Classic stays native.
- The selected item's box is a lighter shade of the theme: in the weapon and mod shops through the `Item_VersionColor` hook, in the ship shop by drawing the box and the icons again after the game's list (`mark_ship_item`).
- Includes 0.3.3-dev.7 (PR 36). The bolt counter and the ammo panel over the vendors are not part of this (HUD, 0.3.3-dev.9).
- Tested: UBSan mock (buying, ammo count, maxed out, too poor, question, leaving), words and layout tests, renders over glawks's captures, Windows tests. Never run in the game. glawks to check: name, price and buying in each shop, the ammo count, the platinum bolts beside both mod lines, the ship icons in the lighter box.

## 2027-01-02 — 0.3.3-dev.7 Bought weapon mods on the Weapons page

- glawks: the rows of bought mods (Shock, Acid, Lock On) still had the game's look. The game's two sprites (+0x400, +0x44C) are hidden and its names blanked; Native+ draws each row in the theme (`classic_weapons::mod_row`). A weapon without mods has no rows, as in the game.
- Which rows there are comes from the game's own draw: it looks up a mod's name (0x31CE to 0x31D0) only for a row it draws (`weapon_mod_text`). So no mod flags are read, and custom weapons work the same way.
- The icon box was empty because the game draws the mod's icon in the colour of the last weapon in the grid, which Native+ makes see-through. Native+ now draws the upscaled icon, or lets the game's own show until that is ready.
- Tested: UBSan mock (each mod, two, none, icon ready or not, both page looks, leaving the page), words and layout tests, renders, Windows tests. Never run in the game. glawks to check: a weapon with one, two and no mods, and the icons in the boxes.

## 2027-01-02 — 0.3.3-dev.6 The armour's name in the vendor

- glawks, in game: the bottom banner showed a description, and the one of the armour before. Native+ had taken 0x2FD1 on for the names; they are 0xAAD to 0xAB0 (0x3318 to 0x331B on v2.00), and the descriptions start at 0x2FD2. It also blanked those descriptions, which could leave the top banner empty for other armours.
- A name too long for its banner gets smaller instead of running over the screen.
- The branch has dev's PR 34 merged in.
- Tested: UBSan mock with both sets of texts, words and layout tests, Windows tests. glawks to check: name and description for each armour. glawks's capture shows the rest of the page and the lighter box right in game. The log confirms the wrong texts, and shows Slim's station drawn by Native+ through the look, Protection, Helmet and Foot Items steps. Nothing was bought in it yet.
