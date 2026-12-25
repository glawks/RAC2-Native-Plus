// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "gadget_shell.h"
#include "native_menu.h"

// The Default theme's pop-ups (dev.123): a pointed title banner, a body with
// the first menu's double rim and a notched prompt box, tied by dark links.
// Camera, Sound and the other short Options pages, Keyboard and mouse, Video,
// Cheats, Random Stuff, First Person Mode and the Controller page share them.
namespace popup_shell {
using namespace classic_weapons;
// Options' own banner art over (l,t)-(r,b). `centre` clear leaves an opening.
inline void banner(const Frame& f,float l,float t,float r,float b,Ink centre=panel){
    const float sx=(r-l)/native_menu::banner_w,sy=(b-t)/native_menu::banner_h;
    for(const auto& layer:native_menu::banner()){
        Shape p=layer.points;for(auto& q:p)q={l+q.x*sx,t+q.y*sy};
        const Ink ink=layer.ink==native_menu::cap?light:layer.ink==native_menu::panel?centre:Ink(layer.ink);
        f.fill(p,ink);
    }
}
// Where the banner's text is centred.
constexpr float banner_middle=55.f/native_menu::banner_h;
// The body's corner, as traced from the game's.
constexpr float cut_x=20.5f,cut_y=23.f;
inline Shape body(float l,float t,float r,float b){return cut_box(l,t,r,b,cut_x,cut_y);}
// A dark tie between two windows; the windows are drawn over its ends.
inline void link(const Frame& f,float l,float t,float r,float b){
    f.fill({{l,t},{r,t},{r,b},{l,b}},trim);
    f.fill({{l+4,t},{r-4,t},{r-4,b},{l+4,b}},shadow);
}
constexpr float notch=13.5f;
// The prompt box and its tie to a body that ends at `body_bottom`.
inline void prompt(const Frame& f,float l,float t,float r,float b,float body_bottom,Ink centre=panel){
    const float top=body_bottom-.5f,low=t+notch+2;
    f.fill({{l+26,top},{r-26,top},{r-26,t+2},{r-38,low},{l+38,low},{l+26,t+2}},trim);
    f.fill({{l+30,top},{r-30,top},{r-30,t+2},{r-42,low},{l+42,low},{l+30,t+2}},shadow);
    f.twin({{l,t},{l+26,t},{l+38,t+notch},{r-38,t+notch},{r-26,t},{r,t},{r,b-12.5f},{r-11.5f,b},{l+11.5f,b},{l,b-12.5f}},centre);
}
// The prompt box alone, for the pages whose body is a stretched picture.
constexpr float prompt_w=254.f,prompt_h=140.f,prompt_lift=14.f;
inline Mask prompt_box(){
    // Two samples a canvas unit; the tie reaches prompt_lift above the box.
    Mask mask(int(prompt_w)*2,int(prompt_h+prompt_lift)*2);
    Mask& m=mask;const Frame f{m,7.f/6.f,2.f};
    const auto twice=[](Shape p){for(auto& q:p)q={q.x*2,(q.y+prompt_lift)*2};return p;};
    constexpr float r=prompt_w,b=prompt_h;
    f.fill(twice({{26,-prompt_lift},{r-26,-prompt_lift},{r-26,2},{r-38,notch+2},{38,notch+2},{26,2}}),trim);
    f.fill(twice({{30,-prompt_lift},{r-30,-prompt_lift},{r-30,2},{r-42,notch+2},{42,notch+2},{30,2}}),shadow);
    f.twin(twice({{0,0},{26,0},{38,notch},{r-38,notch},{r-26,0},{r,0},{r,b-12.5f},{r-11.5f,b},{11.5f,b},{0,b-12.5f}}));
    return mask;
}
}
