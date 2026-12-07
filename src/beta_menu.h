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
}
