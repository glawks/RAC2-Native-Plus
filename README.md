# RAC2 Native+

An [OpenRAC](https://openrac.dev) mod that redraws the pause menus of Ratchet & Clank: Going Commando at high resolution, in a theme and colour you choose. It also adds an in-game mod browser and sharper weapon icons. Mod id: `rac2-native-plus`.

**This is an early release, and feedback is what it is for.** It has been played on Windows only. The Linux and macOS builds have not been tried in the game yet.

## What it does

- **Themed menus:** the pause menu, Weapons, Gadgets, Items, Quick Select, Options, Help, Specials, Save and Load, and most of the pages inside them. With OpenRAC's dev build (see Install), the title screen's menus too.
- **Themed HUD:** the ammo, health and bolt panels while playing, in the same colours. It can be turned off in the mod's settings.
- **Three pause themes:** Default follows the game's own layout, Proto gives the main pause menu the look of the game's prototype and is the same as Default everywhere else, and Native+ has its own frames and lists.
- **Six colourways:** Classic, Blue, Violet, Amber, Grey, or your own red, green and blue.
- **Sharper icons:** weapon, gadget and item icons are rebuilt at a higher resolution from your own copy of the game.
- **Equipped weapon marked:** the weapon in your hand has a light outline on the Weapons page, custom weapons too.
- **Mouse support** on the equipment screens, menu lists, Save and Load, with the game's cursor sound when you point at another row (it can be switched off), and the left stick works as a D-pad.
- **Mod browser:** see your installed mods and their current settings from the pause menu. Native+'s own settings can be changed there. With OpenRAC's dev build, so can other mods', and a mod with its own menu, such as Dead Aim, opens it from the list; on the stable OpenRAC they are changed in the launcher.

The game still handles selection, saving and sounds. If Native+ does not recognise a page, the game's own page stays.

On the stable OpenRAC 1.2.0, icons and backgrounds in the menus can flicker. OpenRAC fixed this in its dev build `1.2.1-dev.1046121`. If you stay on 1.2.0, set anti-aliasing to 2 samples or more, with enhanced graphics off.

## Install

You need OpenRAC with Going Commando set up from the **NTSC-U v1.01** disc, the **NTSC-U v2.00** Greatest Hits disc (SCUS-97268) or the **PAL** disc (SCES-51607) in English, French, German, Spanish or Italian. Native+ uses the game's own words where the disc has them. The rest are Native+'s own draft translations, and corrections are welcome (`src/words.hpp`). Other discs are not supported yet.

Native+ works on the stable OpenRAC 1.2.0. The themed title screen, the themed rows of Video and of Keyboard and Mouse, and the changes to other mods' settings and menus need OpenRAC's dev build `1.2.1-dev.1046121` or later. On 1.2.0 those parts stay as they are without Native+.

1. In the OpenRAC launcher, open the **Mods** tab and choose **Add from a link**.
2. Paste `https://github.com/glawks/RAC2-Native-Plus`.

Or download `rac2-native-plus-<version>.zip` from [Releases](https://github.com/glawks/RAC2-Native-Plus/releases) and add it in the Mods tab. That ZIP works on every platform. If you have an older test build, remove it first.

| Platform | Built | Played in game |
|---|---|---|
| Windows x86_64 | yes | yes |
| Linux x86_64, Linux aarch64 | yes | not yet |
| macOS arm64, macOS x86_64 | yes | not yet |

The first time you play, the icons take a little while to build in the background. The game's own icons show until then, and the result is kept for next time.

## Settings

Change the theme and colour in game: pause, then **Mods**, **Native+ Options**, **Appearance**. Everything is also in the launcher, including a switch for each equipment screen. Default with the Classic colour is the closest to the original game.

## Feedback

Please [open an issue](https://github.com/glawks/RAC2-Native-Plus/issues). It helps to include:

- your platform, the OpenRAC and Native+ versions, and the theme and colour you use;
- the page and planet, and what you pressed;
- a screenshot, and the OpenRAC log (lines starting `Native+` say what the mod did).

## Works with

[Custom Weapon Framework](https://github.com/glawks/custom-weapon-framework) (0.68.1 or later is best) and [Expanded Quick Select](https://github.com/glawks/expanded-quick-select). Neither is needed. The Cosmetics Stations of Slim's Model Swap Framework (3.7.0 or later) are drawn in your theme too. Weapon icons keep the colours that Slim's Endgame and NG++ give them.

## Build

On Windows with Visual Studio 2022, CMake, Python 3 and Git, run `build.cmd`; the ZIP goes in `dist/`. On Linux or macOS:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOpenRACMod_DIR="$(python3 tools/fetch_sdk.py)/cmake"
cmake --build build && ctest --test-dir build
```

The build downloads the pinned OpenRAC SDK, xBRZ, Potrace, two fonts and the PLKSR icon weights. How the features work is in [docs/Development-Notes.md](docs/Development-Notes.md).

Release ZIPs are built by GitHub Actions and attested. To check one: `gh attestation verify <file> --repo glawks/RAC2-Native-Plus`.

## Licence

Copyright (c) 2026 glawks. GPL-3.0-only, see [LICENSE](LICENSE). Third-party parts are listed in [NOTICE.md](NOTICE.md). No game files are included.
