# Native+ dev67 — Claude / developer starting brief

**Maintainer:** glawks (glawks) | **Date:** 5 December 2026
**Baseline:** 0.1.0-dev.66, RAC2 NTSC-U, OpenRAC Mod SDK 1.42.0

Read this file first, then NativePlus-Developer-Handover.md (the unchanged 4 December technical handbook), NativePlus-Menu-Regression.md and the supplied source ZIP. This brief supersedes older roadmap priorities and design instructions, not verified historical facts. Treat source and current upstream interfaces as authoritative.

## Mission

Restore reliable menus after the upstream integration/repositioning of Keyboard and Mouse. We have made many attempts to implement menu behaviour in previous builds; take a fresh architectural look. The exact cause remains unconfirmed. The highest priority is native behaviour and robust fallbacks, not another cosmetic redesign.

## Native-first architecture and visual choice

- Prefer the original game/OpenRAC state, navigation, input, transitions, callbacks, sounds, settings and persistence. Avoid parallel state machines and double input ownership.
- Investigate supported SDK hooks, native page registration, rendering, geometry and asset enhancement before duplicating behaviour. Use validated relocation or stable identities and live descriptors where available; don't just substitute hardcoded addresses or row indices.
- Provide a genuinely **Native** presentation option using the existing game renderer and its own geometry, fonts, textures and effects where possible. This is not merely a custom overlay with a native-looking font. Native mode should retain useful mod enhancements wherever safe, and permit untouched original pages.
- Retain **Enhanced** presentation with existing higher-resolution fonts, themes, icon options and expanded layout potential. Keep it visually consistent with RAC2's aesthetic, avoiding generic dashboards, cards and trendy application styling. Use existing runtime native resources rather than distributing copied game art.
- Both modes should share native behaviour wherever possible. If a custom view is required (e.g. future expanded weapon capacity), explain why and reuse the existing game actions. Do not implement additional weapons now.
- Unknown or partially validated pages must stay fully usable. Never suppress native drawing/input until the replacement is ready and validated. Restore only owned changes on failure, transitions, unload and level changes. Preserve existing safeguards and do not bypass validation.

## Configuration cleanup

Audit all settings in manifest, in-game UI, persistence and implementation. Classify each as permanent player preference, active experiment, diagnostic, or obsolete. Keep meaningful customisation (native/enhanced, fonts/themes, icon style) and useful sliders/toggles for features still being actively refined. Do not impose an arbitrary setting count. Remove stale A/B switches, redundant tuning controls and superseded code only after checking dependencies, fallback use and evidence of completed testing. Consolidate related options and use proven defaults. Separate developer controls from routine player settings; keep diagnostic access, avoid log spam. Preserve compatible setting keys and safely migrate older configurations. Document each retention, consolidation or removal and reason. Keep launcher and in-game settings aligned.

## Preserve the working subsystems

- Runtime local HUD icon extraction, actual HUD IDs, persistent cache, bounded gameplay preload and safe per-icon fallback. Glawks Adaptive default and filled style; preserve the dev66 per-weapon tuning and meaningful icon preferences.
- Existing Weapons and Gadgets functionality: native equip/preview/XP, grid navigation, validated cursor and mouse behavior, theme/opacity, live setting updates, device-aware prompts. Preserve font atlas and Pixel fallback.
- Do not regress title/pause entry, Mods browser, save/load actions or unrelated features.
- Maintain GPL-3.0-only project terms, third-party notices and source obligations; no game ISO, extracted game textures or generated disk caches in distribution.
- No ESRGAN/NCNN integration, additional weapons, new regional/platform support or unrelated redesign for this iteration. Keep future portability in mind without claiming untested support.

## Investigation and delivery order

1. Read the actual baseline, README, manifest, SDK lock, tests and current upstream OpenRAC source. Compare the recent keyboard/mouse and options/menu registration changes against the previously compatible revision. Record exact commits and API versions; do not assume a new SDK is necessary.
2. Trace native page lifecycle, root/Options identification, live parent links, callbacks, input ownership, render suppression and restoration. Separate wrong-page classification from an input-routing or visibility failure. Verify the Mods path and port-added pages independently.
3. Present the evidence-backed root cause, design tradeoffs and which pieces can be retained, simplified or replaced. If source access is missing, state the limitation rather than inventing API calls. Use a minimal regression reproduction and targeted tests before changing code.
4. Fix the regression first. Refactor the menu architecture in reviewable stages as needed; do not rewrite unrelated subsystems. Ensure fallback works even where no enhanced adapter exists. Audit settings after the functional baseline is stable.
5. Package a complete, separately versioned dev67 source ZIP with changelog, updated handover, test status and concise in-game test instructions. Preserve dev66 for rollback. If multiple test iterations are needed, increment version identifiers consistently; keep all outputs distinguishable.

## ForgeDock build environment

ForgeDock is glawks's local Windows x64 build manager, not a Native+ dependency. It imports complete source ZIP archives into a project workspace and runs their build entry point. glawks uses Windows 11 x64, MSVC/LLVM and CMake; ForgeDock can use Ninja on other projects. For Native+ specifically, the existing build.cmd/build.ps1, CMake configuration, SDK lock and packaging are the source of truth. Preserve those scripts, dependency pinning, manifest and output structure. The dev66 handbook explains the exact commands, SDK lookup, xBRZ/Potrace/font dependencies and packaging. Do not replace the build system or install ForgeDock. Supply a fully buildable source ZIP, not just a DLL or isolated replacement files. Keep version strings, manifest and package names consistent. If updating SDK, justify and test against the actual new API.

glawks will build and test on his Ryzen 9 7950X3D / RTX 4090 / 64 GB system. Local tests, actual linked-dependency tests, Windows compilation and in-game checks are distinct; clearly report which were performed. Future public releases require verified platform matrix builds and attestation for OpenRAC Mods. This task does not authorize public release, pushing, tagging or upstream changes.

## Acceptance

Every current Options entry can be opened, used and exited with controller, keyboard and mouse as supported by native game/port; no invisible pages, wrong selections or duplicate confirmations. Native and enhanced modes preserve behavior. Unknown/reordered/added entries fail safely. Verify transitions across planets, repeated open/back, different saves and aspect ratios, settings persistence and existing icon functionality. See regression notes and the full historical test matrix. glawks's live tests are required before declaring the fix verified.

## Handover discipline

Use concise, focused source inspection and tests to avoid repeating completed experiments. After each build record baseline/new version, actual cause/evidence, files changed, setting migrations, SDK/cache changes, tests run, unresolved limitations and the next specific in-game checks. Update the current handbook when facts change. Do not treat historical documentation or speculative diagnosis as current verified code.
