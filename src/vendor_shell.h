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

// The weapon shop, Slim Cognito's weapon mods and his ship parts (0.3.3-dev.8),
// traced the same way. `game_y` turns a line of the game's 416 into the canvas's.
constexpr float game_y(float y){return y*672.f/416.f;}
constexpr Window tab_left{24,252,202,304},tab_right{566,252,744,304};
inline void side_tab(const Frame& frame,const Window& w,bool left){
    const float m=(w.t+w.b)*.5f;
    const float in=left?w.r:w.l,out=left?w.l:w.r,cut=left?20.f:-20.f;
    frame.fill(left?Shape{{in-8,m-12},{in+14,m-12},{in+14,m+12},{in-8,m+12}}:Shape{{in-14,m-12},{in+8,m-12},{in+8,m+12},{in-14,m+12}},trim);
    frame.fill(left?Shape{{in-8,m-8},{in+14,m-8},{in+14,m+8},{in-8,m+8}}:Shape{{in-14,m-8},{in+8,m-8},{in+8,m+8},{in-14,m+8}},shadow);
    frame.twin(left?Shape{{out,m},{out+cut,w.t},{in,w.t},{in,w.b},{out+cut,w.b}}:Shape{{in,w.t},{out+cut,w.t},{out,m},{out+cut,w.b},{in,w.b}});
}
inline void opening(const Frame& frame,const Window& w){frame.fill({{w.l,w.t},{w.r,w.t},{w.r,w.b},{w.l,w.b}},clear);}
inline void strip(const Frame& frame,float t,float b,const Window& w){
    frame.twin(popup_shell::body(48,t,720,b));
    opening(frame,w);
}
constexpr Window shop_icons{92,521,676,622},shop_model{228,186,540,331},shop_bolt{351,337.5f,381,367.5f};
constexpr float shop_name_t=414,shop_name_b=502,shop_price_y=352/1.5f;
inline Mask weapon_shop(){
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,148,486,176);
    popup_shell::link(frame,282,374,486,424);
    popup_shell::link(frame,282,492,486,518);
    popup_shell::banner(frame,title_l,title_t,title_r,title_b);
    side_tab(frame,tab_left,true);side_tab(frame,tab_right,false);
    frame.twin(cut_box(210,168,558,384,14,16));
    opening(frame,shop_model);opening(frame,shop_bolt);
    popup_shell::banner(frame,name_l,shop_name_t,name_r,shop_name_b);
    strip(frame,508,642,shop_icons);
    return mask;
}
// Its two lines of platinum end in a bolt whose place moves with their length.
// Both rows stay open from `mod_bolt_l` on, and the page closes them round it.
constexpr Window mod_icons{92,500,676,624},mod_model{228,214,540,325};
constexpr Window mod_cost{384,179,540,209},mod_got{384,329,540,359};
constexpr float mod_name_t=397,mod_name_b=485;
inline Mask mod_shop(){
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,148,486,174);
    popup_shell::link(frame,282,362,486,408);
    popup_shell::link(frame,282,476,486,498);
    popup_shell::banner(frame,title_l,title_t,title_r,title_b);
    side_tab(frame,tab_left,true);side_tab(frame,tab_right,false);
    frame.twin(cut_box(210,164,558,373,14,16));
    opening(frame,mod_model);opening(frame,mod_cost);opening(frame,mod_got);
    popup_shell::banner(frame,name_l,mod_name_t,name_r,mod_name_b);
    strip(frame,488,642,mod_icons);
    return mask;
}
constexpr Window ship_icons=shop_icons,ship_model{44,112,578,338},ship_pad{600,108,732,189},ship_rarity{688,26,734,74};
constexpr float ship_title_l=72,ship_title_t=6,ship_title_r=566,ship_title_b=84;
constexpr float ship_name_t=419,ship_name_b=505;
inline Mask ship_shop(){
    Mask mask(gadget_shell::w,gadget_shell::h);
    const Frame frame{mask};
    popup_shell::link(frame,282,390,486,430);
    popup_shell::link(frame,282,494,486,518);
    popup_shell::link(frame,217,74,421,100);
    popup_shell::link(frame,628,74,700,100);
    popup_shell::banner(frame,ship_title_l,ship_title_t,ship_title_r,ship_title_b);
    frame.twin(cut_box(580,11,753,89,12,14));opening(frame,ship_rarity);
    frame.twin(popup_shell::body(17,92,751,400));
    frame.view(cut_box(34,104,586,346,12,14),cut_box(ship_model.l,ship_model.t,ship_model.r,ship_model.b,8,9));
    frame.rim(cut_box(34,350,586,386,10,11));
    frame.rim(cut_box(594,102,738,298,10,11));opening(frame,ship_pad);
    frame.rim(cut_box(594,302,738,386,10,11));
    popup_shell::banner(frame,name_l,ship_name_t,name_r,ship_name_b);
    strip(frame,508,642,ship_icons);
    return mask;
}
}
