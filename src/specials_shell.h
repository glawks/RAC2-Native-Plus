// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "popup_shell.h"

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
    const Frame frame{mask};
    popup_shell::link(frame,282,150,486,170);
    frame.twin(popup_shell::body(left,164,right,473));
    // Title banner (over the game's arrows).
    popup_shell::banner(frame,174,89,594,157);
    popup_shell::prompt(frame,257,482,511,622,473);
    if(picture){
        // The game's picture frame (AppendScreenRectPacket, 2 HUD units)
        // sits under a Native+ rim; the picture shows through.
        shape({{465.5f,203.5f},{679.f,203.5f},{679.f,434.5f},{465.5f,434.5f}},trim);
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
// The scroll box's opening. Native+ fills it and draws the arrows (dev.128).
constexpr float scroll_left=61.5f,scroll_top=449.f,scroll_right=94.5f,scroll_bottom=593.f;
inline classic_weapons::Mask preview(bool skill){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{20,61},{52,28},{489,28},{517,62},{722,62},{746,86},{746,606},{715,642},{52,642},{20,605},{20,578},{42,578},{42,442},{20,442}},5.5f);
    // Title plate, its rule and the lower window's.
    shape({{30,64},{56,37.5f},{484,37.5f},{505,62},{505,74.5f},{30,74.5f}},light);
    shape({{32,65},{57,39.8f},{483,39.8f},{503,63},{503,72.2f},{32,72.2f}},panel);
    shape({{25,79},{736,79},{740,83.5f},{25,83.5f}},trim);
    shape({{42,432},{742,432},{742,436.5f},{42,436.5f}},trim);
    // Scroll arrows: a Native+ rim over the game's frame lines.
    frame.view({{55,442},{101,442},{101,600},{55,600}},{{61.5f,449.f},{94.5f,449.f},{94.5f,593.f},{61.5f,593.f}},4.f);
    // Selection lane.
    shape({{108,501.5f},{732,501.5f},{732,543.5f},{108,543.5f}},light);
    shape({{110.5f,504.f},{729.5f,504.f},{729.5f,541.f},{110.5f,541.f}},shadow);
    if(skill){
        // Preview picture and the help text box (with the game's divider
        // line under a Native+ rule) beside it.
        frame.view({{33,91},{512,91},{512,397},{33,397}},{{40.5f,99.5f},{504.5f,99.5f},{504.5f,388.5f},{40.5f,388.5f}});
        frame.rim({{518,91},{714,91},{734,114},{734,374},{714,397},{518,397}});
        shape({{521,350},{731,350},{731,354.5f},{521,354.5f}},trim);
    }else{
        frame.rim({{32,114},{52,91},{136,91},{136,397},{52,397},{32,374}});
        frame.view({{142,91},{621,91},{621,397},{142,397}},{{149.f,98.5f},{614.5f,98.5f},{614.5f,388.5f},{149.f,388.5f}});
        frame.rim({{627,91},{714,91},{734,114},{734,374},{714,397},{627,397}});
    }
    return mask;
}
// Box left edges (canvas units), measured in glawks's captures.
constexpr float cheats_left=27.f,random_left=46.f,first_person_left=106.f;
}
