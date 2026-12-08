// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace beta_menu {
// A row occupies the first 136 pixels. The remaining 50 join the next row.
constexpr int width=620, row=136, height=186;
template<class Colour> inline std::vector<uint8_t> artwork(bool selected,Colour colour) {
    using namespace classic_weapons;
    Mask mask(width*height);
    const auto paint=[&](Poly points, Ink ink){polygon_on(mask,width,height,points,ink);};
    paint({{82,102},{135,101},{200,164},{200,186},{146,186},{146,178}},trim);
    paint({{94,105},{130,105},{191,167},{191,186},{156,186},{156,175}},shadow);
    paint({{0,68},{62,0},{556,0},{620,68},{556,136},{510,136},{486,110},
           {128,110},{103,136},{61,136}},trim);
    paint({{8,68},{66,8},{552,8},{610,68},{552,128},{514,128},{490,101},
           {122,101},{99,128},{65,128}},shadow);
    paint({{24,68},{65,25},{65,111}},light);
    paint({{596,68},{554,111},{554,25}},light);
    paint({{78,21},{540,21},{540,116},{521,116},{497,90},{116,90},{93,116},{78,116}},panel);
    std::vector<uint8_t> pixels(width*height*4);
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        const int i=y*width+x;
        const uint32_t color=mask[i]==panel?(selected?0x91E1F9FF:0x072D40EF):
            mask[i]==light?0x92E1F8FF:mask[i]==trim?0x659BB2FF:
            mask[i]==shadow?0x153B50FF:0u;
        const uint32_t rgba=colour(color);
        for(int c=0;c<4;++c)pixels[4*i+c]=uint8_t(rgba>>(24-8*c));
    }
    return pixels;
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
