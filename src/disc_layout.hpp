// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// mod.cpp names everything by its NTSC v1.01 address, menu object offset and
// text number. A DiscLayout says where another disc has the same things
// (pal_layout.hpp, ntsc2_layout.hpp).
#include <cstddef>
#include <cstdint>
#include <iterator>

struct LevelFunction{const char* name;uint32_t exe;uint32_t at[31];}; // 0 = not in that level

namespace disc_layout {
struct Address{uint32_t ntsc,other;};
constexpr uint32_t find(const Address* first,const Address* last,uint32_t ntsc){
    for(;first!=last;++first)if(first->ntsc==ntsc)return first->other;
    return 0;
}
template<std::size_t N> constexpr uint32_t find(const Address (&table)[N],uint32_t ntsc){return find(table,table+N,ntsc);}
// The front end's objects (NTSC gui+0x39140 .. gui+0x3DBB0).
constexpr uint32_t menu_begin=0x39140,menu_end=0x3DBB0;
// A text label is 0x48 bytes on NTSC v1.01 and 0x58 on the later discs, with
// its fields at the same places, so everything after a label sits 0x10 further
// on for each label before it.
constexpr uint32_t label_size=0x48,label_growth=0x10;
constexpr uint32_t weapons_object=0x39590;
struct MenuObject{uint32_t ntsc,other;uint32_t labels[8];};
template<std::size_t N> constexpr const MenuObject& object_at(const MenuObject (&objects)[N],uint32_t ntsc){
    const MenuObject* object=objects;
    for(const auto& o:objects)if(o.ntsc<=ntsc)object=&o;
    return *object;
}
constexpr uint32_t labels_moved(const MenuObject& object,uint32_t field){
    uint32_t moved=0;
    for(const auto label:object.labels)if(label&&field>=label+label_size)moved+=label_growth;
    return moved;
}
}

struct DiscLayout{
    const char* icon_cache;                       // the runtime icon folder
    // Null on NTSC v1.01, where every number is already right.
    const disc_layout::Address *addresses,*addresses_end,*texts,*texts_end;
    const LevelFunction *level_functions,*level_functions_end;
    uint32_t (*menu_offset)(uint32_t);
    // The root menu's callback to the other pages' (the same on every level),
    // and Camera's update callback to its draw callback.
    uint32_t root_to_camera,root_to_gadgets,root_to_quick_select,root_to_items,camera_draw;
    // Level 1's pause menu and its callbacks, Options page, Camera callback
    // and the two Options widgets' callbacks.
    uint32_t root_page,root_update,root_draw,options_page,camera_update,options_first,options_second;
    // Later discs print a save slot's bolts as one right-aligned number: how
    // far right it ends, and the "," and "." formats. 0 on NTSC v1.01.
    uint32_t save_right,save_comma,save_stop;
    int weapon_text;                              // size of the ammo text on Weapons
};
