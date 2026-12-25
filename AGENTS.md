# Native+ development instructions
Start with docs/NativePlus-Dev67-Brief.md and docs/Development-Log.md (recent entries; older ones are in docs/Development-Log-Archive.md, read only when needed). Read docs/NativePlus-Menu-Regression.md for the active issue and docs/NativePlus-Developer-Handover.md for the historical technical reference. Current source and SDK supersede historical claims.
- Work on dev; preserve main and baseline tags. Do not force-push, publish releases or push version tags without glawks's explicit request. Keep changes scoped and reviewable.
- Native behavior first; genuine native presentation option plus enhanced mode. Preserve safety checks, restoration and native fallback. Test controller, keyboard and mouse.
- Preserve runtime icon generation and cache; default Glawks Adaptive. Keep active experiment controls but remove obsolete options after auditing them.
- Preserve build.cmd, build.ps1, CMake and pinned SDK workflow. ForgeDock imports source ZIPs on Windows; keep build entry points at project root. Increment version consistently for test builds (openrac-mod.json and src/mod.cpp).
- .github/workflows/build-and-release.yml builds all five platforms. A "release: publish vX.Y.Z" commit on main, or a vX.Y.Z tag, publishes a release; put its player notes in docs/releases/vX.Y.Z.md.
- Record actual tests and remaining in-game checks in docs/Development-Log.md, 3-5 lines per version. Keep the last five versions there and move older entries to docs/Development-Log-Archive.md. Do not claim in-game verification from mocks or compilation alone.
- Never commit game data, extracted assets, runtime caches, secrets or local build output.
