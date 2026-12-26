# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

## 2026-12-26 — 0.2.1-dev.2 Beta is now Proto, and only its pause menu differs

- glawks: the prototype's pages match the final game except the main pause menu, so Beta's other pages should be Default's; and Proto is the more accurate name. This replaces the per-page Beta design of dev.119 to dev.121 (src/beta_shell.h, its slot borders and panel frame are removed).
- Under Proto every page but the pause menu goes through Default's code (default_pages()): frames, rows, mouse areas, colour bars. With Classic those pages are the game's own, and the Mods row opens the Native+ hub; the extra Native+ row in Options is only in the Native+ theme.
- The saved setting is still "beta", so an existing choice is kept. The page windows are one set again, made once at load.
- Tested: UBSan mock (Proto and Default draw the same Options and Camera pages, Classic leaves them to the game, pause menu rows and mouse), real-SDK clang check. glawks to check in game: Proto in Classic and in a colour, the way from the pause menu into each page and back, switching themes on the Appearance page.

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
