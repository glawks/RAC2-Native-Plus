// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include <cstdint>
struct openrac_mod;

// Native+'s side of the Cosmetics Station service of Slim Cognito's Model Swap
// Framework (its 3.7.0 and later, msf_cosmetics.h): the same table and structs,
// declared here in Native+'s own words. The framework keeps the input, the lists
// and the saving. Members are only ever added at the end of each struct.
namespace cosmetics_station {
constexpr char service[]="rac2-model-swap-framework/cosmetics";
constexpr std::uint32_t version=1;
// The picker's pages, and since his 3.8.0 the ship's wrench menu on the same
// screen: a wrench and its finish, then its damage. 6 and 7 were 3.7.0's only.
enum Step:std::int32_t{none=0,look=1,protection=2,helmet=3,feet=4,wrench=5,damage=8};
inline bool drawn(std::int32_t step){return (step>=look&&step<=wrench)||step==damage;}
inline bool tabbed(std::int32_t step){return step==look||step==wrench;}
enum Cell:std::int32_t{empty=0,as_is=1,colours=2};
constexpr int columns=4,max_cells=16;
struct State{
    std::uint32_t size;
    std::int32_t step,shown;
    float fade;                                 // texts and icons only at 1
    std::int32_t tab;
    const char *tab_current,*tab_prev,*tab_next; // neighbours null at the ends
    const char* tab_keys[2];
    const char* title;                          // instead of tabs after the look page
    const char *about,*note;
    std::int32_t grid,cells,cell,cell_worn,cell_first; // for the looks; for the helmets too from his 3.8.0
    std::int32_t cell_kind[max_cells];
    std::uint32_t cell_colour[max_cells][2];    // 0xRRGGBB over and under the diagonal
    const char* picked[3];
    const char* name;
    const char* prompt[2];
    std::int32_t items,item;
    float strip_rect[4],window_rect[4],preview[3]; // 512 x 416
};
struct Table{
    std::uint32_t size;
    std::int32_t (*station)();
    // Holds this frame and the next; `fill` is 0xRRGGBBAA.
    std::int32_t (*claim)(openrac_mod*,std::uint32_t fill);
    std::int32_t (*state)(State*);
    std::int32_t (*item)(std::int32_t,void*);
    // His 3.8.0 on, made for Native+: the inside of the strip's highlight, 0xRRGGBBAA,
    // while a claim holds. Asked like claim. Shorter tables end before it.
    std::int32_t (*highlight)(openrac_mod*,std::uint32_t fill);
};
// The description's own scrolling, in frames and in lines of 416: it waits, rises
// out of its box, starts again under it, waits, and so on.
constexpr float wait=200.f,speed=.17333f,restart=2.08f;
// How far the text stands under its first place, `age` frames after it came.
inline float scroll(float age,float text,float box){
    if(text<=box)return 0.f;
    const float first=wait+text/speed;
    if(age<first)return age<=wait?0.f:-(age-wait)*speed;
    const float from=box+restart,cycle=wait+(from+text)/speed;
    age-=first;age-=cycle*float(int(age/cycle));
    return age<=wait?from:from-(age-wait)*speed;
}
}
