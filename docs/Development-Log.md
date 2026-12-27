# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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
