// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "popup_shell.h"

// The armour vendor (0.3.3-dev.3), traced from glawks's 2560x1440 captures in
// the 768 x 672 canvas of the equipment pages. The game's four shell sprites are
// hidden. What it draws after them stays visible through openings: the strip of
// armour icons with its highlight, the turning model and the bolt by the price.
namespace vendor_shell {
using namespace classic_weapons;
struct Window{float l,t,r,b;};
constexpr Window icons{48,188,452,309},model{471,188,724,530},bolt{233,467,259.5f,495.5f};
// Where the texts stand, in the game's own places.
constexpr float title_l=84,title_t=60,title_r=684,title_b=158;
constexpr float name_l=104,name_t=559,name_r=664,name_b=647;
constexpr float banner_y(float t,float b){return (t+(b-t)*popup_shell::banner_middle)/1.5f;}
constexpr float cost_y=321.5f,prompt_y=342.5f;
inline Mask armour(){
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,148,486,172);
    popup_shell::link(frame,282,544,486,570);
    frame.twin(popup_shell::body(25,164,743,554));
    popup_shell::banner(frame,title_l,title_t,title_r,title_b);
    popup_shell::banner(frame,name_l,name_t,name_r,name_b);
    const auto inside=[](const Window& w,float cx,float cy){return cut_box(w.l,w.t,w.r,w.b,cx,cy);};
    frame.view(cut_box(41,180,459,317,14,16),inside(icons,10,11));
    frame.view(cut_box(464,180,731,538,14,16),inside(model,10,11));
    frame.rim(cut_box(41,325,459,538,14,16));
    frame.fill({{bolt.l,bolt.t},{bolt.r,bolt.t},{bolt.r,bolt.b},{bolt.l,bolt.b}},clear);
    return mask;
}
}
