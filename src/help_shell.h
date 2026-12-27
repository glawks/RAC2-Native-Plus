// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "popup_shell.h"

namespace help_shell {
// A page's title plate over the line that carries on the page's top rim.
inline void title_plate(classic_weapons::Mask& mask,float left,float right,float rim_top,float top){
    using namespace classic_weapons;
    const auto shape=[&](const Shape& p,Ink ink){polygon_on(mask,mask.w,mask.h,p.data(),p.data()+p.size(),ink);};
    const float bottom=rim_top-4.5f,cut=(bottom-top-13.f)*6.f/7.f,slant=(bottom-top)*6.f/7.f;
    shape({{left-15,rim_top},{right+22,rim_top},{right+22,rim_top+5.5f},{left-15,rim_top+5.5f}},trim);
    shape({{left,top+cut*7/6},{left+cut,top},{right-slant,top},{right,bottom},{left,bottom}},light);
    shape({{left+2.4f,top+cut*7/6+1.2f},{left+cut+1.2f,top+2.8f},{right-slant-1.4f,top+2.8f},{right-6,bottom-2.8f},{left+2.4f,bottom-2.8f}},panel);
}
// Weapons Help and Gadgets Help (dev.98): one native object (the game's item
// menu at gui+0x3C108) draws both. Same centred 4:3 canvas as Gadgets,
// traced from glawks's 2560x1440 captures. The outer outline covers the whole
// native frame; transparent openings keep the game's icon column (icons and
// selection box) and the help video. Text is drawn by Native+.
inline classic_weapons::Mask items_help(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{11,62},{39.5f,29},{310,29},{349.5f,75},{703,75},{746,125},{746,603},{711,644},{69,644},{14,579},{14,499},{24,488},{24,153},{11,138}},5.5f);
    title_plate(mask,31,332,75,39.5f);
    // Icon column: a Native+ rim, the game's icons and selection box inside.
    frame.view(cut_box(34,87,117,571,13,15),cut_box(44,97,109,555,7,8));
    // Description column.
    frame.rim(cut_box(123,87,346,571,13,15));
    // Help video.
    frame.view({{352,87},{690,87},{702,101},{702,336},{690,350},{352,350}},{{356,97},{692,97},{692,341},{356,341}});
    // Lower panel: the second text and Exit.
    frame.rim({{352,371},{365,356},{719,356},{736,376},{736,598.4f},{707.2f,632},{365,632},{352,617}});
    return mask;
}
// Help Log (dev.100): the simple page frame (gui+0x3C440) with the text
// list on the left, the help text on the right and Exit below it. Traced
// from glawks's 2560x1440 capture; everything is Native+ ink, the list, the
// text and Exit are drawn by Native+ over it.
inline classic_weapons::Mask help_log(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{13,56},{41,23},{335,23},{377,72},{708,72},{750,121},{750,516},{709,564},{394,564},{394,628},{384.6f,639},{58,639},{13,586.5f},{13,581},{26,566},{26,221},{13,206}},5.5f);
    title_plate(mask,33,359,72,34.5f);
    // List column.
    frame.rim({{36,99.8f},{50,83.5f},{367,83.5f},{381,99.8f},{381,611},{367,627.5f},{62,627.5f},{36,597}});
    // Help text.
    frame.rim({{387,99.8f},{401,83.5f},{704,83.5f},{740,125.5f},{740,511.5f},{387,511.5f}});
    // Exit plate.
    frame.rim({{387,517.5f},{734.7f,517.5f},{704.7f,552.5f},{387,552.5f}});
    return mask;
}
// Moves (dev.100): the popup box (resident sprites 0x96-0x98) with the text
// list on the left, the help video top right (a transparent opening keeps
// the game's video) and the help text with Exit below it.
inline classic_weapons::Mask help_moves(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{13,56},{41,23},{319,23},{361,72},{711,72},{752,120},{752,607},{725,639},{74,639},{16,571.5f},{16,506},{27,493},{27,154},{13,138}},5.5f);
    title_plate(mask,33,343,72,34.5f);
    // List column.
    frame.rim({{37,99.8f},{51,83.5f},{340,83.5f},{354,99.8f},{354,611},{340,627.5f},{78,627.5f},{37,579.6f}});
    // Help video: a Native+ rim around the game's picture.
    frame.view(cut_box(361,83.5f,709,345,12,14),{{365,99.1f},{371.1f,92},{699,92},{701,94.5f},{701,333},{368.1f,333},{365,329.4f}});
    // Help text and Exit.
    frame.rim({{361,367.3f},{375,351},{728,351},{742,367.3f},{742,602.6f},{720.6f,627.5f},{375,627.5f},{361,611}});
    return mask;
}
// Controller (dev.103): the simple popup box (resident sprites 0x8B-0x8D)
// keeps the game's controller picture (a texture with its own frame and
// labels) native; the title plate and the Exit box are Native+. dev.104:
// the game's rims (0x8C) are hidden, so Native+ rims the picture, and the
// title plate is solid (shadow ink, drawn opaque on this page) because the
// streamed picture carries its own "Controller" title underneath.
inline classic_weapons::Mask help_controller(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const Frame frame{mask};
    popup_shell::link(frame,282,148,486,164);
    frame.twin(popup_shell::body(7,157,761,467),clear);
    popup_shell::banner(frame,172,86,596,154);
    popup_shell::prompt(frame,254,478,512,618,467);
    return mask;
}
// Ship Help (dev.103): options_menu_draw's frame (resident sprites
// 0xD0-0xD3). Openings keep the game's ship model, its grid, the controller
// icon and the row of ship part choices with its selection box.
inline classic_weapons::Mask help_ship(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    frame.rim({{12,58.5f},{50,14},{420,14},{442.3f,40},{727,40},{757,75},{757,352},{731,382},{731,524},{750,546},{750,630},{734.5f,648},{38.5f,648},{18,624},{18,551},{38,528},{38,393},{12,363}},5.5f);
    shape({{27,55},{52.7f,25},{414.3f,25},{440,55}},light);
    shape({{33,52.3f},{54,27.8f},{413,27.8f},{434,52.3f}},panel);
    // Ship model.
    frame.view(cut_box(25,61,594,360,20,23),{{50,76},{574,76},{588,90},{588,336},{572,352},{52,352},{36,336},{36,90}});
    // Controller icon and "Rotate Ship".
    frame.rim({{600,61},{728.3f,61},{746,81.6f},{746,264},{600,264}});
    shape({{608,80},{736,80},{736,168},{608,168}},clear);
    // Exit.
    frame.rim({{600,270},{746,270},{746,344.7f},{733,360},{600,360}});
    // Help text.
    frame.rim({{48,384.5f},{64,366},{700,366},{720,389.3f},{720,511.5f},{48,511.5f}});
    // Ship part choices and the selection box.
    frame.view(cut_box(40.1f,519.5f,727.9f,628.5f,17.6f,20.5f),{{60,524},{708,524},{724,540},{724,608},{708,624},{60,624},{44,608},{44,540}});
    return mask;
}
// Monsterpedia (DrawItemStatsMenu, dev.107), traced from glawks's capture:
// title and stats column, the monster picture (kept native through an
// opening), the four native stat bars (openings in themed tracks), and the
// name bar with the game's prev/next arrows (openings) over the help text.
inline classic_weapons::Mask help_monsterpedia(){
    using namespace classic_weapons;
    constexpr int w=gadget_shell::w,h=gadget_shell::h;
    Mask mask(w,h);
    const auto shape=[&](Poly points,Ink ink){polygon_on(mask,w,h,points,ink);};
    const Frame frame{mask};
    // Behind everything: the game's light backdrop must not show in a join.
    shape({{18,390},{756,390},{756,430},{18,430}},trim);
    shape({{22.5f,390},{751.5f,390},{751.5f,430},{22.5f,430}},shadow);
    // Title and stats column.
    frame.rim({{18,58},{52,22},{436,22},{436,404},{18,404}},5.5f);
    shape({{22,77},{432,77},{432,81.7f},{22,81.7f}},trim);
    shape({{29,60},{58,32.5f},{425,32.5f},{425,72.5f},{29,72.5f}},light);
    shape({{31,61},{59,34.8f},{423,34.8f},{423,70.2f},{31,70.2f}},panel);
    // Stat bar tracks: the game's bars (HUD x 31..275) show through.
    // dev.111 (openings) / dev.112 (Native+ tracks): only over the bar and its dark track (canvas x 45.5
    // to 410.5, track top to top + 12, measured in glawks's dev.110 capture):
    // the game's light track rims sit inside the bar's rect (left x 43-45,
    // right 410.5-414, bottom band top + 12..16) and cannot be hidden.
    for(const float top:{125.5f,173.5f,223.5f,272.5f}){
        frame.fill(cut_box(38,top-5,420,top+17,7,8),trim);
        // dev.112: an opaque dark track (shadow ink) for the Native+ bar.
        shape({{45.f,top},{413.f,top},{413.f,top+12},{45.f,top+12}},shadow);
    }
    shape({{24,352},{430,352},{430,358},{24,358}},trim);
    // Monster picture, over the game's light backdrop around it (dev.108:
    // that backdrop is not one of the page's sprites, so Native+ covers it).
    frame.rim({{431,22},{724,22},{756,58},{756,404},{431,404}},5.5f);
    frame.view({{441,45},{730,45},{746,63.6f},{746,392.5f},{441,392.5f}},{{448,56},{733,56},{740,64},{740,386},{448,386}});
    // Name bar and help text.
    frame.rim({{36,410},{736,410},{756,433},{756,606},{726,640},{46,640},{16,606},{16,433}},5.5f);
    frame.rim(cut_box(50,437,736,481,12,14),4.f);
    // The game's prev / next arrows.
    shape({{58,445},{82,445},{82,473},{58,473}},clear);
    shape({{706,445},{730,445},{730,473},{706,473}},clear);
    return mask;
}
// Canvas (768 x 672 over the centred 4:3 picture) to overlay reference units.
constexpr float overlay_x(float x){return 64.f+x*.5f;}
constexpr float overlay_y(float y){return y/1.5f;}
// Overlay reference units to the game's 512 x 416 HUD space.
constexpr float hud_x(float x){return x/1.5f;}
constexpr float hud_y(float y){return y/1.5f*416.f/448.f;}
}
