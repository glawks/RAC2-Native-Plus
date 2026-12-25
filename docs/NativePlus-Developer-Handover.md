# RAC2 Native+ — developer handbook and AI handover

For dev67 see [Development Log](Development-Log.md) and the [current testing instructions](Development-Notes.md#dev67-testing). The handbook below describes dev66.

**Maintainer:** glawks (glawks)  
**Documentation snapshot:** 4 December 2026  
**Source baseline:** `RAC2-Native-Plus-0.1.0-dev.66-source.zip` (2 December 2026)  
**Mod ID:** `rac2-native-plus` · **Version:** `0.1.0-dev.66` · **SDK:** OpenRAC 1.42.0  
**Licence:** GPL-3.0-only

> Start here when resuming Native+ in a new chat, IDE, local model or AI coding agent. This document is a technical handover, not a replacement for the source. Read the actual current source, manifest and logs before editing. It contains verified information from dev.66 and separately identified development history, intentions and open questions. No source code has been modified by this documentation task.

## 1. Project vision

Native+ is an experimental enhanced menu system for the OpenRAC port of Ratchet & Clank: Going Commando (RAC2). The aim is a high-resolution, native-feeling interface with modern usability and room to expand past the original UI's constraints. Preserve the game's original feel and gameplay, rather than replacing everything with an unrelated generic interface.

The project started with a mod browser and pause-menu modifications. It has become a hybrid UI system: it observes real game menu state, validates page and widget identity, selectively suppresses native presentation, draws replacement UI, adapts input and restores original objects on transitions. Weapons are a particularly large subsystem, including a custom shell, themes and a local high-quality icon-generation pipeline.

Longer term, Native+ could provide an interface for additional modded weapons, improved layouts and richer settings. Those are goals, not features already implemented.

### Design principles

- Preserve native game actions, ownership, save data, equipment logic, sounds, transitions and setting persistence wherever possible.
- Use SDK hooks, callbacks and relocation facilities instead of arbitrary host offsets or guessed guest memory.
- Unknown layouts must **fall back to the original native UI**; a partially validated layout is not permission to hide panels or write cursors.
- Keep the visual enhancement separate from the underlying game logic.
- Treat controller, keyboard and mouse as first-class input methods. Never double-confirm or activate a different row from the visible selection.
- Provide settings to compare native, hybrid and enhanced rendering. Keep the reliable fallback available.
- Generate weapon artwork from the user's own game data at runtime; do not bundle extracted game textures or depend on another mod's icon pack.
- Preserve prior tested functionality when iterating. Prefer a narrowly scoped change and an incremented development build over unrelated refactoring.

## 2. Current scope and evidence

| Area | dev.66 status |
|---|---|
| Target | RAC2 NTSC-U, manifest version key `ntsc`; Windows x64 experimental build path |
| SDK | Locked 1.42.0, API minor 42 or newer required; do not assume compatibility with a newer SDK without verification |
| Main pause menu | Seven-row validated overlay, native actions, pointer selection; restricted layouts stay native |
| Options | Enhanced scrolling two-column layout; virtual Native+ entry after Mods |
| Native+ pages | Hub, mod browser/details/settings, preferences, Appearance, diagnostics/help |
| Camera, Sound, Controls, HelpDesk, Subtitles | Validated adapters with live native state and native actions |
| Video | Native on stock host; optional read-only Windows host bridge prototype |
| Weapons | Hybrid layout, custom Classic shell, native preview/grid logic/cursor/XP; generated silhouettes and themes |
| Gadgets | Native-art hybrid, enhanced typography and mouse selection; native equip logic |
| Title menu | Mods entry retained; not a comprehensive enhanced front-end renderer |
| Save/Load, Quick Select and other original pages | No complete independent replacement in dev.66 |
| PAL, NTSC-U v2, Linux, macOS, Android | Not supported/verified for Native+ by this archive; do not infer support from other glawks mods |
| Additional weapon slots | Not implemented; stock 24-slot grid remains |
| ESRGAN/NCNN | Discussed and experimented with outside the mod; not integrated in dev.66 |
| Testing | Source contains extensive mock tests and real dependency integration smoke test; historical live testing is not equivalent to a complete release qualification |

The manifest and `openrac_mod_load` enforce `rac2` / `ntsc`. Several planets have been explored during development, but no all-planet compatibility claim is made. The user has tested visual builds in game, supplied screenshots/logs and compared icon quality. Earlier README sections often describe the state of their individual development build; do not interpret those old restrictions or defaults as current ones.

## 3. Architecture: how the mod works

```mermaid
flowchart TD
    A[OpenRAC SDK callbacks] --> B[Read game phase and page]
    B --> C{Validate page and widgets}
    C -->|No| D[Restore or retain native UI]
    C -->|Yes| E[Capture owned native fields]
    E --> F[Publish render snapshot]
    F --> G[Menu overlay drawing]
    H[Pad and pointer input] --> I[Validated cursor adapter]
    I --> J[Native game actions]
    J --> B
```

### 3.1 SDK integration and lifecycle

`src/mod.cpp` is the central implementation (about 2,400 lines in dev.66). It uses C++17-compatible project code, with the xBRZ dependency built separately as C++20.

Entry points: `openrac_mod_load`, `openrac_mod_unload`, and the SDK mod-definition macro. Load validates game, regional version and SDK API; creates an owned-back SDK UI page; registers one Mods entry in title Options and pause Options when possible; installs frame, pad, menu-overlay, settings and mods-loaded callbacks; creates shared textures; and, when available, chains the equipment text and item-colour hooks.

| Callback / function | Responsibility |
|---|---|
| `on_frame` → `sync_options()` | Discover active native layout, synchronize UI state, dispatch adapter, restore on invalid transition |
| `on_frame` → `preload_runtime_icons()` | Prepare local game icons on safe gameplay ticks |
| `on_pad` → `options_pad()` | Page-scoped keyboard/controller/pointer adaptation, including virtual Options navigation |
| `on_overlay_phases(... OPENRAC_OVERLAY_MENU)` → `draw()` | Draw 512×448 reference-coordinate UI using SDK overlay primitives |
| SDK UI `event()`, `render()`, `back()` | Mods browser, Native+ hub, settings and navigation |
| `Text_ById` → `equipment_text_lookup` | Scoped native prompt/name replacement using a guest whitespace string, chained original |
| `Item_Colors` → `equipment_item_colors` | Preserve original behaviour, optionally tint native item colours and suppress matching native icon alpha only |
| `on_settings` | Read new values and refresh settings presentation |
| unload | Restore native changes, release textures and clear state |

State types: `View`, `Action`, `Row`, `Entry`, `Snapshot`, `HiddenPanel`, `OptionsLinks`, `WeaponsState`, `GadgetState`, `WeaponStick` and the drawing helper `Paint`. Snapshot and icon state use mutexes and some atomic variables; do not introduce unsynchronized cross-thread guest-memory access.

### 3.2 Native-state validation and restoration

Most native pages are identified via SDK-relocated symbols, resident menu objects, parent/child links and live widget callbacks. The existing checks include guest-range and page-range validation, callable functions, expected offsets/row IDs/counts, current phase, level and load counter, and appropriate object identity.

The Options parent discovery was expanded after a real planet transition exposed failed relocation. It can infer the live parent from consistent native Camera, Video and SDK mod-clone descriptors, but still requires the existing row/widget validations. Root validation permits the known seven-item layout, not restricted pause menus.

Native draw flags, label/resource pointers, slot coordinates and underlay colour words are deliberately captured and restored. Only restore when the original level/load/object identity is still valid and the value is still owned; do not overwrite another mod's changes. Key helpers: `restore_panels`, `restore_options`, `restore_weapons`, `restore_gadgets`, `restore_weapon_shell`, `restore_weapon_slots`, `restore_weapon_shift`, `restore_weapon_underlay`, `restore_font_probe`.

**Important:** a fallback log is often evidence of a working safety guard. Gather page descriptors, callback identities, row IDs and native screenshot instead of deleting validation checks.

### 3.3 Options and input

The SDK limits native menu registrations; Native+ adds a **virtual** row after Mods rather than patching the native item array. Mods is the carrier row. Boundary pad handling and pending intent choose the destination when the SDK page opens. The enhanced viewport scrolls 11 rows at a time. Intent is bounded by timeout and cleared on phase/level changes.

Native pages still own actual Save/Load/Quit and settings actions. Do not invoke destructive game commands when testing unintentionally.

Mouse input maps the SDK's centred 4:3 pointer space to the full overlay's aspect ratio. Clicks should only confirm valid visible rows; reject gaps, disabled entries, empty cells and out-of-bounds coordinates. Validated menu-object cursors are synchronized when necessary. Native-only layouts must remain operable.

Analogue translation for Weapons uses page-local state, directional hysteresis (56 engage / 42 release around neutral), axis preference near diagonals, then a 20-tick initial repeat delay and 7-tick repeats. A real mouse hit or held D-pad has priority. Reset input state on leaving pages. These constants are current code details, not an instruction to reuse them on every page.

A prior Gadgets bug occurred when Native+ injected Cross on mouse press while the built-in keyboard/mouse layer could confirm on release. dev.37 removed the duplicate owner; preserve the native confirmation path.

### 3.4 Presentation and fonts

- Default `Use native font` off: overlay renderer with Oxanium semibold (1), Rajdhani (2) or Pixel (0). Native-font experiment is limited to validated cases; native/overlay A/B comparison remains useful.
- At CMake configure time, `tools/generate_fonts.py` fetches verified Google Fonts sources and OFL notices, uses Pillow to construct an alpha atlas, and generates `nativeplus_fonts_generated.h`. There is no runtime font download. Missing atlas/upload falls back to Pixel.
- `Paint` draws text and textures at aspect-aware reference coordinates. Measure text before drawing; account for glyph bearings, cap-height stability, descenders, footer bounds and long remapped keys.
- `button_label` resolves actual active control bindings. Keyboard/Xbox text uses the chosen font; PlayStation symbols retain the SDK icon renderer.
- Keep native menu visibility gates and selection effects where not explicitly replaced.

The standard test aspect ratios are 4:3, 16:9 and 21:9; screenshot similarity at one resolution is insufficient.

### 3.5 Options child-page specifics

Read `sync_camera`, `sync_sound`, `sync_controls`, `sync_toggles`, `sync_video` for the exact current guards.

- Camera: validated Options child, cursor and native choices.
- Sound: reads the native 0–1024 volume values as percentages; native adjustment/mixer/persistence. Stereo/Mono based on native playback flag.
- Controls: Vibration and Quick Select Pause. Earlier dev.27–28 read the wrong object/flag addresses. dev.29 identifies two_toggle_b at GUI + 0x3CDB0, cursor + 0x2A8; flags at individually relocated 0x001A7BB2 and 0x001A7BB3. Do not resurrect fixed-address/two_toggle_a assumptions.
- HelpDesk/Subtitles: separate widget shapes and row signatures, live toggles; preserve native action ownership.
- Video: stock SDK 1.42 does not expose live host-private cursor/rows. Optional Windows export `openrac_rac2_video_snapshot_v1` gives a read-only snapshot. The included `host-patch/video-snapshot-sdk-1.42.0.patch` needs applying to an exact upstream OpenRAC source checkout and rebuilding the **host executable**. It is not a stock SDK feature or required for the rest of Native+. Without it, Video stays native. Prefer an upstream public API in future.

## 4. Weapons: current subsystem

### 4.1 Rendering modes

1. Enhanced Weapons off: native game.
2. Enhanced Weapons on, custom layout off: hybrid typography/mouse, original shell.
3. Custom layout on, Classic off: rectangular prototype; optional custom frame/grid shift.
4. Custom layout on, Classic on (default): procedurally generated chamfered Classic shell. Retains original slot interiors and cursor; optionally retains/tints the native underlay for a correct background behind icons and preview.

The shell is rendered over the native menu. Earlier dev.48 under-HUD experiment did not actually put the replacement below icons/preview in live game screenshots and was removed in dev.49. The current top-layer design uses transparent cut-outs, generated masks and a carefully scoped underlay rather than pretending to own all render layers. Retained native art can still have seams or native tints; do not claim pixel-exact replacement.

The native grid is 4 rows × 6 columns. Native icon spacing is 53.5 × 47 guest units; grid calibration, active item matching and mouse hit-testing must agree. The optional 12-guest-unit left shift is for the rectangular custom shell, not Classic. Classic intentionally ignores it.

Native labels use validated item-grid text buffers and pointers. `Text_ById` hook substitutes the Weapons Exit label (English ID 0x2D4F), conditionally drawing the overlay control prompt. Item names, ammo, native model preview, XP, selection and equip remain sourced from the game. This is not yet an independent inventory system.

### 4.2 Theme and palette

`weapon_palettes`, `read_weapon_style` and `theme_guest_blue` centralize colour decisions. Overlay colour words are RRGGBBAA; guest colours are AABBGGRR, and PS2 opacity has a 0–128 convention. Convert intentionally. Native blue/cyan item colours can be rehued in the validated page; preserve gold/orange/red/neutral upgrades and alpha. Do not recolour all items indiscriminately.

Theme indices: 0 original-style, 1 blue, 2 violet (fresh-install default), 3 amber, 4 grey. Opacity defaults to 91%. In-game Native+ hub > Appearance > Weapons theme writes the existing setting through SDK `setting_set_int`; no game restart required to reopen Weapons with the new palette. Launcher updates depend on the host delivering settings changes to the running game.

### 4.3 Gadgets

Retain native equipment grid/art/preview and real equip operations. Enhanced title/category headings, active localized gadget name and Exit/Equip labels are supported only under their own validation. Preserve visibility gates. Five hand-item cells, two backpacks and three foot-items have separately validated hitboxes. Do not write ownership/equipped IDs or force confirmation on both press and release.

## 5. Weapon icons: most recent development focus

### 5.1 Why runtime icons

dev.55–58 used supplied 256×256 icon images. That is no longer the approach. dev.59 removed those embedded images and implemented an independent extraction and reconstruction path using the player's locally available RAC2 HUD textures. No external PNG pack, other mod, AI server or runtime executable is needed.

The initial guessed icon ID formula `0xEA60 + item` was wrong. dev.60 corrected it using the **actual unsigned 16-bit HUD icon ID at item record +0x3C**, frame 0. Item IDs are not HUD IDs. Preserve this distinction for upgrades, new weapons and cache identity.

### 5.2 End-to-end data flow

```mermaid
flowchart TD
    A[Player's installed RAC2 data] --> B[Read sectors.tsv or disc.iso]
    B --> C[Locate level HUD header and five banks]
    D[Read current item record HUD ID] --> E[Decode indexed icon and CLUT]
    C --> E
    E --> F[Source RGBA fingerprint]
    F --> G{Valid disk mask?}
    G -->|Yes| H[Recreate neutral RGBA texture]
    G -->|No| I[Generate selected silhouette]
    I --> J{Valid result?}
    J -->|Yes| K[Save mask and upload texture]
    J -->|No| L[xBRZ or native fallback]
    H --> M[Validated Weapons draw with live tint]
    K --> M
```

**Data access:** `game_data_dir(self, "rac2", ...)/iso_data/rac2`. `LocalHud` reads a safe, bounded sector map or disc ISO, finds the level record in the TOC (GC reader starts at LBA 1001), extracts the HUD header (section 3) and five banks (4–8), handles lump compression and validates the record structure. These format constants are NTSC assumptions; inspect regional data before porting.

`rac2_hud_reader.hpp` resolves the actual icon record and frame; `native_icon.hpp` handles indexed RGBA conversion, PS2 CSM1 palette rearrangement, GS alpha normalization (0x80 = opaque), background/mask estimation and resizing. Reject malformed, empty or uncertain images. Do not modify the user's game files.

**Scheduling:** `preload_runtime_icons()` only during playable game phase and with relevant renderer settings/hook APIs. It reads the 24 known item records from the relocated item-map/table, up to four changed or missing textures per tick. It runs synchronously on the game thread, not a worker. No disk reading, generation or texture upload inside the drawing/item-colour hook. Early Weapons visit remains native; replacement eligibility is latched for that visit once preload completed. A failed slot remains native without blocking the others. Cache invalidates on level/load, actual ID or style/method change.

**Draw:** `equipment_item_colors` chains original first; validated item name, native grid position and matching texture gate the native icon's alpha suppression. Overlay draws neutral straight-alpha silhouette with the original/themed tint. If anything fails, do not erase the original icon. Remaining one-frame native-to-overlay transition behaviour should be verified rather than assuming zero flicker.

### 5.3 Upscaler choices

| Value | Method |
|---:|---|
| 0 | Bicubic (original baseline, separable interpolation since dev.61) |
| 1 | xBRZ (alpha-aware edge scaling, bounded intermediate dimensions) |
| 2 | Hybrid xBRZ + contour smoothing + bicubic |
| 3 | **Glawks Adaptive** (default) |
| 4 | Glawks Standard forced |
| 5 | Glawks Detail forced |
| 6 | Glawks Thin forced |
| 7 | Glawks Precision forced |

Glawks Adaptive uses CPU xBRZ, Gaussian prefiltering, grayscale closing, contrast, unsharp sharpening and stroke adjustments, threshold, Potrace vector contour tracing and native supersampled rasterization. 256×256 output, approximately 10% padding for the Glawks path, neutral white RGB plus alpha. Outline, if enabled, is applied after generation. The native implementation is not bit-for-bit identical to Python/Pillow/Potrace CLI experiments in Icon Lab.

dev.66 defaults to method 3, **filled** silhouette (`weapons_icon_outline=false`). Historical dev.63 defaulted to outline; do not use that as the current default. The outline option remains available (eight-pixel inner contour). Return to gameplay after switching style or upscaler to trigger preload, then reopen Weapons. Persisted existing settings may override new-build defaults.

### 5.4 Stock weapons and current Adaptive mapping

The order below matches `preload_items` and `hd_weapons::slot`; IDs are stock item numbers, NOT HUD icon IDs. The latter must be read from the current record. Accepted aliases include upgrades and Mega/Ultra prefixes; Synthenoid/Kilonoid accept singular and plural after dev.57.

| Slot (0-based) | Item ID | Weapon | dev.66 Adaptive |
|---:|---:|---|---|
| 0 | 30 | Lancer | Detail |
| 1 | 42 | Gravity Bomb | Standard |
| 2 | 22 | Chopper | Detail |
| 3 | 24 | Seeker Gun | Detail |
| 4 | 23 | Pulse Rifle | Detail |
| 5 | 41 | Miniturret Glove | Individual override |
| 6 | 26 | Blitz Gun | Standard |
| 7 | 45 | Shield Charger | Detail |
| 8 | 31 | Synthenoid | Standard |
| 9 | 29 | Lava Gun | Precision |
| 10 | 37 | Bouncer | Standard |
| 11 | 27 | Minirocket Tube | Standard |
| 12 | 28 | Plasma Coil | Detail |
| 13 | 25 | Hoverbomb Gun | Individual override |
| 14 | 32 | Spiderbot Glove | Precision |
| 15 | 16 | Sheepinator | Precision |
| 16 | 18 | Tesla Claw | Standard |
| 17 | 12 | Bomb Glove | Detail |
| 18 | 53 | Walloper | Standard |
| 19 | 14 | Visibomb Gun | Standard |
| 20 | 17 | Decoy Glove | Detail |
| 21 | 43 | Zodiac | Individual override |
| 22 | 44 | RYNO II | Precision |
| 23 | 9 | Clank Zapper | Individual override |

The dev.65 Icon Lab v2 mapping had eight each of Standard, Detail and Precision. dev.66 only changes four former Precision items. `tools/glawks-adaptive-v2.json` is the historical mapping; `tools/glawks-adaptive-v3-overrides.json` records the changes; **the actual runtime authority is `src/glawks_trace.hpp`**, not the JSON.

### 5.5 Exact dev.66 profiles

| Profile | Blur | Closing | Contrast | Sharpen % | Threshold | Stroke | Alphamax | Tolerance |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard | 1.50 | 1 | 1 | 75 | 112 | 0 | .65 | .05 |
| Detail | .85 | 0 | 1.75 | 100 | 112 | 0 | .65 | .05 |
| Thin | 1.25 | .5 | 2.50 | 75 | 112 | 0 | .65 | .05 |
| Precision | .60 | 0 | 2 | 100 | 128 | -1 | .40 | .01 |
| Clank Zapper | .60 | 1.0 | 3.00 | 200 | 198 | -1 | 1.34 | 1.00 |
| Miniturret Glove | 1.05 | 1.5 | 1.15 | 200 | 182 | -1 | 1.34 | 1.00 |
| Hoverbomb Gun | 1.10 | 0 | 2.65 | 150 | 254 | 0 | .05 | .03 |
| Zodiac | .40 | 0 | 1.95 | 0 | 230 | +1 | .79 | .62 |

Four overrides use turdsize 0 and curve optimization. High threshold 254 may reject or distort Hoverbomb Gun depending on native preprocessing. Inspect actual visuals. The four overrides apply only to Adaptive; forced presets keep their existing parameters.

### 5.6 Persistent cache

Location: SDK writable `data_dir(self)/runtime-icons/rac2-ntsc`. Each file contains a 256×256 alpha mask (65,536 payload bytes), magic `NATIVEPLUS-MASK-1`, and payload checksum. The cache reader requires exact size, valid header/checksum and nonempty alpha. Neutral white RGB is reconstructed on read to allow tint changes without regeneration.

Filename: cache revision + actual HUD ID + source dimensions + output size + outline/filled + upscaler + profile variant + decoded source RGBA fingerprint. Hash uses the FNV-1a-style 64-bit implementation in `runtime_icon_cache.hpp`. The 20 unaffected stock-weapon profiles retain legacy `g1_*` tags; the four individualized tags are `g2_clank_zapper`, `g2_miniturret_glove`, `g2_hoverbomb_gun`, `g2_zodiac`. No manual cache deletion necessary for dev.66.

A failed Potrace trace falls back to xBRZ; never save this fallback under a successful Glawks cache key. If generation or upload fails, use native icon. A disk hit skips reconstruction but still requires source decoding/fingerprinting and GPU texture upload. Increment algorithm revision or affected profile tag after output-affecting parameter/algorithm changes. Do not invalidate unrelated cached images unnecessarily. No cache file must be shipped.

## 6. Icon Lab and possible ESRGAN work (NOT current implementation)

In separate experiments, Icon Lab 0.12 was used to compare upscale/trace methods and tune Adaptive. User observed that ESRGAN Anime + Gentle Trace was especially promising for Spiderbot and Clank artwork; xBRZ alone looked too rough on certain fine details. Blitz Gun mouth/line detail and thin silhouettes are useful regression cases. These are visual observations, not objective scores or universal improvements.

Possible future work:
1. Establish reproducible comparisons of the same decoded native source (native, baseline xBRZ, current Adaptive, ESRGAN Anime + Gentle Trace).
2. Investigate an optional NCNN CPU inference backend and its platform/compiler/dependency/model-licence implications. Do not integrate a Python process or server dependency into the normal game path.
3. Keep the existing Glawks Adaptive result available immediately; replace it with a successfully generated and validated improved icon only at a safe boundary (e.g. before the next Weapons visit).
4. If making generation asynchronous, copy immutable source pixels/settings/jobs on an authorized game-thread tick; isolate CPU work; do guest access and SDK texture upload on their appropriate SDK thread; cancel stale jobs on level/load/style changes. Check SDK thread guarantees first.
5. Bound CPU concurrency according to machine capacity. The maintainer discussed using 2–4 cores on higher-core systems, not using every core by default. Benchmark cold start, frame time, memory and package-size overhead; unload the model after jobs finish if practical.
6. Include model identity, backend and trace parameters in a separate cache namespace; keep plain Adaptive/xBRZ/native fallback on unsupported platforms, missing models, failed inference or bad masks.

No ESRGAN/NCNN code, model weights, worker pool, GPU dependency or related runtime capability is included in dev.66. Do not claim an integrated AI icon pipeline.

## 7. Source map (dev.66)

| Path | Purpose |
|---|---|
| `src/mod.cpp` | SDK lifecycle, state, page discovery, adapters, input, hooks, icon orchestration, renderer |
| `src/classic_weapons.h` | Procedural Classic shell geometry and mask textures |
| `src/hd_weapons.h` | Normalize localized English weapon names, match upgrades and stock slots (legacy name; no embedded art) |
| `src/native_icon.hpp` | Image type, palette/alpha decoding, mask estimation, upscale enum and non-tracing generators |
| `src/glawks_trace.hpp` | Adaptive mapping, profile parameter sets, preprocessing, Potrace tracing and rasterization |
| `src/rac2_disc_icons.hpp` | Disc sector reader, local HUD bank loading and lump decompression |
| `src/rac2_hud_reader.hpp` | Bounds-checked HUD record/frame lookup and decode |
| `src/runtime_icon_cache.hpp` | Mask paths, hash/checksum, validating reads and temporary-file writes |
| `src/font_atlas.h` | Select generated atlas or fallback |
| `src/video_bridge.h` | Optional host snapshot ABI |
| `tools/generate_fonts.py` | Build-time font preparation |
| `tools/glawks-adaptive-v2.json` | Icon Lab baseline mapping reference |
| `tools/glawks-adaptive-v3-overrides.json` | Exact dev.66 individualized profiles reference |
| `tests/menu_test.cpp` | Mock integration tests; includes main implementation and simulates game/SDK state |
| `tests/mock/openrac/openrac_mod.h` | Test-only SDK subset; not ABI-compatible with the real SDK |
| `tests/runtime_icon_test.cpp`, `tests/runtime_icon_fixture.hpp` | Synthetic icon/decode/cache/profile tests and optional actual dependency smoke tests |
| `host-patch/video-snapshot-sdk-1.42.0.patch` | Optional read-only Windows Video host bridge |
| `openrac-mod.json` | Mod identity, API, game/version support and launcher settings |
| `sdk.lock` | SDK version, download URL and checksum |
| `CMakeLists.txt`, `build.cmd`, `build.ps1` | Build, dependency integration, tests and Windows ZIP packaging |
| `README.md` | Extensive chronological changelog dev.19–66; valuable details for debugging old regressions |
| `LICENSE`, `NOTICE.md` | Project and third-party distribution terms |

### Upstream research starting points

These references are recorded by the source README. Inspect the exact current SDK/decomp revision; they are not evidence of ABI compatibility across versions.

- OpenRAC SDK 1.42.0: `include/openrac/openrac_mod.h`, `port/game/rac2/host/options.c`, `port/game/rac2/host/mod_pages.c`.
- RAC2 decomp: menu pages `002C7748-panels-g8.c`, `002CAB00-g8.c`, `0033F030.c`, `0029BCC8.c`; item grid `00337210.c` (DrawItemGrid), `00346710-rc2.c`, `00345358-shop-g8.c`, `003478F0-grid-g8.c`, `00336A78.c`, `002CD3C0.c`.
- Asset format references: `extractor/wads.py`, `extractor/formats.py`, `tools/openrac_common/disc_files.py`, `port/assets/world/hud.h`.
- Verify any new callback signature against the real SDK header and original source, rather than trusting the mock.

## 8. Building and packaging

The maintainer normally uses ForgeDock on Windows x64 (Ryzen 9 7950X3D / RTX 4090 / 64 GB RAM). Provide a complete buildable source ZIP for testing, not an isolated replacement file unless requested. A `build.cmd` entry point is important for ForgeDock.

1. Import the source ZIP in ForgeDock or extract in a fresh folder.
2. Run `call build.cmd` (or `build.cmd` from Command Prompt). Optionally `build.cmd "C:\path\to\unpacked\sdk"`.
3. `build.ps1` finds `OPENRAC_SDK`, local `.sdk`, or `%LOCALAPPDATA%\ForgeDock\sdk-cache\openrac-mod-sdk-1.42.0`. Otherwise downloads the pinned archive and checks SHA256.
4. Configures CMake with `-A x64`, `-DOpenRACMod_DIR=<sdk>\cmake`, `-DBUILD_TESTING=ON`, builds Release and runs CTest.
5. Checks for `build/package/native_plus/lib/windows-x86_64/native_plus.dll`; copies licence/notice files.
6. Output: `dist/rac2-native-plus-0.1.0-dev.66-windows-x86_64.zip`. Replace the earlier installed Native+ package; do not load two builds simultaneously.

Pinned SDK URL: https://github.com/OpenRAC/OpenRAC/releases/download/sdk-v1.42.0/openrac-mod-sdk-1.42.0.zip

SDK SHA-256: `f16093e5bc93a697be5a69bdf80c2cb87b9c8d8e2f0105af9d76cc0e8ee7bcf1`.

### Dependencies

- OpenRAC SDK 1.42.0; CMake ≥ 3.20 and suitable Windows C/C++ toolchain. Choose ForgeDock's supported RAC2 toolchain rather than assuming a random compiler works.
- xBRZ 1.8 from https://github.com/atheros/xbrzscale, revision `a2d8dce723e8fab548bf8460b46eeebfc64abca6`, static scaler only, C++20. Offline override `NATIVEPLUS_XBRZ_SOURCE_DIR` points to root containing `xbrz/`.
- Potrace 1.16 (core C library, C99), static linkage; SHA256 `be8248a17dedd6ccbaab2fcc45835bb0502d062e40fbded3bc56028ce5eb7acc`. Direct CMake build must define `HAVE_INTTYPES_H=1` (dev.65.1 Windows fix). Offline override `NATIVEPLUS_POTRACE_SOURCE_DIR` points to extracted source root. `-DNATIVEPLUS_WITH_POTRACE=OFF` disables tracing and retains fallback.
- Python 3/Pillow for optional font generation/cache. If unavailable, Pixel font fallback. Dependency downloads are at build time; no AI models in mod.

For dev.67 or later, synchronize version across manifest, C++ version/log strings, package output name, README and source archive. Keep settings keys stable when semantics are unchanged, especially the existing v2 keys. Older persisted settings can override defaults.

For an eventual OpenRAC community release: glawks's other mods use platform matrix builds and attestation so the listing can show Built by CI. This source ZIP has **no CI workflow**. Add/test real multi-platform support and attestation separately, using the actual upstream release requirements. Do not infer that a Windows ZIP is a published cross-platform release. Do not push/tag or publish experimental versions unless requested.

## 9. Tests and troubleshooting

### 9.1 Local tests

Mock menu regression with baseline dependencies absent:

```sh
g++ -std=c++17 -O2 -pthread -Itests/mock tests/menu_test.cpp -o /tmp/nativeplus_menu_test
/tmp/nativeplus_menu_test
g++ -std=c++17 -O2 tests/runtime_icon_test.cpp -o /tmp/nativeplus_icon_test
/tmp/nativeplus_icon_test
```

For extra memory/undefined behaviour coverage, build the menu test with `-fsanitize=undefined` and optionally a locally generated fixture atlas (generator `--local-test-font`, include its output path). These are synthetic fixtures and mock SDK structs, not real game render tests. Windows script enables CTest's `nativeplus_icon_test` against the same actual xBRZ/Potrace libraries when enabled. Do not describe the standalone fallback compile as testing actual Potrace/xBRZ, Windows SDK ABI or in-game behaviour.

### 9.2 Focused real-game test matrix

| Test | Expected |
|---|---|
| Native+ fresh install + existing saved config | Correct default vs persisted settings; one Mods entry |
| Overlay off / Native font / Pixel fallback | Usable native/original fallback; no duplicate text |
| Pause root on several planets, restricted menu | Valid seven-row enhanced; restricted/unknown native |
| Options scroll, virtual Mods/Native+ boundary | Correct selection, routing and Back; native actions intact |
| Camera/Sound/Controls/HelpDesk/Subtitles | Live values update; settings persist natively |
| Video without host patch | Original Video screen |
| Weapons in native/hybrid/Classic/rectangle modes | No blank panels, seams identified, preview and XP visible |
| Controller D-pad and analogue all four directions | No skips, repeat problems, stuck axes or unexpected equip |
| Keyboard/pointer/wheel, long bindings, clicks in gaps | Correct target; no double activation; coherent prompts |
| Gadgets with missing inventory and mouse equip | Empty slots safe, only one native confirmation |
| All 24 base/upgraded icons, challenge-mode prefixes | Correct silhouette, slot, tint and native fallback |
| Change icon style/upscaler; return to gameplay | Correct preload, then new icon style on next visit |
| First launch, second launch, new level/save | Bounded preload, cache hits, no stale icon IDs or textures |
| Theme and opacity change, reopen page | Correct recolouring; gold/red/neutral distinctions maintained |
| 4:3, 16:9, 21:9, different HUD resolutions | Text and inputs aligned, prompts not clipped |
| Exit menu, death, load, planet transition, unload | Restore original native fields and release old textures |

Test new regional versions separately; collect logs and compare native screenshots before enabling the mod for them. Use a disposable test save for destructive actions. Do not claim a mock-generated frame proves actual in-game rendering.

### 9.3 Useful log prefixes

- `Native+ dev.66:`, `Native+ probe registration:` — registration/availability.
- `Native+ options probe:`, `Native+ planet probe:`, `Native+ menu survey:`, `Native+ submenu survey:` — identities, table/row shape, refusal or restoration.
- `Native+ root state:`, `Native+ root fallback:` — seven-entry adapter.
- `Native+ Controls state:` — actual live cursor/flags.
- `Native+ Weapons state:`, `Native+ Weapons hybrid active`, `Native+ Gadgets state:` — equipment identity and layout.
- `Native+ equipment text hook`, `Native+ Gadgets name hook` — scoped text hooks.
- `Native+ Runtime HUD:`, `Native+ Runtime preload:`, `Native+ Runtime menu:`, `Native+ Runtime generator:` — actual HUD IDs, source size, cache/generator state, completion and fallback.
- `Native+ Classic weapon masks:`, `Native+ font textures:` — texture availability.
- `Native+ Video bridge:` — optional host snapshot.

When debugging, collect exact build/source version, SDK, game region, level ID, loaded save, settings, controls, screen aspect/HUD configuration, expected vs actual behaviour, screenshot and complete relevant startup/transition log. Preserve the minimal reproduction. Reproduce unsupported paths natively first before blaming Native+.

## 10. Development history (condensed)

| Builds | Main change / lesson |
|---|---|
| Early work–dev.18 | Mod browser, native vs overlay approach, suppression and fallback prototypes |
| dev.19–21 | Actual enhanced Options, custom font atlases and device-aware footer |
| dev.22–25 | Virtual Native+ row, scrolling, analogue/mouse, relocation and live parent discovery |
| dev.26–32 | Sound, Controls (two corrections), optional Video bridge, HelpDesk/Subtitles and mouse adapters |
| dev.33–34 | Full seven-row pause-root experiment, more planet signatures, mouse support |
| dev.35–41 | Weapons/Gadgets hybrids, scoped native text hooks, single-owner gadget mouse confirmation, font fitting/cap-height |
| dev.42–47 | Custom Weapons shell, slots/theme/grid shift, analogue fix, Classic recreation and masks |
| dev.48–50 | Under-HUD layering experiment abandoned; refine top-layer cut-outs, validated tinted underlay |
| dev.51–54 | Default preset keys, item-colour hook, in-game theme selector, title seam |
| dev.55–58 | 24 externally supplied HD icons, grid alignment, upgrade aliases, revised pack |
| dev.59–60 | Remove embedded art; local HUD extraction, corrected actual HUD ID mapping |
| dev.61–63 | Faster bicubic, four-icon gameplay preload, persistent mask cache, outline option |
| dev.63.2 | Licence-only transition to GPL-3.0-only |
| dev.64 | xBRZ and Hybrid comparison |
| dev.65–65.1 | Glawks Adaptive, active tracing pipeline, filled default, CMake/Potrace/MSVC fixes |
| dev.66 | Four per-weapon adaptive profiles, selective versioned mask-cache invalidation |

## 11. Outstanding roadmap and tradeoffs

These are suggested investigation priorities derived from the source and our prior project discussions, not promises or explicit instructions to start implementation.

### Near term: stabilize dev.66

- Confirm all four newly tuned icons on real game saves, including upgraded variants. Capture known icon regressions (Blitz details, Clank, Spiderbot, thin lines).
- Measure cold-start frame hitch vs cache-hit path; validate early pause behaviour and remaining first-frame transitions.
- Confirm theme recolour, opacity, Classic shell seams, mouse/controller/keyboard parity across tested planets.
- Keep icon generation predictable; avoid changing rendering/input simultaneously with silhouette algorithms.

### Medium term: optional advanced icon backend

Evaluate ESRGAN/NCNN in a standalone experiment, with explicit go/no-go criteria for visual quality, correctness, runtime performance, licensing and package size. See Section 6. Prefer optional per-icon improvement rather than replacing Glawks Adaptive wholesale.

### Larger architectural work: extensibility

- Fully independent expandable weapon-menu navigation, paging or scrolling for extra weapons.
- Replace the fixed 24-entry mapping with a validated data model that can discover additional item records. Do not simply increase array sizes: native grid/preview/equip/cursor code currently assumes original structure; additional weapons may require SDK/game changes or a separate adapter.
- Treat custom weapon gameplay implementation as a separate project from the menu display. Native+ must be able to draw/select safely; it does not create new weapon mechanics.
- Decide whether to continue hybrid overlay approach or investigate public render-layer/geometry facilities; prior under-HUD attempt failed. Consider incremental adapter extraction out of `mod.cpp` only after tests cover the behaviour.
- Port PAL and NTSC-U v2 through verified per-version/relocation descriptors and asset-format probes. Keep the manifest allowlist conservative until tested. Related Ammo-Max's NTSC-v2 missing native draw visual issue is **not** a confirmed Native+ defect; do not import that assumption.
- Explore remaining pages and upstream Video snapshot/render API support. Front-end phase support is a separate concern.
- Stabilize and build platform support before distribution.

## 12. Licensing and release hygiene

Project-authored files are GPL-3.0-only (copyright glawks 2026). Preserve SPDX notices, `LICENSE` and `NOTICE.md`.

- xBRZ 1.8 comes with GPLv3 and the upstream special linking exception; retain the upstream terms and provide exact corresponding source as described by the project's notices.
- Potrace 1.16 core is GPL-2.0-or-later; preserve COPYING and corresponding source.
- Oxanium/Rajdhani remain under SIL OFL 1.1; include their individual notices if distributing generated atlases.
- OpenRAC SDK and upstream host patch context have their own terms.
- No extracted RAC2 art, disk masks, external weapon icon PNGs or another mod's implementation should be distributed in a Native+ package. No actual game ISO should enter a source ZIP.

Read current component terms and seek suitable clarification for new models/dependencies before release. This section records project distribution requirements, not legal advice.

## 13. Instructions for another AI or coding assistant

**Copy/paste this section as a starting brief:**

> You are assisting glawks with RAC2 Native+, an experimental OpenRAC mod. Start from the exact latest source ZIP supplied by the maintainer; the documented baseline is dev.66, SDK 1.42.0, NTSC-U. Read openrac-mod.json, README.md, sdk.lock, relevant source and tests. Respect the native game as the source of truth. Verify exact SDK interfaces, page signatures and current object identity before writing guest memory. Keep native fallback and conditional restoration intact. Never blindly disable guards to make a page appear. Preserve controller/keyboard/mouse parity and existing settings keys. Do not introduce double confirmations, writes to ownership/save data, arbitrary offsets, unrelated changes or bundled game artwork. Icon generation must not happen in the menu draw hook. Distinguish mock and real dependency tests from actual in-game verification. Provide a focused incremented source build, build.cmd, a changelog, test results and precise in-game verification steps. Do not publish, push, tag, or alter other mods unless explicitly requested. If the user says “speaking technically” or “don't make changes”, discuss feasibility only. Ask for the actual latest logs/source if an assumption cannot be checked.

### Efficient workflow (especially with limited AI allowance)

1. Supply this handover and the relevant current source archive at the start of a new session.
2. Give one well-defined target (e.g. fix one icon profile, investigate the missing underline, or prototype a new rendering mechanism).
3. Ask for the relevant file/function and likely failure before changing the whole project. Do not send all 2,400 lines to a model for every small issue if local tooling can identify the scope.
4. Do lightweight comparisons, log parsing and source searches locally where possible; use higher-reasoning assistance for genuinely difficult reverse engineering. The user's local Qwen3.8-27B Q5_K_M in LM Studio can assist with bounded tasks, but validate its edits like any other model.
5. Write/update a focused regression test where appropriate, make the smallest reliable change, then compile.
6. Provide source ZIP with next version, preserve last-known-good build, and test in actual OpenRAC through ForgeDock.
7. Record the working result and failures in a short changelog and update the handover when architecture, current defaults or support changes. No need to reconstruct long chat histories.

### Per-build handover template

- Baseline → new version:
- Goal and non-goals:
- Files/functions changed:
- Changes to settings/defaults, cache format/tag or SDK:
- Unit/mock results:
- Real linked-dependency result:
- Windows build result:
- In-game verification (region, level, input, aspect):
- Remaining issue/known fallback:
- Next smallest useful action:

## 14. Sources and verification status

Primary source reviewed: `RAC2-Native-Plus-0.1.0-dev.66-source.zip` (SHA-256 `ce2953334e497714df64dadf8f5f87302f842d945eb9d4fbab2ccfca41d5585d`). The archive contains the full current README and project code, tests and build files. The architecture, settings, profile parameters and paths in this handbook were checked against that source; user observations and future work are identified separately. It is not a statement that every historical dev build was inspected, nor that every feature has been certified in-game.

Documentation-session verification (4 December 2026):
- Standalone C++17 mock menu integration: **PASS**.
- Standalone C++17 synthetic icon suite: **PASS** (including exact dev.66 mapping/overrides, selective cache invalidation, decode/extraction, cache corruption recovery, masks and prefilters).
- Real linked xBRZ/Potrace integration, Windows SDK build and actual RAC2 rendering were **not run** in this session. Both standalone tests above omit the optional external dependency macros.

Use an updated source archive if newer than the documented snapshot. In case of conflict, the actual newest manifest and code, real SDK API and current test logs take precedence over this handover.

