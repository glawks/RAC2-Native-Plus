// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// OpenRAC's calls for the rows it draws in the game's menus and for other
// mods' settings (interface 1.43). An SDK without them builds the same code
// with every call answering "not available", and so does an older OpenRAC at
// run time: the rows and settings then stay as they were. The manifest's "api"
// stays 1.42, so one build runs on both.
#pragma once
#include <openrac/openrac_mod.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace port_menus {
struct MenuRow { std::string label,value; bool selected=false,disabled=false; int kind=0; float x=0,y=0,w=0,h=0; };
struct Menu { int first=0,total=0; std::vector<MenuRow> rows; };
enum class Type { boolean, integer, number, choice, other };
struct Setting {
    std::string key,name,value,shown,fallback;
    Type type=Type::other;
    bool is_default=false,editable=false,live=false,has_min=false,has_max=false,has_step=false;
    double min=0,max=0,step=0;
    std::vector<std::pair<std::string,std::string>> choices; // value, name
};
enum class Set { saved, refused };
inline std::string text(const char* s){return s?s:"";}

#ifdef OPENRAC_MENU_PAGES
constexpr uint32_t pages=OPENRAC_MENU_PAGES,save_marks=OPENRAC_MENU_SAVE_MARKS;
constexpr int text_row=OPENRAC_MENU_ROW_TEXT;
// The table only grows at its end, so its size says which calls it has.
inline bool has_rows(const openrac_api* api){return api&&api->size>=offsetof(openrac_api,menu_rows_take)+sizeof(void*)&&api->menu_view&&api->menu_row&&api->menu_rows_take;}
inline bool has_settings(const openrac_api* api){return api&&api->size>=offsetof(openrac_api,mod_setting_set)+sizeof(void*)&&api->mod_setting_info&&api->mod_setting_choice&&api->mod_setting_set;}
inline bool take(const openrac_api* api,openrac_mod* self,uint32_t menus){return has_rows(api)&&api->menu_rows_take(self,menus)==OPENRAC_OK;}
// The rows on screen; false while that menu is not shown.
inline bool read(const openrac_api* api,openrac_mod* self,uint32_t menu,Menu& out){
    out={};
    openrac_menu_view view{};view.size=sizeof view;
    if(!has_rows(api)||api->menu_view(self,int(menu),&view)!=OPENRAC_OK)return false;
    out.first=view.first;out.total=view.total;
    for(int i=0;i<view.rows;++i){
        openrac_menu_row row{};row.size=sizeof row;
        // Going Commando gives every row its place.
        if(api->menu_row(self,int(menu),i,&row)!=OPENRAC_OK||!(row.flags&OPENRAC_MENU_ROW_PLACED))continue;
        out.rows.push_back({text(row.label),text(row.value),(row.flags&OPENRAC_MENU_ROW_SELECTED)!=0,(row.flags&OPENRAC_MENU_ROW_DISABLED)!=0,int(row.kind),row.x,row.y,row.width,row.height});
    }
    return true;
}
// Adds what the setting takes to the name and value already in `s`.
inline void describe(const openrac_api* api,openrac_mod* self,int mod,int setting,Setting& s){
    openrac_mod_setting_info info{};info.size=sizeof info;
    if(!has_settings(api)||api->mod_setting_info(self,mod,setting,&info)!=OPENRAC_OK)return;
    s.type=info.type==OPENRAC_SETTING_BOOL?Type::boolean:info.type==OPENRAC_SETTING_INT?Type::integer:info.type==OPENRAC_SETTING_FLOAT?Type::number:info.type==OPENRAC_SETTING_CHOICE?Type::choice:Type::other;
    s.live=(info.flags&OPENRAC_SETTING_LIVE)!=0;s.fallback=text(info.fallback);
    s.has_min=(info.flags&OPENRAC_SETTING_HAS_MINIMUM)!=0;s.min=info.minimum;
    s.has_max=(info.flags&OPENRAC_SETTING_HAS_MAXIMUM)!=0;s.max=info.maximum;
    s.has_step=(info.flags&OPENRAC_SETTING_HAS_STEP)!=0&&info.step>0;s.step=info.step;
    for(uint32_t i=0;i<info.choices;++i){
        const char *value=nullptr,*name=nullptr;
        if(api->mod_setting_choice(self,mod,setting,int(i),&value,&name)==OPENRAC_OK)s.choices.emplace_back(text(value),text(name));
    }
    s.editable=s.type!=Type::other&&!(info.flags&(OPENRAC_SETTING_LOCKED|OPENRAC_SETTING_OTHER_GAME))&&(s.type!=Type::choice||!s.choices.empty());
}
inline Set set(const openrac_api* api,openrac_mod* self,int mod,const std::string& key,const std::string& value){
    return has_settings(api)&&api->mod_setting_set(self,mod,key.c_str(),value.c_str())==OPENRAC_OK?Set::saved:Set::refused;
}
#else
constexpr uint32_t pages=1,save_marks=2;
constexpr int text_row=-1;
inline bool has_rows(const openrac_api*){return false;}
inline bool has_settings(const openrac_api*){return false;}
inline bool take(const openrac_api*,openrac_mod*,uint32_t){return false;}
inline bool read(const openrac_api*,openrac_mod*,uint32_t,Menu& out){out={};return false;}
inline void describe(const openrac_api*,openrac_mod*,int,int,Setting&){}
inline Set set(const openrac_api*,openrac_mod*,int,const std::string&,const std::string&){return Set::refused;}
#endif

