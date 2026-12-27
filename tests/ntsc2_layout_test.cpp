// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// The USA v2.00 layout table: sorted, complete against PAL's, and menu fields
// where rac2-decomp's v2.00 structs (include/structs/ui.h) have them.
#include "../src/ntsc2_layout.hpp"
#include "../src/pal_layout.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
    static_assert(ntsc2::find(ntsc2::addresses,0x1F2840)==0x1F27C0&&ntsc2::find(ntsc2::addresses,0x1A8CFC)==0x1A8D04);
    static_assert(ntsc2::find(ntsc2::texts,0x2D4F)==0x2BE5&&ntsc2::find(ntsc2::texts,0xAD2)==0x333E);
    for(std::size_t i=1;i<std::size(ntsc2::addresses);++i){
        assert(ntsc2::addresses[i-1].ntsc<ntsc2::addresses[i].ntsc);
        assert(ntsc2::addresses[i-1].other<ntsc2::addresses[i].other);
    }
    for(std::size_t i=1;i<std::size(ntsc2::texts);++i)assert(ntsc2::texts[i-1].ntsc<ntsc2::texts[i].ntsc);
    // Everything PAL has a place for, v2.00 has too.
    for(const auto& a:pal::addresses)assert(ntsc2::find(ntsc2::addresses,a.ntsc));
    for(const auto& t:pal::texts)assert(ntsc2::find(ntsc2::texts,t.ntsc));
    assert(std::size(ntsc2::level_functions)==std::size(pal::level_functions));
    for(std::size_t i=0;i<std::size(pal::level_functions);++i){
        const auto &a=ntsc2::level_functions[i],&b=pal::level_functions[i];
        assert(!std::strcmp(a.name,b.name)&&!a.exe==!b.exe);
        for(int level=0;level<31;++level)assert(!a.at[level]==!b.at[level]);
    }
    const auto field=[](uint32_t object,uint32_t offset){return ntsc2::menu_offset(object+offset);};
    for(const auto& o:ntsc2::menu_objects)assert(field(o.ntsc,0)==o.other);
    uint32_t last=0;
    for(uint32_t at=ntsc2::menu_begin;at<ntsc2::menu_end;at+=4){
        const auto now=ntsc2::menu_offset(at);
        if(at>=0x39590+0x2E8&&at<0x39590+0x378){assert(!now);continue;}
        assert(now>last);last=now;
    }
    // Weapons: no mark labels, a longer ammo text.
    const uint32_t weapons=0x39590;
    assert(field(weapons,0x258)==0x39620+0x268&&field(weapons,0x2A0)==0x39620+0x2C0);
    assert(field(weapons,0x378)==0x39620+0x318&&field(weapons,0x3B4)==0x39620+0x354);
    assert(field(weapons,0x4A0)==0x39620+0x440&&field(weapons,0x4B8)==0x39620+0x480);
    assert(field(weapons,0x4F8)==0x39620+0x4C0&&field(weapons,0x500)==0x39620+0x4C8);
    // The later pages are PAL's, further down.
    assert(field(0x3BE08,0x2F4)==0x3C160+0x314&&field(0x3A388,0xA58)==0x3A4C0+0xAB8);
    assert(field(0x3C108,0x290)==0x3C480+0x2C0&&field(0x3D060,0x2A8)==0x3D4B8+0x2D8);
    // Root and Camera callbacks agree with the level 1 page table.
    constexpr const auto& l=ntsc2::layout;
    static_assert(l.root_update+l.root_to_camera==l.camera_update&&l.root_draw==l.root_update+0x138);
    std::cout<<"USA v2.00 layout tests passed\n";
}
