# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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

## 2026-12-31 — 0.3.3-dev.1 Monsterpedia's arrows without squares

- glawks: a blank square by prev/next on Monsterpedia cut out part of the screen. The window had two square openings for the game's own arrows; the level showed through them and they cut into the name bar's border.
- The openings are gone. Native+ draws the two arrows in the theme's colour at the same places; when they show, pulse and turn white (held) follows the game's own code (`monsterpedia_page_draw` in rac2-decomp).
- Tested: UBSan mock (both arrows, last and unmet monster, held left and right), words and layout tests, a render, Windows cross-build. Never run in the game. glawks to check: Monsterpedia's arrows, also at the first and last monster. Waits in dev for a later release, as glawks asked.

## 2026-12-31 — 0.3.2 Fourth public release

- glawks asked for the release. The code is 0.3.2-dev.9's; only the version, the README's "Works with" and docs/releases/v0.3.2.md are new. The stable OpenRAC is still 1.2.0.
- Confirmed in game by glawks on v1.01 with the dev build: no flash when a page opens, WASD, the title's time-out and hints, the frames, the Challenge Mode question, Endgame's border on Weapons, NG++'s colours, Quick Select.
- Not confirmed: mouse clicks on the title's Mods pages and on the Challenge Mode answers, v2.00 and PAL, the stable OpenRAC, Linux and macOS.
- Tested: UBSan mock, words and layout tests; the workflow builds the five platforms.