// The pause menu's Options has one row for mods beside OpenRAC's keyboard and
// mouse. When several mods add one, they share it: "Mods" opens OpenRAC's list
// of them, or the page of the mod that took the list. All of this answers
// "not available" on an OpenRAC without the list.
struct PauseItem { int index=0,mod=0; };
inline std::vector<PauseItem> pause_items(const openrac_api* api,openrac_mod* self){
    std::vector<PauseItem> out;
#ifdef OPENRAC_UI_PAUSE_LIST_ITEMS_MAX
    if(!api||api->size<offsetof(openrac_api,ui_pause_item_info)+sizeof(void*)||!api->ui_pause_item_info)return out;
    for(int n=0;n<OPENRAC_UI_PAUSE_LIST_ITEMS_MAX;++n){
        openrac_ui_pause_item_info info{};info.size=sizeof info;
        if(api->ui_pause_item_info(self,n,&info)!=OPENRAC_OK)break;
        out.push_back({n,info.mod});
    }
#else
    (void)api;(void)self;
#endif
    return out;
}
// The "Mods" row opens `page` from now on. Only while the mod loads.
inline bool take_pause_list(const openrac_api* api,openrac_mod* self,int page){
#ifdef OPENRAC_UI_PAUSE_LIST_ITEMS_MAX
    return api&&api->size>=offsetof(openrac_api,ui_pause_item_open)+sizeof(void*)&&api->ui_pause_list_take&&api->ui_pause_item_info&&api->ui_pause_item_open&&
        api->ui_pause_list_take(self,page)==OPENRAC_OK;
#else
    (void)api;(void)self;(void)page;return false;
#endif
}
// Hands the menu to another mod until it closes its own page.
inline bool open_pause_item(const openrac_api* api,openrac_mod* self,int index){
#ifdef OPENRAC_UI_PAUSE_LIST_ITEMS_MAX
    return api->ui_pause_item_open(self,index)==OPENRAC_OK;
#else
    (void)api;(void)self;(void)index;return false;
#endif
}

// What a row in the mod browser offers for a setting: the value and the name
// of each choice, and which one it has now.
struct Options { std::vector<std::pair<std::string,std::string>> list; uint32_t now=0; };
inline std::string number_text(const Setting& s,double v){
    char out[48];
    if(s.type==Type::integer)std::snprintf(out,sizeof out,"%lld",static_cast<long long>(std::llround(v)));
    else std::snprintf(out,sizeof out,"%.6g",v);
    return out;
}
// One press of Left or Right: the mod's own step, else 1 or a tenth, and
// about a hundred steps for a wide range.
inline double number_step(const Setting& s){
    if(s.has_step)return s.step;
    double step=s.type==Type::integer?1.:.1;
    if(s.has_min&&s.has_max&&s.max>s.min){
        const double want=(s.max-s.min)/100.,unit=std::pow(10.,std::floor(std::log10(want)));
        double nice=want<=unit*1.001?unit:want<=unit*2.001?unit*2.:want<=unit*5.001?unit*5.:unit*10.;
        if(s.type==Type::integer)nice=std::max(1.,nice);
        step=nice;
    }
    return step;
}
inline Options options(const Setting& s,const std::string& value){
    Options out;
    if(s.type==Type::boolean){out.list={{"false","Off"},{"true","On"}};out.now=value=="true";return out;}
    if(s.type==Type::choice){
        const auto n=s.choices.size();size_t at=0;
        for(size_t i=0;i<n;++i)if(s.choices[i].first==value)at=i;
        // A page takes 64 choices: a longer list shows its neighbours only.
        if(n<=64){out.list=s.choices;out.now=uint32_t(at);}
        else{out.list={s.choices[(at+n-1)%n],s.choices[at],s.choices[(at+1)%n]};out.now=1;}
        return out;
    }
    // A number: one step down, the value, one step up, on the range's grid.
    const double v=std::strtod(value.c_str(),nullptr),step=number_step(s),base=s.has_min?s.min:0.,at=(v-base)/step;
    double down=base+step*std::ceil(at-1.-1e-6),up=base+step*std::floor(at+1.+1e-6);
    if(s.has_min)down=std::max(down,s.min);
    if(s.has_max)up=std::min(up,s.max);
    const auto item=[&](double x){const auto t=number_text(s,x);return std::make_pair(t,t);};
    out.list={item(down),{value,number_text(s,v)},item(up)};out.now=1;
    return out;
}
inline std::string option_name(const Setting& s,const std::string& value){const auto o=options(s,value);return o.list[o.now].second;}
}
