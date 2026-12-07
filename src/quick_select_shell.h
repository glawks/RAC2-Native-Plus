// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "gadget_shell.h"

namespace quick_select_shell {
// The native pause editor uses a 4:3 canvas. The wheel, grid cells and
// footer labels are transparent so native assignment and progress stay live.
inline classic_weapons::Mask artwork(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w*h,clear);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    shape({{18,75},{52,36},{123,36},{134,48},{339,48},{360,24},{695,24},
           {721,53},{721,175},{730,187},{730,316},{652,402},{652,552},
           {700,552},{730,583},{730,611},{704,642},{63,642},{30,602},
           {30,185},{18,177}},trim);
    shape({{38,97},{333,97},{358,69},{370,69},{370,358},{391,385},
           {550,385},{560,397},{408,397},{380,426},{380,556},{397,573},
           {58,573},{38,551}},panel);
    // Inventory grid, four columns by six rows. Include the strip under
    // each icon and the entire selection rim in the opening.
    for(int row=0;row<6;++row)for(int col=0;col<4;++col){
        const float x=46.f+80.7f*col,y=106.f+77.6f*row;
        shape({{x,y},{x+76,y},{x+76,y+73},{x,y+73}},clear);
    }
    shape({{24,76},{52,51},{331,51},{331,67},{312,91},{42,91}},light);
    shape({{28,76},{54,55},{327,55},{327,65},{310,87},{44,87}},clear);
    // Keep one continuous wheel opening for the eight moving slots,
    // assignment cursor, L1/R1 hints and any native page indicator.
    shape({{378,57},{400,33},{691,33},{713,57},{713,303},{653,376},
           {395,376},{378,355}},clear);
    shape({{381,425},{406,398},{543,398},{553,408},{629,408},{644,426},
           {644,557},{629,574},{399,574},{381,555}},panel);
    shape({{384,426},{407,405},{625,405},{639,424},{639,552},{626,566},
           {401,566},{384,549}},light);
    shape({{387,428},{409,410},{623,410},{635,426},{635,550},{624,561},
           {403,561},{387,547}},clear);
    shape({{39,599},{53,582},{696,582},{715,600},{698,632},{68,632}},panel);
    shape({{46,599},{56,588},{213,588},{213,627},{70,627}},light);
    shape({{50,600},{58,592},{210,592},{210,623},{72,623}},clear);
    shape({{220,588},{538,588},{538,627},{220,627}},light);
    shape({{223,592},{535,592},{535,623},{223,623}},clear);
    shape({{545,588},{694,588},{707,601},{690,627},{545,627}},light);
    shape({{548,592},{692,592},{703,601},{688,623},{548,623}},clear);
    return mask;
}
}
