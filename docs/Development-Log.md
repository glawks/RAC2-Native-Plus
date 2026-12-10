# Native+ development log

## 2026-12-10 — 0.1.0-dev.88 Glawks Adaptive v3 (PLKSR + Detail)

glawks's Icon Lab 0.13 handoff: one new method, PLKSR + Glawks Detail, which glawks found better than Adaptive v2 on Clank Zapper and equal or slightly better on Spiderbot Glove and Zodiac. Adaptive v3 uses it for 22 of 24 weapons; Blitz Gun (26) and Visibomb Gun (14) stay Standard (ids from the dev.60 preload order and the handover table).

- `src/plksr_rep.hpp`: C++ CPU inference of `PLKSRRep.forward` (head conv, per block RepVGG 3x3, exact-erf GELU, 3x3, large kernel on the first n channels, sigmoid 3x3 attention, 1x1 refine + input, tail to 48, pixel shuffle x4 + nearest 4x of the input; zero "same" padding). Shapes are read from the weight file and checked; anything unexpected is refused. Convolutions use zero-bordered planes, four output channels at a time with explicit SSE, split over a few threads; cancellable between layers. `upscale_mask` follows `plksr_rep.upscale` and plksr_compare (R=G=B, reflect pad up to 8, crop, clamp, mean, `*255+0.5` truncated).
- `tools/plksr_convert.py` (stdlib only, restricted unpickler that only rebuilds tensors) folds the 1x1 branches and writes the flat float32 file. CMake fetches the .pth from the URL in Icon Lab's `plksr_rep.py`, checks SHA-256 2990afbf..., honours `NATIVEPLUS_PLKSR_WEIGHTS`, converts it, and embeds it as an RCDATA resource (`src/plksr_weights.cpp` reads it). Missing Python, Potrace or weights: warning, build without PLKSR.
- `src/glawks_trace.hpp`: `GlawksProfile::plksr_detail` (Detail trace values, cache tag `g3_plksr_detail`), `bicubic_pil` (Pillow BICUBIC, 22-bit fixed point, horizontal then vertical), `plksr_source` and `generate_plksr_detail` (steps 1-6 of the handoff, ending in `trace_mask(..., detail)`). trace_mask's radii scale with max(w,h)/128 like tune.py `preprocess`, so a 256 px PLKSR mask gets the same blur/sharpen radii as the lab. Remaining known difference, also true of the existing xBRZ path: Pillow's GaussianBlur is a box approximation, Native+ uses a true Gaussian. Adaptive maps every item except 26/14 to it; the dev.66 overrides (`clank_zapper`, `miniturret_glove`, `hoverbomb_gun`, `zodiac`) and `tools/glawks-adaptive-v3-overrides.json` are removed (no forced preset used them). New forced upscaler 8 (manifest max 8).
- `src/mod.cpp`: PLKSR runs on one worker thread on a copy of the decoded icon (no guest memory, files or overlay calls). Preload starts one job at a time, polls only that slot while it runs (other slots wait, so at most one PLKSR icon per tick), then writes the cache and uploads on the game thread. Level change and unload cancel and join it. A rejected PLKSR icon uses xBRZ Detail under `g1_detail`; if the weights are missing or invalid, the session uses xBRZ Detail. Log: `Native+ PLKSR: item= slot= load= run= threads=`.

Tested here (Linux, g++/clang, no game): `nativeplus_plksr_test` against the PyTorch reference on a tiny random network in PLKSR-Rep's key layout, saved with torch.save and converted by the stdlib converter: max difference 1.8e-7 with 1 and 3 threads, 8-bit output within 1, Pillow bicubic within 1, malformed weight files and cancellation refused. Speed, on a synthetic network of the expected size (12 blocks, dim 64, 12.7 MB; the real file was not reachable from this sandbox): 0.66 s for a 32 px icon on one thread, 0.41 s on two (g++ -O2, SSE). `runtime_icon_test` (v3 mapping, 22 new and 2 retained cache keys, Detail values) and the UBSan menu mock passed; real-SDK clang syntax check of mod.cpp passed with and without PLKSR. CMake configure checked for both the weights-missing and the converted-and-embedded paths. Not run here: Potrace (not reachable), the real weights, MSVC.

Licence (glawks's wording): NOTICE now names team VIPSL (JiaHao Deng et al.), Copyright (c) 2026 Jiatong Li, and PLKSR, Copyright (c) 2024 Dongheon Lee, both MIT. `licenses/PLKSR-LICENSE.txt` holds both full MIT texts and is copied beside the DLL (`lib/windows-x86_64/`) and to the package root whenever the weights are built in.

Still needed from glawks: the build log should say `Native+ PLKSR + Detail: ON` and ctest should print the real-weights timing. In game, compare Clank Zapper, Spiderbot Glove, Zodiac, Blitz Gun and Visibomb Gun at 64 px, and note the first-run delay (`Native+ PLKSR:` lines) and any hitch while it runs.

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

glawks: the Options pages had the same whole-area tint. The only area tint left was `native_page_wash` (Default theme, Save, Load, Keyboard and mouse, and Video without the host bridge: add/subtract rects over the page). It is removed with `native_washes` and the View::native_page draw. Those pages are fully native again until they get a proper hide-and-redraw or colour-word recolour like the equipment pages. No `set_blend` call remains. The redrawn Default pages (root, Camera, Sound, Controller, HelpDesk, Subtitles, Video with the bridge) hide the native widgets and draw Native+ art, with no tint. Mock and real-SDK clang check passed.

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

Default + any colourway except Classic now draws, over the already suppressed native widgets, a traced copy of the native layout. The Options root gets a banner with arrow caps, chevron rows with an icon box, procedural row icons (HelpDesk, Save, Load, Controller, Keyboard, Sound, Camera, Video, Subtitles, Quit, Mods, Native+), a description panel and an Exit prompt. Camera, Sound (bars), Controller, HelpDesk/Subtitles and Video (with the host bridge) use the native banner, body width per page, link tabs and Toggle/Exit footer, with native wording ("Up/Down movement: Reversed", "Toggle stereo/mono: STEREO"). The art lives in `src/native_menu.h`. Polygons are traced in a 2000-px reference and rendered once per colourway at 1.3x (icons 192 px) with 3x3 supersampling, plus a 120 px nine-slice panel skin. Mouse targets follow the new rows and text lines. Save, Load, Keyboard and mouse, and Video without the bridge are identified through the validated Options table (row destination and text ID). They stay fully native and get only the add/subtract colour wash over their frame areas (rects, read-only). Default + Classic is unchanged (fully native).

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
