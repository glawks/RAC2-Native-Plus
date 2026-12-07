// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace pause_row {
constexpr int width=752,height=108;
// Native pause row outline on the widescreen reference. Each pixel belongs
// to a single layer so the game scene shows through the centre.
inline classic_weapons::Mask artwork(){
    using namespace classic_weapons;
    Mask mask(width*height);
    const auto layer=[&](Poly points,Ink ink){polygon_on(mask,width,height,points,ink);};
    layer({{0,67},{67,0},{684,0},{752,67},{713,108},{638,108},{631,101},
           {122,101},{115,108},{40,108}},trim);
    layer({{17,67},{70,13},{681,13},{736,67},{708,95},{45,95}},shadow);
    layer({{24,67},{74,18},{677,18},{728,67},{704,89},{48,89}},light);
    layer({{33,67},{78,23},{673,23},{719,67},{699,84},{51,84}},panel);
    return mask;
}
}
