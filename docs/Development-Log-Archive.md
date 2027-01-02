# Native+ development log archive

Older entries, newest first. Read only when a task needs this history.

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

## 2026-12-29 — 0.3.2-dev.1 Mouse and WASD on the title's Mods pages

- glawks got stuck in the title's Mods page on 0.3.1, and the menus were wrong after leaving it until a restart. Found by reading: with the rows drawn by Native+, OpenRAC's mouse finds none, so a click anywhere pressed Cross on the selected row (in a mod's settings, its first setting). Native+'s own page there also ignored WASD and the left stick.
- `page_rows_mouse` takes the mouse on every page whose rows Native+ draws for OpenRAC, in a level too (Video, Keyboard and Mouse). Native+'s own page takes the cursor at once; the others only take the D-pad, so the selection walks to the row, then a click confirms it. A click beside the rows does nothing.
- Not found yet: what left the menus wrong afterwards. It needs a log or a picture.
- Tested: UBSan mock (click, hover, text rows, binding a key, giving up), words and layout tests, Windows cross-build. Never run in the game. glawks to check: mouse, WASD and stick in the title's Mods pages, Video, and Keyboard and Mouse in a level.

## 2026-12-29 — 0.3.1 Third public release

- glawks asked for the release ("works great"). The code is 0.3.1-dev.7's; only the version, the README (what needs OpenRAC's dev build) and docs/releases/v0.3.1.md are new.
- The stable OpenRAC is still 1.2.0, interface 1.42. Checked in the source, not in the game: every 1.43 call goes through the size checks of src/port_menus.h, and the title phase falls back to the pause menu's alone.
- Confirmed in game by glawks on v1.01 with the dev build: Video, Keyboard and Mouse, Dead Aim's menu, the title screen. Not yet: v2.00 and PAL, the stable OpenRAC, Linux and macOS.
- Tested: UBSan mock, words and layout tests; the workflow builds the five platforms. GitHub had no Arm Mac free, so both Mac builds now run on Intel Macs, where the Arm build's tests cannot run.

## 2026-12-28 — 0.3.1-dev.7 Enter and clicks open the title's menus

- glawks on dev.6: on the title's main menu, Enter and a click went back to "Press START"; the controller worked. OpenRAC's keyboard and mouse presses Start with Cross at the title when the game prints fewer than three texts (`confirm_presses_start`), and Native+ blanks them. Start closes the menu.
- `title_start_press` leaves out a Start that comes with Cross on the title's themed pages and while the next one comes in, until it is let go. A controller's Start alone, and "Press START" itself, are as before.
- Tested: UBSan mock (Enter, a click, a page change, Start alone, "Press START"), words and layout tests, Windows cross-build. glawks to check: each title page by Enter and by click, and "Press START" with both.

## 2026-12-28 — 0.3.1-dev.6 The title's main menu, Options and Save hints

- glawks's log of dev.5: the main menu and Options stayed native because of one row each (Mods 0x7E80, Planets 0x7F01). OpenRAC answers for its own rows above the text hook, so the hook's original does not know them. `shown_game_text` asks the game's lookup itself (00288FB8 by address), which also gives "Video" instead of the disc's "16:9".
- Save after New Game: its three hints are not in a text label ("labels none"). Their buttons are known from the page's update function (002DD400), so Native+ writes them itself. The log no longer repeats two lines each frame there.
- The mock now keeps OpenRAC's own rows out of the hook's original, as the game does; dev.5's did not, which hid the fault.
- Tested: UBSan mock, words and layout tests, Windows cross-build. Confirmed by glawks's log of dev.5: Video, Planets, Mods, Load, Progressive Scan, Vibration and Subtitles are found and drawn. glawks to check: main menu, Options, Save after New Game, and quitting from the pause menu.

## 2026-12-28 — 0.3.1-dev.5 The title screen's menus and the quit question

- glawks: replace the extra screens too, now that the game supports it. OpenRAC's `OPENRAC_OVERLAY_TITLE` lets Native+ draw there: the title's main menu, Options, Vibration, Subtitles, Progressive Scan, Video, mods' pages, Save and Load use the frames of the pause menu (`sync_title`). On a stable OpenRAC without it, the title stays native.
- "Are you sure you want to quit your current game?" is a Native+ window (`sync_question`). The game's box is held back by its own timer (g_modal_state +0x7C), which runs out by itself.
- Mouse and WASD work on the new pages. Still the game's font: the names on Planets and another mod's footer or question, which OpenRAC prints itself. The memory card messages stay native.
- Tested: UBSan mock (every page, mouse, stick, refusals, an OpenRAC without the title phase), words and layout tests, Windows cross-build. Never run in the game. glawks to check: each title page by keyboard, mouse and controller, Save after New Game with its three hints, starting and loading a game, and quitting from the pause menu.

## 2026-12-28 — 0.3.1-dev.4 WASD moves through Keyboard and Mouse

