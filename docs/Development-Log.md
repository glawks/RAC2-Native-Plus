# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-31 — 0.3.2-dev.6 The tier borders of Slim's Endgame

- glawks on dev.5: Endgame's Platinum colour is right in the Weapons menu, Hyper is not. Endgame (1.0.25, `outlines.h`) keeps the icon's colour and draws a 1.5 pixel border round it in the tier's colour for Hyper, Seraph, Quantum and Experimental, with the game's own sprites. Native+ hides the native icon, and the border went with it.
- `draw_icon` draws that border from the upscaled icon's shape, on Weapons, the Quick Select grid and the wheel. Endgame gives no other mod the tier, so it is read from the weapon's name ("Platinum Hyper Tetrabomb Gun"), only with Endgame loaded. Its four colours are copied from its source and must follow if Slim changes them.
- dev.5's question for the colours could make Endgame draw outside the game's own drawing; `NoWeaponsIcon` prevents that.
- Tested: UBSan mock (the four tiers, later tiers, no Endgame, both load orders, the wheel and grid), words and layout tests, Windows cross-build. Never run in the game. glawks to check: a Hyper weapon on Weapons and Quick Select, and a Carbonox one, which has a solid colour and no border.

## 2026-12-31 — 0.3.2-dev.5 Weapon icons keep their own colours

- glawks: Native+'s recolour of the icons clashes with Slim's Endgame and NG++, and the game colours its own (blue, gold). On the Weapons page Native+ turned every blue icon and name into the theme's colour, Platinum Weapons' pale blue too. Now icons and names are never recoloured, only upscaled. The XP bars still follow the theme.
- A second fault, found in the source of NG++ and Slim's Platinum Weapons (Endgame's was not read): with Native+, all three take `Item_Colors`, and the mod loaded last has the last word. With NG++ or Platinum Weapons after Native+, the upscaled icon had the game's colour instead of theirs. `refresh_item_colours` asks the game's function through every mod's hook, once a tick, for Weapons and the Quick Select grid. The wheel already read the final colour.
- Tested: UBSan mock (every theme, a colour mod loaded before and after Native+, a cycling colour, no OpenRAC entry), words and layout tests, Windows cross-build. Never run in the game or with the real mods. glawks to check: Weapons and Quick Select with each mod, in both load orders; the log says "icon colours: asked with every mod's hook".

## 2026-12-31 — 0.3.2-dev.4 The title's time-out and doubled hints

- glawks: the title timed out with a mod menu open; the menu stayed over "Press START", and after closing it the keyboard's Start did nothing. Without a button for 1800 ticks the game leaves its menu mode, but its menu system keeps the page. Native+ now draws at the title only in the menu mode (3). After closing it, `title_start_press` still took the Start out of Enter and clicks (a controller's Start worked, as glawks found); it now needs a menu mode too. Before closing it, OpenRAC keeps the whole pad for the page, so `leave_timed_out_page` puts the page back to its parent.
- glawks: "Select" over "Toggle" and "Back" over "Exit" in Mods. After a level, OpenRAC leaves the 16:9 page's own hints in the prompt bar (`hints_cleared` in its options.c is not reset), and Native+ drew both. Its own page there now only draws its own. Other mods' pages can still say "Toggle" and "Exit" then.
- The mock used mode 2 for the title, which hid the first fault. Causes read from the game's and OpenRAC's code and glawks's log.
- Tested: UBSan mock (time-out from the main menu and a mod page, Start, reopening, the stale hints), words and layout tests, Windows cross-build. Never run in the game. glawks to check: leave Mods open until it times out, then Start; and Mods after quitting from a level.

## 2026-12-31 — 0.3.2-dev.3 Frames close on the game's fill

- glawks's capture of Dead Aim's settings on the title screen: the prompt box's fill stopped 25 pixels (of 1440) above its frame and a strip under the title had none. The game's fill ends where its own wide rim begins, which Native+ does not draw. The same picture is used for Video, Keyboard and Mouse and mods' pages, in a level too.
- The banner and the prompt box in `save_shell::submenu` are now that much shorter, so their inner lines sit on the fill's end; the thin gap under the title's inner line is drawn by Native+.
- Tested: the new frame laid over the capture's measured fill edges, UBSan mock, words and layout tests, Windows cross-build. Never run in the game. glawks to check: those pages at the title and in a level.

## 2026-12-30 — 0.3.2-dev.2 No flash of the game's menu when a page opens

- glawks: some menus are hidden quicker than others. In the code every page had one tick of the game's own art: the game draws a page the tick it is entered, before `on_frame` runs. The Help and Specials sub-pages, Keyboard and Mouse, Video, Save and Load took longer, because they share one picture set that was redrawn on opening (16 to 19 ms).
- `hide_first_draw` now hides a page's widgets the tick before it is entered, and behind a question or message, and the page's own code takes over after that. A page that stays native is remembered and only blank for its first tick once per load. The Help Log's text loader is left alone, as it hides itself. The quit question is taken in the pad read, before its first draw.
- A thread draws the 13 window picture sets once at load, as runs in memory; opening a page only uploads them (`start_window_art`).
- Tested: UBSan mock (17 page openings tick by tick, memory the same afterwards, the question, the picture sets), words and layout tests, Windows cross-build. Never run in the game. glawks to check: every menu for a flash on opening, going back and after the quit question, and that no page stays blank.
