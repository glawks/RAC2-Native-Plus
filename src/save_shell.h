// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "gadget_shell.h"

// Keyboard and mouse, Video, Save and Load (dev.118). Traced from glawks's
// 2560x1440 captures in the 768 x 672 canvas (x = (X - 320) / 2.5,
// y = Y * 672 / 1440); the numbers below are twice the canvas across and
// 12/7 of it down, the size the captures were measured at.
//
// All four pages draw the game's prompt bar: five resident sprites, a title
// and two hints. The port prints the rows of the first two itself, and Save
// and Load print their slots, picture and place name, all under the overlay.
// So these masks hold rims only: every window is an opening, and the fill
// seen through it is the game's own, recoloured to the theme (as on Weapons).
namespace save_shell {
struct Pen {
    classic_weapons::Mask& mask;
    void operator()(std::initializer_list<classic_weapons::Point> at,classic_weapons::Ink ink) const {
        // polygon_on takes a list; scale into a fixed set of points first.
        classic_weapons::Point p[12]{};size_t n=0;
        for(auto q:at)if(n<12)p[n++]={q.x*.5f,q.y*7.f/12.f};
        const auto draw=[&](classic_weapons::Poly points){classic_weapons::polygon_on(mask,mask.w,mask.h,points,ink);};
        // Repeating the last point adds only an empty edge.
        for(size_t i=n;i<12;++i)p[i]=p[n-1];
        draw({p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],p[10],p[11]});
    }
};
// Keyboard and mouse, Video: the Camera page's window.
inline classic_weapons::Mask submenu(){
    using namespace classic_weapons;
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Pen shape{mask};
    // Joins between the banner, the body and the prompt box.
    shape({{595,208},{935,208},{961,250},{569,250}},trim);
    shape({{569,766},{961,766},{937,816},{593,816}},trim);
    // Banner: outer rim, gap, title plate, arrows.
    shape({{346,176},{405,118},{1125,118},{1184,176},{1125,234},{405,234}},trim);
    shape({{361,176},{409,128},{1121,128},{1169,176},{1121,224},{409,224}},clear);
    shape({{596,196},{934,196},{950,214},{961,234},{569,234},{580,214}},trim);
    shape({{418,128},{1112,128},{1112,221},{977,221},{954,201},{576,201},{553,221},{418,221}},trim);
    shape({{427,138},{1103,138},{1103,212},{981,212},{958,191},{572,191},{549,212},{427,212}},clear);
    shape({{376,176},{412,144},{412,208}},light);
    shape({{1154,176},{1118,144},{1118,208}},light);
    // Body: outer rim, gap, inner rim, the rows.
    shape({{160,288},{201,248},{1329,248},{1370,288},{1370,731},{1329,770},{201,770},{160,731}},trim);
    shape({{169,292},{205,257},{1325,257},{1361,292},{1361,727},{1325,761},{205,761},{169,727}},clear);
    shape({{175,294},{207,263},{1323,263},{1355,294},{1355,724},{1323,755},{207,755},{175,724}},trim);
    shape({{182,297},{210,269},{1320,269},{1348,297},{1348,721},{1320,748},{210,748},{182,721}},clear);
    // Prompt box: the same, with its notched top.
    shape({{512,791},{564,791},{588,814},{942,814},{966,791},{1018,791},{1018,1010},{995,1031},{535,1031},{512,1010}},trim);
    shape({{522,801},{560,801},{584,824},{946,824},{970,801},{1008,801},{1008,999},{522,999}},clear);
    shape({{530,808},{556,808},{580,831},{950,831},{974,808},{1000,808},{1000,999},{530,999}},trim);
    shape({{537,815},{553,815},{577,838},{953,838},{977,815},{993,815},{993,985},{537,985}},clear);
    return mask;
}
// Save and Load share one window. The four slot frames are not in the trim:
// the first slot's is kept in the panel ink and drawn once a slot, so the
// chosen one can take its own colour (each slot_step below the last).
constexpr float slot_step=247.7f;
constexpr float slot_step_overlay=slot_step*448.f/1152.f;
constexpr float slot_image_bottom=332.f/1152.f; // of the picture's height
inline classic_weapons::Mask save(){
    using namespace classic_weapons;
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Pen shape{mask};
    // Slot column: top and bottom caps, the ties between the slots.
    shape({{80,93},{118,54},{651,54},{669,73},{669,93}},trim);
    shape({{78,1066},{505,1066},{505,1085},{95,1085}},trim);
    for(int i=0;i<3;++i){const float y=326.f+slot_step*float(i);
        shape({{80,y},{124,y},{124,y+13},{80,y+13}},trim);}
    // Title window: outer rim, gap, title plate.
    shape({{505,73},{1058,73},{1077,54},{1418,54},{1491,122},{1491,178},{1443,223},{505,223}},trim);
    shape({{505,82},{1437,82},{1455,100},{1455,191},{1434,212},{505,212}},clear);
    shape({{505,92},{1431,92},{1443,104},{1443,202},{505,202}},trim);
    shape({{513,115},{1434,115},{1434,192},{513,192}},clear);
    shape({{505,212},{515,212},{515,276},{505,276}},trim);
    // Picture window: outer rim, gap, picture and place name.
    shape({{505,266},{1437,266},{1491,318},{1491,684},{1417,756},{1070,756},{1052,738},{505,738}},trim);
    shape({{505,275},{1433,275},{1455,296},{1455,704},{1431,727},{505,727}},clear);
    shape({{505,286},{1424,286},{1443,304},{1443,692},{1422,713},{505,713}},trim);
    shape({{512,309},{1434,309},{1434,587},{512,587}},clear);
    shape({{512,594},{1434,594},{1434,690},{512,690}},clear);
    // Rail down to the slot column's foot.
    shape({{505,727},{515,727},{515,1085},{505,1085}},trim);
    // Hints and the memory card.
    shape({{531,752},{1052,752},{1070,770},{1412,770},{1412,1085},{531,1085}},trim);
    shape({{540,779},{1060,779},{1060,1077},{540,1077}},clear);
    shape({{1068,779},{1378,779},{1378,1075},{1068,1075}},clear);
    // The first slot's frame.
    shape({{42,128},{78,91},{487,91},{487,328},{78,328},{42,291}},panel);
    shape({{50,131},{82,100},{473,100},{473,319},{82,319},{50,288}},clear);
    return mask;
}
}
