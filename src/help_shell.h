// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "popup_shell.h"

namespace help_shell {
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
    shape({{12,60},{40,29},{310,29},{353,79},{661,79},{665,74},{702,74},{746,120},{746,603},{711,644},{373,644},{365,634},{99,634},{91,642},{69,642},{14,579},{14,498},{24,488},{24,152},{11,139}},trim);
    shape({{19,62},{43,35},{307,35},{350,85},{663,85},{667,80},{699,80},{740,123},{740,600},{708,638},{376,638},{368,628},{96,628},{88,636},{72,636},{20,576},{20,500},{30,490},{30,150},{19,137}},panel);
    // Title plate.
    shape({{20,63},{45,36},{304,36},{341,77},{20,77}},trim);
    shape({{24,64},{47,40},{302,40},{333,74},{24,74}},light);
    shape({{26,65},{49,42},{300,42},{328,72},{26,72}},panel);
    // Icon column: a Native+ rim, the game's icons and selection box inside.
    shape({{36,99},{45,89},{107,89},{117,99},{117,553},{107,564},{45,564},{36,553}},trim);
    shape({{44,105},{52,97},{101,97},{109,105},{109,548},{102,555},{51,555},{44,548}},clear);
    // Description column.
    shape({{120,102},{131,89},{346,89},{358,102},{358,550},{345,564},{120,564}},trim);
    shape({{125,104},{134,94},{343,94},{353,104},{353,547},{342,559},{125,559}},panel);
    // Help video.
    Frame{mask}.view({{348,97},{358,86},{693,86},{702,95},{702,342},{692,352},{348,352}},{{356,97},{692,97},{692,341},{356,341}});
    // Lower panel: the second text and Exit.
    shape({{362,370},{380,353},{722,353},{738,372},{738,600},{708,636},{380,636},{362,620}},trim);
    shape({{368,373},{383,359},{718,359},{732,374},{732,598},{705,630},{383,630},{368,617}},panel);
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
    shape({{13,62},{41,23},{335,23},{375,72},{702,72},{750,117},{750,480},{726,508},{692,564},{394,564},{394,628},{384,639},{58,639},{13,586},{13,576},{26,566},{26,218},{13,206}},trim);
    shape({{19,64},{44,29},{332,29},{372,78},{699,78},{744,120},{744,477},{721,504},{688,558},{388,558},{388,625},{381,633},{61,633},{19,584},{19,579},{32,569},{32,215},{19,203}},panel);
    // Title plate.
    shape({{20,63},{45,36},{328,36},{365,77},{20,77}},trim);
    shape({{24,64},{47,40},{326,40},{357,74},{24,74}},light);
    shape({{26,65},{49,42},{324,42},{352,72},{26,72}},panel);
    // List column.
    shape({{40,102},{53,88},{372,88},{372,612},{58,612},{40,594}},trim);
    shape({{46,104},{56,94},{366,94},{366,606},{61,606},{46,591}},panel);
    // Help text.
    shape({{378,96},{390,86},{706,86},{720,100},{720,512},{378,512}},trim);
    shape({{384,99},{393,92},{703,92},{714,103},{714,506},{384,506}},panel);
    // Exit plate.
    shape({{388,516},{717,516},{689,556},{388,556}},trim);
    shape({{392,520},{708,520},{685,552},{392,552}},panel);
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
    shape({{13,62},{41,23},{321,23},{359,72},{706,72},{752,116},{752,603},{725,639},{74,639},{16,573},{16,503},{27,493},{27,152},{13,138}},trim);
    shape({{19,64},{44,29},{318,29},{356,78},{703,78},{746,119},{746,600},{722,633},{77,633},{22,570},{22,506},{33,496},{33,149},{19,135}},panel);
    // Title plate.
    shape({{20,63},{45,36},{316,36},{352,77},{20,77}},trim);
    shape({{24,64},{47,40},{314,40},{345,74},{24,74}},light);
    shape({{26,65},{49,42},{312,42},{340,72},{26,72}},panel);
    // List column.
    shape({{40,100},{53,86},{358,86},{358,612},{76,612},{40,576}},trim);
    shape({{46,102},{56,92},{352,92},{352,606},{79,606},{46,573}},panel);
    // Help video: a Native+ rim around the game's picture.
    Frame{mask}.view({{356,92},{366,82},{712,82},{722,92},{722,342},{356,342}},{{365,92},{701,92},{701,333},{365,333}});
    // Help text and Exit.
    shape({{362,368},{378,352},{726,352},{738,364},{738,598},{712,626},{362,626}},trim);
    shape({{368,371},{381,358},{722,358},{732,368},{732,596},{709,620},{368,620}},panel);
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
    shape({{12,60},{50,14},{420,14},{446,40},{724,40},{757,74},{757,352},{731,380},{731,524},{750,544},{750,630},{734,648},{42,648},{18,628},{18,548},{38,528},{38,390},{12,364}},trim);
    shape({{18,62},{53,20},{417,20},{443,46},{721,46},{751,77},{751,349},{725,377},{725,527},{744,547},{744,627},{731,642},{45,642},{24,625},{24,551},{44,531},{44,387},{18,361}},panel);
    // Title plate.
    shape({{24,58},{56,24},{412,24},{440,58}},trim);
    shape({{30,56},{58,28},{410,28},{434,56}},light);
    shape({{34,54},{60,31},{408,31},{429,54}},panel);
    // Ship model.
    Frame{mask}.view(cut_box(28,66,596,360,16,18.5f),{{50,76},{574,76},{588,90},{588,336},{572,352},{52,352},{36,336},{36,90}});
    // Controller icon and "Rotate Ship".
    shape({{600,70},{744,70},{744,264},{600,264}},trim);
    shape({{606,76},{738,76},{738,258},{606,258}},panel);
    shape({{608,80},{736,80},{736,168},{608,168}},clear);
    // Exit.
    shape({{600,270},{744,270},{744,358},{600,358}},trim);
    shape({{606,276},{738,276},{738,352},{606,352}},panel);
    // Help text.
    shape({{38,376},{52,362},{702,362},{716,376},{716,506},{38,506}},trim);
    shape({{44,379},{55,368},{699,368},{710,379},{710,500},{44,500}},panel);
    // Ship part choices and the selection box.
    Frame{mask}.fill(inset({{60,524},{708,524},{724,540},{724,608},{708,624},{60,624},{44,608},{44,540}},-4.5f,7.f/6.f),trim);
    shape({{60,524},{708,524},{724,540},{724,608},{708,624},{60,624},{44,608},{44,540}},clear);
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
    frame.view({{441,48.5f},{740,48.5f},{749.f,58.5f},{749.f,399},{441,399}},{{448,56},{736,56},{742,62},{742,392},{448,392}});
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
