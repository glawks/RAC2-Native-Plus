# Licensing and third-party notices

## Native+ project code

Copyright (c) 2026 glawks.

Native+ is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 3 of the License only. Native+ is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See `LICENSE` for the GNU GPL version 3 text.

## Other materials

- OpenRAC SDK (interface 1.43, the commit in `sdk.lock`): obtained separately by the build process. Its own licence and notices apply. The test-only mock SDK declarations are intended to match parts of that interface and are not an independent SDK or ABI-compatible implementation.
- Custom Weapon Framework service header (`src/openrac-weapons/service.h`): MIT License, Copyright (c) glawks, copied from https://github.com/glawks/custom-weapon-framework. It keeps its MIT terms.
- Cosmetics Station service of Slim Cognito's Model Swap Framework (MIT License, Copyright (c) 2026 Slim Cognito): `src/cosmetics_station.h` declares the same interface in Native+'s own words. None of that mod's code or assets is included.
- Oxanium and Rajdhani: separately fetched Google Fonts sources under the SIL Open Font License 1.1. The build downloads verified font files and matching upstream OFL notices and includes the notices with generated font data in every package. No claim is made to relicense the fonts.
- xBRZ 1.8, Copyright (C) Zenju (zenju AT gmx DOT de), GNU GPL version 3, with the upstream special linking exception retained in its source headers. The build fetches the exact revision `a2d8dce723e8fab548bf8460b46eeebfc64abca6` from https://github.com/atheros/xbrzscale (upstream project https://sourceforge.net/projects/xbrz/). Only the xBRZ scaler is compiled, not the command-line program. The upstream files are unmodified and fetched at build time. Every package includes its licence as `LICENSE-xBRZ.txt`. Provide the complete corresponding source including that exact xBRZ source when distributing a binary; do not distribute the local game-icon cache.
- Potrace 1.16, Copyright (C) 2001–2019 Peter Selinger, GPL-2.0-or-later. Core library source fetched from https://potrace.sourceforge.net/download/1.16/potrace-1.16.tar.gz (SHA256 be8248a17dedd6ccbaab2fcc45835bb0502d062e40fbded3bc56028ce5eb7acc). The upstream COPYING notice accompanies binaries as `LICENSE-Potrace.txt`; provide the exact corresponding source with distributions. No CLI or game-derived assets are bundled.
- PLKSR-Rep weights by team VIPSL (JiaHao Deng et al.), distributed in the NTIRE 2026 Mobile Real-World SR model zoo, MIT License, Copyright (c) 2026 Jiatong Li. PLKSR architecture, MIT License, Copyright (c) 2024 Dongheon Lee. The build fetches the checkpoint (SHA256 2990afbf1460cf4b6cb6b34a5c2994ec6f4d3a64328565c87bd2fa85b23484af), converts it to float32 with `tools/plksr_convert.py` and embeds it in the mod's library; the full MIT licence texts are in `licenses/PLKSR-LICENSE.txt`, which every package carries as `LICENSE-PLKSR.txt`.
- RAC2: the player's own game data is read locally. No extracted weapon icon artwork or generated cache is supplied with this archive.

## Distribution

Packages carry this file as `LICENSE-NOTICES.md`. The source for a release is this repository at the release's tag; the build fetches the third-party sources named above at the revisions it pins.

Provide the complete corresponding source when distributing the binary under the applicable GPL terms. Include this notice and the licence text; retain separate notices for external components.
