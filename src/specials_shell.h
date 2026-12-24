// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "gadget_shell.h"

namespace specials_shell {
// Specials sub-pages (dev.113). Cheats (DrawUnlockableOptionsMenu), Random
// Stuff (extras_menu_draw) and First Person Mode (menu_toggle_option_draw)
// draw the same popup frame from resident sprites 0x8B-0x8D as the
// Controller help page: a title banner, a box of rows and a prompt box.
// Only the box width changes. Traced from glawks's 2560x1440 captures in
// the 768 x 672 canvas (x = (X - 320) / 2.5, y = Y * 672 / 1440); every box
// is centred on x 384. `picture` adds Random Stuff's picture opening (the
// game's own picture and its light frame, HUD 312..451 x 128..267).
inline classic_weapons::Mask popup(float left,bool picture=false){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const float right=768.f-left;
    // Box of rows.
    shape({{left+21,164},{right-21,164},{right,186},{right,451},{right-21,473},{left+21,473},{left,451},{left,186}},trim);
    shape({{left+24,170},{right-24,170},{right-6,188},{right-6,449},{right-24,467},{left+24,467},{left+6,449},{left+6,188}},panel);
    // Title banner (its arrows included) and its join to the box.
    shape({{174,123},{201,89},{567,89},{594,123},{567,157},{486,157},{486,168},{282,168},{282,157},{201,157}},trim);
    shape({{182,123},{205,95},{563,95},{586,123},{563,151},{479,151},{471,159},{297,159},{289,151},{205,151}},light);
    shape({{188,123},{208,99},{560,99},{580,123},{560,147},{208,147}},panel);
    // The prompt box, its join to the box of rows, and a fill for the notch
    // between them (the scene showed through it).
    shape({{290,480},{478,480},{478,496},{290,496}},panel);
    shape({{284,469},{484,469},{484,486},{284,486}},trim);
    shape({{257,482},{300,482},{310,494},{458,494},{468,482},{511,482},{511,612},{501,622},{267,622},{257,612}},trim);
    shape({{263,488},{298,488},{308,500},{460,500},{470,488},{505,488},{505,609},{498,616},{270,616},{263,609}},panel);
    if(picture){
        // The game's picture frame (AppendScreenRectPacket, 2 HUD units)
        // sits under a Native+ rim; the picture shows through.
        shape({{465,203},{680,203},{680,435},{465,435}},trim);
        shape({{471.5f,210.5f},{673.f,210.5f},{673.f,427.5f},{471.5f,427.5f}},clear);
    }
    return mask;
}
// Skill Points (DrawFiveRowProgressMenu), Movies (menu_draw_extras_page_list),
// Short Cuts (menu_entry_list_draw) and the movie list (movie_list_draw):
// resident sprites 0xD7/0xD8 (dark fills, kept under the openings), 0xD9
// and 0xDA or 0xDD (light rims, hidden). Upper window: the game's preview
// picture (an opening) with, on Skill Points, the help text box at its
// right; on the others empty side boxes. Lower window: the five-row list,
// the game's scroll arrows (an opening; their 2-unit frame lines sit under a
// Native+ rim) and an opaque selection lane over the game's highlight box
// (fixed HUD rows 312..335, whose width follows the blanked row text).
inline classic_weapons::Mask preview(bool skill){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    shape({{20,61},{52,28},{489,28},{517,62},{722,62},{746,86},{746,606},{715,639},{52,639},{20,605},{20,578},{42,578},{42,442},{20,442}},trim);
    // Title plate.
    shape({{28,64},{55,35},{486,35},{508,62},{508,79},{28,79}},light);
    shape({{32,66},{57,39},{484,39},{503,62},{503,75},{32,75}},panel);
    // Lower window.
    shape({{48,438},{740,438},{740,603},{712,633},{56,633},{48,625}},panel);
    // Scroll arrows: a Native+ rim over the game's frame lines.
    shape({{55,442},{101,442},{101,600},{55,600}},trim);
    shape({{61.5f,449.f},{94.5f,449.f},{94.5f,593.f},{61.5f,593.f}},clear);
    // Selection lane.
    shape({{108,501.5f},{732,501.5f},{732,543.5f},{108,543.5f}},light);
    shape({{110.5f,504.f},{729.5f,504.f},{729.5f,541.f},{110.5f,541.f}},shadow);
    if(skill){
        // Preview picture and the help text box (with the game's divider
        // line under a Native+ rule) beside it.
        shape({{33,92},{512,92},{512,396},{33,396}},trim);
        shape({{40.5f,99.5f},{504.5f,99.5f},{504.5f,388.5f},{40.5f,388.5f}},clear);
        shape({{521,94},{722,94},{732,104},{732,384},{722,394},{521,394}},panel);
        shape({{521,350},{732,350},{732,358},{521,358}},trim);
    }else{
        shape({{34,104},{44,94},{134,94},{134,394},{44,394},{34,384}},panel);
        shape({{142,92},{621,92},{621,396},{142,396}},trim);
        shape({{149.f,98.5f},{614.5f,98.5f},{614.5f,388.5f},{149.f,388.5f}},clear);
        shape({{630,94},{724,94},{734,104},{734,384},{724,394},{630,394}},panel);
    }
    return mask;
}
// Box left edges (canvas units), measured in glawks's captures.
constexpr float cheats_left=27.f,random_left=46.f,first_person_left=106.f;
}
