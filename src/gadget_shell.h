// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "classic_weapons.h"

namespace gadget_shell {
using namespace classic_weapons;
constexpr int w=768,h=672;

// The openings for the game's slots, from its own grid layout (HUD pixels,
// logged on every disc): first slot, columns and rows. Each is the outline of
// Native+'s slot border (native_ring), a little under it, so that the panel
// meets the border and the game's cursor still shows whole.
constexpr float ring_x=37.4f,ring_y=35.6f;
inline void cell_openings(Mask& mask,float x,float y,int columns,int rows,float step_x=54.f,float step_y=46.f,int skip=-1){
    constexpr float rx=ring_x-.5f,ry=ring_y-.5f,cx=rx*38.f/116.f,cy=ry*38.f/94.f;
    for(int i=0;i<columns*rows;++i){
        if(i==skip)continue;
        const float px=1.5f*(x+step_x*float(i%columns)),py=1.5f*448.f/416.f*(y+step_y*float(i/columns));
        const Shape cell{{px-rx+cx,py-ry},{px+rx-cx,py-ry},{px+rx,py-ry+cy},{px+rx,py+ry-cy},
            {px+rx-cx,py+ry},{px-rx+cx,py+ry},{px-rx,py+ry-cy},{px-rx,py-ry+cy}};
        polygon_on(mask,w,h,cell.data(),cell.data()+cell.size(),clear);
    }
}

// Coordinates in the centred 4:3 menu area, traced from the native capture.
inline Mask artwork(){
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{11.5f,57.2f},{38.5f,26.2f},{247,26.2f},{291,77},{696,77},{737,124.2f},{737,229.8f},
           {724.5f,245},{724.5f,436.3f},{677,490},{373,490},{373,571.7f},{340,610.8f},{85,610.8f},{11.5f,527},
           {11.5f,498.8f},{24.5f,483.6f},{24.5f,322.6f},{33.5f,311.5f},{33.5f,170.9f},{21.5f,170.9f},{11.5f,159.8f}},5.5f);
    // Divider under the title plate, in line with the top rim at its right.
    shape({{17,77},{291,77},{291,81.7},{17,81.7}},trim);
    shape({{31.5,51.3},{46.5,35},{242.5,35},{273,72.3},{31.5,72.3}},light);
    shape({{33.5,52.5},{47.5,37.3},{241,37.3},{268,70},{33.5,70}},panel);
    // Each category has one continuous bevel around its occupied rows.
    frame.rim({{35,109.1f},{52,88.1f},{329.5f,88.1f},{346.5f,108},{346.5f,283.5f},{331.5f,300.4f},{187.5f,300.4f},{172.5f,281.8f},
           {105.5f,281.8f},{91,264.8f},{91,159.8f},{35,159.8f}});
    frame.rim({{35,323.8f},{50.5f,306.2f},{330,306.2f},{346.5f,325},{346.5f,428.2f},{333,444.5f},{184.5f,444.5f},{170.5f,427.6f},
           {170.5f,377.4f},{35,377.4f}});
    frame.rim({{35,471.3f},{50,453.2f},{330,453.2f},{346.5f,472},{346.5f,576.9f},{334,592.1f},{105,592.1f},{91,576.3f},
           {91,524.4f},{35,524.4f}});
    for(float top:{94.f,312.f,459.f}){
        // The heading's rule.
        shape({{39,top+42},{342,top+42},{342,top+45},{39,top+45}},trim);
    }
    cell_openings(mask,92,112,3,2,54,46,3);
    cell_openings(mask,145,247,2,1);
    cell_openings(mask,92,337,3,1);
    // Frame only the preview. Leave its gridded backdrop and 3D model live.
    frame.view({{356.5f,109},{374,88.7f},{688,88.7f},{712.5f,116.7f},{712.5f,343},{693,365.8f},{374,365.8f},{356.5f,346}},
        {{371.5f,102.7f},{683.5f,102.7f},{701.5f,123.1f},{701.5f,335.4f},{690.5f,348.2f},{371.5f,348.2f}});
    // Native names and prompts also use these windows when a label is unrecognised.
    shape({{356,370.4},{706,370.4},{706,408.3},{356,408.3}},trim);
    shape({{359,374.5},{703,374.5},{703,404.8},{359,404.8}},clear);
    shape({{356,413.6},{706,413.6},{706,434.8},{690,450.9},{356,450.9}},trim);
    shape({{359,417.1},{703,417.1},{703,433.4},{688.5f,446.8},{359,446.8}},clear);
    return mask;
}
}
