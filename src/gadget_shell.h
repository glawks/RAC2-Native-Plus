// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "classic_weapons.h"

namespace gadget_shell {
using namespace classic_weapons;
constexpr int w=768,h=672;

// Layout in the native 4:3 picture. Transparent windows retain the live
// model, selection/equipped rims and the title-dependent native prompt gates.
inline Mask artwork(){
    Mask m(w*h,clear);
    const auto poly=[&](Poly points,Ink ink){polygon_on(m,w,h,points,ink);};
    const auto box=[&](float x,float y,float r,float b,float cut,Ink ink){
        poly({{x+cut,y},{r-cut,y},{r,y+cut},{r,b-cut},{r-cut,b},{x+cut,b},{x,b-cut},{x,y+cut}},ink);
    };
    poly({{12,58},{42,26},{249,26},{291,77},{694,77},{738,121},{729,452},{684,490},
          {687,471},{360,471},{360,581},{329,612},{94,612},{40,559},{12,552},
          {12,475},{33,448},{33,162},{12,150}},trim);
    poly({{20,60},{45,31},{246,31},{287,80},{691,80},{733,123},{724,449},{685,484},
          {689,466},{355,466},{355,578},{327,605},{97,605},{44,554},{18,548},
          {18,478},{39,451},{39,158},{20,148}},panel);
    const auto inset=[&](float x,float y,float r,float b,float cut,Ink inside){
        box(x,y,r,b,cut,light);
        box(x+2,y+2,r-2,b-2,std::max(0.f,cut-1),inside);
    };
    poly({{32,55},{48,34},{245,34},{274,74},{31,74}},light);
    poly({{35,56},{49,36},{244,36},{270,72},{34,72}},panel);
    for(float y:{94.f,312.f,460.f})inset(43,y,346,y+44,8,panel);
    inset(357,90,715,366,12,clear);
    inset(357,369,715,412,4,clear);
    inset(357,414,715,456,7,clear);
    return m;
}
}
