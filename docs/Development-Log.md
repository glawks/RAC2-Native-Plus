# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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
