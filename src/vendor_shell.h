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

// Slim's Cosmetics Station (0.3.3-dev.4), in the places his page has. He fills the
// strip (13.8,521.8)-(754.8,631.3) and the model's window (252.9,171.4)-
// (524.9,375.7) with the theme's colour: both lie wholly under their frames, and
// the openings are wholly inside them, so that no edge of his boxes shows.
constexpr Window station_strip{78,523,694,619},station_model{255,174,522,373};
constexpr float tabs_t=58,tabs_b=152,bar_t=393,bar_b=493,bar_l=132,bar_r=636;
inline Mask station(){
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,140,486,172);
    popup_shell::link(frame,282,374,486,404);
    popup_shell::link(frame,282,482,486,510);
    popup_shell::banner(frame,64,tabs_t,704,tabs_b);
    popup_shell::banner(frame,64,bar_t,704,bar_b);
    frame.twin(cut_box(10,160,229,387,14,16));
    frame.twin(cut_box(539,160,758,387,14,16));
    frame.twin(cut_box(238,160,530,387,14,16));
    frame.fill(cut_box(station_model.l,station_model.t,station_model.r,station_model.b,8,9),clear);
    frame.twin(popup_shell::body(8,498,760,656));
    const auto& w=station_strip;
    frame.fill({{w.l,w.t},{w.r,w.t},{w.r,w.b},{w.l,w.b}},clear);
    return mask;
}
// White marks beside each other, `mark` pixels square: the half under a colour
// cell's diagonal, the cross of "as it is" and the tick of the one in use.
constexpr int mark=64,marks=3;
inline Mask station_marks(){
    Mask mask(mark*marks,mark);
    const auto shape=[&](Poly p){polygon_on(mask,mask.w,mask.h,p,trim);};
    shape({{64,0},{64,64},{0,64}});
    shape({{78,20},{84,14},{114,44},{108,50}});shape({{108,14},{114,20},{84,50},{78,44}});
    shape({{136,34},{143,27},{154,38},{180,12},{187,19},{154,52}});
    return mask;
}
}
