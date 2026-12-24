// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace beta_menu {
// A row is 620 x 136; the next one starts 186 below its top. The link between
// two rows is its own picture, drawn behind a row that has another below it.
constexpr int width=620, row=136, pitch=186;
constexpr int link_left=80, link_top=98, link_width=124, link_height=pitch-link_top;
template<class Colour> inline std::vector<uint8_t> link(Colour colour) {
    using namespace classic_weapons;
    Mask mask(link_width,link_height);
    // Coordinates less (link_left, link_top).
    polygon_on(mask,link_width,link_height,{{2,4},{55,3},{120,66},{120,88},{66,88},{66,80}},trim);
    polygon_on(mask,link_width,link_height,{{14,7},{50,7},{111,69},{111,88},{76,88},{76,77}},shadow);
    return resolve(mask,{0u,0u,colour(0x659BB2FF),0u,colour(0x153B50FF)});
}
template<class Colour> inline std::vector<uint8_t> artwork(bool selected,Colour colour) {
    using namespace classic_weapons;
    Mask mask(width,row);
    const auto paint=[&](Poly points, Ink ink){polygon_on(mask,width,row,points,ink);};
    paint({{0,68},{62,0},{556,0},{620,68},{556,136},{510,136},{486,110},
           {128,110},{103,136},{61,136}},trim);
    paint({{8,68},{66,8},{552,8},{610,68},{552,128},{514,128},{490,101},
           {122,101},{99,128},{65,128}},shadow);
    paint({{24,68},{65,25},{65,111}},light);
    paint({{596,68},{554,111},{554,25}},light);
    paint({{78,21},{540,21},{540,116},{521,116},{497,90},{116,90},{93,116},{78,116}},panel);
    return resolve(mask,{0u,colour(selected?0x91E1F9FF:0x072D40EF),colour(0x659BB2FF),
        colour(0x92E1F8FF),colour(0x153B50FF)});
}
// Panel skin for the nine-slice renderer (the outer quarter of each side is a
// corner). Thick trim, a dark inset and long diagonal cuts on the top-left and
// bottom-right corners, with a light stripe echoing the row end caps.
constexpr int frame_side=128;
// Namespace scope, so MSVC needs no lambda capture for it.
constexpr float frame_extent=float(frame_side);
template<class Colour> inline std::vector<uint8_t> frame(bool selected,Colour colour) {
    const auto ink=[selected](float x,float y)->uint32_t {
        constexpr float side=frame_extent;
        const float l=x,r=side-x,t=y,b=side-y;
        const bool long_cut=(x<side/2)==(y<side/2);
        const float edge=std::min(std::min(l,r),std::min(t,b));
        const float diagonal=(std::min(l,r)+std::min(t,b)-(long_cut?30.f:10.f))*0.70710678f;
        const float d=std::min(edge,diagonal);
        if(d<0)return 0;
        if(long_cut&&diagonal<edge&&d>=3.f&&d<7.f)return 0x92E1F8FF;
        if(d<10)return selected?0x91E1F9FF:0x659BB2FF;
        if(d<15)return 0x0A1E2AFF;
        return selected?0x245B76FF:0x072D40FF;
    };
    std::vector<uint8_t> pixels(frame_side*frame_side*4);
    for(int y=0;y<frame_side;++y)for(int x=0;x<frame_side;++x){
        // Supersample the edges; accumulate premultiplied, store straight RGBA.
        unsigned a=0,r=0,g=0,b=0;
        for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){
            const uint32_t c=colour(ink(x+(sx+.5f)/4,y+(sy+.5f)/4));const unsigned al=c&255u;
            a+=al;r+=((c>>24)&255u)*al;g+=((c>>16)&255u)*al;b+=((c>>8)&255u)*al;
        }
        auto* v=&pixels[(y*frame_side+x)*4];
        v[0]=uint8_t(a?r/a:0);v[1]=uint8_t(a?g/a:0);v[2]=uint8_t(a?b/a:0);v[3]=uint8_t(a/16);
    }
    return pixels;
}
}