- glawks: WASD does not move through the Keyboard and Mouse menu. The movement keys are the left stick, and OpenRAC's pages for mods only take the D-pad; the game's own pages take both.
- Native+ now turns the stick into D-pad presses there (`mod_page_stick`), on its own pages and on other mods' pages opened from the pause menu too. A controller's left stick gains the same. A key held as the page opens, or pressed to bind it, moves nothing until it is let go.
- Tested: UBSan mock (the four directions, repeat, binding a key, another mod's page, Camera left alone) and Windows cross-build. Never run in the game. glawks to check: WASD in Keyboard and Mouse and in Native+'s Mods pages, and binding W to an action without the cursor moving.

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

## 2026-12-27 — 0.2.1-dev.4 USA v2.00 support joins dev

- glawks on v2.00 with ntsc2.1: "fit fine". Icons and backgrounds flickered at 100% scale, 1 sample and V-Sync on, not at 200%, 8 samples and adaptive V-Sync, and not without mods. It also happens on v1.01 with anti-aliasing off (glawks).
- Read in OpenRAC (23d4346), not measured: a menu tick with no world draws its 2D once and keeps that picture for the frames between ticks (scene_frame.cpp, TickPicture::Overdraw). With 1 sample the mods' overlay is drawn into that same picture, so see-through art adds up until the next tick. With 2 or more samples each frame starts from a clean resolved copy. It is not specific to v2.00, and the overlay call does not say which case it is in, so the fix belongs in OpenRAC. The README names the way round it.
- Only the version, README and log changed since ntsc2.1.
- Tested: UBSan mock and both layout tests. glawks to check in game: v1.01 and PAL once more.

## 2026-12-27 — 0.2.1-ntsc2.1 USA v2.00 (Greatest Hits) test build (own branch, not dev)

- glawks has a v2.00 copy to test with. `src/ntsc2_layout.hpp` translates the v1.01 addresses, menu offsets and text numbers for it, as pal_layout.hpp does for PAL; both now fill one `DiscLayout` (`src/disc_layout.hpp`), so a page asks the disc instead of asking "is it PAL". Sources: rac2-decomp src/us2 and config/us2, and OpenRAC's rac2-ntsc2 tables.
- v2.00 keeps v1.01's picture height, Options rows, Movies rows and month-first date. Like PAL it right-aligns one bolt number in save slots and titles the Ship page "Ship". Its Weapons page has no mark labels.
- tools/verify_release.py now expects the three discs in the manifest; it would have refused a release with PAL.
- Tested: UBSan mock (NTSC v1.01, and v2.00's lookups), PAL and v2.00 layout tests, 160 menu fields against rac2-decomp's v2.00 structs, and the callback spacing on all 27 levels. No v2.00 page has been drawn yet. glawks to check in game: every pause page on v2.00, then v1.01 and PAL once more.

## 2026-12-27 — 0.2.1-dev.3 PAL support joins dev

- glawks: "okay pal looks good now", after pal.3. pal.1 to pal.3 are merged with dev.1 (OpenRAC's menu rows) and dev.2 (Proto).
- On PAL, Proto's pages take PAL's height as Default's do, apart from its own pause menu. OpenRAC's rows come with places on the real picture, so they are set back into the NTSC layout before drawing. The README names the PAL disc.
- Tested: UBSan mock (NTSC, PAL height and mouse under Proto), PAL layout test, real-SDK clang check, and the replayed PAL log in all three themes. glawks to check in game: Proto on PAL, and once more NTSC. OpenRAC's rows on PAL wait for its new SDK.

## 2026-12-27 — 0.2.1-pal.3 PAL menus back to full speed (own branch, not dev)

- glawks: PAL runs at 144 fps, but under 20 in every menu with Native+ (pal.2's log). Native+ checks each menu widget by its NTSC function name when its address does not match. PAL has none of those names, and OpenRAC walks its whole function table for a name it lacks: 6 to 34 times a frame.
- PAL now goes by the address table alone (`game_function`). NTSC is unchanged.
- Tested: the replayed PAL log with a function table about as large as OpenRAC's took 4 to 24 ms a frame before and under 0.05 ms after, with the same pages in all three themes; UBSan mock with a check that PAL asks for no name. glawks to check in game: the frame rate in every menu.

## 2026-12-27 — 0.2.1-pal.2 PAL pages at PAL's height (own branch, not dev)

- glawks: many pal.1 pages looked slightly off, with captures of the game's own PAL pages. Measured against their NTSC captures of 16 pages, PAL has the same layout but 92.3% as tall (its picture is 448 lines, NTSC's 416). Pages over the game's art, and all of the Default theme, are now drawn through `pal_down()`; the mouse uses `pal_pointer()`, and grids use the 448-line picture. Native+ and Beta's own list pages keep their size.
- PAL's Ship page is titled "Ship", not "Ship Help".
- Tested: UBSan mock (NTSC, and the PAL height), and the replayed PAL log drawn over glawks's captures: the frames lie on the game's on every page shown. glawks to check in game: every page again, mouse on Weapons, Gadgets, Items and Quick Select, and the pages without a capture (first pause menu, Special, Options and its pages).

## 2026-12-26 — 0.2.1-pal.1 English PAL test build (own branch, not dev)

- glawks chose to start PAL now, English only. The code keeps the NTSC v1.01 addresses, menu offsets and text numbers; on the PAL disc `src/pal_layout.hpp` translates them (`exe_address`, `relocate`, `menu_object`, `disc_text`, `level_function`). NTSC takes the old path. Another PAL language leaves the menus the game's own.
- PAL differences handled: Options has no Subtitles row, Movies shows three rows, save slots right-align one bolt number and put the day first.
- PAL's sound mode was shown the wrong way round, so it is corrected there. The NTSC decomp has the same logic, so NTSC's Mono/Stereo is probably swapped too; left alone until glawks checks it.
- Tested: UBSan mock on NTSC, tests/pal_layout_test.cpp, and a replay of glawks's PAL menu log (Oozla, not committed: game data) in which every pause page takes the theme and is restored on leaving. That replay does not show positions on screen. glawks to check in game: every pause page, on several planets.

## 2026-12-26 — 0.2.1-dev.2 Beta is now Proto, and only its pause menu differs

- glawks: the prototype's pages match the final game except the main pause menu, so Beta's other pages should be Default's; and Proto is the more accurate name. This replaces the per-page Beta design of dev.119 to dev.121 (src/beta_shell.h, its slot borders and panel frame are removed).
- Under Proto every page but the pause menu goes through Default's code (default_pages()): frames, rows, mouse areas, colour bars. With Classic those pages are the game's own, and the Mods row opens the Native+ hub; the extra Native+ row in Options is only in the Native+ theme.
- The saved setting is still "beta", so an existing choice is kept. The page windows are one set again, made once at load.
- Tested: UBSan mock (Proto and Default draw the same Options and Camera pages, Classic leaves them to the game, pause menu rows and mouse), real-SDK clang check. glawks to check in game: Proto in Classic and in a colour, the way from the pause menu into each page and back, switching themes on the Appearance page.

## 2026-12-26 — 0.2.1-dev.1 Ready for OpenRAC's menu rows; Video host patch removed

- glawks: build against OpenRAC pull request 1533 (read at b8a80d6d, not merged) and remove the patch file. The host patch, the code that looked for it, its tests and its docs are gone.
- src/port_menus.h wraps the new calls. Video and Keyboard and mouse get their rows in the Native+ font, saves get the "MODS" label in the theme's colour. The rows are taken only while Native+ draws that page, so OpenRAC draws them everywhere else.
- The mod browser can change switches, choices and numbers of other mods. Text, key bindings and locked settings stay read-only. A mod that does not listen for changes has them from the next start; the page says so and shows the new value.
- With SDK 1.42 (sdk.lock) all of this compiles to "not available" and nothing changes in game. When OpenRAC releases the calls: raise sdk.lock, then check them. A build against the newer SDK needs that OpenRAC or later.
- Tested: UBSan mock (rows, scrolling, another mod holding them, save label, every setting type, refusals, an older OpenRAC), clang check against SDK 1.42.0 and against their branch, pages rendered. Never run in the game. glawks to check once the new SDK is out: Video and Keyboard and mouse in each theme, the save label, changing another mod's setting and restarting.

## 2026-12-25 — 0.2.0 First public release, five platforms

- glawks asked for a public release for feedback, with builds for Windows, Linux x86_64 and aarch64, macOS arm64 and x86_64 as in his other mods. .github/workflows/build-and-release.yml builds and tests each, joins them into one ZIP and, on a vX.Y.Z tag, publishes them with SHA256SUMS and attestations. tools/verify_release.py checks versions, notices and hashes first.
- .gitattributes checks text out with LF everywhere, and the font notices are copied byte for byte: package_mod.py --merge refuses a file that differs between platforms. Licence notices are now named LICENSE-*, the names that tool packs, and CMake places them (build.ps1 no longer does).
- Linux and macOS: the PLKSR weights are inside the library (.incbin) instead of read from the build folder, and the icon worker runs at low priority as on Windows. NATIVEPLUS_REQUIRE_ALL stops a release build that lacks PLKSR or a font. The menus are otherwise dev.130's.
- The old README is docs/Development-Notes.md; README.md is now for players.
- glawks's first 0.2.0 log: Specials (2 of 6 icons missing) and Help (7 of 7) stayed the game's own pages, because PLKSR had not reached their icons yet. Those rows now get a quick xBRZ Detail icon in the first ticks, and PLKSR's replaces it when ready ("page stand-in" in the log). The mock menu suite now also runs with real xBRZ and Potrace in ctest on Linux.
- Tested: UBSan mock, Linux x86_64 build with ctest and packaging, the .incbin data read back byte for byte. The other platforms are built by the workflow. glawks to check in game: Help and Specials soon after starting with the runtime-icons cache folder removed, the Windows ZIP from the workflow, including PLKSR icons and the dev.129 and dev.130 save pages. Linux and macOS have not been run in the game.

## 2026-12-24 — 0.1.0-dev.130 Save slot text in the Native+ font

- glawks asked for the text inside the save slots in the Native+ font, with the icons kept. Time, count, bolts, date and "EMPTY" on Save, Load and the overwrite question are now Native+'s, at the game's own places (layout words from 001ABBF0, rows from 00139410).
- The game still draws its slots, so its icons stay. Its texts are blanked through their five sprintf formats (001ABC28, 001ABAF0, 001ABB20, 001ABC38, 001ABC48) and the text id 0x2F14, and put back on leaving. If a format or value cannot be read, all four slots stay the game's ("slot texts kept" in the log).
- The "MODS" label is OpenRAC's own drawing and stays as it is.
- Tested: UBSan mock (each number range, empty slots, loading, restore, an unknown format), real-SDK clang check, rendered beside glawks's capture. glawks to check in game: the values match the game's, their place beside the icons, and Save and Load after leaving and coming back.

## 2026-12-24 — 0.1.0-dev.129 Yes and No on the overwrite question, clean slot corners

- glawks's dev.128 captures: the overwrite question had no buttons, and each save slot's frame stuck out at its top right corner. The rest of the page looked right.
- The game keeps the answers in a widget of their own (menu_draw_item_side_icons, 002C9B88: texts 4412 and 4408), not in the question's text as dev.128 assumed, so its fill covered them. Native+ now reads them there. If one cannot be read, the whole question stays the game's.
- The slot frame's picture ran on a few pixels under the line above the first slot, and is drawn four times. It now ends at the frame. Closed windows are painted under the rims, which removes a thin blue line at their left edge.
- Tested: UBSan mock (answers from the widget, an unreadable answer), real-SDK clang check, Default and Beta rendered. glawks to check in game: Yes and No with keyboard and controller, and the slots' corners on Save and Load.

## 2026-12-24 — 0.1.0-dev.128 The last blue parts of Save, Load and Specials

- glawks's dev.127 captures (Custom orange): the pages take the theme now, but the overwrite question was still wholly the game's, "Saving/Loading Data" and the list scroll boxes were blue, and Save's windows showed two shades. The overwrite question's slot list has no update function, so shell_page() did not know it; it now goes by the question box (002DBB78/002DBC10).
- Windows in a fixed native colour are closed by an opaque fill over the opening (Snapshot::fills), and Native+ draws what was in them: the question with its Yes/No buttons, the message, the place name, the scroll arrows. A Save window whose text cannot be read stays open. The memory card is cropped to its outline, without its blue square.
- An empty picture window (locked short cut or movie, skill point not earned) gets the theme's fill; a picture is never covered. The rule under the Specials title no longer pokes through the frame's corner.
- Tested: UBSan mock (question, message, names, unreadable texts, picture on and off), real-SDK clang check, Default and Beta rendered over the captures. glawks to check in game: overwrite (Yes and No), save and load messages, place names per slot, Skill Points and Short Cuts while scrolling. The slots' own text and the "MODS" label stay in the game's font.

## 2026-12-24 — 0.1.0-dev.127 Skill Points, Cheats, Save and Load get the theme

- glawks's dev.126 log and captures (Default, Custom colour): these four pages opened in the game's own frame. The log also shows Keyboard and mouse and Video refused for the same reason as Save and Load.
- Save, Load, Keyboard and mouse, Video: two hint switches of the game's prompt bar (+0x298, +0x29C) are never set and hold 0xCDCDCDCD. The game reads that as on; Native+ took it for a broken bar. It now reads them as the game does.
- Skill Points and Cheats: the shared text "Skill Points" (0x2E10) could not be read as plain ASCII, and one unreadable text refused the whole page. page_text() now skips such bytes, falls back to the English words, and logs the bytes once ("Native+ page text"). The exact bytes are not known yet.
- Tested: UBSan mock (unset switches, odd and unreadable texts, a skill point not earned), real-SDK clang check. glawks to check in game: all six pages take the theme and leave cleanly, the slot highlight on Save and Load, the preview and help text on Skill Points, and the "page text" and "menu window" log lines.

## 2026-12-24 — 0.1.0-dev.126 Works with Custom Weapon Framework's pages

- glawks: Native+ draws weapon icons over the framework's page 2 and its frame covers the page label. Native+ now reads the framework's service (copy of its header in src/openrac-weapons/service.h). On a custom page, page 1's icons are dropped and the framework's own show. Older frameworks are recognised by their borrowed item 33.
- With framework 0.63.0 or later, Native+ claims the page label and draws it in the title bar ("1/2 > RT", "LT < 2/2") on Weapons and Quick Select, in every pause theme. When Native+ does not draw that title, the framework keeps its label. The framework itself now puts the level in weapon names ("Blaster V3").
- Tested: UBSan mock (page 2, claim and release, native title), real-SDK clang check, both pages rendered. glawks to check with both new builds: paging back and forth on Weapons and Quick Select, icons on each page, the label in Default and Beta, and Native+ without the framework.

## 2026-12-24 — 0.1.0-dev.125 Upscaled icons on the Quick Select wheel

- glawks sent a dev.124 capture: wheel icons blurry beside the sharp grid, icons not central, full bars on empty slots. The wheel was replaced all or nothing, so one custom weapon (its icon key, 61520 up, is not on the disc) left all eight native. Each icon is now hidden by its own colour's alpha, which the game keeps; a custom weapon's stays the game's by itself.
- Wheel icons sit in the middle of their slots at the grid's size (30 HUD px). Grid icons on Quick Select, Gadgets and Items are centred across on their slot frame (about 1 px left). A grid with one item in several cells (Custom Weapon Framework's page 2) keeps the game's icons.
- The bars are XP bars; the game sets an empty wheel slot's to 100 of 100. Its fill is now see-through on the Quick Select page. The "Page 1/2" label is Custom Weapon Framework's overlay text (menu_pages.hpp, draw, centre 256, y 18), not ours.
- Tested: UBSan mock (mixed wheel, restore on leaving, setting off, shared colour, empty bars), real-SDK clang check. glawks to check in game: the wheel with and without a custom weapon, assigning and clearing slots, empty slots' bars, the framework's page 2, and leaving Quick Select.

## 2026-12-24 — 0.1.0-dev.124 The Native+ pause theme in the same frames

- glawks asked for one angled design on every page. The Native+ pause theme still had its own small boxes, and left Help, Specials, their sub-pages, Keyboard and mouse, Video, Save and Load to the game. It now uses Default's frames, pointed rows and page windows everywhere, in Classic too (themed_pages()).
- It keeps its own pause list, its scrolling Options list with the extra Native+ entry, and a Select/Back bar along the bottom (plus_footer). Help and Specials show the game's icons beside the rows. Camera, Sound, Controller, HelpDesk and Subtitles use the game's wording and row positions, as in Default; pointer_row follows. Custom's frames are made for it as well.
- Tested: UBSan mock (mouse rows on Help, Specials, Options and submenus), real-SDK clang check, every page rendered in Classic and Violet, the pause list and four pages in Custom. Default and Beta renders match dev.123 pixel for pixel. glawks to check with the Native+ theme: Help, Specials, Save and Load open and close cleanly (Classic first), the mouse on every list, and switching between the three themes in game.

## 2026-12-24 — 0.1.0-dev.123 One frame design across the Default theme

- glawks asked for a last look at Default: every page should share the first pause menu's angled design. Renders of all pages showed three kinds of pop-up frame, see-through square panels on Options, plain boxes on the Mods pages, and solid slabs on Movies, Skill Points, Save, Gadgets and Quick Select.
- classic_weapons.h now has one Frame: twin (outer rim, dark line, inner line, 45-degree cuts) for windows that stand alone, rim and view for windows inside a page. New src/popup_shell.h gives Camera, Sound, Controller, HelpDesk, Subtitles, Keyboard and mouse, Video, Cheats, Random Stuff, First Person Mode and the Controller help page the same banner, body and notched prompt box. Options, Help and Specials panels use the same rim and are as solid as the rest.
- The Mods pages and the Native+ hub use those frames and pointed rows in Default (any colourway, Custom's art is made for them too). Rows moved a little; pointer_row follows. Frames' dark line is the palette's shadow colour. The Beta and Native+ pause themes are unchanged.
- Tested: UBSan mock, real-SDK clang check, every page rendered over glawks's captures. glawks to check in game with Default and a colour: the game's old frame showing at a corner or through a panel (Gadgets, Quick Select, Movies, Skill Points, Save), mouse on the Mods and Options rows, and the pictures' edges on the Controller page, Gadgets and Ship Help.

## 2026-12-24 — 0.1.0-dev.122 Custom RGB colourway

- glawks asked for an RGB colour selector. Menu colourway has a sixth value, Custom: Red, Green and Blue bars appear under it on the Appearance page (Left/Right in steps of 5, hold to repeat, mouse drag), and the launcher has custom_red/green/blue (0 to 255). It works with all three pause themes.
- The colour is the border colour; custom_palette() derives fill, shadow and icon colours at the depth of the fixed colourways. Colours under luma 125 are brightened. Custom's pictures are made only when it is used and remade when the colour changes (about 20 ms, spaced out during a drag); a drag or hold saves once, on release.
- Tested: UBSan mock (steps, hold, drag, launcher values, readable palette over the RGB range, 256 picture / 128 MB limits), real-SDK clang check, Appearance and Options rendered in six colours. glawks to check in game: dragging and holding the bars, that the colour is kept after a restart, and Weapons, Gadgets, Items, Quick Select and Help in Custom.

## 2026-12-24 — 0.1.0-dev.121 Pass over every Beta page

- glawks asked for a quick pass over the remaining Beta pages. All were rendered over glawks's captures. Fixed doubled borders in the corners of Skill Points, Movies, Short Cuts and the movie list, Ship Help's lower window, and the Items and Quick Select titles.
- Items: the strip under the picture cut through its border; the border now runs below it. Specials lists: more room between the bottom line of text and the border. Submenu and Options rows: text sits higher, clear of the notch in the Beta bar.
- The mock uses logged text boxes for Weapons/Gadgets Help, Moves and Ship Help too. The Help Log and Skill Points boxes are not in a log yet; the pictures place them by eye.
- Tested: UBSan mock (openings still equal Default's), real-SDK clang check, pages rendered. glawks to check in Beta: the pages above, then the dev.119 list.

## 2026-12-24 — 0.1.0-dev.120 Clean join on Beta's Monsterpedia

- glawks: in the dev.119 picture, Gadgets had floating slot outlines and Monsterpedia overlapping text. Both came from made-up positions in the mock (Back Packs and Foot Items rows, help text box), not from the menu code. The mock now uses the values from glawks's game logs; with them the outlines sit on their slots and the text under the name bar.
- Beta's Monsterpedia had ragged ends on the bar between the upper and lower windows; it is one solid bar now.
- Tested: UBSan mock, real-SDK clang check, both pages rendered over glawks's captures. glawks to check: those two pages in Beta, with the dev.119 list.

## 2026-12-24 — 0.1.0-dev.119 Beta's own windows on every page

- glawks: the Beta theme should carry its style through all menus. New src/beta_shell.h has a Beta window for Weapons, Gadgets, Items, Quick Select, all Help and Specials pages, Keyboard and mouse, Video, Save and Load: thick rim, dark inner line, long top-left and bottom-right cuts with a light stripe, arrowheads beside titles. Chosen rows are a bright bar with dark text. Icons, pictures, bars and native text are untouched.
- Help, Specials, their sub-pages and the four prompt-bar menus were native in Beta; themed_pages() now turns them on, in Classic too. The Help and Specials tabs use the Beta Options layout with the game's icons beside the rows, and the hub uses Beta rows. The Native+ theme is unchanged.
- Only one set of page windows is uploaded (ensure_equipment_art), remade when the pause theme changes, to stay inside the 128 MB picture limit.
- Tested: UBSan mock (openings equal Default's on every page, switching themes), real-SDK clang check, all pages rendered. glawks to check in Beta: every page above in Classic and a colour, readability of bright rows, mouse on Help and Specials, a short pause after switching theme, and that the Default theme looks as before.

## 2026-12-24 — 0.1.0-dev.118 Keyboard and mouse, Video, Save and Load themed

- glawks: these four menus still showed the game's own window. All stand on the game's prompt bar (Camera object gui+0x3D060 for the first two, popup gui+0x3CAA8 for Save and Load). New src/save_shell.h, traced from glawks's captures, holds rims only; every window is an opening. The bar's dark sprites stay under them in the theme's fill colour, its light rims are not drawn, title and button hints are drawn in the Native+ font from the game's live strings. All of it is put back on leaving.
- The rows of Keyboard and mouse and Video stay in the game's font: the port prints them itself and SDK 1.42 gives mods no way to read rows or cursor. Slots, icons, picture, place name, MODS badge and memory card also stay native; the chosen slot's frame is near white (the game's highlight, sprite 0xD6, is hidden).
- Save and Load are found by the slot list widget (draw 002DDA10; update 002DCB58, 002DD400 or 002DCFE8, rac2-decomp addresses, not yet seen in a log). Sprites are sorted into fill and rim by their colour; if none is dark they all stay. Default + Classic and the title screen's Load stay native.
- Tested: UBSan mock (all pages, restore on leaving, bad bar and Native+'s own page untouched), real-SDK clang check, masks laid over the captures. glawks to check: the four pages in a coloured theme, rows readable, KB sub-pages and Yes/No questions, saving over a used slot, and the `Native+ menu window:` log lines.

## 2026-12-24 — 0.1.0-dev.117 Menu cleanup

- Review of every overlay page in dev.115 renders. Panels on the Mods pages, Options and submenus drew their centre more see-through than their edges, a hard step inside the frame: Paint::skin now uses one opacity (91%, like the Weapons panels). Beta row links are their own picture, drawn only on the pause rows that have one below: no slivers in short lists, no stub under the last row.
- The notch above the prompt box is filled on Cheats, Random Stuff, First Person Mode and Controller. Specials lists: thinner selection lane, neighbouring rows 1.5 units further out at size 18. Monsterpedia: stat names raised off the bars, bars inset and in the icon colour where the border already has the light colour (all but Classic). Default Options, Help and Specials: icon boxes stay inside the panel border.
- One key spelling everywhere ([Enter], [Bksp]); "ONE NATIVE ENTRY" removed from the hub; build.ps1 names its ZIP from openrac-mod.json (was fixed at dev.97) and the load log prints the real version (was dev.84); unused outline, equipment_tint and under_registered removed.
- Tested: UBSan mock (new link, notch, opacity and bar asserts), real-SDK clang check, pages rendered at 1920x1080 with the real fonts. build.ps1 was not run (Windows only). glawks to check: all of the above in game, readability of the more solid panels, the ZIP name in dist.

## 2026-12-24 — 0.1.0-dev.116 One shade of fill, joins lined up

- glawks: parts of the overlay show two shades of blue and do not line up. Weapons had a dark inset (palette.shadow, 96%) touching the panel fill, ending in a straight line beside the title plate, and a slanted tooth at the header's lower-left corner. The inset is now fill, the footer inset uses the fill colour, and the preview rail, bottom edge and corners follow the outer rim.
- With the native underlay on, the fill's edges right of and below the grid (x 772..785, y 748..760) are drawn by Native+, where the inset was.
- Gadgets: same tooth removed, divider under the title in line with the top rim. Weapons/Gadgets Help: sloping top rim. Quick Select: hairlines and a saw-tooth around the gadget box. Ship Help: a corner outside the frame.
- Tested: UBSan mock (new: panel and shadow inks never touch on Weapons), real-SDK clang check, all pages rendered. glawks to check: those five pages, above all the Weapons grid's right and bottom edges.

## 2026-12-24 — 0.1.0-dev.115 Smooth diagonal lines

- glawks: diagonal lines are jagged on every overlay menu. Cause: the window masks were hard on/off pixels (768x672, 1649x928 for Weapons) stretched to the screen, and the small cut-corner boxes were stacked one-unit rectangles.
- classic_weapons::Mask now holds 4x4 samples per texture pixel; rgba/resolve turn them into coverage. Where two inks meet, the lower one fills what the upper leaves and runs one pixel under it, so no game picture shows in the seam. Equipment pages draw shadow, panel, trim, light in that order (equipment_layers). Paint::chamfer uses one white cut-corner image (128x128).
- Texture sizes are unchanged because of the 128 MB overlay picture limit (dev.110); the only new picture is the 64 KB chamfer one.
- Tested: UBSan mock (new coverage and seam asserts), real-SDK clang check, before/after of Gadgets, Help Log and Weapons simulated at 2560x1440. glawks to check: diagonals on Weapons, Gadgets, Items, Quick Select, Help and Specials sub-pages, Mods pages and the Beta and themed Pause rows; all page icons still there.

## 2026-12-17 — 0.1.0-dev.114 Weapons page icons for level-5 names

- glawks's dev.113 log: Ultra Megaturret, Ultra Mega Rocket and Mega Decoy were drawn with the game's small icons on the Weapons page (`result=unmatched name`), although their upscaled icons were preloaded (items 41, 27, 17). The page finds a weapon's slot by its shown name, and the name table only knew "Megaturret Glove", "Mega Rocket Cannon" and "Decoy Glove".
- hd_weapons::slot now also knows Megaturret, Mini-Turret, Mega Rocket, Mini-Rocket and Decoy; when a name is still unknown, hd_item_slot falls back to the preload's item-to-slot table.
- Tested: UBSan mock (new name asserts), real-SDK clang check. glawks to check: all 24 `Native+ Runtime icon:` lines say `preloaded cache`, and the three icons look upscaled.

## 2026-12-16 — 0.1.0-dev.113 Specials sub-pages themed

- glawks asked for the Specials sub-menus next. Cheats (DrawUnlockableOptionsMenu), Skill Points (DrawFiveRowProgressMenu + help text + preview) and Movies (menu_draw_extras_page_list + preview) are identified from glawks's dev.95 log; Random Stuff (extras_menu_*), First Person Mode (menu_handle_page_toggle_input / menu_toggle_option_draw), Short Cuts (menu_entry_list_draw) and the Cinematics movie list (movie_list_draw) by rac2-decomp level addresses only, not yet seen in a log.
- New src/specials_shell.h, traced from glawks's 2560x1440 captures. Cheats, Random Stuff and First Person Mode: the popup frame (sprites 0x8B-0x8D, all hidden) becomes a Native+ banner, box and prompt box; Random Stuff keeps its picture through an opening. Skill Points, Movies, Short Cuts: the light rims (0xD9 with 0xDA or 0xDD) are hidden, the dark fills stay under openings for the preview and the scroll arrows; an opaque selection lane covers the game's highlight box.
- Every text is the game's own, blanked by id (row lines and values through their sprintf formats, put back on leaving) and drawn in the Native+ font at the game's places: selected and earned rows in the theme's light colour, locked rows grey, the five-row lists fade their outer rows like the game.
- Tested: UBSan mock (all seven pages, sprites hidden and restored, formats restored, extra widget or missing label stays native), real-SDK clang check, masks previewed over glawks's captures. glawks to check: each sub-page and its frame edges, toggling cheats and First Person Mode, scrolling the lists, the Random Stuff picture, `Native+ Help page:` lines if a page stays native.

## 2026-12-12 — 0.1.0-dev.112 Game frame hidden on Help sub-pages, Monsterpedia bars

- glawks (dev.111): the game's window still shows faintly through the Native+ panels. Cause: the resident sprites' scale (+12) is about 4e-4 in their own units, and hide_help_sprites refused anything under 0.01, so no sprite was ever hidden (the dev.107 "game frame kept" lines). Any finite scale above 0 is now accepted: Controller 0x8C and Ship Help 0xD2/0xD3 rims are hidden for the first time, and Monsterpedia hides all four of its sprites (0xAE/0xAF fills, 0xB0/0xB1 rims).
- With the fills gone the native bars would sit over the scene, so Monsterpedia's bar tracks are opaque (shadow ink) and Native+ draws the four bars on them in the theme's light colour, at the game's widths (stat * 2.44 HUD, at most 244, from g_item_menu_table +16).
- Tested: UBSan mock (all four sprites hidden and restored, small scale accepted, bar widths), real-SDK clang check. glawks to check: nothing of the game's frame behind Monsterpedia, Controller and Ship Help; bars match the stats when paging.

## 2026-12-11 — 0.1.0-dev.111 Monsterpedia bar openings and lower join

- glawks's dev.110 capture: the game's light track rims showed inside the stat bar openings (they sit within the bar's own rect: left x 43-45, right 410.5-414, a band at track top + 12..16 canvas), and its light backdrop showed in the gap under the stats column and the picture.
- The openings now cover only the bar and its dark track (x 45.5..410.5, top..top+12, tops 125.5/173.5/223.5/272.5 as measured); the trim hides the rims and the bar's bottom 4 units. A trim band (y 396..418) joins the upper windows to the help text box.
- Tested: UBSan mock, real-SDK clang check, mask previewed over the dev.110 capture. glawks to check: no light blue in or around the bars or under the stats column.

## 2026-12-11 — 0.1.0-dev.110 Help tab icons back (overlay picture budget)

- glawks's dev.109 log: `Help native: icons not ready 7/7`, and every page icon from slot 27 on logged `upload failed`. The SDK keeps at most 256 pictures or 128 MB of them a mod (OPENRAC_HOOK_FULL past that); dev.107's Monsterpedia window added 4 more 768x672 images (8 MB) and crossed it, so the Help tab's icons (and two Gadgets Help icons) could not upload.
- The six Help sub-page windows no longer each keep 4 images (48 MB): one set of 4 is made for the page on screen and replaced when another Help sub-page opens (ensure_help_images; the ids travel in the snapshot). Saves 40 MB.
- Tested: UBSan mock, real-SDK clang check. glawks to check: Help tab drawn by Native+ again with its icons, Gadgets Help icons upscaled, every Help sub-page still shows its window.

## 2026-12-11 — 0.1.0-dev.109 Help sub-page log spam, Help tab diagnostics

- glawks's dev.107 log: the frame sprite test failed on Controller, Ship Help and Monsterpedia every frame (record +12 holds ~3e-4, so it is not the scale; nothing was ever written). The failure path restored and re-logged each frame (2,400 lines) and also put the Monsterpedia formats back, so the game's "7 " was only hidden under the Native+ text. Now the game frame is simply kept (the Native+ trims cover its rims), logged once per page, and the formats stay blanked.
- glawks: the Help tab itself stopped being drawn by Native+ on dev.107. The log has no `Native+ tab page:` line at all, so sync_tab_page returned before any of its logged checks; those early checks (theme, text hook, HD icons setting) and a changed page now log why.
- Tested: UBSan mock, real-SDK clang check. glawks to check: the `Native+ tab page:` line on the Help tab.

## 2026-12-11 — 0.1.0-dev.108 Monsterpedia backdrop and text sizes

- glawks's dev.107 screenshot: Monsterpedia works in game (texts, bars, arrows, picture, help text). Left over: a light-blue backdrop around the picture (not one of the page's sprites; it comes with the picture panel) and light bits left of the gap between the stats column and the help text box.
- The Native+ picture block now covers that backdrop (x 434..756, y 22..412, picture opening unchanged) and the help text box starts at x 16; texts are drawn at size 16 (title 20) to sit closer to the game's medium font, and Exit moves in from the box's corner.
- Tested: UBSan mock, real-SDK clang check, mask previewed over the dev.107 screenshot. glawks to check: no light blue left around the picture or on the left, labels clear of the bar tracks.

## 2026-12-11 — 0.1.0-dev.107 Monsterpedia themed

- Monsterpedia (menu_handle_item_list_input 002CDB30 / DrawItemStatsMenu 002CDD88 + help text label 002CC490 + picture) now uses a traced Native+ window (help_shell::help_monsterpedia) on coloured Default. The picture, the four stat bars and the prev/next arrows stay the game's, through openings; the light rim sprites 0xB0/0xB1 are hidden by scale as on Ship Help.
- DrawItemStatsMenu prints its texts itself: Native+ blanks their ids (title, stat names, prev/next/exit, the monster's name/size/planet from g_item_menu_table 00264630 at g_item_list_cursor 001AB9B0) and draws them at the game's places (x 64+.75x, centre y*448/416+8.5). Size, planet and "N enemies killed" go through sprintf formats (001AB9C0/C8/D8), so their first byte is zeroed while Native+ draws the page and put back on leaving. Name, values and kill count only when the monster has been met, as the game does.
- Tested: UBSan mock (page found, texts, unmet monster, last entry without next, formats and rims restored, unknown format stays native), real-SDK clang check. glawks to check: texts line up, bars and arrows visible and not tinted, picture rim, prev/next, no leftover native text (log `Native+ Help page:` says why if it stays native).

## 2026-12-11 — 0.1.0-dev.106 Controller and Ship Help edge fixes

- glawks's dev.104 screenshots: both pages right, with small leftovers. Controller: the game's light-blue backdrop showed beside the title plate tab and between the picture and the Exit box. The title tab is now a full rectangle down to the picture rim, and a trim connector joins the picture rim to the Exit box.
- Ship Help: a line of the game's frame showed above the window's top-right edge; the outer trim and panel there now start 6 units higher (y 40/46).
- Tested: UBSan mock, real-SDK clang check, masks previewed over glawks's dev.104 screenshots. glawks to check: no blue at the Controller title/Exit joins, no line above Ship Help's top-right edge. Monsterpedia is next.

## 2026-12-11 — 0.1.0-dev.105 Left stick moves like the D-pad on Gadgets, Items and Quick Select

- glawks: the controller stick did nothing on Gadgets, Items and Quick Select. These pages now use the Weapons stick translator (weapon_stick_input): the left stick gives discrete D-pad pulses in all four directions with the same deadzone, axis hysteresis and repeat (20 ticks, then every 7), and the raw stick axes are neutralised. A held D-pad or a pointer hit on a cell owns the input that frame.
- Items and Quick Select: the stick now works on the grids and on the Quick Select wheel; the mouse hit test is still grid-only. Previously the whole input branch was skipped unless the pointer was inside the window.
- Tested: UBSan mock (Weapons stick sequence on Gadgets, Items, Quick Select grid and wheel; fails on dev.104), real-SDK clang check. glawks to check: stick moves one cell per push in every direction on all three pages, holding repeats, Quick Select wheel still selects sensibly.

## 2026-12-11 — 0.1.0-dev.104 Game frame rims hidden on Controller and Ship Help

- glawks's dev.103 test: both pages render, but the game's frame showed through the translucent Native+ panels, and a faint "Controller" sat behind the Native+ "Controls" title. That word is part of the streamed controller picture (menu_texture_pair_draw), not a text the hook can blank.
- The rim sprites are now hidden while the page is current by zeroing their record scale (+12) in the resident sprite table (gui+0x8710): Controller 0x8C, Ship Help 0xD2/0xD3; restored on leaving. Dark fills (0x8B, 0xD0, 0xD1) and Controller's picture backdrop 0x8D stay: openings and the picture need them. If a sprite is missing or its scale is implausible, nothing is hidden (`Native+ Help page: game frame kept: ...`).
- Controller: a Native+ rim around the picture in the theme colour, and a solid title plate (shadow ink drawn opaque on this page) over the picture's own title.
- Tested: UBSan mock (only the listed sprites hidden and restored, missing sprite keeps the frame), real-SDK clang check. glawks to check: no old rims on either page, picture rim position, title plate hides "Controller".

## 2026-12-11 — 0.1.0-dev.103 Controller and Ship Help themed

- glawks confirmed Help Log (dev.102) and Moves (dev.101) in game. Controller (popup 002D5048/002D50F0 + picture 002DAD18/002DAE90) and Ship Help (options_menu_draw 002D36A0/002D3FA0 + text label 002CC490/002CC6B0) now use traced Native+ windows on coloured Default (src/help_shell.h). Controller keeps the game's controller picture whole (it carries its own frame and labels); Native+ draws the title plate and Exit box. Ship Help keeps the model, grid, controller icon and the part choice row with its selection box through openings.
- Texts the pages print themselves are blanked in the text hook only while the page is current and drawn by Native+: Controller 0x2D61, Ship Help 0x3213+0x2D55 (title), 0x3212/0x3213 (Rotate Ship), all Exit 0x2D4F. The Ship Help text is the page label like Moves; if its mode is unexpected the page stays native (`Native+ Help page: native: help text native ...`).
- Tested: UBSan mock (both pages, blanking only while current, unknown label mode native), real-SDK clang check. glawks to check: title/Exit positions, openings line up with the model, icon and part row; Ship Help text scrolls. Monsterpedia still native.

## 2026-12-11 — 0.1.0-dev.102 Help Log text follows the selection

- glawks's dev.101 test: Moves works; Help Log's list works but its help text stayed on the entry selected when the page opened. Cause: that label (+0x30 flag 0x1000) gets its text in its own draw (render_configured_text_label: selected row's id looked up in g_text_pair_table 00254EC8, written to +0x34), and the draw never runs while Native+ hides the label. Native+ now does the same lookup each frame and writes +0x34 as the game would.
- Tested: UBSan mock (text changes with the selection, 0xFFFF for a row with no pair), real-SDK clang check. glawks to check: Help Log text changes with every entry.

## 2026-12-11 — 0.1.0-dev.101 Help Log and Moves: small-font lists

- glawks's dev.100 log: both pages were found and their title, Exit and help text taken over, but the list was refused (`list flags=1040`): both lists use the small font with fixed spacing (0x410), not the large font dev.100 assumed. Now any font size is accepted (height 12/14, +2 with 0x40000; rows height + 10 apart; first row y + spacing - height/2).
- The logged rects (Help Log 0,62,276,310; Moves -35,65,270,310) put the rows exactly where glawks's captures show them: across, the game centres rows on w / 2, not x + w / 2. Help Log's help text label uses flag 0x1000 and stays hidden until its text block has loaded.
- Tested: UBSan mock with the logged flags and rects (rows within 2 units of the captures), real-SDK clang check. glawks to check as for dev.100.

## 2026-12-11 — 0.1.0-dev.100 Help Log and Moves themed

- Help Log (simple page frame gui+0x3C440 + help text loader 002D8338) and Moves (popup box 002D4E48, label 002D4FF0, help video) now use traced Native+ windows (src/help_shell.h) on coloured Default, identified by level address from glawks's dev.98 survey. Title and Exit: Help Log through the frame's prompt bar labels (+0x1A0, +0x1E8); Moves blanks its immediate texts 0x2D62/0x2D4F in the text hook. The help text is the page label (now also with +0x30 flag 0x1000), drawn like the Items description; the video stays native through an opening.
- The text list (002D5EC0/002D89D8) keeps drawing, so selection, scroll and input stay native; its row texts are blanked and Native+ draws them at the game's positions (first row y + h/(rows+1) - 7, 22 HUD units apart, minus scroll +0x44), selected row in the theme's light colour. All or nothing: unexpected list flags, labels or texts keep the whole page native (`Native+ Help page: native: ...`).
- Tested: UBSan mock (both pages, blanking only while current, scroll follows the game, restore byte for byte, check-box lists and Classic stay native), real-SDK clang check. glawks to check: rows line up with the native selection while scrolling (`Native+ Help list:` line says `native` or `traced` geometry), help text, Exit, video opening.

## 2026-12-11 — 0.1.0-dev.99 Upscaled icons on Weapons Help and Gadgets Help

- glawks's dev.98 test: both pages work but kept the game's icons. The icon column is the item menu's list (+0x298, menu_list_draw_entries): each visible entry's record icon (+0x3C, frame 0) at position + rowHeight*i + scroll, iconSize 32, cut to g_menu_clip_rect rows 63..340. Native+ now zeroes iconSize (the selection box does not use it; restored on leaving) and draws the upscaled icons in the list's own colour, cropped at the clip rows while scrolling. If any visible icon is not ready the game's icons stay (`icons=native(missing ...)` on the `Native+ editor text: Help` line).
- Preload now also collects the owned entries of both help lists (g_menu_item_table_first/second, 00259F58/00259CE0). dev.98 log also surveyed Moves (popup 002D4E48, label 002D4FF0, text list 002D89D8, video): still native.
- Tested: UBSan mock (icons replaced only when all ready, crop at the clip, iconSize restored, page fields byte for byte), real-SDK clang check. glawks to check: icons on both pages, scrolling through a long Weapons list, the selection box, first visit after loading (icons may need one return to gameplay to generate).

## 2026-12-11 — 0.1.0-dev.98 Weapons Help and Gadgets Help themed

- glawks asked for the Help tab's sub-pages next. The dev.95 survey identified them by widget (level 2): Weapons Help and Gadgets Help are one page (update 002D3400, draw item_menu_draw at gui+0x3C108 via L00_0034C8E8, plus the second-text label 002CC6B0 and the help video 002DA9A8). Help Log (menu_draw_frame, 0x3C440), Controller (002D50F0/002DAE90), Ship Help (002D36A0/002D3FA0) and Monsterpedia (DrawItemStatsMenu 002CDD88, resident sprites 0xAE-0xB1) stay native for now; Moves has not been surveyed yet.
- On coloured Default these two pages get a Native+ window (src/help_shell.h, traced from glawks's captures) in the Gadgets style: window sprites recoloured through their colour words, native icon column (icons and selection box) and video in openings, title, Exit and paragraph in the Native+ font (paragraph hidden through its own visibility value, colour codes kept). The second text label uses the Items description path, now matched by level address. All or nothing: any unexpected widget or label keeps the page native (`Native+ Help page:` log line says why).
- Tested: UBSan mock (identity by level address, fields hidden and restored byte for byte, refusal on a wrong Exit label or extra widget, Default+Classic native), real-SDK clang check. glawks to check: both pages with several items, colour words in the paragraph (Thermanator), long paragraphs, the lower panel, video framing, Exit and back.

## 2026-12-11 — 0.1.0-dev.97 Specials icons read as icon ids

- glawks's dev.96 test: Help draws, Specials stayed native with `icons not ready 5/6`. One cause: `tab_menu_draw_icons` treats the records differently per tab. Help/Options records are frames of the tab's icon; Specials records are icon ids drawn at frame 0, and only the value 5 means icon 60062 frame 5. Native+ read every Specials record as a frame, so five keys were invalid: never preloaded, never found (the one ready icon was 60062/5). Preload and the page now read them as ids.
- The later `options probe: fallback: page identity ... linked=0` line is not a second fault: it is the generic line printed for any non-Options page that nothing claimed, after the tab-page refusal. `linked` is the Options table's parent check and is 0 for Help and Specials alike. The `tab page:` line is printed only when its text changes, which is why it did not repeat.
- Tested: UBSan mock (Specials ids preloaded, refused with the old reading, drawn with ids at frame 0), real-SDK clang check. glawks to check: `Native+ Runtime page icon:` lines for the Specials ids during gameplay, then `Native+ tab page: Specials Native+`.

## 2026-12-11 — 0.1.0-dev.96 Help and Specials: correct update callbacks

- glawks's dev.95 log (level 2): the draw callbacks matched (Help 0034DDF8 = 002CDA20, Specials 0034F690 = 002CF2B8) and the description label too (0034CA88), but the updates did not: dev.94/95 guessed the input handlers. The pages really use `pad_update_input_callback_with_request` (func_L00_00346DB0, 0034DD28) for Help and `menu_handle_input_send_selection_or_refuse` (func_002CF1D0, 0034F5A8) for Specials. The table now uses those. Icons were ready (`page icons: complete wanted=32 ready=32`, incl. 60061/60066/60055/60062); the label widget is `menu_init_list_object` + 002CC6B0 as expected.
- The same wrong name kept the native-fallback stick mapping off in dev.95; it uses the corrected identity too.
- The dev.95 log shows Help rows opening native sub-pages (sources 2657672, 2644704 with tab still 0); these are refused by identity, so they stay native. Tested: UBSan mock with glawks's level-2 addresses, real-SDK clang check. glawks to check: `Native+ tab page: Help Native+` / `Specials Native+`, look of both pages, stick, rows opening, left/right, back.

## 2026-12-11 — 0.1.0-dev.95 Help and Specials identified by level address

- glawks's dev.94 log: Help and Specials refused with `unknown widget slot=0`. Identification bug, not an unsupported widget or icons: the page widget calls the level program's own copy of each menu function (Help update/draw on level 1 at 0033D368/0033D258, not 002CDB30/002CDA20), and the SDK's `function(name)` does not name those copies, so the symbol match always failed. Now matched by a per-level address table from rac2-decomp `config/levels/functions.tsv` (also for the 002CC6B0 description label); executable address and symbol stay as fallbacks. A refusal now logs the found and expected addresses.
- The stick-as-D-pad mapping also applies while Help or Specials stays native.
- dev.94 changed nothing on these pages in game (it refused before hiding or writing anything), so row opening, left/right and back were native there. Tested: UBSan mock (SDK naming no level copies, wrong-level address refused with expected addresses logged, native-fallback stick), real-SDK clang check. glawks to check: `Native+ tab page: Help Native+` / `Specials Native+` lines; if `icons not ready`, return to gameplay for the preload and reopen; every row opens, left/right and back as native.

## 2026-12-11 — 0.1.0-dev.94 Help and Specials redrawn like Options

- glawks: Options has the Default-theme redraw, Help and Specials did not. They are tabs 0 and 2 of the same tab menu as Options (rac2-decomp `tab_menu_switch_tab`, list at gui+0x3BE08: tab +0x2FC, rows +0x1CC, per-tab cursor +0x1B8+4*tab). On the coloured Default theme each page is now drawn with the Options banner, rows, icon boxes and description panel. Labels, title and description are the game's own text (row text ids, 0x2D55/0x31FE, `g_tab_menu_values`), so locked Specials rows still read `????`. Row icons are the game's own HUD icons (`tab_menu_draw_icons`: icon +0x1C4, frames at +0x1C8, Ship 60055, Specials frame 5 60062) upscaled by the runtime pipeline and drawn in their native colours; preload collects them. Identity: the page widget must be Help 002CDB30/002CDA20 or Specials 002CF5B0/002CF2B8 by symbol, plus at most the 002CC6B0 description label. If anything differs or any icon is not ready the page stays native (`Native+ tab page:` log line says why).
- Left stick on Help and Specials gives D-pad pulses in all four directions (Weapons deadzone and repeat); mouse hover, click and wheel follow the redrawn rows.
- Tested: UBSan menu mock (native until icons ready, labels/description/icons, hide and restore, stick up/left/right, mouse row, tab switch, Specials), real-SDK clang check. glawks to check: Help and Specials look like Options with their native icons; stick moves like the D-pad; selecting each row still opens it; left/right and back behave as before; the `Native+ tab page:` line in the log if a page stays native.

## 2026-12-10 — 0.1.0-dev.93 PLKSR icons saved to the disk cache

- glawks: icons regenerated after every return to menu or restart. Since dev.88 a finished PLKSR icon went straight to the GPU; the disk save sat in the non-PLKSR branch only, so every load ran the network again. Every fresh result is now saved (`disk saved` on the `Native+ Runtime` line) and later loads read it back (`disk hit uploaded`).
- Tested: new mock round trip built with PLKSR on (fixture weights; fails on dev.92, passes now), UBSan menu mock, real-SDK clang check. glawks to check: first load generates once, the next load or restart shows the icons at once with no `Native+ PLKSR:` lines. Icons generated by dev.88-92 were never saved, so the first dev.93 run generates them one more time.

## 2026-12-10 — 0.1.0-dev.92 Options rows end cleanly

- glawks's dev.91 captures (Default theme, Options root): each row banner was cut flat where the icon box began, and the box sat over the row's end. The row art now has a right-hand chevron matching the left one, ends at 227 instead of running under the box, and the icon box starts at 231 with a small gap. Labels are centred on the row.
- Tested: art render preview, UBSan mock, real-SDK clang check. glawks to check: rows point into their icon boxes with a visible gap, no overlap, on both selected and unselected rows.

## 2026-12-10 — 0.1.0-dev.91 Page icons aligned; Quick Select wheel icons

- glawks's dev.90 captures: every grid icon was upscaled but sat half an icon up and left of its cell. The icon sprite's position is its top-left corner, so icons are now centred at position + half size (32x32 icons: +16 HUD px each way).
- Quick Select wheel: the eight icon widgets (+0x5EC + 0x3C*i, rac2-decomp 0033F030) share one size array (32,32); zeroing it hides all eight, and Native+ draws each from its own position, icon/frame pair and colour, all or none. Log: `wheel=Native+ N` or `wheel=native(reason)` on the `Native+ equipment chrome:` line.
- Tested: UBSan mock (grid offset, wheel hide/draw/position, all-or-nothing, restore on exit), real-SDK clang check. glawks to check: grid and wheel icons centred in their slots, no doubled wheel icons.

## 2026-12-10 — 0.1.0-dev.90 Upscaled icons on Gadgets, Items and Quick Select grids

- Those grids are drawn by DrawItemGrid (rac2-decomp 00337210.c) with one shared icon sprite (+0x258; Quick Select +0x7D0) and no Item_Colors call, so the Weapons approach does not apply. Preload now also generates the icons those grids show (`collect_page_icons`, the game's own cell tables and ownership rules), in icon slots 24-71 keyed by HUD icon and frame; weapon icons are reused. On the page, if every shown cell has its icon, the shared sprite is hidden by zeroing its scale (restored on exit) and Native+ draws each icon at iconStep*col + iconOrigin + origin, tinted as the game would (0x60F0F0B0, grey when disabled, Item_Colors colour on Quick Select's weapon grid). Otherwise the page stays native. Not covered: the eight Quick Select wheel icons.
- Tested: UBSan mock (key collection, native until ready, hide + position/size/tint, all-or-nothing, restore, setting off), real-SDK clang check. glawks to check: the `Native+ equipment chrome:` line shows `icons=Native+ N scale=...`; native icons really disappear (if they double up, the scale hide does not work); icon size and position on each page; `Native+ Runtime page icon:` lines during the first run.

## 2026-12-10 — 0.1.0-dev.89 PLKSR frame-rate fix

- glawks's dev.88 log: `plksr started` 4,929 times for one slot and one `Native+ PLKSR: ... ok` (182 ms, 4 threads). Preload restarted the running job on every poll (cancel + join on the game thread each frame), so the game fell to 10 fps and icons never finished. Now it restarts only if the slot's icon changed, and preload does not poll a running job.
- The worker now runs one thread in Windows background mode and sleeps as long as each layer took (about half of one core; roughly 1 s per icon, about 25 s for the first run, cached afterwards). Log adds `idle=`.
- Tested: PLKSR test, menu mock, real-SDK clang check. glawks to check: steady fps during the first-run preload, one `Native+ PLKSR:` line per weapon, then the icons.

## 2026-12-10 — 0.1.0-dev.88 Glawks Adaptive v3 (PLKSR + Detail)

- Icon Lab 0.13 method in C++ (`src/plksr_rep.hpp`, `generate_plksr_detail`); weights fetched, SHA-checked, converted (`tools/plksr_convert.py`) and embedded by CMake; MIT notices in `licenses/PLKSR-LICENSE.txt` beside the DLL. Adaptive v3: PLKSR + Detail except Blitz Gun (26) and Visibomb Gun (14), Standard. Forced upscaler 8. Cache tag `g3_plksr_detail`. dev.66 overrides removed. Worker thread, one icon at a time; xBRZ Detail fallback.
- Tested (Linux, no game): C++ vs PyTorch reference within 2e-7 on a tiny fixture network; Pillow bicubic parity; icon, menu mock and real-SDK checks. Same-size synthetic net: 0.66 s/icon (1 thread). Not run: real weights, Potrace, MSVC.
- glawks to check: build log `Native+ PLKSR + Detail: ON`, ctest timing, `PLKSR-LICENSE.txt` beside the DLL; in game Clank Zapper, Spiderbot Glove, Zodiac, Blitz Gun, Visibomb Gun at 64 px and the first-run delay (`Native+ PLKSR:` log lines).

## 2026-12-10 — 0.1.0-dev.87 Items description placement

glawks's dev.86 log: the description is panel slot 3 (label flags 0x114: text id, medium font), rect -68,156,200,150. It matched but failed the rect check. On the pause pages render_configured_text_label puts its window at the panel centre (originX = centre x + 1, originY = centre y), so the box is 33..229 x 231..381 in HUD units, which fits glawks's screenshot with the HUD mapping (x 64 + 0.75x, y * 448/416). The overlay now uses that window, the line pitch in the same units (size 1.1x pitch), and the check validates the window instead of the raw rect. The repeated fallback log line is fixed. Mock and real-SDK check passed.

## 2026-12-10 — 0.1.0-dev.86 Items description match, with a panel survey

glawks's dev.85 test: the description was still the game's font, so the panel match fell back to native. The match no longer needs `function_at` for the fixed boot addresses (002CC6B0 draw, 002CD878 update). Every text label shares that draw function, so the description is the one fed by 002CD878, else the only text-id label (+0x30 & 4). Once per page the log now lists every panel slot (`Native+ Items panel slot=`: callbacks, flags, rect, label flags, data) and the result (`Native+ Items description:`), so a second miss gives the exact values. Mock and real-SDK check passed.

## 2026-12-10 — 0.1.0-dev.85 Items description in the Native+ typeface

glawks asked whether the Items description could use the Native+ font and still scroll like the game. From rac2-decomp: the description is a pause panel of the Items page, not part of the Items object. `render_configured_text_label` (002CC6B0) draws it; `menu_set_object_panel_pointer` (002CD878) puts the selected item's text id at panel +0x34 on every update. Panel +0x18/+0x1c/+0x20/+0x24 are x, y, w, h in the 512x448 picture, +0x30 label flags (1 centre lines, 2 centre the block, 4 text id). The game wraps with FontPrintWindow: 0x01 breaks a line, 0x08..0x0F pick `g_text_color_table` (001A89B0) entries 0..7 (the orange names). When the text is taller than the box it loops upward at 3/16 px a frame with three blank lines between copies, clipped by a scissor.

New `apply_item_description` (Items only): finds that one panel by its update/draw pair (fixed boot addresses or the func_ symbols), sets its panel flag 4 so `menu_draw_pause_panels` skips the draw (updates still run), and passes the rect, flags, line height (`g_label_line_height` 001AB984), colour table and the raw text to the overlay. The overlay word-wraps the game bytes in the chosen typeface (`wrap_game_text`), keeps the colour codes, clips each glyph quad to the box (`game_line`), and loops it at the native speed after a 1.5 s hold. Panel x maps like the HUD (64 + 0.75x); y is used as is. If the panel does not validate, or the game hides it, it stays native. Restored on exit. Log line: `Native+ Items description:` (gives the rect and flags to correct placement).

UBSan mock (hide, snapshot, colour, wrap width, game-hidden panel left alone, restore) and the real-SDK clang check passed. Not verified in game: the panel-to-overlay mapping and the text size (line height as the size).

## 2026-12-10 — 0.1.0-dev.84 Items and Quick Select use the chosen typeface

glawks's dev.83 test: the swapped labels used the overlay's default font, not the Oxanium typeface set in the launcher (`overlay_typeface`) that the other pages use. `sync_equipment_editor` never copied `overlay_typeface` into its snapshot; it does now. The Quick Select centre name follows the native label's visibility (the game shows no name for the gadget group, glawks confirmed). Mock and real-SDK check passed.

## 2026-12-10 — 0.1.0-dev.83 Items and Quick Select mouse and font

glawks's dev.82 test: Gadgets is right (borders aligned). On Items and Quick Select the mouse no longer worked, and their text was still the game's font.

Mouse: the game's built-in mouse grid seek found the cells through the native slot frame, which dev.81 hides. The pad hook now places the cursor itself on those pages (`native_grid_hit`, same grid descriptors as the borders; pointer x*512, y*416 is the HUD pixel), only while the cursor is on one of the grids (not the Quick Select wheel). Confirm stays with the built-in handler, as on Gadgets.

Font (`apply_editor_text`, `editor_text_hook`; labels from rac2-decomp 0033F030-radial-g8.c and 003439A0.c): Quick Select title 0x828, L1 0x948, R1 0x990, Equip 0x8b8 and Exit 0x900; Items title 0x1c8 and Exit 0x298 have their text pointer cleared and are drawn by Native+ (prompts as on Gadgets). The selected name (Quick Select 0x870, Items 0x210) and the Items panel title (0x2e0, text 0xACF-0xAD2) are blanked in the text lookup and drawn by Native+. The Items counters (0x328/0x370/0x3b8) are rewritten every draw, so they are hidden through their own visibility value; Native+ draws "Found:/Used:/Remain:" (text 0x2DBB-0x2DBD) and the game's numbers from the buffers at +0x400/+0x410/+0x420. Each label falls back to native on its own if it does not validate. Positions are traced from glawks's 16:9 captures. Still native: the Items description paragraph (it is not drawn by this object and carries colour markup). Log line: `Native+ editor text:`.

UBSan mock (Quick Select labels, name hook, mouse on both grids and not on the wheel, restore; Items title and counters, restore) and the real-SDK clang check passed.

## 2026-12-08 — 0.1.0-dev.82 no tint on the native Options pages

glawks: the Options pages had the same whole-area tint. The only area tint left was `native_page_wash` (Default theme, Save, Load, Keyboard and mouse and Video: add/subtract rects over the page). It is removed with `native_washes` and the View::native_page draw. Those pages are fully native again until they get a proper hide-and-redraw or colour-word recolour like the equipment pages. No `set_blend` call remains. The redrawn Default pages (root, Camera, Sound, Controller, HelpDesk, Subtitles) hide the native widgets and draw Native+ art, with no tint. Mock and real-SDK clang check passed.

## 2026-12-08 — 0.1.0-dev.81 equipment pages use the Weapons hybrid

glawks's dev.80 test: the rim-only wash still sat as a misaligned tint across the icons, and the windows stayed native blue. His direction: drop tinting and keep the Weapons architecture (native icons, preview, XP, cursor and logic; Native+ hides shell sprites and draws panels, borders and text; the native fill is recoloured through its colour word). The tint (`make_ring_wash`, `equipment_washes`) is gone.

From the RAC2 decomp: Gadgets (`gui+0x39a98`, selection_menu_init) and Items (`gui+0x39f38`) draw four window sprites first (+0x0 fill 0x60442D00, +0x4c dark 0x60241700, +0x98/+0xe4 light trims 0x55F0C070), then DrawItemGrid per grid with the slot frame at +0x130 (colour rewritten to 0x30F0C070 per cell, 0x80FFDE8D when equipped) and the cursor at +0x17c. Quick Select (`gui+0x3a388`, radial_menu_draw) draws +0x0/+0x4c/+0xe4/+0x130, the grid backing +0x98, the wheel links +0x2a8/+0x2f4 and eight wheel slots at +0x340+0x4c*i; its grid frame +0x17c gets its texture reset every draw, so it is hidden through its visibility value. Sprites draw in a 512x416 HUD space (SetupFS_AA_buffer 0x200x0x1A0); overlay x = 64 + 0.75*x, y = x*448/416.

New `apply_native_chrome` (called from sync_gadgets and sync_equipment_editor): recolours the window sprites' colour words (`native_chrome_colour`: dark fills to the colourway's underlay/shadow, trims to its edge hue, alpha kept; only words owned solely by those sprites), hides the slot frame, and computes the cell centres from the descriptor globals (`native_layout`: g_item_grid_*_desc_a/b/e/f, origin pointer, hidden list g_info_word_pair_page, equipped item at g_pause_menu_state+0x40). The overlay draws `native_ring_image` (the Weapons cell outline) at each centre, white when equipped, skipping the selected cell so the native cursor shows. Implausible layouts keep the native frame. Everything is restored on exit when still owned. The launcher bool `equipment_native_tint` is now "Recolour native menu windows".

UBSan mock (new: centres, hidden index, equipped, recolour per theme, Classic, switch off, game-set colour, invalid layout, restore) and the clang check against the real SDK passed. Not verified in game: the HUD-to-overlay mapping and the assumption that the frame mesh is centred on its position. If the borders are offset, the `Native+ equipment chrome:` log line gives the exact numbers to correct it.

## 2026-12-08 — 0.1.0-dev.80 slot rims only

glawks's dev.79 test, second time raised: Weapons has no filter over icons or text, while the other pages still tint them. It should colour only the window elements. The overlay cannot pick out native pixels by content, so any area wash also shifts the icons and text inside that area. The wash is now drawn only as thin octagonal rim bands at the traced slot positions (`make_ring_wash`, outer 36x34 px, band 6 px): Gadgets from `gadget_cells`, Items and Quick Select from slot centres traced in glawks's 16:9 captures (`capture_slots`). Icons, text, slot interiors, the 3D preview and the game's dark window fills stay native and are covered only by the Native+ frame. Amounts in `native_washes` were raised for the narrow bands. Limits: the window fills behind text cannot be recoloured without also tinting the text; large icons may touch the band at their edges; the Quick Select wheel positions assume the wheel is not rotated. UBSan mock and clang syntax check against the real SDK passed. In-game: rim alignment on all three pages (especially the Quick Select wheel and Items), and that icons and text match Weapons.

## 2026-12-08 — 0.1.0-dev.79 softer equipment wash

glawks's in-game dev.78 Violet test: Weapons looks right, while Gadgets, Quick Select and Items read as a purple tint overlay. The 3D models turned pink (Gravity Boots, Platinum Bolt), and the dark slots and windows were lifted to a flat purple. Weapons keeps its preview and model untouched, its dark slots dark and only re-hues the icons. The wash now excludes the Gadgets and Items preview windows (model and backdrop stay native). It is mostly subtractive (Violet: +0x10 red, -0x3C green; table `native_washes`), so dark backgrounds stay dark while cyan icons and rims move toward lavender. UBSan mock and clang syntax check against the real SDK passed. In-game: compare Gadgets/Items/Quick Select with Weapons in each colourway.

## 2026-12-08 — 0.1.0-dev.78 Default Options redrawn

glawks asked for Default to be a themeable, upscaleable version of the native Options screens, with each option page redone. He supplied 16:9 captures of Options, HelpDesk, Save, Load, Controller, Keyboard and mouse, Sound, Camera, Video and Subtitles.

Default + any colourway except Classic now draws, over the already suppressed native widgets, a traced copy of the native layout. The Options root gets a banner with arrow caps, chevron rows with an icon box, procedural row icons (HelpDesk, Save, Load, Controller, Keyboard, Sound, Camera, Video, Subtitles, Quit, Mods, Native+), a description panel and an Exit prompt. Camera, Sound (bars), Controller, and HelpDesk/Subtitles use the native banner, body width per page, link tabs and Toggle/Exit footer, with native wording ("Up/Down movement: Reversed", "Toggle stereo/mono: STEREO"). The art lives in `src/native_menu.h`. Polygons are traced in a 2000-px reference and rendered once per colourway at 1.3x (icons 192 px) with 3x3 supersampling, plus a 120 px nine-slice panel skin. Mouse targets follow the new rows and text lines. Save, Load, Keyboard and mouse, and Video are identified through the validated Options table (row destination and text ID). They stay fully native and get only the add/subtract colour wash over their frame areas (rects, read-only). Default + Classic is unchanged (fully native).

Camera wording maps the existing "Inverted" read to "Reversed" and speed 1-3 to Slow/Medium/Fast. Both mappings are unverified against the game's own labels. Build fix (same version): glawks's ForgeDock MSVC build of dev.77 and dev.78 failed with C3493 in `beta_menu::frame`. A lambda with an explicit capture list used the enclosing function's `constexpr` local `side`; g++ and clang accept that, MSVC does not. The constant now lives inside the lambda. Before pushing, also run `clang++ -std=c++17 -fsyntax-only -Wall -I<sdk>/include -Isrc src/mod.cpp` against the real SDK headers (not only the mock), and avoid using enclosing `constexpr` locals in lambdas with explicit captures.

The UBSan mock test passed. New checks cover the Default banner and icons, Options and Camera mouse rows, Camera wording, and the Video wash page with the tint on and off. Art was previewed offline over glawks's captures. No Windows build was run in this session. In-game checks: every page in Violet/Amber/Grey at 16:9 and 4:3, mouse on Options and Camera/Sound/Controller rows, the Camera labels against Classic, the Sound bars while adjusting, and Save/Load/KBM/Video tint.

## 2026-12-08 — 0.1.0-dev.77 equipment colour wash and Beta frames

glawks's dev.76 screenshots (Violet) showed Gadgets, Quick Select and Items still blue inside the frame: the native slots, icons, rims, preview backdrop and windows are drawn by the game and the overlay only framed them. Before the frame, each page now draws a white mask of everything the frame encloses (flood fill from the canvas edge through clear pixels) once with OPENRAC_OVERLAY_BLEND_ADD and once with _SUBTRACT, then restores alpha. Per colourway amounts are in `native_washes` (Classic none). OpenRAC's overlay list applies the current blend to image_quad. New launcher bool `equipment_native_tint` (default on, Advanced layout) turns it off. It is read with the colourway, so launcher changes apply on the next page frame. The 3D model and native text inside the frame are shifted too.

Options under the Beta theme drew Native+ panel frames around Beta rows. Paint::panel now uses a Beta frame skin (`beta_menu::frame`: thick trim, dark inset, long diagonal cuts top-left and bottom-right with a light stripe) whenever the Beta theme is active. This covers the Options title, both columns and the footer, the hub and the supported submenus. The Options description header uses Beta trim and fill.

The UBSan mock menu test passed. New checks cover the wash tints per colourway, the blend returning to alpha, no overlay art drawn under a wash blend, the setting off and a port without set_blend. The wash amounts and frame were previewed offline by applying them to glawks's screenshots. No Windows build was run in this session. In-game checks: each colourway on Gadgets, Items and Quick Select (contrast of icons, model and orange/white native text), the setting off, and Beta Options, Camera and the hub at 16:9 and 4:3.

## 2026-12-07 — 0.1.0-dev.76 shared menu colourway

Appearance uses the existing equipment palette preference across pause layouts, Options, supported submenus and the mod browser. Default + Classic uses the original widgets. Other Default colours use a native-style row outline and two-column Options overlay. Beta retains its connectors and bright selection. Unsupported pages fall back to the game.

Windows x64 and Linux builds, the linked icon test and UBSan mock menu integration passed. The mock exercised each non-Classic colour in all three root layouts, Violet Options and Camera, and switching back to Classic. Live colour contrast and layout alignment still need an in-game check.

## 2026-12-07 — 0.1.0-dev.75 beta pause theme

Added a named Default / Beta / Native+ choice in the launcher and Appearance. Beta uses procedurally drawn notched rows with cyan end caps, diagonal links and a bright selection. The six-row reference was adapted to the retail seven-entry menu. The Options list and supported submenus share the row design. Upgrading from the old two-way setting starts on Default.

The Windows x64 package built with SDK 1.42.0. UBSan menu integration passed with the generated font atlases, covering theme selection, Options, seven root mouse targets and rejection of the gaps. In-game appearance and input checks are pending.

## 2026-12-07 — 0.1.0-dev.74 shared pause menu theme

The existing main-menu preference now controls Options and its supported submenus too. Removed the independent launcher Options switch. Profiles with conflicting choices follow their main-menu preference. Original restores the game's widgets. Equipment screens retain their separate appearance settings.

The Windows x64 build, linked Linux icon test and UBSan menu integration passed. The menu replay switched themes while Options and Camera were open and checked that native widget visibility was restored. Live visual and input testing is pending.

## 2026-12-07 — 0.1.0-dev.73 pause menu style

Appearance now offers Original and Native+ for the main pause menu. The selector uses the existing overhaul_root preference, so existing profiles retain their choice. Original lets the game draw the seven blue rows, selection highlight and native text. A launcher change takes effect on the next menu frame.

Windows x64 build, linked Linux icon test and UBSan menu integration passed. The mock checks the Appearance selector, invalid choice handling, and restoration and reactivation of the level-1 pause widget. A live visual and input check on both styles is still pending.

## 2026-12-07 — 0.1.0-dev.72 settings cleanup

Grouped launcher settings using the SDK section field and renamed the player-facing controls. Advanced layout contains the alternate frames, underlay, grid offset and pause-panel options. All 24 original keys, types, ranges and defaults were compared against dev.71. In-game font settings now live in Appearance, accessible both from the hub and Native+ Options. Back returns to the originating page. The browser reset label describes the existing reset scope.

Windows x64 build, UBSan menu integration and linked Linux icon test passed. Launcher presentation and in-game navigation still need a live check.

## 2026-12-07 — 0.1.0-dev.71 Quick Select editor

Added an independently enabled equipment-theme frame for Pause > Quick Select based on the native 16:9 capture. Openings preserve all 24 inventory slots and their progress strips, the entire wheel and shoulder prompts, the gadget group and the three footer labels. Recognition follows the editor's input and draw wrappers (0x002CD660 and 0x002CD6F0 at boot) and checks the enabled resident radial menu and its owner. The overlay reads editor state. The game handles selection, wheel assignments and persistence.

The UBSan menu mock passed with both release atlases, including all five palette selections, transitions between Items and Quick Select, disable, mismatched owner, pending exit and preservation of the editor object. Linked Linux icon tests passed and the Windows x64 package built with SDK 1.42.0. Live alignment, assignment and page switching with Expanded Quick Select still need in-game testing.

## 2026-12-07 — 0.1.0-dev.70 combined Items and Gadgets test

Added an independent Enhanced Items frame switch and a procedural overlay traced from the native Items capture. It follows the equipment theme and opacity. Windows in the artwork preserve the native title, equipment and collectible icons, selection, model, coloured descriptions, counter text and Exit prompt. Navigation stays with the game. Dev.69 Gadgets is included in the same package.

NTSC grid_menu_construct initializes the resident grid at GUI + 0x39f38 and points three labels into the object's own counter buffers. The page check also matches the input and draw wrappers relative to the linked root. The Items path reads this state without changing it. The menu integration fixture checks all five themes, intact object bytes, mismatched callbacks and buffers, transition fallback and disabling. The UBSan menu test and linked Linux icon test passed. The Windows x64 package was cross-built with SDK 1.42.0. Page activation on real saves and frame alignment across selections still require in-game testing.

## 2026-12-07 — 0.1.0-dev.69 Gadgets test build

Retraced the Gadgets frame from the maintainer’s native widescreen capture. The outer silhouette and continuous bevels follow the hand, backpack and foot groups. The intervening fields use one third of the configured panel alpha. Chamfered openings preserve the native slot art and selection rims. The model, name and prompt windows remain transparent so native fallback text stays legible. Exit and Equip share an action-text height and fit the active binding separately.

UBSan menu integration passed with the release font atlases, including footer bounds for keyboard, remapped keys and both controller schemes at 4:3, 16:9 and 21:9. The linked Linux icon test passed. Windows x64 was cross-built with the pinned SDK. The new silhouette, preview surround and keyboard prompt spacing still need an in-game comparison against the native capture.

## 2026-12-07 — 0.1.0-dev.68 Gadgets test build

Added a layered overlay frame for the validated Gadgets page. The three category headers, preview surround and outer panel share the equipment palette and panel opacity. Transparent windows leave the native item slots, selection rims and live model visible. The shape was estimated from a reference screenshot.

The UBSan menu integration test passed, including all five palette tints, opacity, item changes, prompt visibility, pointer selection and fallback. The linked Linux icon test passed. Linux and Windows x64 builds used SDK 1.42.0 with both font atlases. Inspected the Windows DLL exports. In-game frame alignment at 4:3 and widescreen, equipped rims and input still need testing on Windows.

## 2026-12-06 — 0.1.0-dev.67 test build

OpenRAC #1042 moved registered pause rows below Controller. Dev66 assumed Camera, Video and the mod entries occupied consecutive fixed positions. Dev67 resolves rows by text ID and native action, follows validated destinations and Camera clone parent/widget links, and renders the live table order. Unrecognised layouts use the game's screen.

Fresh profiles use native root and Options, one Mods row and independently enabled equipment enhancements. Existing configuration keys are preserved. No SDK, icon algorithm or cache migration. See README for testing and existing-profile switches.

Verified the menu integration mock under UBSan, including modern and previous ordering, duplicate-ID fallback, Camera transitions and enhanced equipment with native menu preferences. Built with pinned SDK 1.42.0 on Linux and cross-built Windows x64 using LLVM-MinGW, with both official font atlases, xBRZ and Potrace. Linux linked icon CTest passed. The Windows DLL exports and imports were inspected. Live Windows/ForgeDock and in-game navigation, pointer hit testing, appearance and equip/preview still need testing.

## 2026-12-05 — repository baseline
- Imported exact dev66 source archive (SDK 1.42.0), NTSC-U.
- Source archive SHA-256: ce2953334e497714df64dadf8f5f87302f842d945eb9d4fbab2ccfca41d5585d.
- Added developer and Claude instructions and historical handbook; no gameplay, build or rendering code changed.
- Known active regression: Options submenu handling after upstream keyboard/mouse integration. Root cause not yet verified.
- Prior documentation reports standalone mock/synthetic tests passed; this import does not claim new Windows or in-game testing.
- Next: inspect current upstream and implement dev67 native-first fix on dev.
- Download source ZIP from the desired branch or commit for ForgeDock; no CI or releases.
