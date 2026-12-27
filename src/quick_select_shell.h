// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "gadget_shell.h"

namespace quick_select_shell {
// The native pause editor uses a 4:3 canvas. The wheel, the slots and the
// footer labels are transparent so native assignment and progress stay live.
inline classic_weapons::Mask artwork(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{18,75},{55.7f,31},{123,31},{133.3f,43},{343.7f,43},{360,24},{700,24},{730,59},
           {730,316},{652,407},{652,556},{707,556},{730,583},{730,611},{704,642},{63,642},{30,603.5f},
           {30,191},{18,177}},5.5f);
    // Runs into the outline at both ends.
    shape({{32,570},{714,570},{718,574.7f},{32,574.7f}},trim);
    // Title plate: the same gap to the outline all round.
    shape({{31,73.5f},{48.5f,53},{327,53},{327,71},{309,92},{47,92}},light);
    shape({{34.5f,73.5f},{50,55.8f},{324.4f,55.8f},{324.4f,69.9f},{307.9f,89.2f},{48.3f,89.2f}},clear);
    gadget_shell::cell_openings(mask,56,88,4,6,53.5f,48.f);
    // Keep one continuous wheel opening for the eight moving slots,
    // assignment cursor, L1/R1 hints and any native page indicator.
    frame.view({{374.5f,58},{394.6f,34.5f},{696.2f,34.5f},{716.5f,58.2f},{716.5f,316.8f},{661.9f,380.5f},{391,380.5f},{374.5f,361.2f}},
        {{378.5f,59.6f},{396.5f,39},{694.4f,39},{712.6f,60.2f},{712.6f,306},{652.7f,376},{392.8f,376},{378.5f,359.4f}});
    frame.rim({{383,427.3f},{400.4f,407},{618.6f,407},{636,427.3f},{636,544.7f},{618.6f,565},{400.4f,565},{383,544.7f}},3.5f);
    gadget_shell::cell_openings(mask,284,278,3,2,54.f,46.f,3);
    shape({{46,607.5f},{62.7f,588},{213,588},{213,627},{62.7f,627}},light);
    shape({{50,607.5f},{64.2f,591},{210.4f,591},{210.4f,624},{64.2f,624}},clear);
    shape({{220,588},{538,588},{538,627},{220,627}},light);
    shape({{222.6f,591},{535.4f,591},{535.4f,624},{222.6f,624}},clear);
    shape({{545,588},{690.3f,588},{707,607.5f},{690.3f,627},{545,627}},light);
    shape({{547.6f,591},{688.8f,591},{703,607.5f},{688.8f,624},{547.6f,624}},clear);
    return mask;
}
}
