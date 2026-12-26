// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace proto_menu {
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
}
