// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "popup_shell.h"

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
inline classic_weapons::Shape bar(std::initializer_list<classic_weapons::Point> in){
    classic_weapons::Shape p(in);for(auto& q:p){q.x*=.5f;q.y*=7.f/12.f;}return p;
}
// Keyboard and mouse, Video, mods' pages: the Camera page's window. The game's
// fill ends at y 251 in the banner and 1246 in the prompt box (of 1440), where
// its own wide rim begins, so the frames' inner lines close on it there.
inline classic_weapons::Mask submenu(){
    using namespace classic_weapons;
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,122,486,150);
    frame.twin(popup_shell::body(80,144.7f,685,449.2f),clear);
    popup_shell::banner(frame,173,68.8f,592,131.5f,clear);
    // Below the inner line there is no fill of the game's left to see.
    frame.fill({{200.8f,118.2f},{564.2f,118.2f},{564.2f,121},{200.8f,121}},panel);
    popup_shell::prompt(frame,256,461.4f,509,589.6f,449.2f,clear);
    return mask;
}
// Save and Load share one window. The four slot frames are not in the trim:
// the first slot's is kept in the panel ink and drawn once a slot, so the
// chosen one can take its own colour (each slot_step below the last).
constexpr float slot_step=247.7f;
constexpr float slot_step_overlay=slot_step*448.f/1152.f;
// The first slot's frame in overlay units, for the mouse.
constexpr float slot_left=64.f+42*.25f,slot_right=64.f+487*.25f,slot_top=91*7.f/18.f,slot_height=237*7.f/18.f;
constexpr float slot_image_bottom=332.f/1152.f; // of the picture's height
// The memory card's outline in the game's picture of it. The picture's blue
// square round the card stays covered (dev.128).
inline classic_weapons::Shape card(float grow=0){
    const float l=1124-grow,t=798-grow,r=1323+grow,b=1053+grow,c=6;
    return bar({{l+c,t},{r-c,t},{r,t+c},{r,b-c},{r-c,b},{l+c,b},{l,b-c},{l,t+c}});
}
inline classic_weapons::Mask save(){
    using namespace classic_weapons;
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    const auto shape=[&](std::initializer_list<Point> p,Ink ink){frame.fill(bar(p),ink);};
    // Slot column: top and bottom caps, the ties between the slots.
    frame.rim(bar({{80,100},{118,54},{651,54},{669,73},{669,100}}),4.5f,shadow);
    shape({{78,1066},{505,1066},{505,1085},{95,1085}},trim);
    for(int i=0;i<3;++i){const float y=326.f+slot_step*float(i);
        shape({{80,y},{124,y},{124,y+13},{80,y+13}},trim);}
    // Title window.
    frame.view(bar({{505,73},{1058,73},{1077,54},{1418,54},{1491,122},{1491,178},{1443,223},{505,223}}),
        bar({{514,115},{1434,115},{1434,192},{514,192}}));
    // Picture and place name.
    frame.view(bar({{505,266},{1437,266},{1491,318},{1491,684},{1417,756},{505,756}}),bar({{514,309},{1434,309},{1434,587},{514,587}}));
    shape({{514,594},{1434,594},{1434,690},{514,690}},clear);
    shape({{514,587},{1483,587},{1483,594},{514,594}},trim);
    // Hints and the memory card.
    frame.rim(bar({{505,766},{1376,766},{1412,800},{1412,1085},{505,1085}}),4.5f,shadow);
    shape({{540,779},{1060,779},{1060,1077},{540,1077}},clear);
    frame.fill(card(8.f),trim);frame.fill(card(),clear);
    // The first slot's frame.
    shape({{42,128},{78,91},{487,91},{487,328},{78,328},{42,291}},panel);
    shape({{50,131},{82,100},{473,100},{473,319},{82,319},{50,288}},clear);
    return mask;
}
}
