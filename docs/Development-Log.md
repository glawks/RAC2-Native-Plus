# Native+ development log

Recent entries only (last five versions). Older entries: docs/Development-Log-Archive.md. Keep each entry to 3-5 lines: what changed, what was tested, what to check in game.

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
