# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2027-01-02 — 0.3.3-dev.6 The armour's name in the vendor

- glawks, in game: the bottom banner showed a description, and the one of the armour before. Native+ had taken 0x2FD1 on for the names; they are 0xAAD to 0xAB0 (0x3318 to 0x331B on v2.00), and the descriptions start at 0x2FD2. It also blanked those descriptions, which could leave the top banner empty for other armours.
- A name too long for its banner gets smaller instead of running over the screen.
- The branch has dev's PR 34 merged in.
- Tested: UBSan mock with both sets of texts, words and layout tests, Windows tests. glawks to check: name and description for each armour. glawks's capture shows the rest of the page and the lighter box right in game. The log confirms the wrong texts, and shows Slim's station drawn by Native+ through the look, Protection, Helmet and Foot Items steps. Nothing was bought in it yet.

## 2027-01-02 — 0.3.3-dev.5 A lighter box behind the selected armour

- glawks: the box behind the selected armour should be a lighter shade of the theme, not dark blue. The game has that blue in its code and draws the box only for a row with a price, so Native+ draws the box itself after the last text that needs the price and takes the price out of the row until the icons are drawn (`draw_armour_highlight`).
- The price is back at the game's next text, or at the end of the tick, before the game's next update can sell anything. The rim keeps the game's yellow pulse.
- Slim's stations still have the dark blue: his mod draws it with a fixed colour. He needs to add one function to his service; glawks has the text for him.
- Tested: UBSan mock (shop, question, too poor, nothing to buy, price restored each time), renders, Windows tests. Never run in the game. glawks to check: the box in a few colours, and that buying still costs the full price.

## 2027-01-02 — 0.3.3-dev.4 Slim's Cosmetics Stations in Native+'s colours

- Slim's Model Swap Framework 3.7.0 has a service for his stations, made to glawks's list. Native+ reads what the page shows and claims it every tick (`cosmetics_station.h`, `sync_station`); he then leaves out his frames, texts and colour grid and fills the strip and the model's window with the theme's colour. His icons and input and the game's model stay.
- `vendor_shell::station` covers the edges of his two boxes and opens only inside them; a test holds both. The description scrolls at his pace. L1 and R1 are dim at the ends, as his are.
- His own page stays: Default with Classic, his mod before 3.7.0, a page not up, a prompt Native+ cannot draw, and the ship's Omniwrench menus (he draws those on the vendor's own screen and they cannot be claimed). While a station is open the vendor of 0.3.3-dev.3 steps aside.
- Tested: UBSan mock with a fake service, struct layout against his header, renders, Windows tests. Never run in the game or with his mod. glawks to check: tabs, the grid, picking a look, the Helmet step, leaving, then a real armour vendor.

## 2027-01-02 — 0.3.3-dev.3 The armour vendor in Native+'s colours

- glawks asked for the default armour vendor as Native+. The game's four shell sprites (0x75-0x78) are hidden while it is open; Native+ draws Default's frames and every text (`vendor_shell.h`, `sync_armour_vendor`). Icons, highlight, model, bolt and buttons stay the game's. Default with Classic stays native, as on the other redrawn pages.
- The theme's fill has to lie under the icons and the model, so it goes in as plain boxes (`DrawFramebufferRect`, the level's own copy) when the game looks up the page's first text. If another mod answers that text first, the game's two dark fills come back.
- Slim's Cosmetics Stations open this same vendor with rows that have no price; those are left alone.
- Tested: UBSan mock (opening, buying, too poor, nothing to buy, a mod's rows, closing), words and layout tests, renders, Windows cross-build. Never run in the game. glawks to check: the vendor on v1.01 in any colour but Classic, buying, and leaving it.

## 2026-12-31 — 0.3.3-dev.2 Bolt totals past 9,999,999 on Save and Load

- glawks: Native+ showed 9,999,999 on slots where OpenRAC shows 87.4M and 98.3M. Native+ had copied the game's own cap for the slot texts.
- Past 9,999,999 a slot now shows millions cut to a tenth, as OpenRAC does (`bolt_totals.h`), up to 2147.4M. Smaller totals are unchanged. French, German, Spanish and Italian write a comma ("87,4M"). The saves were never affected, only the display.
- Tested: UBSan mock (9,999,999, 10.0M, 87.4M, 98.3M and the largest total), words and layout tests, Windows cross-build. Never run in the game. glawks to check: the same four saves on Load, and the Save page.
