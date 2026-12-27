// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// The PAL layout table: sorted, complete, and menu fields moved as glawks's
// PAL menu log of 26 December 2026 shows them.
#include "../src/pal_layout.hpp"
#include <cassert>
#include <iostream>
int main(){
    static_assert(pal::find(pal::addresses,0x1F2840)==0x1F2840&&pal::find(pal::addresses,0x1A8CFC)==0x1A8DAC);
    for(std::size_t i=1;i<std::size(pal::addresses);++i)assert(pal::addresses[i-1].ntsc<pal::addresses[i].ntsc);
    for(std::size_t i=1;i<std::size(pal::texts);++i)assert(pal::texts[i-1].ntsc<pal::texts[i].ntsc);
    // Not in the list: no PAL data (the save slot's "millions" format).
    assert(!pal::find(pal::addresses,0x1ABC38));
    const auto field=[](uint32_t object,uint32_t offset){return pal::menu_offset(object+offset);};
    // Every object starts where PAL has it and never runs into the next one.
    for(const auto& o:pal::menu_objects)assert(field(o.ntsc,0)==o.other);
    uint32_t last=0;
    for(uint32_t at=pal::menu_begin;at<pal::menu_end;at+=4){const auto now=pal::menu_offset(at);assert(now>last);last=now;}
    // Tab menu: fields before the labels stay, those after move by 0x10 each.
    assert(field(0x3BE08,0x1CC)==0x3C210+0x1CC&&field(0x3BE08,0x220)==0x3C210+0x230);
    assert(field(0x3BE08,0x2F4)==0x3C210+0x314&&field(0x3BE08,0x2FC)==0x3C210+0x31C);
    // Quick Select's wheel, the help icon list, Camera's row.
    assert(field(0x3A388,0x810)==0x3A570+0x810&&field(0x3A388,0xA58)==0x3A570+0xAB8);
    assert(field(0x3C108,0x290)==0x3C530+0x2C0&&field(0x3D060,0x2A8)==0x3D568+0x2D8);
    for(const auto& f:pal::level_functions){assert(f.name&&f.at[1]);}
    std::cout<<"PAL layout tests passed\n";
}
