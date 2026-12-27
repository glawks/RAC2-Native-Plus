// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "gadget_shell.h"

namespace items_shell {
// The same centred 4:3 canvas as Gadgets. Transparent openings expose the
// game's item icons, description, model, counters and binding prompt.
inline classic_weapons::Mask artwork(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{11.5f,57.8f},{39,26.2f},{246.5f,26.2f},{291,77},{693.5f,77},{736.5f,126},{736.5f,210.6f},{724.5f,225.2f},{724.5f,373},
           {737,388},{737,606.7f},{710.5f,637.6f},{44,637.6f},
           {11.5f,598.5f},{11.5f,592.7f},{24.5f,577},{24.5f,325.5f},{11.5f,310.3f}},5.5f);
    shape({{17,77},{291,77},{291,81.7},{17,81.7}},trim);
    shape({{31.5,52.5},{46,35.6},{242,35.6},{272.5,72.3},{31.5,72.3}},light);
    shape({{34,53.7},{47.5,37.9},{239.5,37.9},{267.5,69.4},{34,69.4}},clear);
    // Worn items: two slots, a waist and a third slot; then the grid.
    frame.rim({{21,105},{34.7f,89},{191,89},{198,97.2f},{270,97.2f},{277,89},{336.3f,89},{350,105},{350,152.9f},{336.3f,168.9f},
           {277,168.9f},{270,160.7f},{198,160.7f},{191,168.9f},{34.7f,168.9f},{21,152.9f}},3.f);
    gadget_shell::cell_openings(mask,43,80,2,1);
    gadget_shell::cell_openings(mask,205,80,1,1);
    frame.rim({{21,188.5f},{34.7f,172.5f},{336.3f,172.5f},{350,188.5f},{350,312},{336.3f,328},{34.7f,328},{21,312}},3.f);
    gadget_shell::cell_openings(mask,43,132,4,2);
    shape({{35,331.9},{335.5,331.9},{350.5,349.4},{350.5,626.5},{46.5,626.5},{35,613.1}},light);
    shape({{37.5,334.8},{334.5,334.8},{347.5,350.6},{347.5,366.9},{37.5,366.9}},clear);
    shape({{37.5,369.8},{347.5,369.8},{347.5,623.6},{48,623.6},{37.5,611.3}},clear);
    frame.view({{357,109.1f},{374.1f,89.2f},{687.5f,89.2f},{712,117.8f},{712,352},{686,382},{374.1f,382},{357,362}},
        {{372.5,101.5},{684.5,101.5},{701,120.8},{701,332.5},{688,349.4},{372.5,349.4}});
    // Materials, their counts and Exit: one window with one dividing line.
    frame.rim({{357,408},{374.1f,388},{704,388},{726,413.7f},{726,600.8f},{704,626.5f},{374.1f,626.5f},{357,606.5f}},4.5f,shadow);
    shape({{549.5,420},{561.5,407},{710,407},{717.5,416},{717.5,597},{705.5,611.3},{385.5,611.3},{385.5,568.8},{549.5,568.8}},clear);
    shape({{358,408},{374.8f,389},{549.5,389},{549.5,568.8},{358,568.8}},trim);
    shape({{360.9f,409.6f},{376.1f,392.5f},{546.9f,392.5f},{546.9f,565.8f},{360.9f,565.8f}},panel);
    gadget_shell::cell_openings(mask,280,279,2,2);
    // Over the game's own line above Remain, which keeps the game's blue.
    shape({{573,532.2},{693,532.2},{693,537.8},{573,537.8}},trim);
    return mask;
}
}
