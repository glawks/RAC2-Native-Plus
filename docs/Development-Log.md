# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2027-01-02 — 0.3.3-dev.3 The armour vendor in Native+'s colours

- glawks asked for the default armour vendor as Native+. The game's four shell sprites (0x75-0x78) are hidden while it is open; Native+ draws Default's frames and every text (`vendor_shell.h`, `sync_armour_vendor`). Icons, highlight, model, bolt and buttons stay the game's. Default with Classic stays native, as on the other redrawn pages.
- The theme's fill has to lie under the icons and the model, so it goes in as plain boxes (`DrawFramebufferRect`, the level's own copy) when the game looks up the page's first text. If another mod answers that text first, the game's two dark fills come back.
- Slim's Cosmetics Stations open this same vendor and, in his next version, draw over it. Rows without a price are taken for such a page and left alone; his new version has not been read yet.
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

## 2026-12-31 — 0.3.2-dev.9 Endgame's names can be read

- glawks on dev.8: still no border; the log said "tier borders: 0". A mod's own texts (`guest_text`) lie in the port's string literals (0xE0100000 to 0xE01FFFFF). Native+ only read text from the game's memory and the port's statics, so Endgame's "Platinum Hyper Heavy Lancer" came back empty. `text_range` allows reading text there, for every page.
- The mock kept such texts in the game's memory, which hid this in dev.6 and dev.8. They now lie where OpenRAC puts them: with dev.8's reading the border test fails, with this one it passes.
- glawks's Endgame is the release v1.1.0-EARLY, which calls itself 1.0.20; its code was read for this. The log line "tier borders" now lists the name Native+ gets for each weapon, or the address it could not read.
- Tested: UBSan mock, words and layout tests, Windows cross-build. dev.8's steady name is confirmed by glawks's log. The border has never been seen in the game. glawks to check: Hyper on Weapons and Quick Select.
