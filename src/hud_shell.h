// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "classic_weapons.h"

// The HUD in play (ammo, health and bolts) in the style of Default's frames:
// the double rim, 45-degree cuts and pointed ends of the banners. Places are in
// the game's 512 x 416 HUD, where a unit is 13/12 as wide as it is high.
namespace hud_shell {
using namespace classic_weapons;
constexpr int ppu=5;              // pixels a unit
constexpr float ax=13.f/12.f,pad=1.f,top=9.f;
// The side panels: the icon's cell, a stretch for the text, a pointed end. The
// ammo panel stands as drawn and the bolts panel is its mirror image.
constexpr float side_w=92.f,side_h=44.f,bar_h=34.f,tip=bar_h/2/ax;
constexpr float stretch_l=63.f,stretch_r=73.f; // the columns that repeat
constexpr float icon_x=26.f,icon_y=22.f,icon_size=32.f,divider=53.f;
constexpr float text_l=59.f,end_w=side_w-stretch_r;
constexpr float least_w=112.f;    // what the two are wide at least
// The health panel for up to 20, 40 and 80 points: four to a ring.
struct Tier{int columns,rows;float half,height;};
constexpr Tier tiers[]={{6,1,49.f,32.f},{10,1,80.f,32.f},{10,2,80.f,46.f}};
constexpr float ring_w=15.5f,ring_h=14.2f,ring_y=11.4f,ring_r=6.5f,xp_up=9.5f,xp_h=3.6f;
constexpr int tier_of(int most){return most>40?2:most>20?1:0;}
constexpr float tier_tip(const Tier& t){return t.height/2/ax;}
constexpr float tier_half(const Tier& t){return t.half+tier_tip(t);}

inline Shape scaled(Shape p){for(auto& q:p)q={(q.x+pad)*ppu,(q.y+pad)*ppu};return p;}
inline int pixels(float units){return int((units+2*pad)*ppu+.5f);}
inline Frame frame_of(Mask& m){return Frame{m,ax,ppu*.3f};}
inline Mask side(){
    Mask mask(pixels(side_w),pixels(side_h));
    const Frame frame=frame_of(mask);
    constexpr float w=side_w,cut=9.f,step=(side_h-bar_h)/ax;
    frame.twin(scaled({{cut/ax,0},{w-tip,0},{w,bar_h/2},{w-tip,bar_h},{61,bar_h},{61-step,side_h},{cut/ax,side_h},{0,side_h-cut},{0,cut}}));
    // The line beside the icon, from rim to rim.
    frame.fill(scaled({{divider,2.f},{divider+1.1f,2.f},{divider+1.1f,39.4f},{divider,40.6f}}),trim);
    return mask;
}
inline Mask meter(int tier){
    const Tier& t=tiers[tier];const float c=tier_half(t),h=t.height;
    Mask mask(pixels(2*c),pixels(h));
    frame_of(mask).twin(scaled({{c-t.half,0},{c+t.half,0},{2*c,h/2},{c+t.half,h},{c-t.half,h},{0,h/2}}));
    return mask;
}
// The bolts just gained or spent: one rim, a pointed left end.
constexpr float popup_w=40.f,popup_h=16.f,popup_l=12.f,popup_r=30.f;
inline Mask popup(){
    Mask mask(pixels(popup_w),pixels(popup_h));
    constexpr float w=popup_w,h=popup_h,p=h/2/ax,cut=4.f;
    frame_of(mask).rim(scaled({{p,0},{w,0},{w,h-cut},{w-cut/ax,h},{p,h},{0,h/2}}),4.f);
    return mask;
}
// The top left quarter of a ring, its middle in the lower right corner.
constexpr int quarter=72;
inline Mask ring(){
    Mask mask(quarter,quarter);
    constexpr float s=quarter/(ring_r+.4f),o=ring_r,i=3.7f,t=.41421f,gap=.5f;
    Shape p={{o,gap},{o,o*t},{o*t,o},{gap,o},{gap,i},{i*t,i},{i,i*t},{i,gap}};
    for(auto& q:p)q={quarter-q.x*s,quarter-q.y*s};
    polygon_on(mask,quarter,quarter,p.data(),p.data()+p.size(),trim);
    return mask;
}
// White, from clear at the left to solid at the right.
constexpr int ramp_w=64,ramp_h=4;
inline std::vector<uint8_t> ramp(){
    std::vector<uint8_t> out(size_t(ramp_w)*ramp_h*4,255);
    for(int y=0;y<ramp_h;++y)for(int x=0;x<ramp_w;++x)out[(size_t(y)*ramp_w+x)*4+3]=uint8_t(x*255/(ramp_w-1));
    return out;
}
}
