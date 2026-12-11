// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "gadget_shell.h"

namespace help_shell {
// Weapons Help and Gadgets Help (dev.98): one native object (the game's item
// menu at gui+0x3C108) draws both. Same centred 4:3 canvas as Gadgets,
// traced from glawks's 2560x1440 captures. The outer outline covers the whole
// native frame; transparent openings keep the game's icon column (icons and
// selection box) and the help video. Text is drawn by Native+.
inline classic_weapons::Mask items_help(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w*h,clear);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    shape({{12,60},{40,29},{310,29},{353,79},{661,79},{665,74},{702,74},{746,120},{746,603},{711,644},{373,644},{365,634},{99,634},{91,642},{69,642},{14,579},{14,498},{24,488},{24,152},{11,139}},trim);
    shape({{19,62},{43,35},{307,35},{350,85},{699,81},{740,123},{740,600},{708,638},{376,638},{368,628},{96,628},{88,636},{72,636},{20,576},{20,500},{30,490},{30,150},{19,137}},panel);
    // Title plate.
    shape({{20,63},{45,36},{304,36},{341,77},{20,77}},trim);
    shape({{24,64},{47,40},{302,40},{333,74},{24,74}},light);
    shape({{26,65},{49,42},{300,42},{328,72},{26,72}},panel);
    // Icon column: a Native+ rim, the game's icons and selection box inside.
    shape({{36,99},{45,89},{107,89},{117,99},{117,553},{107,564},{45,564},{36,553}},trim);
    shape({{44,105},{52,97},{101,97},{109,105},{109,548},{102,555},{51,555},{44,548}},clear);
    // Description column.
    shape({{120,102},{131,89},{346,89},{358,102},{358,550},{345,564},{120,564}},trim);
    shape({{125,104},{134,94},{343,94},{353,104},{353,547},{342,559},{125,559}},panel);
    // Help video.
    shape({{348,97},{358,86},{693,86},{702,95},{702,342},{692,352},{348,352}},trim);
    shape({{356,97},{692,97},{692,341},{356,341}},clear);
    // Lower panel: the second text and Exit.
    shape({{362,370},{380,353},{722,353},{738,372},{738,600},{708,636},{380,636},{362,620}},trim);
    shape({{368,373},{383,359},{718,359},{732,374},{732,598},{705,630},{383,630},{368,617}},panel);
    return mask;
}
// Canvas (768 x 672 over the centred 4:3 picture) to overlay reference units.
constexpr float overlay_x(float x){return 64.f+x*.5f;}
constexpr float overlay_y(float y){return y/1.5f;}
// Overlay reference units to the game's 512 x 416 HUD space.
constexpr float hud_x(float x){return x/1.5f;}
constexpr float hud_y(float y){return y/1.5f*416.f/448.f;}
}
