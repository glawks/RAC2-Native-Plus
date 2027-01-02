// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#include <openrac/openrac_mod.h>
#include <algorithm>
#include <functional>
#include <atomic>
#include <cmath>
#include "font_atlas.h"
#include "words.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__APPLE__)
#include <pthread.h>
#elif defined(__linux__)
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#include <array>
#include <chrono>
#include <mutex>
#include <cstddef>
#include <cstdint>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <list>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include <initializer_list>
#include <memory>
#include <thread>
#include "classic_weapons.h"
#include "proto_menu.h"
#include "pause_row.h"
#include "items_shell.h"
#include "quick_select_shell.h"
#include "popup_shell.h"
#include "help_shell.h"
#include "specials_shell.h"
#include "save_shell.h"
#include "vendor_shell.h"
#include "hud_shell.h"
#include "cosmetics_station.h"
#include "native_menu.h"
#include "port_menus.h"
#include "openrac-weapons/service.h"
#include "hd_weapons.h"
#include "rac2_disc_icons.hpp"
#include "runtime_icon_cache.hpp"
#include "glawks_trace.hpp"
#include "pal_layout.hpp"
#include "ntsc2_layout.hpp"
#ifdef NATIVEPLUS_WITH_PLKSR
// src/plksr_weights.cpp: the converted PLKSR-Rep weights embedded in the DLL.
bool nativeplus_plksr_weights(const unsigned char** data,std::size_t* size);
#endif

namespace {
constexpr char id[] = "rac2-native-plus";
constexpr char version[] = "0.3.3-dev.12";
const openrac_api* api = nullptr;
openrac_mod* self = nullptr;
int page = -1;
constexpr int chunk = 8;
constexpr uint32_t reset_tag = 1;
enum class View { list, detail, preferences, hub, appearance, diagnostics, help, options, camera, sound, controls, toggles, pause_root, weapons, gadgets, items, quick_select, native_page, help_items, help_log, help_moves, help_controller, help_ship, help_monsterpedia, special_cheats, special_random, special_first_person, special_skill_points, special_movies, special_short_cuts, special_movie_list, shell_submenu, shell_save, title_menu, question, armour_vendor, cosmetics, weapon_shop, mod_shop, ship_shop };
// The Help sub-pages and the Specials sub-pages (dev.113) share one path.
constexpr bool specials_list_view(View v){return v==View::special_skill_points||v==View::special_movies||v==View::special_short_cuts||v==View::special_movie_list;}
constexpr bool specials_view(View v){return v==View::special_cheats||v==View::special_random||v==View::special_first_person||specials_list_view(v);}
// Keyboard and mouse and Video (shell_submenu), Save and Load (dev.118).
constexpr bool bar_view(View v){return v==View::shell_submenu||v==View::shell_save;}
constexpr bool help_page_view(View v){return bar_view(v)||v==View::help_items||v==View::help_log||v==View::help_moves||v==View::help_controller||v==View::help_ship||v==View::help_monsterpedia||specials_view(v);}
enum class Action { none, mod, prev, next, back, prefs, sort, defaults, reset, renderer, transparency, hover_sound, font, typeface, pause_style, weapon_theme, custom_colour, mod_setting, browse, appearance, diagnostics, help, hub };
struct Row { std::string label; uint32_t kind; Action action; int arg; uint32_t choice; std::string value; std::string full_label; std::vector<std::pair<std::string,std::string>> options={}; };
struct Entry { int index; std::string id, name, version; int count; int menu=-1; }; // menu: its own page in the pause menu
std::vector<Entry> entries;
std::vector<Row> rows;
View view = View::list;
int list_page = 0, detail_page = 0, return_cursor = 0, hub_cursor = 0;
bool appearance_from_prefs=false;
int appearance_return_cursor=0;
bool enhanced_hub = true, hub_session = false, prefs_from_hub = false;
enum class PauseTheme { original, proto, native_plus };
PauseTheme pause_theme=PauseTheme::original;
struct MenuArt { int frame=-1,row=-1,selected=-1,proto[2]={-1,-1},proto_link=-1,native[2]={-1,-1}; };
// Menu colourways: five fixed ones, then the player's own (dev.122).
constexpr int custom_theme=5,theme_count=6;
std::array<MenuArt,theme_count> menu_art;
// Default theme's redrawn Options screens (see native_menu.h), per colourway.
struct DefaultArt { int banner=-1,row[2]={-1,-1},box[2]={-1,-1},tab=-1,skin=-1,prompt=-1; };
std::array<DefaultArt,theme_count> default_art;
std::array<int,native_menu::icon_count> default_icons{};
bool overhaul_weapons=false, overhaul_gadgets=false, overhaul_items=false, overhaul_quick_select=false;
bool custom_weapons_shell=true, custom_weapon_slots=true, custom_weapon_shift=false, custom_weapon_classic=true, classic_native_underlay=true;
std::atomic<bool> hd_weapon_icons{false};
std::atomic<uint32_t> hd_weapon_seen{0};
// Slots 0..23: the Weapons grid (preload_items order). Slots 24..: other
// icons the Gadgets, Items and Quick Select grids show, keyed by HUD icon
// and frame (dev.90). Same generator, cache and PLKSR worker.
// The last slots are quick xBRZ Detail icons for the Help and Specials rows,
// used until PLKSR has made theirs (page_icon_slot finds the PLKSR one first).
constexpr int weapon_icon_slots=24,standin_slot=75,standin_slots=13,icon_slots=standin_slot+standin_slots;
std::array<int,icon_slots> hd_weapon_images{};
std::array<int,icon_slots> hd_weapon_items{};
std::array<unsigned,icon_slots> hd_weapon_ids{};
std::array<unsigned,icon_slots> hd_icon_frames{};
std::array<uint32_t,icon_slots> hd_weapon_tints{};
std::array<uint32_t,24> hd_weapon_outlines{}; // Slim's Endgame's tier borders, overlay colours; 0 none
// Wanted page icons (slot 24+i), from the grids' own cell tables.
struct PageIcon { unsigned icon=0,frame=0;int item=0; bool operator==(const PageIcon& o)const{return icon==o.icon&&frame==o.frame;} };
std::array<PageIcon,standin_slot-weapon_icon_slots> page_icon_keys{};
// Colour Item_Colors last gave each item (Quick Select's weapon grid has
// XP bars, so the game colours those icons by upgrade, as on Weapons).
std::array<uint32_t,128> item_icon_colour{};
bool page_icons_complete=false;
std::string page_icons_sample;
std::mutex runtime_icons_mutex;
nativeplus::icons::LocalHud runtime_hud;
int runtime_level=-1;
uint32_t runtime_loads=0;
bool runtime_attempted=false,runtime_ready=false,runtime_preload_complete=false;
bool runtime_outline=false;
nativeplus::icons::Upscaler runtime_upscaler=nativeplus::icons::Upscaler::glawks_adaptive;
// Native RAC2 NTSC-U item numbers in weapon-grid order, confirmed by dev.60's live log.
// These are item numbers, NOT HUD icon IDs; read the active record for the latter.
constexpr std::array<int,24> preload_items{{30,42,22,24,23,41,26,45,31,29,37,27,28,25,32,16,18,12,53,14,17,43,44,9}};
constexpr unsigned preload_batch=4;
// Icon Lab 0.13 PLKSR + Detail runs on one worker thread, one icon at a time
// (about a second per icon on a CPU; cached on disk afterwards). The worker
// only sees a copy of the decoded source icon: no guest memory, files or
// overlay calls. The game thread starts it, polls it from preload and
// uploads the result; level changes and unload cancel and join it.
struct PlksrJob {
    std::atomic<bool> done{false},cancel{false};
    nativeplus::icons::Image source;bool outline=false;int threads=1;
    std::shared_ptr<const nativeplus::plksr::Network> net;
    std::optional<nativeplus::icons::Image> result;std::string error;double load_ms=0,run_ms=0;float idle=1.f;
};
std::shared_ptr<PlksrJob> plksr_job;
std::thread plksr_thread;
int plksr_slot=-1,plksr_item=-1;unsigned plksr_icon=0;
std::shared_ptr<const nativeplus::plksr::Network> plksr_net;
bool plksr_failed=false; // weights missing or invalid: use xBRZ Detail for the session
bool plksr_available(){
#ifdef NATIVEPLUS_WITH_PLKSR
    return !plksr_failed;
#else
    return false;
#endif
}
void stop_plksr(){
    if(plksr_job)plksr_job->cancel=true;
    if(plksr_thread.joinable())plksr_thread.join();
    plksr_job.reset();plksr_slot=plksr_item=-1;plksr_icon=0;
}
void run_plksr(std::shared_ptr<PlksrJob> job){
    using clock=std::chrono::steady_clock;
#ifdef _WIN32
    // Background mode: lowest CPU, I/O and memory priority, so the game's
    // own threads always win (dev.88 dropped the game to 10 fps).
    const bool background=SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_BEGIN)!=0;
    if(!background)SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_IDLE);
#elif defined(__APPLE__)
    pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#elif defined(__linux__)
    // Linux keeps a nice value per thread; this one ends with its icon.
    setpriority(PRIO_PROCESS,static_cast<id_t>(syscall(SYS_gettid)),19);
#endif
    try{
        if(!job->net){
#ifdef NATIVEPLUS_WITH_PLKSR
            const auto t0=clock::now();const unsigned char* data=nullptr;std::size_t size=0;
            if(nativeplus_plksr_weights(&data,&size)){
                auto net=nativeplus::plksr::parse(data,size,job->error);
                if(net)job->net=std::make_shared<const nativeplus::plksr::Network>(std::move(*net));
            }else job->error="embedded weights not found";
            job->load_ms=std::chrono::duration<double,std::milli>(clock::now()-t0).count();
#else
            job->error="not compiled in";
#endif
        }
        if(job->net){
            const auto t0=clock::now();
            job->result=nativeplus::icons::generate_plksr_detail(*job->net,job->source,job->outline,job->threads,&job->cancel,job->idle);
            job->run_ms=std::chrono::duration<double,std::milli>(clock::now()-t0).count();
            if(!job->result&&job->error.empty())job->error=job->cancel?"cancelled":"mask or trace rejected";
        }
    }catch(const std::exception& e){job->result.reset();job->error=e.what();}
    catch(...){job->result.reset();job->error="unknown exception";}
#ifdef _WIN32
    if(background)SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_END);
#endif
    job->done.store(true,std::memory_order_release);
}

// Native grid uses guest coordinates rather than normalized screen positions.
bool hd_grid_calibrated=false;
float hd_grid_x=0.f,hd_grid_y=0.f;
std::array<bool,128> hd_grid_reported{};
void reset_hd_grid(){hd_weapon_seen.store(0);hd_grid_calibrated=false;hd_grid_reported.fill(false);}
int classic_images[6]={-1,-1,-1,-1,-1,-1};
int mod_row_images[2][4]={{-1,-1,-1,-1},{-1,-1,-1,-1}}; // the well closed and open; panel, trim, light, shadow
int weapon_theme_index=2;
// All Classic artwork colours are RGB (overlay packs RRGGBBAA; the game packs AABBGGRR).
struct WeaponPalette { uint32_t fill,edge,classic_fill,classic_edge,light,shadow,slot,underlay,icon; };
WeaponPalette weapon_palettes[theme_count]={
    {0x092D3B,0x73D2CF,0x052A3C,0x5593B5,0x90E1FF,0x082D42,0x346882,0x002D44,0x91C4D0},
    {0x092D43,0x80C9F5,0x092D43,0x80C9F5,0x80C9F5,0x102739,0x80C9F5,0x092D55,0xA9DAFF},
    {0x302047,0xBA98F2,0x302047,0xBA98F2,0xBA98F2,0x21152F,0xBA98F2,0x302047,0xD9C6FF},
    {0x3D2710,0xF3B85D,0x3D2710,0xF3B85D,0xF3B85D,0x24180C,0xF3B85D,0x3D2710,0xFFE0A8},
    {0x20252B,0xBAC8D4,0x20252B,0xBAC8D4,0xBAC8D4,0x14171A,0xBAC8D4,0x20252B,0xDBE0E5},
    {} // Custom: custom_palette(), from the player's red, green and blue
};
// Map the original skin's shadow, fill, rim and highlight onto the equipment
// palette. Preserve transparency and leave pale text readable on dark panels.
uint32_t mix_rgb(uint32_t a,uint32_t b,unsigned n,unsigned d){
    uint32_t result=0;
    for(unsigned shift:{0u,8u,16u}){
        const unsigned x=(a>>shift)&255u,y=(b>>shift)&255u;
        result|=((x*(d-n)+y*n)/d)<<shift;
    }
    return result;
}
constexpr unsigned rgb_luma(uint32_t rgb){return (((rgb>>16)&255u)+2*((rgb>>8)&255u)+(rgb&255u))/4;}
constexpr uint32_t scale_rgb(uint32_t rgb,unsigned n,unsigned d){
    uint32_t result=0;
    for(unsigned shift:{0u,8u,16u}){const unsigned v=(((rgb>>shift)&255u)*n+d/2)/d;result|=(v>255u?255u:v)<<shift;}
    return result;
}
// The player's colour is the border colour. Panels and shadows are the same
// hue at the depth the fixed colourways use, icons a paler one. A colour too
// dark to see on its own panel is raised first: brighter, then paler.
uint32_t custom_edge(uint32_t rgb){
    constexpr unsigned least=125;
    const unsigned peak=std::max({(rgb>>16)&255u,(rgb>>8)&255u,rgb&255u});
    if(!peak)return least*0x010101u;
    unsigned luma=rgb_luma(rgb);
    if(luma>=least)return rgb;
    rgb=scale_rgb(rgb,std::min(255u*std::max(luma,1u),least*peak),peak*std::max(luma,1u));
    luma=rgb_luma(rgb);
    return luma>=least?rgb:mix_rgb(rgb,0xFFFFFF,least-luma,255-luma);
}
WeaponPalette custom_palette(uint32_t rgb){
    const uint32_t edge=custom_edge(rgb);
    const unsigned luma=std::max(1u,rgb_luma(edge));
    const uint32_t fill=scale_rgb(edge,40,luma),shadow=scale_rgb(edge,25,luma);
    return {fill,edge,fill,edge,edge,shadow,edge,fill,mix_rgb(edge,0xFFFFFF,9,20)};
}
constexpr const char* custom_keys[]={"custom_red","custom_green","custom_blue"};
constexpr int custom_step=5,custom_choices=255/custom_step+1;
uint32_t custom_rgb=0x50D7A0;
bool custom_unsaved=false; // being dragged or held: saved on release
int custom_channel(uint32_t rgb,int channel){return int((rgb>>(16-8*channel))&255u);}
uint32_t with_channel(uint32_t rgb,int channel,int value){
    const int shift=16-8*channel;
    return (rgb&~(255u<<shift))|(uint32_t(std::clamp(value,0,255))<<shift);
}
void set_custom_rgb(uint32_t rgb){custom_rgb=rgb;weapon_palettes[custom_theme]=custom_palette(rgb);}
uint32_t menu_colour(uint32_t rgba,int theme){
    if(theme==0||!(rgba&255u))return rgba;
    const auto& p=weapon_palettes[theme];
    const unsigned red=rgba>>24,green=(rgba>>16)&255u,blue=(rgba>>8)&255u;
    const unsigned light=(red+2*green+blue)/4;
    const uint32_t rgb=light<34?p.shadow:light<64?p.fill:
        light<123?mix_rgb(p.fill,p.edge,1,3):light<181?p.edge:
        red>212?0xF3F3F4u:p.icon;
    return (rgb<<8)|(rgba&255u);
}
// Proto changes the main pause menu alone, as in the game's preview version:
// every other page is Default's (glawks, 2026-12-26).
bool default_pages(){return pause_theme!=PauseTheme::native_plus;}
bool coloured_default(){return default_pages()&&weapon_theme_index!=0;}
// Pages Native+ redraws whole: Help, Specials and their sub-pages, Keyboard
// and mouse, Video, Save and Load. Native+ stands on Default's frames
// (dev.124) in every colourway; Default with Classic is the game's own menu.
bool themed_pages(){return !default_pages()||coloured_default();}
constexpr uint32_t rgb_to_guest(uint32_t rgb){return ((rgb&0xffu)<<16)|(rgb&0xff00u)|((rgb>>16)&0xffu);}
// Only re-hue the native blue/cyan family. Leave gold, red, orange, purple,
// neutral greys and all alpha values intact, including XP gradients.
uint32_t theme_guest_blue(uint32_t original,uint32_t rgb){
    const unsigned r=original&255u,g=(original>>8)&255u,b=(original>>16)&255u;
    if(b<=r||g<=r||std::min(g,b)-r<12)return original;
    const unsigned peak=std::max({r,g,b}), target=std::max({(rgb>>16)&255u,(rgb>>8)&255u,rgb&255u});
    if(!target)return original;
    const unsigned rr=(((rgb>>16)&255u)*peak+target/2)/target;
    const unsigned gg=(((rgb>>8)&255u)*peak+target/2)/target;
    const unsigned bb=((rgb&255u)*peak+target/2)/target;
    return (original&0xff000000u)|(bb<<16)|(gg<<8)|rr;
}
bool mod_rows_ready(){for(const auto& set:mod_row_images)for(int id:set)if(id<=0)return false;return true;}
bool classic_ready(){return std::all_of(std::begin(classic_images),std::end(classic_images),[](int id){return id>0;});}
uint32_t weapon_panel_rgb=0x092D3B, weapon_border_rgb=0x73D2CF;
int weapon_panel_opacity=91;
bool equipment_native_tint=true;
void log(int level,const std::string& s);
void read_weapon_style(){
    if(!api->setting_int)return;
    const auto theme=std::clamp<int64_t>(api->setting_int(self,"weapon_theme_v2"),0,theme_count-1);
    if(!custom_unsaved){
        uint32_t rgb=0;
        for(int i=0;i<3;++i)rgb=with_channel(rgb,i,int(std::clamp<int64_t>(api->setting_int(self,custom_keys[i]),0,255)));
        set_custom_rgb(rgb);
    }
    weapon_theme_index=int(theme);weapon_panel_rgb=weapon_palettes[theme].fill;weapon_border_rgb=weapon_palettes[theme].edge;
    weapon_panel_opacity=int(std::clamp<int64_t>(api->setting_int(self,"weapon_panel_opacity"),0,100));
    equipment_native_tint=api->setting_bool&&api->setting_bool(self,"equipment_native_tint")!=0;
}
void save_custom_rgb(){
    if(!custom_unsaved)return;
    custom_unsaved=false;
    if(!api->setting_set_int)return;
    // Settings notifications may read back mid-way: write from a copy.
    const uint32_t rgb=custom_rgb;
    for(int i=0;i<3;++i)
        if(api->setting_int(self,custom_keys[i])!=custom_channel(rgb,i)&&api->setting_set_int(self,custom_keys[i],custom_channel(rgb,i))!=OPENRAC_HOOK_OK)
            log(OPENRAC_LOG_WARN,std::string("Native+ custom colour refused: ")+custom_keys[i]);
    read_weapon_style();
}
constexpr float weapon_shift_guest=-12.f, weapon_shift_overlay=-9.f;
bool direct_session=false, pause_registered=false;
// OpenRAC's list of the mods has the Options row that would be Native+'s.
bool pause_shared=false;
bool own_pause_row(){return pause_registered&&!pause_shared;}
// Native+ shows that list: its mod browser opens the other mods' own menus.
bool pause_list_taken=false;
// Another mod's menu is open from the browser, and where the player left it.
struct Handoff{bool active=false,separate=false,config=false;int cursor=0,level=0;uint32_t loads=0;};
Handoff handoff;
bool extra_options=false, pad_registered=false, separate_session=false, config_session=false;
// Virtual row lives immediately after Mods. Its native carrier is always Mods.
bool virtual_selected=false, config_pending=false, expanded_parent=false;
int parent_age=0;
int config_age=0;
uint32_t options_list=0, options_source=0, mods_index=0, options_table=0, options_count=0;
uint32_t validated_options_table=0, validated_options_loads=0;
int validated_options_level=-1;
uint16_t last_held=0, blocked_pad=0;
bool pad_armed=false, up_to_virtual=false;
std::atomic<float> overlay_aspect{16.f/9.f};
uint32_t analog_tick=0, analog_since=0, mouse_tick=0;
bool analog_seen=false, mouse_seen=false;
int analog_dir=0;
uint16_t analog_pulse=0, mouse_pulse=0;
uint32_t mouse_page_source=0;
// Separate from Options' vertical translator; no repeat state crosses pages.
struct WeaponStick {
    bool seen=false;
    uint32_t tick=0, since=0;
    uint16_t direction=0, pulse=0;
};
WeaponStick weapon_stick;
constexpr uint16_t weapon_directions=OPENRAC_PAD_LEFT|OPENRAC_PAD_RIGHT|OPENRAC_PAD_UP|OPENRAC_PAD_DOWN;
uint16_t weapon_stick_input(uint8_t* report,int size,uint32_t tick,uint16_t held,bool mouse_select){
    if(size<6)return held;
    const int x=int(report[4])-128,y=int(report[5])-128;
    report[4]=report[5]=128;
    // D-pad and an actual pointer hit own their input; don't combine directions.
    if(mouse_select||(held&weapon_directions)){weapon_stick={};return held;}
    auto& a=weapon_stick;
    if(!a.seen||a.tick!=tick){
        a.seen=true;a.tick=tick;a.pulse=0;
        const int ax=std::abs(x),ay=std::abs(y);
        uint16_t dir=0;
        const int threshold=a.direction?42:56;
        if(std::max(ax,ay)>=threshold){
            // Keep the previous axis near a diagonal to avoid direction chatter.
            const bool horizontal=ax==ay?(a.direction!=OPENRAC_PAD_UP&&a.direction!=OPENRAC_PAD_DOWN):
                (a.direction==OPENRAC_PAD_LEFT||a.direction==OPENRAC_PAD_RIGHT)?ax+12>=ay:
                (a.direction==OPENRAC_PAD_UP||a.direction==OPENRAC_PAD_DOWN)?ax>ay+12:ax>ay;
            dir=horizontal?(x<0?OPENRAC_PAD_LEFT:OPENRAC_PAD_RIGHT):(y<0?OPENRAC_PAD_UP:OPENRAC_PAD_DOWN);
        }
        if(dir!=a.direction){a.direction=dir;a.since=tick;a.pulse=dir;}
        else if(dir){const uint32_t elapsed=tick-a.since;if(elapsed>=20&&(elapsed-20)%7==0)a.pulse=dir;}
    }
    return held|a.pulse;
}
constexpr float native_top=38.5f,native_step=53.85f,native_height=41.5f,native_left=157.f,native_width=188.f;
constexpr float proto_top=27,proto_step=58,proto_height=proto_step*proto_menu::row/proto_menu::pitch;
constexpr float proto_width=156,proto_left=256-proto_width/2;
constexpr float root_top=72.f,root_step=44.f,root_height=36.f,root_left=143.f,root_width=226.f;
// Default Options layout, in the 16:9 reference units used by px()/pw(),
// traced from the native capture.
constexpr float default_rows_top=80.f,default_rows_bottom=378.f,default_row_left=87.f,default_row_split=223.5f,default_box_left=226.f,default_row_right=257.5f;
// Corner cell of the Default panel skin, in overlay units down.
constexpr float default_skin_corner=18.f;
// Row centres of the redrawn Default submenus, matching the native spacing.
// The title screen's main menu: one pointed row for each entry, closer
// together when mods add more of them than the game's three.
constexpr float title_left=166,title_width=180,title_row_height=38;
float title_step(int count){return count>4?std::min(64.f,300.f/float(count)):64.f;}
float title_top(int count){return std::max(60.f,224.f-title_step(count)*float(count-1)*.5f)-title_row_height*.5f;}
float title_height(int count){return std::min(title_row_height,title_step(count)-4.f);}
float default_submenu_row(View v,int n,int i){
    if(v==View::sound){constexpr float sound[]={164.5f,213.f,250.f};return i<3?sound[i]:250.f+37.f*(i-2);}
    if(n<=1)return 192.f;
    if(n==2)return 170.f+43.8f*i;
    if(n==3)return 137.4f+37.8f*i;
    return 124.6f+23.9f*i;
}
struct ColourDrag{int channel=-1;uint32_t tick=0,held_since=0;int direction=0;uint32_t release=0;bool released=false;};
ColourDrag colour_drag;
// A click on a Native+ row is one confirm. The built-in keyboard and mouse mod
// also presses Cross while the button is down, and may queue steps and a Cross
// of its own. Motion and page changes split that into several presses, which
// ran on through the pages behind. From the click until the button is up and
// the queue has run dry, Cross and the directions stay out of the report.
struct ClickGuard{bool active=false;uint16_t buttons=0;uint32_t clicked=0,seen=0,released=0;int quiet=0;};
ClickGuard click_guard;
constexpr int click_quiet_ticks=6;          // above the mod's 4 ticks between steps
constexpr uint32_t click_guard_ticks=120;   // longest wait after the release
constexpr uint16_t click_buttons=OPENRAC_PAD_CROSS|OPENRAC_PAD_UP|OPENRAC_PAD_DOWN|OPENRAC_PAD_LEFT|OPENRAC_PAD_RIGHT;
void claim_click(uint32_t tick,uint16_t buttons=click_buttons){click_guard={true,buttons,tick,tick,tick,0};}
// What the click still sends, to leave out of this report.
uint16_t click_leftovers(const openrac_input& in,uint16_t held){
    auto& g=click_guard;
    if(!g.active||in.tick==g.clicked)return 0;
    if(g.seen!=in.tick){
        g.seen=in.tick;
        const bool down=(in.mouse_held&OPENRAC_MOUSE_LEFT)!=0;
        // A new click is for the page to take.
        if(in.mouse_pressed&OPENRAC_MOUSE_LEFT){g={};return 0;}
        if(down)g.released=in.tick;
        g.quiet=down||(held&g.buttons)?0:g.quiet+1;
        if(g.quiet>=click_quiet_ticks||in.tick-g.released>click_guard_ticks){g={};return 0;}
    }
    return held&g.buttons;
}
// Save and Load under the mouse. The game's slot texts are blank there, and
// OpenRAC's own mouse support goes by those, so Native+ does it: the slot
// frames, and Yes and No of the overwrite question. Set by sync_shell_page.
struct SaveAnswer{float x,y,half;uint16_t button;};
struct SaveMouse{uint32_t list=0,loads=0;int level=-1;std::vector<SaveAnswer> answers;};
SaveMouse save_mouse;
// A page change within the click's own tick must not let the next page take it.
void reset_pointer_input(){analog_seen=false;mouse_seen=click_guard.active&&click_guard.clicked==mouse_tick;analog_dir=0;analog_pulse=mouse_pulse=0;mouse_page_source=0;weapon_stick={};colour_drag={};}
// The colour bars on the Appearance page, in the same units as pointer_row.
struct SliderSpan{float left,right;};
constexpr SliderSpan slider_span{218,372};
// The disc in use. The code below names everything by its NTSC v1.01 address,
// object offset and text number; pal_layout.hpp and ntsc2_layout.hpp (USA
// v2.00) say where the other discs have it.
constexpr DiscLayout ntsc_layout{
    "rac2-ntsc",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,
    0x5C00,0x3F8,0x578,0x638,0x140,
    0x00282F78,0x0033C920,0x0033CA58,0x002856E0,0x00342520,0x00344B10,0x00344AC8,
    0,0,0,24};
const DiscLayout* disc=&ntsc_layout;
bool first_disc(){return disc==&ntsc_layout;}
// PAL also has another picture height, languages, and fewer rows.
bool pal_disc=false;
// The game's 2D picture is 512 x 416 on NTSC and 512 x 448 on PAL (SetPalMode),
// and PAL draws the same menus in it line for line, so they end higher up the
// screen. Everything is laid out for NTSC, and the pages that lie over the
// game's own art are drawn through pal_down: measured from glawks's captures
// of 16 pages on both discs (a 0.9225..0.9235, b 1.3 on every page).
float hud_lines(){return pal_disc?448.f:416.f;}
constexpr float hud_down(){return 448.f/416.f;}
constexpr float pal_scale=.9228f,pal_offset=1.3f;
float pal_down(float y){return y*pal_scale+pal_offset;}
// Proto's pause menu is Native+'s own and stands clear of the game's art; the
// rest of Default and Proto, and every page over that art, is PAL's height.
// The vendor's own code stretches it to PAL's height.
bool pal_height(View v,bool default_page,bool proto){
    return pal_disc&&v!=View::armour_vendor&&v!=View::cosmetics&&v!=View::weapon_shop&&v!=View::mod_shop&&v!=View::ship_shop&&((default_page&&!(proto&&v==View::pause_root))||v==View::weapons||v==View::gadgets||v==View::items||v==View::quick_select||help_page_view(v));
}
// A pointer height (0..1 of the picture) in the NTSC layout.
float pal_pointer(float y){return pal_disc?(y-pal_offset/448.f)/pal_scale:y;}
float pointer_base_x(const openrac_input& in){
    const float aspect=overlay_aspect.load(std::memory_order_relaxed);
    return 256.f+(in.pointer_x-.5f)*512.f*std::min(1.f,(4.f/3.f)/aspect)/std::clamp((16.f/9.f)/aspect,0.85f,1.3334f);
}
// The input API uses a centred 4:3 picture; the overlay spans the full frame.
int pointer_row(const openrac_input& in, View mode, bool transparent, int count, int selected, bool tab=false) {
    if(!in.focused||in.captured||in.overlay||!in.pointer_inside||count<=0||!std::isfinite(in.pointer_x)||!std::isfinite(in.pointer_y))return -1;
    const float aspect=overlay_aspect.load(std::memory_order_relaxed);
    const float scale=std::clamp((16.f/9.f)/aspect,0.85f,1.3334f);
    const float x=256.f+(in.pointer_x-.5f)*512.f*std::min(1.f,(4.f/3.f)/aspect), y=(pal_height(mode,default_pages(),pause_theme==PauseTheme::proto)?pal_pointer(in.pointer_y):in.pointer_y)*448.f;
    const float base=256.f+(x-256.f)/scale;
    const bool plus=pause_theme==PauseTheme::native_plus;
    int first=0; float top=140.f, step=std::min(24.f,146.f/count), left=98.f,right=414.f;
    if(mode==View::options){first=std::clamp(selected-10,0,std::max(0,count-11));top=108;step=263.f/11;left=default_row_left;right=default_row_right;}
    else if(mode==View::hub&&transparent){top=121;step=29;left=94;right=248;}
    else if(mode==View::pause_root){top=root_top;step=root_step;left=root_left;right=root_left+root_width;}
    if(mode==View::title_menu){top=title_top(count);step=title_step(count);left=title_left;right=title_left+title_width;}
    const bool proto_root=mode==View::pause_root&&pause_theme==PauseTheme::proto;
    if(proto_root){top=proto_top;step=proto_step;left=proto_left;right=proto_left+proto_width;}
    const bool native_root=mode==View::pause_root&&!proto_root&&coloured_default();
    if(native_root){top=native_top;step=native_step;left=native_left;right=native_left+native_width;}
    // Native+ shares the Help and Specials rows; its own Options scrolls.
    const bool default_options=mode==View::options&&(coloured_default()||(plus&&tab));
    if(default_options){first=0;left=default_row_left;right=default_row_right;top=default_rows_top;step=(default_rows_bottom-default_rows_top)/count;}
    const bool default_submenu=(plus||coloured_default())&&(mode==View::camera||mode==View::sound||mode==View::controls||mode==View::toggles);
    if(default_submenu){
        // Centred text lines: hit the line's band across the body.
        if(base<112.f||base>=400.f)return -1;
        for(int i=0;i<count;++i){
            const float gap=count>1?std::abs(default_submenu_row(mode,count,i==0?1:i)-default_submenu_row(mode,count,i==0?0:i-1)):40.f;
            if(std::abs(y-default_submenu_row(mode,count,i))<std::min(gap*.5f,16.f))return i;
        }
        return -1;
    }
    if(base<left||base>=right||y<top)return -1;
    const int slot=static_cast<int>((y-top)/step);
    const int row=first+slot;
    const float row_height=mode==View::title_menu?title_height(count):default_options?step*.8f:native_root?native_height:proto_root?proto_height:mode==View::pause_root?root_height:mode==View::hub&&transparent?25.f:step-2;
    if(row>=count||(mode==View::options&&!default_options&&slot>=11)||y-top-slot*step>=row_height)return -1;
    return row;
}
std::string selected_id;
bool alphabetical = false, mark_defaults = true, custom_renderer = true, hover_sound = true;
bool transparency_test = true, native_hidden = false;
bool native_font_test = false, native_font_active = false;
bool native_panel_active = false;
int overlay_typeface=1;
int font_images[2]={-1,-1};
bool frame_registered = false;
std::array<int,4> gadget_images{};
std::array<int,4> items_images{};
// dev.110: one set of Help sub-page window images, made for the page on
// screen. dev.107 kept all six pages' (24 x 2 MB) and so reached the SDK's
// 128 MB of overlay pictures a mod: the Help tab's icons failed to upload.
std::array<int,4> help_page_images{};
View help_page_images_view=View::list;
bool ensure_help_images(View view);
void ensure_custom_art();
std::array<int,4> quick_select_images{};
// Native-art washes: Gadgets, Items, Quick Select.
// One Native+ slot border, drawn in place of the hidden native slot frame.
int native_ring_image=-1;
int station_image=-1; // the white marks of vendor_shell::station_marks
int arrow_image=-1; // white triangle, point up, for the list scroll boxes
int chamfer_image=-1; // white cut-corner box, tinted by Paint::chamfer
uint32_t editor_source=0;
// Help Log and Moves (dev.100): texts the game still draws but Native+ shows
// in its own font, blanked by the text hook while that page is current.
std::vector<int32_t> help_list_ids;
std::vector<int32_t> help_blank_ids; // texts the page prints itself
uint32_t help_text_source=0;
void restore_help_sprites();
void restore_shell_bar();
bool apply_shell_sprites(View view,uint32_t bar,std::string& sample,std::string& why);

bool overlay_registered = false, page_visible = false, asking = false;
bool font_faulted=false;
int cursor = 0;
std::string screen_title, screen_hint;
struct SlotMark { float x=0,y=0; bool equipped=false; };
// A page grid icon Native+ draws in place of the native one (dev.90):
// overlay units, the icon slot to draw and the colour the game would use.
struct IconDraw { float x=0,y=0,hw=0,hh=0; int slot=-1; unsigned icon=0,frame=0; uint32_t tint=0xffffffffu; float v0=0,v1=1; uint32_t outline=0; };
// ink (dev.113): low byte 0 white, 1 the theme's light colour (selected or
// earned), 2 grey (locked); bits 8..15 an alpha in place of the colour's own
// (0 keeps it): the five-row Specials lists fade their outer rows.
// maxw: the room for the text, across, for another language's longer words (a
// prompt keeps to it in every language); 0 has no limit.
struct EditorDraw { float x=0,y=0,size=20,maxw=0; int kind=0; std::string text; int ink=0; };
// The Items description panel, in the game's 512 x 448 picture. `text` is the
// game's own bytes: 0x01 breaks a line, 0x08..0x0F pick colour 0..7.
struct DescriptionDraw { bool on=false, centre_x=false, centre_y=false; float x=0,y=0,w=0,h=0,line=14; uint32_t id=0; std::array<uint32_t,8> colours{}; std::string text; };
struct ListRowDraw { float y=0; int state=0; std::string text; };
struct ListDraw { bool on=false; float x=0,top=0,bottom=0,size=19; std::vector<ListRowDraw> rows; };
struct BarDraw { float x0=0,x1=0,y0=0,y1=0; bool over_rims=false; };
// The armour vendor's own texts. `scroll`: how far the game moved the line on top.
struct VendorDraw { bool priced=false, poor=false, asking=false; float scroll=0; std::string name, cost, price, question, about; };
// The weapon shop, the weapon mods and the ship parts. `cost_bolt` and `got_bolt`:
// where the game puts the bolt after a line, in its own 512 across.
struct ShopDraw { bool maxed=false, poor=false, asking=false, counting=false; float scroll=0, cost_bolt=0, got_bolt=0; std::string name, cost, price, got, question, count, total, about, rarity, rotate, ship; };
// Slim's Cosmetics Station as its service told it this tick.
struct StationDraw { float fade=0, age=0; bool tabs=false, grid=false, in_grid=false; int cells=0, cell=-1, worn=-1; std::array<int,cosmetics_station::max_cells> kind{}; std::array<std::array<uint32_t,2>,cosmetics_station::max_cells> colour{}; std::string title, prev, next, about, note, picked, name; std::vector<std::pair<int,std::string>> prompts; };
// A bought mod of the weapon under the cursor; no name: that row stays empty.
struct ModRow { std::string name; unsigned frame=0; bool icon=false; }; // icon: Native+ draws it
struct Snapshot { std::array<ModRow,2> weapon_mods{}; ShopDraw shop; StationDraw station; VendorDraw vendor; bool title_screen=false, long_question=false; std::string note; bool help_desk=false; std::shared_ptr<const words::Words> words; uint32_t custom_rgb=0; int save_slot=-1; int weapon_equipped=-1; uint32_t port_rows=0; std::vector<BarDraw> fills; int scroll_held=-1; std::array<int,2> page_arrows{}; std::vector<BarDraw> help_bars; std::array<int,4> help_images{}; ListDraw help_list; std::vector<SlotMark> slot_marks; std::vector<IconDraw> icon_draws; std::vector<EditorDraw> editor_texts; DescriptionDraw description, paragraph; bool proto=false; uint32_t equipment_source=0; bool visible=false, asking=false, transparent=false, native_font=false, native_body_fill=false, weapons_shell=false, weapons_slots=false, weapons_shift=false, weapons_classic=false, weapons_underlay=false; uint32_t weapon_fill=0x092D3BE8, weapon_edge=0x73D2CFFF; int weapon_theme=0; bool native_layout=false, plus=false; View view=View::list; int cursor=0; int typeface=0; std::string title,hint,version,page_line; std::vector<Row> rows; };
// The words of the disc's language; null for English, where every text is
// drawn as it is written here. Made on the game's thread (sync_words); a
// Snapshot takes it along to the drawing.
std::shared_ptr<const words::Words> disc_words;
std::string say(const std::string& english) { return words::say(disc_words.get(),english); }
// The title screen's menus (0.3.1-dev.5): whether OpenRAC lets Native+ draw over
// them, whether the game is there, and whether a Snapshot is being made for it.
bool title_overlay=false,title_sync=false,title_shown=false;
std::atomic<bool> title_page{false};
Snapshot menu_snapshot(){
    Snapshot s;
    s.title_screen=title_sync;
    s.words=disc_words;
    s.weapon_theme=weapon_theme_index;s.custom_rgb=custom_rgb;
    s.native_layout=default_pages();
    s.proto=pause_theme==PauseTheme::proto;
    s.plus=pause_theme==PauseTheme::native_plus;
    return s;
}
std::mutex snapshot_mutex;
Snapshot snapshot;
const char* const switches[] = {"Off", "On"};
const char* const font_styles[] = {"Overlay", "Native"};
const char* const typefaces[] = {"Pixel", "Oxanium", "Rajdhani"};
const char* const pause_styles[] = {"Default", "Proto", "Native+"};
const char* const weapon_theme_names[] = {"Classic", "Blue", "Violet", "Amber", "Grey", "Custom"};
std::string safe(const char* s) { return s ? s : ""; }
// The SDK copies at most 47 bytes: keep labels short for RAC2's font.
// Text inside Native+ is in the game's bytes (words.hpp); ui_text is for the SDK.
std::string fit(std::string s, size_t limit = 40) {
    for (char& c : s) if (!words::printable(static_cast<unsigned char>(c))) c = '?';
    if (s.size() > limit) s = s.substr(0, limit - 3) + "...";
    return s;
}
std::string setting_line(std::string name, std::string value) {
    return fit(fit(std::move(name), 24) + ": " + fit(std::move(value), 14), 40);
}
std::string ui_text(const std::string& s) { return words::to_utf8(s,47); }
void log(int level, const std::string& s) { api->log(self, level, words::to_utf8(s).c_str()); }
// A byte of the game's text that Native+ has a letter for. Only the PAL disc
// is known to have the accents.
bool game_letter(unsigned char c) { return (c>=32&&c<=126)||(pal_disc&&words::accented(c)); }
// Proto was called Beta up to 0.2.0; its saved value stays, so the choice is kept.
constexpr const char* pause_values[]={"default","beta","native_plus"};
void read_pause_theme(){
    const auto value=safe(api->setting_string?api->setting_string(self,"pause_theme"):nullptr);
    pause_theme=value=="beta"?PauseTheme::proto:value=="native_plus"?PauseTheme::native_plus:PauseTheme::original;
}
void read_prefs() {
    overlay_typeface=api->setting_int ? static_cast<int>(std::clamp<int64_t>(api->setting_int(self,"overlay_typeface"),0,2)) : 0;
    overhaul_quick_select=api->setting_bool(self,"overhaul_quick_select")!=0;
    overhaul_items = api->setting_bool(self,"overhaul_items")!=0;
    overhaul_gadgets = api->setting_bool(self, "overhaul_gadgets") != 0;
    overhaul_weapons = api->setting_bool(self, "overhaul_weapons") != 0;
    custom_weapons_shell = api->setting_bool(self, "weapons_custom_layout_v2") != 0;
    custom_weapon_slots = api->setting_bool(self,"custom_weapon_slots") != 0;
    custom_weapon_shift = api->setting_bool(self,"custom_weapon_shift") != 0;
    custom_weapon_classic = api->setting_bool(self,"custom_weapon_classic") != 0;
    classic_native_underlay = api->setting_bool(self,"weapons_tinted_underlay_v2") != 0;
    read_weapon_style();
    read_pause_theme();
    extra_options = api->setting_bool(self,"extra_options") != 0;
    enhanced_hub = api->setting_bool(self, "enhanced_hub") != 0;
    alphabetical = api->setting_bool(self, "alphabetical") != 0;
    mark_defaults = api->setting_bool(self, "mark_defaults") != 0;
    custom_renderer = api->setting_bool(self, "custom_renderer") != 0;
    hover_sound = api->setting_bool(self, "hover_sound") != 0;
    transparency_test = api->setting_bool(self, "native_panel_suppression") != 0;
    native_font_test = api->setting_bool(self, "native_font_experiment") != 0;
}
bool status_now(openrac_play_status&);
void refresh() {
    entries.clear();
    const int count = api->mod_count();
    // Only the pause menu can open them, so the title's browser shows settings.
    openrac_play_status st{};
    const auto menus = pause_list_taken && status_now(st) && st.phase == OPENRAC_PLAY_MENU ? port_menus::pause_items(api, self) : std::vector<port_menus::PauseItem>{};
    for (int i = 0; i < count; ++i) {
        openrac_mod_entry e{}; e.size = sizeof e;
        if (api->mod_entry(i, &e) != OPENRAC_HOOK_OK) continue;
        auto name = words::from_utf8(safe(e.name)), key = safe(e.id);
        if (key.empty() || key == id) continue;
        entries.push_back({i,key,name.empty()?words::from_utf8(key):name,words::from_utf8(safe(e.version)),std::max(0,e.settings)});
        const auto menu = std::find_if(menus.begin(), menus.end(), [&](const port_menus::PauseItem& m){return m.mod == i;});
        if (menu != menus.end()) entries.back().menu = menu->index;
    }
    if (alphabetical) std::stable_sort(entries.begin(), entries.end(), [](const Entry& a,const Entry& b){return a.name < b.name;});
}
// A value another mod only takes at the next start, by mod and key: until then
// OpenRAC still gives the old one.
std::map<std::pair<std::string,std::string>,std::string> pending_settings;
std::string setting_refused; // the last change its mod did not take
port_menus::Setting read_setting(const Entry& mod,int index){
    port_menus::Setting out;
    openrac_mod_setting s{};s.size=sizeof s;
    if(api->mod_setting(mod.index,index,&s)!=OPENRAC_HOOK_OK)return out;
    out.key=safe(s.key);out.name=safe(s.name);if(out.name.empty())out.name=out.key;
    out.value=safe(s.value);out.shown=safe(s.shown);if(out.shown.empty())out.shown=out.value;
    out.is_default=s.is_default!=0;
    port_menus::describe(api,self,mod.index,index,out);
    // Keys and values go back to OpenRAC as they came; what is read does not.
    out.name=words::from_utf8(out.name);out.shown=words::from_utf8(out.shown);
    for(auto& c:out.choices)c.second=words::from_utf8(c.second);
    return out;
}
int pages(int n) { return std::max(1, (n + chunk - 1) / chunk); }
void line(std::string s) { rows.push_back({fit(std::move(s)),OPENRAC_UI_TEXT,Action::none,0,0}); }
void button(std::string s, Action a, int n=0) { rows.push_back({fit(std::move(s)),OPENRAC_UI_BUTTON,a,n,0}); }
void choice(std::string s, Action a, bool value) { rows.push_back({fit(std::move(s)),OPENRAC_UI_CHOICE,a,0,value?1u:0u}); }
void pagination(int p,int total) {
    if (p > 0) button(say("Previous page"),Action::prev);
    if (p+1 < total) button(say("Next page"),Action::next);
}
// RAC2 NTSC: menu_draw_pause_panels (002CBC58) skips widgets with flags & 4.
// menu_update_pause_widgets (002CAB00) still calls update/open/close independently.
// Only touch the inherited widgets when our own ui_page callback confirms ownership.
// No host code patch, no global HUD hide, no pointer replacement.
struct HiddenPanel { uint32_t address, update, draw; bool was_hidden; };
std::vector<HiddenPanel> hidden_panels;
uint32_t hidden_loads=0, owned_source=0, last_probe_source=0;
std::string last_probe_status;
void probe_status(const std::string& msg) {
    if(msg==last_probe_status)return;
    last_probe_status=msg;
    log(OPENRAC_LOG_INFO,"Native+ panel probe: "+msg);
}
constexpr uint32_t ram_end=0x02000000u, hidden_bit=4u;
constexpr uint32_t pal_language=0x001A7C3Cu;
// A game function by its NTSC v1.01 name, for comparing with function_at. The
// other discs have none of these names, and a name OpenRAC does not know costs
// it a walk through every function of every level (several a frame took the PAL
// menus under 20 fps), so they go by the addresses of their layout alone.
void* game_function(const char* name){return first_disc()&&api->function?api->function(name):nullptr;}
uint32_t exe_address(uint32_t ntsc){return first_disc()?ntsc:disc_layout::find(disc->addresses,disc->addresses_end,ntsc);}
// An executable address in the level's own copy; 0 when the disc has no such data.
uint32_t relocate(uint32_t ntsc){const auto at=exe_address(ntsc);return at?api->relocate_data(at):0;}
int32_t disc_text(int32_t ntsc){
    const auto id=first_disc()?0u:disc_layout::find(disc->texts,disc->texts_end,uint32_t(ntsc));
    return id?int32_t(id):ntsc;
}
// The other discs' menu objects are laid out differently. There, menu_object gives an
// address in a window no guest address falls in, holding the objects as NTSC
// lays them out; guest_address turns one of those into the real address.
// Everything that touches guest memory goes through it, so "object+field"
// means the same field on every disc.
constexpr uint32_t menu_window=0x40000000u;
std::atomic<uint32_t> menu_gui{0};
uint32_t menu_object(uint32_t gui,uint32_t offset){
    if(first_disc())return gui+offset;
    menu_gui.store(gui,std::memory_order_relaxed);return menu_window+offset;
}
uint32_t guest_address(uint32_t address){
    const auto offset=address-menu_window;
    if(offset>=disc_layout::menu_end||first_disc())return address;
    const auto at=offset<disc_layout::menu_begin?0u:disc->menu_offset(offset);
    return at?menu_gui.load(std::memory_order_relaxed)+at:0;
}
bool guest_range(uint32_t address, size_t bytes) {
    address=guest_address(address);
    return api && api->memory && address>=0x10000u && address<ram_end &&
        (address&3u)==0 && bytes<=ram_end-address;
}
// OpenRAC clones its mod pages with openrac_guest_static(), not PS2 RAM.
// SDK 1.42 runtime guest.h: GUEST_STATICS=0xE0200000, size=0x00400000.
// Only permit READS in this additional region; native widget writes remain RAM-only.
constexpr uint32_t statics_begin=0xE0200000u, statics_end=0xE0600000u;
bool page_range(uint32_t address, size_t bytes) {
    return guest_range(address,bytes) || (api && api->memory &&
        address>=statics_begin && address<statics_end && (address&3u)==0 &&
        bytes<=statics_end-address);
}
// Texts a mod makes with guest_text (Endgame's weapon names) lie in the port's
// string literals, between its stack and those statics. For reading text only.
bool text_range(uint32_t address, size_t bytes) {
    return page_range(address,bytes) || (api && api->memory &&
        address>=0xE0100000u && address<statics_begin && (address&3u)==0 &&
        bytes<=statics_begin-address);
}
uint32_t read_word(uint32_t address) {
    uint32_t word=0; if(page_range(address,4)) std::memcpy(&word,api->memory+guest_address(address),4); return word;
}
void write_word(uint32_t address,uint32_t word) {
    if(guest_range(address,4)) std::memcpy(api->memory+guest_address(address),&word,4);
}
bool status_now(openrac_play_status& status) {
    status={};status.size=sizeof status;
    return api->play_status(&status)==OPENRAC_HOOK_OK;
}
// Native text experiment: let the game's Camera widget draw its SDK page rows
// in the correct game render pass, including title and footer. Disable only arrows.
// The exact Camera wrapper seen on level 1 dispatches GUI+0x3D060.  The prompt
// bar is at object+8; the decomp's prompt_bar_draw checks five u16 sprite IDs
// at +0x188 and the title/label gate at +0x290 (leave enabled). Validate the constructor's
// offsets and spacing before touching anything. Never call the native font
// routines from a renderer-thread overlay callback.
struct FontProbe {
    uint32_t bar=0, loads=0, owner=0, anchor=0;
    std::array<uint16_t,5> slots{}, applied{};
};
FontProbe font_probe;
std::string font_status;
void font_log(const std::string& msg) {
    if(msg!=font_status){font_status=msg;log(OPENRAC_LOG_INFO,"Native+ font probe: "+msg);}
}
uint16_t read_half(uint32_t a) {
    uint16_t v=0;if(!(a&1u)&&guest_range(a&~3u,4))std::memcpy(&v,api->memory+guest_address(a),2);return v;
}
void write_half(uint32_t a,uint16_t v) {
    if(!(a&1u)&&guest_range(a&~3u,4))std::memcpy(api->memory+guest_address(a),&v,2);
}
uint32_t float_bits(float x){uint32_t v;std::memcpy(&v,&x,4);return v;}
bool same_font_object(const FontProbe& p,const openrac_play_status& status) {
    if(!p.bar||status.loads!=p.loads||!guest_range(p.bar,0x2A0)||!api->relocate_data)return false;
    const auto gui_global=relocate(0x001A8CFCu);
    if(!guest_range(gui_global,4))return false;
    const auto gui=read_word(gui_global);
    return guest_range(gui,0x3D310u)&&p.bar==menu_object(gui,0x3D068u)&&
        read_word(p.bar+8)==p.owner&&read_word(p.bar)==p.anchor;
}
void restore_font_probe() {
    native_font_active=false;native_panel_active=false;
    if(!font_probe.bar)return;
    openrac_play_status status{};
    if(status_now(status)&&same_font_object(font_probe,status)) {
        // Only restore fields still holding our sentinel. Don't erase a change
        // made by another mod or the game during the page's lifetime.
        for(unsigned i=0;i<5;++i)if(read_half(font_probe.bar+0x188+2*i)==font_probe.applied[i])
            write_half(font_probe.bar+0x188+2*i,font_probe.slots[i]);
        font_log("restored native prompt bar");
    }else font_log("discarded old prompt-bar identity");
    font_probe={};
}
// Sprite 140 produced all three native outlines in the dev.12 screenshot.
// In-game A/B tests confirmed 139 is fill and 141 is arrows. Retain the
// matched fill/outline pair, without duplicating the artwork in the overlay.
void apply_font_slots() {
    constexpr std::array<uint16_t,5> observed{{139,0,140,0,141}};
    auto desired=observed;
    desired[4]=0; // Only the arrow sprite is removed; title gate is untouched.
    for(unsigned i=0;i<5;++i)if(read_half(font_probe.bar+0x188+2*i)!=desired[i])
        write_half(font_probe.bar+0x188+2*i,desired[i]);
    font_probe.applied=desired;
    native_panel_active=desired[0]!=0;
    font_log("ON: native fill A="+std::to_string(desired[0])+" B="+std::to_string(desired[4])+" outline="+std::to_string(desired[2])+"; native title and footer enabled");
}
// The Camera page's callbacks in level 1's program, and how far apart they are.
uint32_t camera_update(){return disc->camera_update;}
uint32_t camera_draw_delta(){return disc->camera_draw;}
bool activate_font_probe(const openrac_play_status& status) {
    // Scope this first experiment to the same level/callback pair actually
    // observed in dev.9. Other planets continue using the proven renderer.
    if(!overlay_registered||font_faulted){font_log("fallback: overlay unavailable or experiment faulted");return false;}
    if(status.level!=1||owned_source<statics_begin||hidden_panels.size()!=1){font_log("fallback: untested level or page");return false;}
    const auto& widget=hidden_panels.front();
    if(widget.address!=exe_address(0x001AB400u)||widget.update!=camera_update()||widget.draw!=camera_update()+camera_draw_delta()||widget.was_hidden){font_log("fallback: unexpected Camera wrapper");return false;}
    if(font_probe.bar) {
        if(!same_font_object(font_probe,status)){restore_font_probe();return false;}
        for(unsigned i=0;i<5;++i)if(read_half(font_probe.bar+0x188+2*i)!=font_probe.applied[i]){restore_font_probe();font_faulted=true;font_log("fallback: sprite flag changed");return false;}
        if(read_word(font_probe.bar+0x290)!=1){restore_font_probe();font_faulted=true;font_log("fallback: text gate changed");return false;}
        apply_font_slots();native_font_active=true;return true;
    }
    const auto gui_global=relocate(0x001A8CFCu);
    if(!guest_range(gui_global,4)){font_log("fallback: GUI global invalid");return false;}
    const auto gui=read_word(gui_global);
    if(!guest_range(gui,0x3D310u)){font_log("fallback: GUI block invalid "+std::to_string(gui));return false;}
    const auto bar=menu_object(gui,0x3D068u);
    const auto owner=read_word(bar+8), anchor=read_word(bar);
    const bool offsets=read_word(bar+0x274)==float_bits(.65f)&&
        read_word(bar+0x278)==float_bits(0.f)&&read_word(bar+0x27c)==float_bits(-143.f)&&
        read_word(bar+0x280)==float_bits(0.f)&&read_word(bar+0x284)==float_bits(140.f)&&
        read_word(bar+0x288)==float_bits(0.f)&&read_word(bar+0x28c)==float_bits(114.f);
    const auto gate=read_word(bar+0x290), extras=read_word(bar+0x294);
    std::string slots;unsigned nonzero=0;bool ids_ok=true;FontProbe next;
    next.bar=bar;next.loads=status.loads;next.owner=owner;next.anchor=anchor;
    for(unsigned i=0;i<5;++i){const auto v=read_half(bar+0x188+2*i);next.slots[i]=v;slots+=" "+std::to_string(v);if(v)++nonzero;if(v>0x1000)ids_ok=false;}
    if(!guest_range(owner,4)||!guest_range(anchor,16)||read_word(bar-8)!=owner||!offsets||gate!=1||extras>1||!ids_ok||!nonzero){
        font_log("fallback: prompt-bar signature mismatch gui="+std::to_string(gui)+" bar="+std::to_string(bar)+" owner="+std::to_string(owner)+" anchor="+std::to_string(anchor)+" offsets="+std::to_string(offsets)+" gate="+std::to_string(gate)+" extras="+std::to_string(extras)+" slots="+slots);return false;
    }
    constexpr std::array<uint16_t,5> observed{{139,0,140,0,141}};
    if(next.slots!=observed){font_log("fallback: unverified native sprite layout");return false;}
    font_probe=next;
    apply_font_slots();
    native_font_active=true;
    log(OPENRAC_LOG_INFO,"Native+ font probe: validated slots="+slots);
    return true;
}
void restore_panels() {
    restore_font_probe();
    native_hidden=false;
    if(hidden_panels.empty()) return;
    openrac_play_status status{};
    if(status_now(status)&&status.loads==hidden_loads) {
        for(const auto& p:hidden_panels) {
            if(!guest_range(p.address,0x28)||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw) continue;
            // Preserve every other bit the native menu changed during the experiment.
            const auto flags=read_word(p.address+0x10);
            write_word(p.address+0x10,p.was_hidden?flags|hidden_bit:flags&~hidden_bit);
        }
        log(OPENRAC_LOG_INFO,"Native+ panel probe restored "+std::to_string(hidden_panels.size())+" widget(s)");
    } else log(OPENRAC_LOG_WARN,"Native+ panel probe discarded old-level addresses");
    hidden_panels.clear();
}
// Validate the live options table independently of an executable-to-level
// relocation. The SDK clones Camera's descriptor for Video and mod entries,
// preserving its parent pointer and all 14 widget slots (options.c).
struct OptionRow {
    uint32_t text, action;
    const char* label;
    const char* help;
};
constexpr OptionRow game_rows[] = {
    {0x2d93,3,"HelpDesk","Toggle in-game HelpDesk messages."},
    {0x2d94,4,"Save","Save your current game progress."},
    {0x2d95,5,"Load","Load a saved game."},
    {0x2d61,3,"Controller","Configure the controller."},
    {0x2d97,3,"Sound","Adjust music and sound settings."},
    {0x2d98,3,"Camera","Adjust camera movement and speed."},
    {0x7f02,3,"Video","Open OpenRAC video settings."},
    {0x2d99,3,"Subtitles","Change subtitle settings."},
    {0x2d9b,12,"Quit Game","Return to the title screen."},
};
// The port adds Video and a row for each mod page: one, or two with OpenRAC's
// keyboard and mouse mod. PAL has no Subtitles row (HelpDesk holds it).
uint32_t option_rows(){return pal_disc?9u:10u;}
bool option_count(uint32_t count){return count==option_rows()||count==option_rows()+1;}
bool option_row_missing(const OptionRow& row){return pal_disc&&row.text==0x2d99;}
uint32_t option_entry(uint32_t table,uint32_t count,uint32_t text,uint32_t action) {
    if (!option_count(count) || !page_range(table,20u*(count+1)) ||
        read_word(table+20u*count+4)!=0) return 0;
    uint32_t found=0;
    for(unsigned i=0;i<count;++i){
        const auto row=table+20u*i;
        if(read_word(row+4)!=text)continue;
        if(found || read_word(row+8)!=action)return 0;
        found=row;
    }
    return found;
}
bool option_destination(uint32_t table,uint32_t count,uint32_t text,uint32_t source){
    const auto row=option_entry(table,count,text,3);
    return row && source && read_word(row+12)==source;
}
struct OptionsLinks { uint32_t parent=0, camera=0, mods=0; };
OptionsLinks options_links(uint32_t table,uint32_t count) {
    if(!option_count(count)||!page_range(table,20u*(count+1))||
        read_word(table+20u*count+4)!=0)return {};
    const auto camera=option_entry(table,count,disc_text(0x2d98),3);
    const auto video=option_entry(table,count,0x7f02,3);
    const auto first=option_entry(table,count,0x7e82,3);
    const auto second=count>option_rows()?option_entry(table,count,0x7e83,3):0;
    if(!camera||!video||!first||(count>option_rows()&&!second))return {};
    const auto cam=read_word(camera+12);
    if(!guest_range(cam,0x130))return {};
    const auto parent=read_word(cam+0xe0);
    if(!guest_range(parent,0x130)||parent==cam)return {};
    unsigned widgets=0;
    for(unsigned j=0;j<14;++j){const auto w=read_word(cam+0xec+4*j);if(!w)continue;
        if(!guest_range(w,0x28)||!api->function_at||!api->function_at(read_word(w))||!api->function_at(read_word(w+4)))return {};
        ++widgets;
    }
    if(widgets!=1)return {};
    std::vector<uint32_t> children{cam};
    for(auto row:{video,first,second}){
        if(!row)continue;
        const auto child=read_word(row+12);
        if(child<statics_begin||!page_range(child,0x130)||read_word(child+0xe0)!=parent||
           std::find(children.begin(),children.end(),child)!=children.end())return {};
        for(unsigned j=0;j<14;++j)if(read_word(child+0xec+4*j)!=read_word(cam+0xec+4*j))return {};
        children.push_back(child);
    }
    return {parent,cam,read_word((second?second:first)+12)};
}
OptionsLinks current_options_links() {
    if(!api->relocate_data)return {};
    const auto g=relocate(0x001a8cfcu);
    if(!guest_range(g,4))return {};
    const auto gui=read_word(g);
    if(!guest_range(gui,0x3c108))return {};
    const auto list=menu_object(gui,0x3be08u);
    if(read_word(list+0x2fc)!=1)return {};
    return options_links(read_word(list+0x2f4),read_word(list+0x1cc));
}
// Whether `source` is a page that a mod's row of the pause Options opens: the
// keyboard and mouse's, Native+'s own, or another mod's.
bool mod_page_shown(uint32_t source){
    const auto links=current_options_links();
    if(!links.parent||source==links.camera)return false;
    const auto list=menu_object(read_word(relocate(0x001a8cfcu)),0x3be08u);
    const auto table=read_word(list+0x2f4),count=read_word(list+0x1cc);
    const auto keyboard=option_entry(table,count,0x7e82,3);
    return source==links.mods||(keyboard&&source==read_word(keyboard+12));
}
uint32_t release_first_draw();
void sync_suppression() {
    release_first_draw();
    openrac_play_status status{};
    if(!page_visible) {restore_panels();owned_source=0;last_probe_source=0;last_probe_status.clear();return;}
    const bool have_status=status_now(status);
    const bool wanted=custom_renderer && overlay_registered && frame_registered && transparency_test &&
        have_status && status.phase==OPENRAC_PLAY_MENU && api->relocate_data && api->function_at && api->memory;
    if(!wanted) {
        probe_status("inactive: setting="+std::to_string(transparency_test)+
            " custom="+std::to_string(custom_renderer)+" overlay="+std::to_string(overlay_registered)+
            " frame="+std::to_string(frame_registered)+" status_ok="+std::to_string(have_status)+
            " phase="+std::to_string(status.phase)+" menu_phase="+std::to_string(OPENRAC_PLAY_MENU)+
            " level="+std::to_string(status.level)+" memory="+std::to_string(api->memory!=nullptr)+
            " relocate="+std::to_string(api->relocate_data!=nullptr)+" function_at="+std::to_string(api->function_at!=nullptr));
        restore_panels();owned_source=0;last_probe_source=0;return;
    }
    const auto state=relocate(0x001F2840u);
    const auto game=relocate(0x001A8BB0u);
    if(!guest_range(state,0x1c)||!guest_range(game,4)||read_word(game)!=3u) {
        probe_status("waiting for pause state: state_addr="+std::to_string(state)+" game_addr="+std::to_string(game)+" game_state="+std::to_string(read_word(game)));
        restore_panels();return;
    }
    const auto source=read_word(state+0x14), destination=read_word(state+0x18);
    if(!page_range(source,0x130)) {
        probe_status("refused page address: source="+std::to_string(source));
        restore_panels();return;
    }
    if(read_word(state+4)==0||(destination&&destination!=source)) {
        probe_status("waiting for stable page: source="+std::to_string(source)+" destination="+std::to_string(destination)+" count="+std::to_string(read_word(state+4)));
        restore_panels();return;
    }
    // An OPENRAC_UI_SHOW/FRAME event is the ownership proof; do not adopt a
    // different page if the menu is already transitioning away from ours.
    if(owned_source && source!=owned_source){probe_status("page changed: owned="+std::to_string(owned_source)+" current="+std::to_string(source));restore_panels();return;}
    if(owned_source!=source) log(OPENRAC_LOG_INFO,"Native+ panel probe: accepted page source="+std::to_string(source)+(source>=statics_begin?" (port statics)":" (PS2 RAM)"));
    owned_source=source;
    if(!hidden_panels.empty() && hidden_loads!=status.loads) {restore_panels();return;}
    if(hidden_panels.empty()) {
        std::vector<HiddenPanel> candidate;
        bool valid=true;
        const bool report=last_probe_source!=source;
        unsigned occupied=0, repeated=0;
        // Camera page update/draw pair, not the parent Options list callbacks.
        // The relocated pair below was observed on the actual Native+ clone.
        // For other levels require matching native function identities.
        const auto named_camera_pair=[](uint32_t update,uint32_t draw) {
            const auto u=game_function("func_0033C590");
            const auto d=game_function("func_0033C738");
            return u && d && api->function_at(update)==u && api->function_at(draw)==d;
        };
        // A cloned mod page points to exactly the Camera page's widget(s).
        // This gives a second validation path when symbol lookup differs by planet.
        const auto links=current_options_links();
        bool matching_camera_clone=links.mods!=0&&source==links.mods;
        bool observed_pair=false;
        for(unsigned i=0;i<14;++i) {
            const auto widget=read_word(source+0xEC+4*i);
            if(report) log(OPENRAC_LOG_INFO,"Native+ panel slot "+std::to_string(i)+" pointer="+std::to_string(widget));
            if(!widget)continue;
            ++occupied;
            if(!guest_range(widget,0x28)) {
                if(report)log(OPENRAC_LOG_WARN,"Native+ panel probe invalid widget address slot="+std::to_string(i));
                valid=false;continue;
            }
            const auto update=read_word(widget), draw=read_word(widget+4), flags=read_word(widget+0x10);
            const bool update_ok=guest_range(update,4)&&api->function_at(update);
            const bool draw_ok=guest_range(draw,4)&&api->function_at(draw);
            const bool live_pair=status.level==1 && source>=statics_begin && i==0 && widget==exe_address(0x001AB400u) &&
                update==camera_update() && draw==camera_update()+camera_draw_delta() && flags==1u;
            const bool named_pair=update_ok&&draw_ok&&named_camera_pair(update,draw);
            const bool known=update_ok&&draw_ok&&(named_pair||live_pair||matching_camera_clone);
            if(live_pair&&!named_pair) observed_pair=true;
            if(report)log(OPENRAC_LOG_INFO,"Native+ panel probe slot="+std::to_string(i)+" widget="+std::to_string(widget)+" update="+std::to_string(update)+" draw="+std::to_string(draw)+" flags="+std::to_string(flags)+" update_ok="+std::to_string(update_ok)+" draw_ok="+std::to_string(draw_ok)+" camera="+std::to_string(known));
            if(!update_ok||!draw_ok||!known||flags>0xffffu) {valid=false;continue;}
            if(std::any_of(candidate.begin(),candidate.end(),[&](const HiddenPanel& p){return p.address==widget;})){++repeated;continue;}
            candidate.push_back({widget,update,draw,(flags&hidden_bit)!=0});
        }
        if(report)log(OPENRAC_LOG_INFO,"Native+ panel probe scan: occupied="+std::to_string(occupied)+" unique="+std::to_string(candidate.size())+" repeated="+std::to_string(repeated)+" valid="+std::to_string(valid));
        last_probe_source=source;
        // Only validated Camera widgets can be modified. A duplicate slot is
        // not a second object; preserve and restore each unique object once.
        if(!valid||candidate.empty()||candidate.size()>2||(observed_pair && (occupied!=1 || candidate.size()!=1))) {
            probe_status("refused layout: source="+std::to_string(source)+" unique="+std::to_string(candidate.size())+" valid="+std::to_string(valid));
            return;
        }
        hidden_loads=status.loads;hidden_panels=std::move(candidate);
        for(const auto& p:hidden_panels) log(OPENRAC_LOG_INFO,"Native+ panel probe: source="+std::to_string(source)+" widget="+std::to_string(p.address)+" update="+std::to_string(p.update)+" draw="+std::to_string(p.draw)+" flags="+std::to_string(read_word(p.address+0x10)));
    }
    for(const auto& p:hidden_panels) {
        if(!guest_range(p.address,0x28)||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw) {restore_panels();return;}
    }
    if(native_font_test && activate_font_probe(status)) {
        // Retain native text and matched native frame art; suppress arrows.
        for(const auto& p:hidden_panels)write_word(p.address+0x10,read_word(p.address+0x10)&~hidden_bit);
        native_hidden=false;return;
    }
    restore_font_probe();
    for(const auto& p:hidden_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    if(!native_hidden) log(OPENRAC_LOG_INFO,"Native+ panel probe ON (draw flags set; verify screenshot)");
    probe_status("active: source="+std::to_string(source));
    native_hidden=true;
}
// Dev.19: render the actual pause Options list, not a cloned SDK page.
// Verified level-1 source/callback identities from the dev.17 runtime log.
// options.c (SDK 1.42): GUI+0x3BE08, list which/count/cursor and 20-byte rows.
// 0033F030.c: the second tab's item table pointer is at +0x2F4.
// Treat the parent independently of our SDK-page suppression ownership.
std::vector<HiddenPanel> options_panels;
uint32_t options_loads=0;
int options_level=-1;
bool root_active=false;
uint32_t root_source=0,root_object=0;
std::string root_sample,root_rejection;
bool camera_active=false;
bool sound_active=false;
bool controls_active=false;
bool toggles_active=false;
// Help (tab 0) and Specials (tab 2) of the shared tab menu (dev.94).
bool tab_active=false;int tab_index=-1;uint32_t tab_source=0,tab_list=0,tab_count=0;
std::string tab_status;
uint32_t toggles_source=0;
// Published only by a validated native submenu adapter. Mouse input writes
// the cursor, never the setting itself.
uint32_t submenu_cursor_addr=0;
int submenu_rows=0;
std::string controls_sample;
uint32_t controls_source=0;
uint32_t sound_source=0;
uint32_t camera_source=0;
uint32_t observed_loads=0;
int observed_level=-1;
std::vector<uint32_t> observed_pages;
std::string options_status;
bool options_active=false;
void options_log(const std::string& msg) {
    if(msg!=options_status){options_status=msg;log(OPENRAC_LOG_INFO,"Native+ options probe: "+msg);}
}
// Weapons uses the native item-grid renderer and the separate preview widget.
// Only the three text-label pointers are suppressed; never hide either widget.
struct WeaponText {uint32_t field=0, original=0, position=0, gate=0, shown=0;}; // gate: see hide_label
struct WeaponsState {uint32_t source=0, object=0, widget=0, update=0, draw=0, preview=0, preview_update=0, preview_draw=0, loads=0;int level=-1;std::array<WeaponText,3> labels{};std::array<WeaponText,4> shell{};std::array<WeaponText,2> slots{},mods{};uint32_t origin=0, underlay_color=0, underlay_original=0, underlay_written=0;bool shell_conflict=false,slots_conflict=false,shift_conflict=false,mods_conflict=false, themed=false,mods_themed=false;};
WeaponsState weapons;
using TextLookup=int32_t(*)(int32_t);
TextLookup original_text_lookup=nullptr;
uint32_t blank_text=0;
bool weapon_exit_replaced=false;
uint32_t gadget_name_original=0;
std::string gadget_name_rendered;
std::string weapons_sample, weapons_probe_sample;
float guest_float(uint32_t a){uint32_t bits=read_word(a);float f;std::memcpy(&f,&bits,4);return f;}
// A byte Native+ has no letter for keeps its text the game's; which byte it
// was is logged once.
void odd_byte(unsigned char c){
    static std::array<bool,256> seen{};
    if(c<128||!pal_disc||seen[c])return;
    seen[c]=true;char hex[8];std::snprintf(hex,sizeof hex,"%02x",unsigned(c));
    log(OPENRAC_LOG_INFO,std::string("Native+ unknown letter byte 0x")+hex);
}
bool weapon_text(uint32_t a,size_t cap,std::string& out){
    out.clear();if(!a)return false;
    a=guest_address(a);
    for(size_t i=0;i<cap;++i){if(!text_range((a+uint32_t(i))&~3u,4))return false;unsigned char c=api->memory[a+i];if(!c)return true;if(!game_letter(c)){odd_byte(c);return false;}out+=char(c);}
    return false;
}
// A label of the Weapons page is hidden by its own visibility float: the game
// draws no label whose float is 0. Its text pointer stays, because Slim's
// Endgame knows the page by the pointers of the ammo and name lines. While they
// were zero it forgot that it had moved a long name, and moved it again on
// every visit. A float shared with another widget is left alone.
void find_label_gate(uint32_t label,WeaponText& l,const WeaponText& old){
    const auto gate=read_word(label+0x10);
    if(!guest_range(gate,4)||read_word(label+0x24))return;
    const auto value=read_word(gate);
    if(value){float f;std::memcpy(&f,&value,4);if(std::isfinite(f)&&f!=0.f){l.gate=gate;l.shown=value;}}
    else if(old.field==l.field&&old.gate==gate){l.gate=gate;l.shown=old.shown;}
}
void hide_label(const WeaponText& l){if(l.gate)write_word(l.gate,0);else write_word(l.field,0);}
void show_label(const WeaponText& l){
    if(!l.field||read_word(l.field-0x40)!=l.position)return;
    if(l.gate){if(read_word(l.field-0x30)==l.gate&&read_word(l.gate)==0)write_word(l.gate,l.shown);}
    else if(read_word(l.field)==0)write_word(l.field,l.original);
}
bool weapon_identity(const WeaponsState& w,const openrac_play_status& st){
    if(!w.source||w.level!=st.level||w.loads!=st.loads||!guest_range(w.source,0x130)||!guest_range(w.object,0x504)||!guest_range(w.widget,0x28)||!guest_range(w.preview,0x28))return false;
    const auto g=relocate(0x001A8CFCu);
    return guest_range(g,4)&&menu_object(read_word(g),0x39590u)==w.object&&read_word(w.source+0xf4)==w.widget&&read_word(w.source+0x114)==w.preview&&read_word(w.widget)==w.update&&read_word(w.widget+4)==w.draw&&read_word(w.preview)==w.preview_update&&read_word(w.preview+4)==w.preview_draw;
}
// The native sprite draw checks +0x40 for a non-null resource. The four
// static shell sprites are independent of the cursor (+0xe4), cell frames
// (+0x98), cell backdrops (+0x3b4), icons, meters and preview callback.
constexpr uint32_t weapon_shell_offsets[]={0,0x4c,0x130,0x17c};
std::string weapon_shell_status;
void shell_log(const std::string& message){if(message!=weapon_shell_status){weapon_shell_status=message;log(OPENRAC_LOG_INFO,"Native+ Weapons shell: "+message);}}
// Native background sprite is drawn before icons. Change only its private
// RGBA cell, not shared textures, and restore only a value we still own.
void restore_weapon_underlay(const WeaponsState& w){
    if(w.underlay_color&&guest_range(w.underlay_color,4)&&read_word(w.object+0xc)==w.underlay_color&&read_word(w.underlay_color)==w.underlay_written)
        write_word(w.underlay_color,w.underlay_original);
}
void restore_weapon_shell(const WeaponsState& w){
    restore_weapon_underlay(w);
    for(const auto& part:w.shell)if(part.field&&read_word(part.field-0x40)==part.position&&read_word(part.field)==0)write_word(part.field,part.original);
}
// Slot resources are independent from the native cursor and XP/icon widgets.
constexpr uint32_t weapon_slot_offsets[]={0x98,0x3b4};
void restore_weapon_slots(const WeaponsState& w){
    for(const auto& part:w.slots)if(part.field&&read_word(part.field-0x40)==part.position&&read_word(part.field)==0)write_word(part.field,part.original);
}
// The bought mods' rows: fill and rim, one pair of sprites that the game draws
// once for each row. It also asks for a mod's name only when it draws the row,
// so the name lookups of a draw tell which rows there are, on any disc and with
// any mod's weapons. Item_Colors comes first in every draw and starts a new set.
constexpr uint32_t weapon_mod_offsets[]={0x400,0x44c};
constexpr unsigned mod_icon=0xea98; // frames: shock, acid, lock on
struct ModText{int32_t text;unsigned row,frame;const char* name;};
constexpr ModText mod_texts[]={{0x31CF,0,0,"Shock Mod"},{0x31CE,0,1,"Acid Mod"},{0x31D0,1,2,"Lock On Mod"}};
std::array<ModRow,2> mod_rows_drawing{},mod_rows_shown{};
bool mod_rows_drawn=false; // the game drew the page since the last frame
std::string mod_rows_sample;
void restore_weapon_mods(const WeaponsState& w){
    for(const auto& part:w.mods)if(part.field&&read_word(part.field-0x40)==part.position&&read_word(part.field)==0)write_word(part.field,part.original);
}
void restore_weapon_shift(const WeaponsState& w){
    if(w.origin&&read_word(w.object+0x498)==w.origin&&guest_range(w.origin,8)&&guest_float(w.origin)==250.f+weapon_shift_guest&&guest_float(w.origin+4)==207.f)write_word(w.origin,float_bits(250.f));
}
template<size_t N> bool capture_weapon_parts(uint32_t object,const uint32_t (&offsets)[N],std::array<WeaponText,N>& parts,const std::array<WeaponText,N>& previous,bool existing,bool& conflict,bool prior_conflict){
    if(existing&&prior_conflict){conflict=true;return false;}
    for(size_t i=0;i<N;++i){
        const auto sprite=object+offsets[i],field=sprite+0x40u;
        const auto pos=read_word(sprite),scale=read_word(sprite+4),color=read_word(sprite+0xc),gate=read_word(sprite+0x10);
        auto resource=read_word(field);const auto& old=previous[i];
        if(existing&&old.field&&(old.position!=pos||(resource&&resource!=old.original))){parts={};conflict=true;return false;}
        if(existing&&!resource&&old.field==field&&old.position==pos)resource=old.original;
        if(!guest_range(pos,8)||!guest_range(scale,8)||!guest_range(color,4)||!guest_range(gate,4)||!page_range(resource,4)||
           !std::isfinite(guest_float(pos))||!std::isfinite(guest_float(pos+4))||!std::isfinite(guest_float(scale))||!std::isfinite(guest_float(scale+4))||
           std::abs(guest_float(pos))>2048||std::abs(guest_float(pos+4))>2048){parts={};return false;}
        parts[i]={field,resource,pos};
    }return true;
}
bool capture_weapon_shell(WeaponsState& candidate,const WeaponsState& prior,bool existing){
    return capture_weapon_parts(candidate.object,weapon_shell_offsets,candidate.shell,prior.shell,existing,candidate.shell_conflict,prior.shell_conflict);
}
bool tint_weapon_underlay(WeaponsState& candidate,const WeaponsState& prior,bool existing){
    const auto ptr=read_word(candidate.object+0xc);
    if(!guest_range(ptr,4))return false;
    // Reject aliasing with every other grid sprite's colour cell.
    for(auto off:{0x4cu,0x98u,0xe4u,0x130u,0x17cu,0x378u,0x3b4u,0x400u,0x44cu})
        if(read_word(candidate.object+off+0xc)==ptr)return false;
    const auto current=read_word(ptr);
    if(existing&&prior.underlay_color){
        if(ptr!=prior.underlay_color||current!=prior.underlay_written)return false;
        candidate.underlay_original=prior.underlay_original;
    }else{
        // Only the known original background colour is safe to replace.
        if(current!=0x60442D00u)return false;
        candidate.underlay_original=current;
    }
    // PS2 RGBA: red low byte, alpha high byte, 0x80 = full intensity.
    // Theme 0 retains the original RGB; other hues are experimental.
    const uint32_t alpha=uint32_t((weapon_panel_opacity*128+50)/100);
    candidate.underlay_color=ptr;
    candidate.underlay_written=(alpha<<24)|rgb_to_guest(weapon_palettes[weapon_theme_index].underlay);
    write_word(ptr,candidate.underlay_written);
    return true;
}
bool capture_weapon_shift(WeaponsState& candidate,const WeaponsState& prior,bool existing){
    if(existing&&prior.shift_conflict){candidate.shift_conflict=true;return false;}
    const auto origin=read_word(candidate.object+0x498);
    if(!guest_range(origin,8)||guest_float(origin+4)!=207.f||(existing&&prior.origin&&prior.origin!=origin)) {candidate.shift_conflict=true;return false;}
    const float x=guest_float(origin);
    if(x!=250.f&&!(existing&&prior.origin==origin&&x==250.f+weapon_shift_guest)){candidate.shift_conflict=true;return false;}
    candidate.origin=origin;write_word(origin,float_bits(250.f+weapon_shift_guest));return true;
}
// Custom weapons all have item 33, so the game would light every one of them.
// The framework (0.36.0, all saves from 0.68.1) gives a cell another item while
// the game draws it: any but the held one leaves it dark, and with a stock
// weapon in the hand the held one lights a custom weapon just picked. Its
// service does not tell about a pick, so Native+ reads those items from its own
// Item_Colors hook. Loaded before the framework, that hook runs inside the
// framework's: it sees each cell's item only at the next cell, and the last
// cell's at Native+'s frame callback, which comes before the framework's.
struct CustomGlow{
    uint32_t page=0;std::array<uint32_t,ORW_PAGE_CELLS> weapon{};
    uint32_t dark=0;int lit=-1,calls=0; // since the last frame
    int cell=-1;
};
CustomGlow custom_glow;
std::string custom_glow_sample;
bool custom_glow_seen=false; // the framework's items are visible to Native+'s hook
void restore_weapons(){
    reset_hd_grid();hd_weapon_icons=false;
    if(!weapons.source)return;
    openrac_play_status st{};
    if(status_now(st)&&weapon_identity(weapons,st)){restore_weapon_shift(weapons);restore_weapon_slots(weapons);restore_weapon_mods(weapons);restore_weapon_shell(weapons);for(const auto& l:weapons.labels)show_label(l);}
    weapon_shell_status.clear();
    weapons={};mod_rows_drawing={};mod_rows_shown={};mod_rows_drawn=false;mod_rows_sample.clear();custom_glow={};weapons_sample.clear();weapon_exit_replaced=false;reset_pointer_input();
    std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.view==View::weapons)snapshot={};
    log(OPENRAC_LOG_INFO,"Native+ Weapons: restored native labels");
}
// The observed native layout is a centred 4:3 picture. These hitboxes use
// the screenshot's cell centres, not the overlay's independent scale.
int weapon_hit(const openrac_input& in){
    if(!in.pointer_inside||!std::isfinite(in.pointer_x)||!std::isfinite(in.pointer_y))return -1;
    const float x=in.pointer_x-(weapons.origin?weapon_shift_guest/512.f:0.f),y=pal_pointer(in.pointer_y);
    for(int r=0;r<6;++r)for(int c=0;c<4;++c)if(std::abs(x-(0.097f+0.105f*c))<0.046f&&std::abs(y-(0.18f+0.113f*r))<0.047f)return r*4+c;
    return -1;
}
// Gadgets uses native geometry; the name is replaced through the localized
// text hook during drawing, not by racing the renderer with a frame write.
struct GadgetState {
    uint32_t source=0,object=0,widget=0,update=0,draw=0,preview=0,preview_update=0,preview_draw=0,loads=0;
    int level=-1;
    std::array<WeaponText,4> labels{};
    std::array<WeaponText,2> prompts{}; // Exit, Equip
};
GadgetState gadgets;
std::string gadget_sample,gadget_rejection;
bool gadget_identity(const GadgetState& g,const openrac_play_status& st){
    if(!g.source||g.level!=st.level||g.loads!=st.loads||!guest_range(g.source,0x130)||!guest_range(g.object,0x49c)||!guest_range(g.widget,0x28)||!guest_range(g.preview,0x28))return false;
    const auto a=relocate(0x001A8CFCu);
    return guest_range(a,4)&&menu_object(read_word(a),0x39a98u)==g.object&&read_word(g.source+0xf8)==g.widget&&read_word(g.source+0xfc)==g.preview&&read_word(g.widget)==g.update&&read_word(g.widget+4)==g.draw&&read_word(g.preview)==g.preview_update&&read_word(g.preview+4)==g.preview_draw;
}
void restore_native_chrome();
View native_chrome_view();
void restore_gadgets(){
    if(native_chrome_view()==View::gadgets)restore_native_chrome();
    if(!gadgets.source)return;
    openrac_play_status st{};
    if(status_now(st)&&gadget_identity(gadgets,st)){
        for(const auto& l:gadgets.labels)if(l.field&&read_word(l.field-0x40)==l.position&&read_word(l.field)==0)write_word(l.field,l.original);
        for(const auto& l:gadgets.prompts)if(l.field&&read_word(l.field-0x40)==l.position&&read_word(l.field)==0)write_word(l.field,l.original);
        if(gadget_name_original&&blank_text&&read_word(gadgets.object+0x250)==blank_text)write_word(gadgets.object+0x250,gadget_name_original);
    }
    gadgets={};gadget_name_original=0;gadget_name_rendered.clear();gadget_sample.clear();reset_pointer_input();
    std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.view==View::gadgets)snapshot={};
    log(OPENRAC_LOG_INFO,"Native+ Gadgets: restored native headings");
}
// Native prompts are localized strings with a device glyph prefix. Require the
// exact English word and a short non-letter prefix, not an arbitrary RAM string.
bool prompt_matches(uint32_t addr,const char* word){
    if(!addr)return false;
    std::string raw;
    for(unsigned i=0;i<32;++i){
        const auto a=addr+i;if(!page_range(a&~3u,4))return false;
        const auto c=api->memory[a];if(!c){
            while(!raw.empty()&&raw.back()==' ')raw.pop_back();
            const std::string suffix(word);if(raw.size()<suffix.size()||raw.compare(raw.size()-suffix.size(),suffix.size(),suffix))return false;
            const auto n=raw.size()-suffix.size();if(n>8)return false;
            for(size_t j=0;j<n;++j)if((raw[j]>='A'&&raw[j]<='Z')||(raw[j]>='a'&&raw[j]<='z'))return false;
            return true;
        }raw+=char(c);
    }return false;
}
// A short text of a page. The game's font skips or draws bytes outside plain
// ASCII (8..15 colour, 16..31 button pictures, 128 up accents), so one of them
// must not send a whole page back to the game's own frame (glawks's dev.126
// log: "Skill Points", 0x2E10, on Skill Points and Cheats). The bytes are
// logged once per text; what cannot be read at all falls back to the disc's
// English words.
std::string raw_game_text(uint32_t a,size_t cap);
std::vector<int32_t> odd_texts;
bool page_text(int32_t id,uint32_t a,std::string& text){
    if(a&&weapon_text(a,64,text)&&!text.empty())return true;
    const auto raw=raw_game_text(a,64);
    text.clear();
    for(const unsigned char c:raw){
        if(c<32)continue;
        const char out=game_letter(c)?char(c):' ';
        if(out!=' '||(!text.empty()&&text.back()!=' '))text+=out;
    }
    while(!text.empty()&&text.back()==' ')text.pop_back();
    if(text.empty())text=id==disc_text(0x2E10)?"Skill Points":id==disc_text(0x2E28)?"That's impossible!":id==disc_text(0x2F2F)?"%d of %d Skill Points":"";
    if(std::find(odd_texts.begin(),odd_texts.end(),id)==odd_texts.end()){
        odd_texts.push_back(id);
        std::string bytes;for(const unsigned char c:raw){char hex[4];std::snprintf(hex,sizeof hex," %02x",unsigned(c));bytes+=hex;}
        log(OPENRAC_LOG_INFO,"Native+ page text "+std::to_string(id)+" at "+std::to_string(a)+" bytes"+(raw.empty()?" none":bytes)+" drawn as \""+text+"\"");
    }
    return !text.empty();
}
// The word of a prompt text (dev.113): up to 8 leading bytes (the button
// glyph and spaces) without letters, then the word itself ("Toggle").
bool prompt_word(uint32_t addr,std::string& word){
    word.clear();if(!addr)return false;
    std::string raw;
    for(unsigned i=0;i<40;++i){
        const auto a=addr+i;if(!page_range(a&~3u,4))return false;
        const auto c=api->memory[a];if(c){raw+=char(c);continue;}
        const auto letter=[](char ch){const auto b=static_cast<unsigned char>(ch);return words::letter(b)&&game_letter(b);};
        const auto start=size_t(std::find_if(raw.begin(),raw.end(),letter)-raw.begin());
        if(start>8||start==raw.size())return false;
        while(!raw.empty()&&raw.back()==' ')raw.pop_back();
        for(size_t j=start;j<raw.size();++j)if(!game_letter(static_cast<unsigned char>(raw[j]))){odd_byte(static_cast<unsigned char>(raw[j]));return false;}
        word=raw.substr(start);return !word.empty();
    }
    return false;
}
// A prompt Native+ may replace by its own: the English word on an English
// disc, and in another language any short text of the button and a word.
bool prompt_ok(uint32_t addr,const char* word){
    std::string read;
    return disc_words?prompt_word(addr,read):prompt_matches(addr,word);
}
constexpr uint32_t menu_mode=3,message_mode=4; // the game's menus; its questions and messages
bool equipment_page_current(uint32_t source){
    if(!source||!api->relocate_data||!custom_renderer||!transparency_test||(page_visible&&!title_page))return false;
    const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u);
    return guest_range(state,0x1c)&&guest_range(game,4)&&read_word(game)==menu_mode&&read_word(state+4)&&read_word(state+0x14)==source&&!read_word(state+0x18);
}
// Item_Colors writes to three caller-owned u32 values. In the native grid
// these are guest stack locals (SDK 1.42 guest.h: E0000000..E00FFFFF).
// Do not broaden generic widget write permissions or touch persistent state.
using ItemColors=void(*)(int32_t,uint32_t,uint32_t,uint32_t);
ItemColors original_item_colors=nullptr;
// Custom Weapon Framework (glawks/custom-weapon-framework): its second page of
// the weapon grid puts custom weapons in the cells of the game's own. From
// 0.63.0 its service tells which page shows and lets Native+ draw the page line.
const orw_service_v1* weapon_framework=nullptr;
// The title moves left by the room and the page line stands right of it.
constexpr float page_line_room=22.f,page_line_offset=46.f,page_line_width=48.f;
constexpr float quick_title_x=152.3f,quick_title_y=47.8f;
bool page_line_claimed=false,page_line_drawn=false;
void find_weapon_framework(){
    weapon_framework=nullptr;
    if(!api->service_find)return;
    for(const char* name:{ORW_SERVICE_NAME,ORW_SERVICE_NAME_OLD}){
        openrac_service found{};found.size=sizeof found;
        if(api->service_find(self,name,ORW_SERVICE_VERSION,&found)!=OPENRAC_OK||!found.table)continue;
        const auto* table=static_cast<const orw_service_v1*>(found.table);
        const bool pages=table->size>=offsetof(orw_service_v1,claim_page_label)+sizeof(table->claim_page_label);
        log(OPENRAC_LOG_INFO,std::string("Native+ Custom Weapon Framework: ")+(pages?"found; its pages are drawn in the theme":"older than 0.63.0; it draws its own page line"));
        if(pages)weapon_framework=table;
        return;
    }
}
// Slim's Model Swap Framework from 3.7.0 tells what its stations show.
const cosmetics_station::Table* station_service=nullptr;
void find_station_service(){
    station_service=nullptr;
    if(!api->service_find)return;
    openrac_service found{};found.size=sizeof found;
    if(api->service_find(self,cosmetics_station::service,cosmetics_station::version,&found)!=OPENRAC_OK||!found.table)return;
    const auto* table=static_cast<const cosmetics_station::Table*>(found.table);
    const bool whole=table->size>=offsetof(cosmetics_station::Table,item)&&table->station&&table->claim&&table->state;
    log(OPENRAC_LOG_INFO,std::string("Native+ Slim's Model Swap Framework: ")+(whole?"found; its Cosmetics Stations are drawn in the theme":"its station service is not one Native+ knows"));
    if(whole)station_service=table;
}
bool endgame_loaded=false,asking_names=false;
void find_endgame(){
    endgame_loaded=false;
    for(int i=0,n=api->mod_count();i<n;++i){openrac_mod_entry e{};e.size=sizeof e;if(api->mod_entry(i,&e)==OPENRAC_HOOK_OK&&safe(e.id)=="rac2-slims-endgame")endgame_loaded=true;}
    if(endgame_loaded)log(OPENRAC_LOG_INFO,"Native+ Slim's Endgame found: tier borders drawn round its icons");
}
bool framework_page(orw_menu_page& page){
    page={};page.size=sizeof page;
    return weapon_framework&&weapon_framework->menu_page(&page)==ORW_OK&&page.screen!=ORW_SCREEN_NONE;
}
// "1/2 > RT", or nothing while there is one page. It stands beside the title
// in its plate; taking it stops the framework drawing its own this frame.
std::string take_page_line(uint32_t screen){
    orw_menu_page page;
    if(!framework_page(page)||page.screen!=screen||page.page_count<2)return {};
    page_line_drawn=true;
    const auto number=std::to_string(page.page)+"/"+std::to_string(page.page_count);
    const std::string prev(page.prev_label,strnlen(page.prev_label,sizeof page.prev_label)),next(page.next_label,strnlen(page.next_label,sizeof page.next_label));
    return (page.page>1?prev+" < ":"")+number+(page.page<page.page_count?" > "+next:"");
}
// After each frame's pages: keep or give back the line.
void settle_page_line(){
    if(weapon_framework&&page_line_drawn!=page_line_claimed&&weapon_framework->claim_page_label(page_line_drawn)==ORW_OK)page_line_claimed=page_line_drawn;
    page_line_drawn=false;
}
// The weapon grid shows custom weapons (one borrowed game item, 33, in each
// used cell), with any version of the framework.
bool custom_weapon_page(){
    orw_menu_page page;
    if(framework_page(page))return page.page>1;
    const auto cells=api->relocate_data?relocate(0x00259F58u):0u;
    if(!guest_range(cells&~3u,24*10+4))return false;
    for(unsigned i=0;i<24;++i)if((unsigned(api->memory[cells+10*i+6])|(unsigned(api->memory[cells+10*i+7])<<8))==33u)return true;
    return false;
}
int weapon_cell_item(uint32_t cells,int cell){
    const auto at=cells+10u*unsigned(cell)+6u;
    return int(int16_t(uint16_t(api->memory[at]|(api->memory[at+1]<<8))));
}
uint32_t held_item_address(){return relocate(0x001F2840u)+0x40u;}
void watch_custom_glow(){
    if(!custom_glow.page||!api->relocate_data)return;
    const auto cells=relocate(0x00259F58u),held_at=held_item_address();
    if(!guest_range(cells&~3u,24*10+4)||!guest_range(held_at,4))return;
    const int held=int(read_word(held_at));
    for(int i=0;i<24;++i){
        const int item=custom_glow.weapon[i]?weapon_cell_item(cells,i):0;
        if(item<=0||item==33)continue;
        custom_glow_seen=true;
        if(item==held)custom_glow.lit=i;else custom_glow.dark|=1u<<i;
    }
}
int custom_weapon_cell(const orw_menu_page& page){
    auto& g=custom_glow;
    if(g.page!=page.page||!std::equal(g.weapon.begin(),g.weapon.end(),page.weapon)){
        g={};g.page=page.page;std::copy(std::begin(page.weapon),std::end(page.weapon),g.weapon.begin());
    }
    if(g.calls)watch_custom_glow(); // the last cell's item
    const auto held_at=held_item_address();
    const int held=guest_range(held_at,4)?int(read_word(held_at)):0;
    int in_hand=-1,bright=-1,count=0,used=0;
    for(int i=0;i<24;++i)if(g.weapon[i]){
        ++used;
        if(!(g.dark&(1u<<i))){bright=i;++count;}
        orw_weapon_info info{};info.size=sizeof info;
        if(weapon_framework->info&&weapon_framework->info(g.weapon[i],&info)==ORW_OK&&info.in_hand)in_hand=i;
    }
    if(g.calls>=used&&used){
        if(g.lit>=0)g.cell=g.lit;
        else if(held!=33)g.cell=-1;
        else if(custom_glow_seen&&count<2)g.cell=count?bright:-1;
        else g.cell=in_hand;
        const auto why="page="+std::to_string(page.page)+" cell="+std::to_string(g.cell)+" held="+std::to_string(held)+" lit="+std::to_string(g.lit)+" dark="+std::to_string(g.dark)+" weapons="+std::to_string(used)+" service="+std::to_string(in_hand);
        if(why!=custom_glow_sample){custom_glow_sample=why;log(OPENRAC_LOG_INFO,"Native+ equipped custom weapon: "+why);}
        g.dark=0;g.lit=-1;g.calls=0;
    }else if(g.cell<0&&!custom_glow_seen&&held==33)g.cell=in_hand;
    return g.cell;
}
// The cell of the weapon in the hand, which the game frames brighter on the
// slot frame Native+ hides; -1 without one. The menu keeps the chosen item at
// its state +0x40. An upgraded weapon may carry another item number, so its
// record (g_item_slot_to_record) counts too. Custom weapons share one borrowed
// item: see custom_weapon_cell. With a framework older than 0.63.0 no cell is
// marked when several match.
int equipped_weapon_cell(){
    if(!api->relocate_data)return -1;
    orw_menu_page page;
    if(framework_page(page)&&page.page>1)return custom_weapon_cell(page);
    custom_glow={};
    const auto held=held_item_address(),cells=relocate(0x00259F58u),records=relocate(0x00139568u);
    if(!guest_range(held,4)||!guest_range(cells&~3u,24*10+4)||!guest_range(records&~3u,128+4))return -1;
    const int item=int(read_word(held));
    if(item<=0||item>=128)return -1;
    int by_item=-1,by_record=-1,items=0,same=0;
    for(int i=0;i<24;++i){
        const int cell=weapon_cell_item(cells,i);
        if(cell<=0||cell>=128)continue;
        if(cell==item){by_item=i;++items;}
        if(api->memory[records+item]&&api->memory[records+cell]==api->memory[records+item]){by_record=i;++same;}
    }
    if(items)return items==1?by_item:-1;
    return same==1?by_record:-1;
}
uint32_t guest_to_overlay(uint32_t v);
bool item_color_output(uint32_t address){
    return api&&api->memory&&!(address&3u)&&address>=0xE0000000u&&address<=0xE00FFFFCu;
}
// Map the actual item record's localized name to the supplied icon. No guessed
// weapon IDs; unknown modded weapons and missing images remain native.
int hd_item_slot(int32_t item,std::string* observed=nullptr,unsigned* hud_id=nullptr){
    if(hud_id)*hud_id=0;
    if(item<=0||item>=128||!api->relocate_data||!original_text_lookup)return -1;
    const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u);
    if(!guest_range(map,128)||!guest_range(table,0xE0u))return -1;
    const auto rec=api->memory[map+item];if(rec>=128)return -1;
    const auto record=table+uint32_t(rec)*0xE0u;
    const auto field=record+8;
    if(!guest_range(record,0x40))return -1;
    // DrawItemGrid reads the current record's u16 HUD icon at +0x3C.
    if(hud_id)*hud_id=unsigned(api->memory[record+0x3c])|(unsigned(api->memory[record+0x3d])<<8);
    const auto text_id=read_word(field);if(!text_id)return -1;
    std::string name;if(!weapon_text(uint32_t(original_text_lookup(int32_t(text_id))),96,name))return -1;
    if(observed)*observed=name;
    const int by_name=hd_weapons::slot(name);
    if(by_name>=0)return by_name;
    // Level-5 names (Ultra Megaturret, Ultra Mega Rocket, Mega Decoy) differ
    // from the base names; the preload already maps these item ids to slots.
    for(size_t i=0;i<preload_items.size();++i)if(preload_items[i]==item)return int(i);
    return -1;
}
// Called while holding runtime_icons_mutex. Images are owned by this mod.
void clear_runtime_icons(){
    stop_plksr();
    if(api&&api->overlay_image_destroy)for(int image:hd_weapon_images)if(image>0)api->overlay_image_destroy(self,image);
    hd_weapon_images.fill(-1);hd_weapon_items.fill(-1);hd_weapon_ids.fill(0);hd_icon_frames.fill(0);hd_weapon_tints.fill(0xffffffffu);hd_weapon_outlines.fill(0);
    page_icon_keys.fill({});page_icons_complete=false;page_icons_sample.clear();
    hd_weapon_seen.store(0);runtime_hud.clear();runtime_ready=false;runtime_attempted=false;runtime_preload_complete=false;runtime_level=-1;runtime_loads=0;
}
// A new level may have a different HUD bank. Do not reuse textures across loads.
void runtime_icon_level(const openrac_play_status& st){
    if(runtime_level!=st.level||runtime_loads!=st.loads){clear_runtime_icons();runtime_level=st.level;runtime_loads=st.loads;}
}
// deferred: 0 finished (success or not), 1 PLKSR job started, 2 PLKSR job still running.
bool ensure_runtime_icon(const openrac_play_status& st,int item,int slot,unsigned icon_id,std::string& why,int& deferred,unsigned frame=0){
    deferred=0;
    runtime_icon_level(st);
    const std::string identity="record HUD id="+std::to_string(icon_id)+" frame="+std::to_string(frame);
    if(hd_weapon_items[slot]==item&&hd_weapon_ids[slot]==icon_id&&hd_icon_frames[slot]==frame){why=identity+(hd_weapon_images[slot]>0?" cached":" cached rejection");return hd_weapon_images[slot]>0;}
    if(hd_weapon_images[slot]>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,hd_weapon_images[slot]);
    hd_weapon_images[slot]=-1;hd_weapon_items[slot]=item;hd_weapon_ids[slot]=icon_id;hd_icon_frames[slot]=frame;
    // Weapons keep their dev.60 exclusions; page icons (slot 24+) may be any HUD icon.
    if(!icon_id||icon_id==0xffff||frame>15||(slot<weapon_icon_slots&&(icon_id==0xea7e||icon_id==0xea85))){why=identity+" invalid or special native icon";return false;}
    if(!runtime_attempted){
        runtime_attempted=true;
        char root[4096]{};std::string detail;
        if(api->game_data_dir&&api->game_data_dir(self,"rac2",root,sizeof root)>0&&root[0]){
            try{runtime_ready=runtime_hud.load(std::filesystem::u8path(root)/"iso_data"/"rac2",st.level,detail);}
            catch(const std::exception& e){detail=e.what();runtime_ready=false;}
        }else detail="game data folder unavailable";
        log(runtime_ready?OPENRAC_LOG_INFO:OPENRAC_LOG_WARN,"Native+ Runtime HUD: level="+std::to_string(st.level)+" "+detail);
    }
    if(!runtime_ready||!api->overlay_image_create){why="HUD or texture API unavailable";return false;}
    // The native weapon-grid draw uses frame 0 of the record icon.
    why=identity;
    try{
        auto original=runtime_hud.icon(icon_id,int(frame));if(!original){why+=" missing";return false;}
        const unsigned cache_id=icon_id|(frame<<16); // frame 0: the dev.88 key
        why+=" source="+std::to_string(original->w)+"x"+std::to_string(original->h);
        using namespace nativeplus::icons;
        std::filesystem::path path;
        auto profile=selected_profile(runtime_upscaler,item);
        // Without PLKSR (not built in, or weights rejected) use xBRZ Detail
        // under its own g1 key, exactly as Icon Lab's make_adaptive falls back.
        if(profile==GlawksProfile::plksr_detail&&slot>=standin_slot){profile=GlawksProfile::detail;why+=" stand-in; xBRZ Detail";}
        if(profile==GlawksProfile::plksr_detail&&!plksr_available()){profile=GlawksProfile::detail;why+=" plksr unavailable; xBRZ Detail";}
        std::string variant=is_glawks(runtime_upscaler)?profile_cache_tag(profile):"";
        std::filesystem::path cache_root;
        if(api->data_dir){const char* dir=api->data_dir(self);if(dir&&*dir)cache_root=std::filesystem::u8path(dir)/"runtime-icons"/disc->icon_cache;}
        if(!cache_root.empty())path=mask_path(cache_root,cache_id,*original,runtime_outline,runtime_upscaler,variant);
        std::optional<Image> generated;
        try{generated=read_mask(path);}catch(const std::exception&){why+=" cache read failed";}
        const bool disk_hit=bool(generated);
        if(!generated&&profile==GlawksProfile::plksr_detail){
            if(plksr_job&&plksr_job->done.load(std::memory_order_acquire)&&plksr_slot==slot&&plksr_item==item&&plksr_icon==cache_id){
                if(plksr_thread.joinable())plksr_thread.join();
                auto job=std::move(plksr_job);plksr_job.reset();plksr_slot=plksr_item=-1;plksr_icon=0;
                if(job->net)plksr_net=job->net;else plksr_failed=true;
                char timing[160];std::snprintf(timing,sizeof timing," plksr load=%.0fms run=%.0fms threads=%d idle=%.1f",job->load_ms,job->run_ms,job->threads,job->idle);why+=timing;
                log(job->result?OPENRAC_LOG_INFO:OPENRAC_LOG_WARN,"Native+ PLKSR: item="+std::to_string(item)+" slot="+std::to_string(slot)+timing+(job->result?" ok":" failed: "+job->error));
                generated=std::move(job->result);
                if(!generated){
                    // One icon failed: xBRZ Detail for it, stored under the g1 Detail key.
                    why+=" plksr rejected; xBRZ Detail";profile=GlawksProfile::detail;variant=profile_cache_tag(profile);
                    if(!cache_root.empty())path=mask_path(cache_root,cache_id,*original,runtime_outline,runtime_upscaler,variant);
                    try{generated=read_mask(path);}catch(const std::exception&){}
                }
            }else{
                // Not this slot's finished job: start one when the worker is free, else wait.
                hd_weapon_items[slot]=-1;hd_weapon_ids[slot]=0;
                // Restart only when this slot's icon changed. dev.88 restarted a
                // running job here on every poll: a cancel+join each frame (10 fps)
                // and no icon ever finished.
                if(plksr_job&&plksr_slot==slot&&(plksr_item!=item||plksr_icon!=cache_id))stop_plksr();
                if(!plksr_job){
                    auto job=std::make_shared<PlksrJob>();
                    job->source=*original;job->outline=runtime_outline;job->net=plksr_net;
                    job->threads=1; // one paced background thread: never compete with the game (dev.89)
                    plksr_job=job;plksr_slot=slot;plksr_item=item;plksr_icon=cache_id;
                    try{plksr_thread=std::thread(run_plksr,job);}
                    catch(const std::exception& e){plksr_job.reset();plksr_slot=plksr_item=-1;plksr_failed=true;why+=std::string(" plksr thread failed: ")+e.what();return false;}
                    deferred=1;why+=" plksr started threads="+std::to_string(job->threads);
                }else deferred=2;
                return false;
            }
        }
        if(!generated){
            if(is_glawks(runtime_upscaler))generated=generate_glawks(*original,profile,runtime_outline);
            else generated=generate(*original,{256,0.07f,1.1f,runtime_outline,runtime_upscaler});
            // Never store an ordinary xBRZ result under a Glawks cache key.
            if(!generated&&is_glawks(runtime_upscaler)){
                why+=" glawks unavailable/rejected; xBRZ fallback";
                generated=generate(*original,{256,0.07f,1.1f,runtime_outline,Upscaler::xbrz});
                path.clear();
            }
            if(!generated){why+=" mask rejected";return false;}
        }
        // Save every fresh result, PLKSR ones included (dev.88-91 kept PLKSR
        // icons only in memory, so they were regenerated on every load).
        if(!disk_hit&&!path.empty()){
            try{why+=write_mask(path,*generated)?" disk saved":" disk save failed";}catch(const std::exception&){why+=" disk save failed";}
        }
        why+=runtime_outline?" outline":" filled";
        why+=" ";why+=upscaler_name(runtime_upscaler);if(is_glawks(runtime_upscaler))why+=" "+variant;
        why+=disk_hit?" disk hit":" disk miss";
        openrac_overlay_image img{};img.size=sizeof img;img.width=generated->w;img.height=generated->h;img.rgba=generated->rgba.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
        hd_weapon_images[slot]=api->overlay_image_create(self,&img);
        why+=hd_weapon_images[slot]>0?(disk_hit?" uploaded":" generated"):" upload failed";
    }catch(const std::exception& e){why+=" exception: ";why+=e.what();return false;}
    return hd_weapon_images[slot]>0;
}
void collect_tab_icons(std::vector<PageIcon>& out);
// PLKSR takes two seconds or more for each icon, only while playing, and the
// Help and Specials rows come after every weapon and item. Without these the
// first minutes of a first run showed the game's own Help and Specials pages.
// One icon per tick; later loads read them from the disk cache.
void preload_tab_standins(const openrac_play_status& st){
    if(nativeplus::icons::selected_profile(runtime_upscaler,0)!=nativeplus::icons::GlawksProfile::plksr_detail||!plksr_available())return;
    std::vector<PageIcon> wanted;collect_tab_icons(wanted);
    for(std::size_t i=0;i<wanted.size()&&i<std::size_t(standin_slots);++i){
        const auto& k=wanted[i];const int slot=standin_slot+int(i);
        if(hd_weapon_items[slot]==0&&hd_weapon_ids[slot]==k.icon&&hd_icon_frames[slot]==k.frame)continue;
        std::string why;int deferred=0;
        ensure_runtime_icon(st,0,slot,k.icon,why,deferred,k.frame);
        log(OPENRAC_LOG_INFO,"Native+ Runtime page stand-in: slot="+std::to_string(slot)+" "+why);
        return;
    }
}
// Game-thread only, after the game tick. Never read changing guest state from a
// worker or do file I/O / image generation inside the native draw hook.
void collect_page_icons(std::vector<PageIcon>& out);
void preload_runtime_icons(){
    if(!api||!api->setting_bool||!api->setting_bool(self,"weapons_hd_icons")||
       !overhaul_weapons||!custom_weapons_shell||!custom_renderer||
       !overlay_registered||!original_item_colors||!api->relocate_data||!api->overlay_image_create)return;
    openrac_play_status st{};
    if(!status_now(st)||st.phase!=OPENRAC_PLAY_PLAYING||st.level<0)return;
    const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u);
    if(!guest_range(map,128)||!guest_range(table,0xE0u*128))return;
    std::lock_guard<std::mutex> lock(runtime_icons_mutex);
    const bool outline=api->setting_bool(self,"weapons_icon_outline")!=0;
    const auto upscaler=api->setting_int?static_cast<nativeplus::icons::Upscaler>(std::clamp<int64_t>(api->setting_int(self,"weapons_icon_upscaler"),0,8)):nativeplus::icons::Upscaler::glawks_adaptive;
    if(outline!=runtime_outline||upscaler!=runtime_upscaler){clear_runtime_icons();runtime_outline=outline;runtime_upscaler=upscaler;log(OPENRAC_LOG_INFO,std::string("Native+ Runtime generator: ")+nativeplus::icons::upscaler_name(upscaler));}
    runtime_icon_level(st);
    preload_tab_standins(st);
    unsigned processed=0;bool pending=false;
    for(int slot=0;slot<int(preload_items.size());++slot){
        const int item=preload_items[slot];const unsigned rec=api->memory[map+item];
        unsigned icon_id=0;
        if(rec<128){const auto record=table+rec*0xE0u;
            if(read_word(record+8))icon_id=unsigned(api->memory[record+0x3c])|(unsigned(api->memory[record+0x3d])<<8);
        }
        if(hd_weapon_items[slot]==item&&hd_weapon_ids[slot]==icon_id)continue;
        // While PLKSR works, only poll its own slot: at most one PLKSR icon
        // per tick, and no other generation competing with the worker.
        if(plksr_job&&(plksr_slot!=slot||!plksr_job->done.load(std::memory_order_acquire))){pending=true;continue;}
        if(processed==preload_batch){pending=true;continue;}
        std::string why;int deferred=0;
        ensure_runtime_icon(st,item,slot,icon_id,why,deferred);
        if(deferred)pending=true;
        if(deferred==2)continue; // still running: no log spam, no batch slot used
        ++processed;
        log(OPENRAC_LOG_INFO,"Native+ Runtime preload: item="+std::to_string(item)+" slot="+std::to_string(slot)+" "+why);
        if(deferred==1)break; // started PLKSR this tick: nothing else this tick
    }
    if(!pending&&!runtime_preload_complete){
        const auto ready=std::count_if(hd_weapon_images.begin(),hd_weapon_images.begin()+weapon_icon_slots,[](int image){return image>0;});
        log(OPENRAC_LOG_INFO,"Native+ Runtime preload: complete level="+std::to_string(st.level)+" ready="+std::to_string(ready)+"/24; remaining slots native");
    }
    runtime_preload_complete=!pending;
    if(pending)return;
    // Then the Gadgets, Items and Quick Select icons (dev.90), after the
    // weapons and with the same batching and PLKSR worker. Icons the
    // weapons already have are reused, not generated twice.
    std::vector<PageIcon> wanted;collect_page_icons(wanted);
    wanted.erase(std::remove_if(wanted.begin(),wanted.end(),[](const PageIcon& k){
        for(int i=0;i<weapon_icon_slots;++i)if(hd_weapon_ids[i]==k.icon&&k.frame==0&&hd_weapon_images[i]>0)return true;return false;}),wanted.end());
    if(wanted.size()>page_icon_keys.size())wanted.resize(page_icon_keys.size());
    // Keep slots whose icon is still wanted; give new icons the free ones.
    std::array<bool,standin_slot-weapon_icon_slots> keep{};
    for(std::size_t i=0;i<page_icon_keys.size();++i)keep[i]=page_icon_keys[i].icon&&std::find(wanted.begin(),wanted.end(),page_icon_keys[i])!=wanted.end();
    for(const auto& k:wanted)if(std::find(page_icon_keys.begin(),page_icon_keys.end(),k)==page_icon_keys.end())
        for(std::size_t i=0;i<page_icon_keys.size();++i)if(!keep[i]){page_icon_keys[i]=k;keep[i]=true;break;}
    for(std::size_t i=0;i<page_icon_keys.size();++i)if(!keep[i])page_icon_keys[i]={};
    bool page_pending=false;
    for(std::size_t i=0;i<page_icon_keys.size();++i){
        const auto& k=page_icon_keys[i];const int slot=weapon_icon_slots+int(i);
        if(!k.icon)continue;
        if(hd_weapon_items[slot]==k.item&&hd_weapon_ids[slot]==k.icon&&hd_icon_frames[slot]==k.frame)continue;
        if(plksr_job&&(plksr_slot!=slot||!plksr_job->done.load(std::memory_order_acquire))){page_pending=true;continue;}
        if(processed==preload_batch){page_pending=true;continue;}
        std::string why;int deferred=0;
        ensure_runtime_icon(st,k.item,slot,k.icon,why,deferred,k.frame);
        if(deferred)page_pending=true;
        if(deferred==2)continue;
        ++processed;
        log(OPENRAC_LOG_INFO,"Native+ Runtime page icon: item="+std::to_string(k.item)+" slot="+std::to_string(slot)+" "+why);
        if(deferred==1)break;
    }
    if(!page_pending&&!page_icons_complete){
        const auto ready=std::count_if(hd_weapon_images.begin()+weapon_icon_slots,hd_weapon_images.begin()+standin_slot,[](int image){return image>0;});
        log(OPENRAC_LOG_INFO,"Native+ Runtime page icons: complete wanted="+std::to_string(wanted.size())+" ready="+std::to_string(ready));
    }
    page_icons_complete=!page_pending;
}
// Mods that colour weapon icons (NG++ by tier, Platinum Weapons) take the same
// hook. One loaded after Native+ writes its colour after Native+'s hook has
// returned, so the colour is asked again through the game's own function, which
// runs every mod's hook. Once a tick while icons show: NG++'s colours can cycle.
bool asking_item_colours=false;
// Slim's Endgame draws its tier border with the game's sprites from inside
// Item_Colors, when the Weapons page's icon widget holds the weapon asked for.
// Without an icon id there it only answers: Native+ draws the border itself,
// and nothing may be drawn outside the game's own drawing.
struct NoWeaponsIcon {
    uint32_t pair=0,icon=0;
    NoWeaponsIcon(){
        const auto g=relocate(0x001A8CFCu),gui=guest_range(g,4)?read_word(g):0;
        if(!guest_range(gui,0x39a94))return;
        const auto at=read_word(menu_object(gui,0x39590u)+0x378+0x34);
        if(guest_range(at,4)){pair=at;icon=read_word(at);write_word(at,0);}
    }
    ~NoWeaponsIcon(){if(pair)write_word(pair,icon);}
    NoWeaponsIcon(const NoWeaponsIcon&)=delete;NoWeaponsIcon& operator=(const NoWeaponsIcon&)=delete;
};
ItemColors item_colours_entry(){
    static const openrac_api* asked=nullptr;static ItemColors entry=nullptr;
    // An unknown name costs OpenRAC a walk through all functions: ask once.
    if(asked!=api){asked=api;entry=api->function?reinterpret_cast<ItemColors>(api->function("Item_Colors")):nullptr;
        log(OPENRAC_LOG_INFO,std::string("Native+ icon colours: ")+(entry?"asked with every mod's hook":"from Native+'s own hook only"));}
    return entry;
}
void refresh_item_colours(){
    if(!original_item_colors||!api->stack_push||!api->stack_pop)return;
    const auto entry=item_colours_entry();if(!entry)return;
    uint32_t saved=0;const auto room=api->stack_push(16,&saved);
    if(item_color_output(room)&&item_color_output(room+8)){
        const NoWeaponsIcon quiet;asking_item_colours=true;
        for(int item:preload_items){
            auto& colour=item_icon_colour[unsigned(item)];
            if(!colour)continue; // not shown yet
            std::memset(api->memory+room,0,12);
            entry(item,room,room+4,room+8);
            uint32_t value;std::memcpy(&value,api->memory+room+8,4);
            if(value>>24)colour=value;
        }
        asking_item_colours=false;
    }
    api->stack_pop(saved);
}
// Slim's Endgame puts a border in the tier's colour round the icons of its
// first four tiers (Hyper to Experimental; outlines.h, tiers_data.h of 1.0.25).
// It gives no other mod the tier, but its weapon names start with it:
// "Platinum Hyper Tetrabomb Gun". Later tiers colour the whole icon instead.
std::vector<std::pair<unsigned,uint32_t>> icon_outlines; // HUD icon, overlay colour
uint32_t endgame_border(const std::string& full){
    std::string_view name=full;
    for(std::string_view metal:{"Platinum ","Gold "})if(name.substr(0,metal.size())==metal){name.remove_prefix(metal.size());break;}
    constexpr std::pair<std::string_view,uint32_t> tiers[]={{"Hyper ",0xFF9600FFu},{"Seraph ",0xC9768BFFu},{"Quantum ",0x6E038FFFu},{"Experimental ",0x094122FFu}};
    for(const auto& t:tiers)if(name.substr(0,t.first.size())==t.first)return t.second;
    return 0;
}
std::string plain_text(const std::string& raw);
// The game's text of an id as every mod's hook leaves it. Native+'s own hook
// only sees what the mods loaded before it did, and Endgame loads after it.
// By name, not by address: inside a level another program's code is there.
TextLookup text_entry(){
    static const openrac_api* asked=nullptr;static TextLookup entry=nullptr;
    if(asked!=api){asked=api;entry=api->function?reinterpret_cast<TextLookup>(api->function("Text_ById")):nullptr;}
    return entry?entry:original_text_lookup;
}
std::string tier_border_sample;
void refresh_icon_outlines(){
    icon_outlines.clear();
    if(!endgame_loaded||!original_text_lookup)return;
    const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u);
    if(!guest_range(map,128)||!guest_range(table,0xE0u*128))return;
    std::string sample;const auto ask=text_entry();
    asking_names=true;
    for(int item:preload_items){
        const unsigned rec=api->memory[map+unsigned(item)];if(rec>=128)continue;
        const auto record=table+rec*0xE0u,text=read_word(record+8);if(!text)continue;
        const auto at=uint32_t(ask(int32_t(text)));const auto name=plain_text(raw_game_text(at,96));
        sample+=" "+std::to_string(item)+"="+(name.empty()?"unreadable at "+std::to_string(at):name);
        if(const auto colour=endgame_border(name)){
            icon_outlines.push_back({unsigned(api->memory[record+0x3c])|(unsigned(api->memory[record+0x3d])<<8),colour});
            sample+=" [border]";
        }
    }
    asking_names=false;
    sample="Native+ tier borders: "+std::to_string(icon_outlines.size())+"; names"+sample;
    if(sample!=tier_border_sample){tier_border_sample=sample;log(OPENRAC_LOG_INFO,sample);}
}
uint32_t icon_outline(unsigned icon){
    for(const auto& o:icon_outlines)if(o.first==icon)return o.second;
    return 0;
}
// The icon's shape in the border's colour, 1.5 of its 32 pixels out all round,
// under the icon. Then the icon is drawn solid, or the border shows through.
void draw_icon(const openrac_overlay* o,int image,const float* q,const float* uv,uint32_t tint,uint32_t outline){
    if(outline){
        const float rx=(q[2]-q[0])*1.5f/32.f,ry=(q[5]-q[1])*1.5f/32.f/(uv[5]-uv[1]);
        constexpr float ways[][2]={{1,0},{.866f,.5f},{.5f,.866f},{0,1},{-.5f,.866f},{-.866f,.5f},{-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1},{.5f,-.866f},{.866f,-.5f}};
        for(const auto& way:ways){
            float at[8];for(int i=0;i<4;++i){at[2*i]=q[2*i]+rx*way[0];at[2*i+1]=q[2*i+1]+ry*way[1];}
            o->image_quad(o->context,image,at,uv,outline);
        }
        tint|=0xFFu;
    }
    o->image_quad(o->context,image,q,uv,tint);
}
bool quick_select_themed();
void equipment_item_colors(int32_t item,uint32_t first,uint32_t second,uint32_t tint){
    if(!original_item_colors)return;
    // Endgame loaded before Native+: its border would show under Native+'s icon.
    const auto known=endgame_loaded&&!asking_item_colours&&hd_weapon_icons&&weapons.themed?std::find(preload_items.begin(),preload_items.end(),item):preload_items.end();
    if(known!=preload_items.end()&&(hd_weapon_seen.load()&(1u<<(known-preload_items.begin())))){
        const NoWeaponsIcon quiet;original_item_colors(item,first,second,tint);
    }else original_item_colors(item,first,second,tint);
    if(asking_item_colours)return;
    if(weapons.mods_themed&&equipment_page_current(weapons.source)){mod_rows_drawing={};mod_rows_drawn=true;}
    if(item==33&&weapons.source&&equipment_page_current(weapons.source)){++custom_glow.calls;watch_custom_glow();}
    // With item_colours_entry this is only the first guess, until the next
    // refresh; writing it each tick would flicker against a later mod's colour.
    if(item>0&&item<128&&item_color_output(tint)&&(!item_icon_colour[unsigned(item)]||!item_colours_entry()))std::memcpy(&item_icon_colour[unsigned(item)],api->memory+tint,4);
    // The game shows an empty wheel slot's XP bar full (meter 100 of 100,
    // menu_update_eight_item_rows). A see-through fill makes it empty. The
    // bar's own visibility must stay: Custom Weapon Framework reads it.
    if(item<=0&&quick_select_themed()&&item_color_output(first)&&item_color_output(second)){
        for(auto addr:{first,second}){uint32_t value;std::memcpy(&value,api->memory+addr,4);value&=0x00ffffffu;std::memcpy(api->memory+addr,&value,4);}
        return;
    }
    if(!weapons.themed||!overhaul_weapons||!custom_weapons_shell||!equipment_page_current(weapons.source))return;
    openrac_play_status st{};
    if(!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||!weapon_identity(weapons,st))return;
    if(!item_color_output(first)||!item_color_output(second)||!item_color_output(tint)||first==second||first==tint||second==tint)return;
    const auto& palette=weapon_palettes[weapon_theme_index];
    // The XP bar only: icons keep the game's colour, or another mod's.
    if(weapon_theme_index!=0)for(auto addr:{first,second}){
        uint32_t value;std::memcpy(&value,api->memory+addr,4);
        value=theme_guest_blue(value,palette.classic_edge);
        std::memcpy(api->memory+addr,&value,4);
    }
    if(!hd_weapon_icons)return;
    std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
    std::string name;
    unsigned icon_id=0;
    const int slot=hd_item_slot(item,&name,&icon_id);
    const auto pos=read_word(weapons.object+0x378);
    const float x=guest_range(pos,8)?guest_float(pos):NAN;
    const float y=guest_range(pos,8)?guest_float(pos+4):NAN;
    const auto report=[&](const char* reason){
        if(item<0||item>=int(hd_grid_reported.size())||hd_grid_reported[item])return;
        hd_grid_reported[item]=true;
        log(OPENRAC_LOG_INFO,"Native+ Runtime icon: item="+std::to_string(item)+" name="+name+" slot="+std::to_string(slot)+" pos="+std::to_string(x)+","+std::to_string(y)+" base="+std::to_string(hd_grid_x)+","+std::to_string(hd_grid_y)+" result="+reason);
    };
    if(slot<0){report("unmatched name");return;}
    if(!std::isfinite(x)||!std::isfinite(y)){report("invalid position");return;}
    // The decompiled native draw uses exactly 53.5 and 47 guest units per
    // column and row. The old guard used normalized screen Y (50.624 per
    // row), which can increasingly disagree with the actual native position.
    // Calibrate the origin from a known name on the validated page, then
    // require all further calls to match the native stride. The initial
    // origin window is bounded and excludes unrelated distant widgets.
    const float bx=x-(weapons.origin?weapon_shift_guest:0.f)-53.5f*(slot%4);
    const float by=y-47.f*(slot/4);
    if(!hd_grid_calibrated){
        if(std::abs(bx-.097f*512.f)>26.f||std::abs(by-.18f*448.f)>40.f){report("origin outside expected grid");return;}
        hd_grid_x=bx;hd_grid_y=by;hd_grid_calibrated=true;
    }
    if(std::abs(bx-hd_grid_x)>6.f||std::abs(by-hd_grid_y)>6.f){report("position mismatch");return;}
    // No lazy generation here: a missing/mismatched entry remains native for
    // this visit. Preload will refresh changed records in gameplay.
    if(runtime_level!=st.level||runtime_loads!=st.loads||hd_weapon_items[slot]!=item||hd_weapon_ids[slot]!=icon_id||hd_weapon_images[slot]<=0){
        hd_weapon_seen.fetch_and(~(1u<<slot),std::memory_order_relaxed);report("native fallback: cache missing or changed");return;
    }
    report("preloaded cache");
    uint32_t value;std::memcpy(&value,api->memory+tint,4);
    // The generated image is a white alpha mask, drawn in the icon's own
    // colour (version, or another mod's; see refresh_item_colours).
    hd_weapon_tints[slot]=guest_to_overlay(item_icon_colour[unsigned(item)]);
    value&=0x00ffffffu; // icon alpha only; XP bar colours remain intact
    std::memcpy(api->memory+tint,&value,4);
    hd_weapon_seen.fetch_or(1u<<slot,std::memory_order_relaxed);
}

bool label_shown(uint32_t label){
    const auto gate=read_word(label+0x10);
    return guest_range(gate,4)&&std::isfinite(guest_float(gate))&&guest_float(gate)!=0.f;
}
// DrawItemGrid uses the item-to-record byte table and the record's +0x08
// localized name ID. Read only; no item/equip state is modified.
bool gadget_text_id(uint32_t item,int32_t text_id){
    if(item==0||item>=128||!api->relocate_data||text_id<=0)return false;
    const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u);
    if(!guest_range(map,128)||!guest_range(table,0xE0u))return false;
    const auto rec=api->memory[map+item];if(rec>=128)return false;
    const auto field=table+uint32_t(rec)*0xE0u+8;
    return guest_range(field,4)&&read_word(field)==uint32_t(text_id);
}
bool editor_text_hook(int32_t text_id,int32_t result);
bool help_text_blanked(int32_t text_id);
bool armour_vendor_text(int32_t text_id);
bool shop_text(int32_t text_id);
void give_back_price();
int page_icon_slot(unsigned icon,unsigned frame);
// A bought mod's name on the Weapons page. The game draws its icon right after,
// still in the colour of the last weapon in the grid: see-through when Native+
// has drawn that weapon's icon itself.
bool weapon_mod_text(int32_t text_id,uint32_t result){
    if(!weapons.mods_themed)return false;
    const auto* mod=std::find_if(std::begin(mod_texts),std::end(mod_texts),[&](const ModText& m){return disc_text(m.text)==text_id;});
    if(mod==std::end(mod_texts)||!equipment_page_current(weapons.source))return false;
    openrac_play_status st{};
    if(!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||!weapon_identity(weapons,st))return false;
    ModRow row;row.frame=mod->frame;
    if(!page_text(text_id,result,row.name))row.name=say(mod->name);
    if(hd_weapon_icons){std::lock_guard<std::mutex> lock(runtime_icons_mutex);row.icon=page_icon_slot(mod_icon,mod->frame)>=0;}
    write_word(read_word(weapons.object+0x378+0xc),row.icon?0x00F0F0F0u:0x80F0F0F0u);
    mod_rows_drawing[mod->row]=std::move(row);mod_rows_drawn=true;
    return true;
}
int32_t equipment_text_lookup(int32_t text_id){
    give_back_price();
    if(!original_text_lookup)return 0;
    const auto result=original_text_lookup(text_id);
    if(asking_names||!blank_text||!result||uint32_t(result)==blank_text)return result;
    if(editor_text_hook(text_id,result))return int32_t(blank_text);
    if(help_text_blanked(text_id)||armour_vendor_text(text_id)||shop_text(text_id)||weapon_mod_text(text_id,uint32_t(result)))return int32_t(blank_text);
    openrac_play_status st{};
    if(overhaul_weapons&&text_id==disc_text(0x2d4f)&&equipment_page_current(weapons.source)&&status_now(st)&&st.phase==OPENRAC_PLAY_MENU&&weapon_identity(weapons,st)){
        const bool matched=prompt_ok(uint32_t(result),"Exit");
        if(matched!=weapon_exit_replaced)log(OPENRAC_LOG_INFO,matched?"Native+ Weapons: Exit text hook active":"Native+ Weapons: Exit text fallback");
        weapon_exit_replaced=matched;
        if(matched)return int32_t(blank_text);
    }
    if(overhaul_gadgets&&equipment_page_current(gadgets.source)&&status_now(st)&&st.phase==OPENRAC_PLAY_MENU&&gadget_identity(gadgets,st)){
        const auto item=read_word(gadgets.object+0x494);
        // The Heli/Thruster fallback may request item 49 after item 7.
        if(gadget_text_id(item,text_id)||(item==7&&gadget_text_id(49,text_id))){
            std::string name;if(weapon_text(uint32_t(result),68,name)&&!name.empty()){
                if(name!=gadget_name_rendered)log(OPENRAC_LOG_INFO,"Native+ Gadgets name hook: item="+std::to_string(item)+" text="+std::to_string(text_id)+" name="+name);
                gadget_name_original=uint32_t(result);gadget_name_rendered=std::move(name);
                return int32_t(blank_text);
            }
        }
    }
    return result;
}
// Native 3x2 hand grid (bottom-left gap), two backpacks, three foot items.
// Mouse coordinates are normalized to the same centred 4:3 picture as Weapons.
struct GadgetCell{int mode,col,row;float x,y;};
constexpr GadgetCell gadget_cells[]={
    {0,0,0,.180f,.269f},{0,1,0,.286f,.269f},{0,2,0,.391f,.269f},
    {0,1,1,.286f,.380f},{0,2,1,.391f,.380f},
    {3,0,0,.286f,.593f},{3,1,0,.391f,.593f},
    {1,0,0,.180f,.810f},{1,1,0,.286f,.810f},{1,2,0,.391f,.810f}
};
const GadgetCell* gadget_hit(const openrac_input& in){
    if(!in.pointer_inside||!std::isfinite(in.pointer_x)||!std::isfinite(in.pointer_y))return nullptr;
    for(const auto& cell:gadget_cells)if(std::abs(in.pointer_x-cell.x)<.046f&&std::abs(pal_pointer(in.pointer_y)-cell.y)<.047f)return &cell;
    return nullptr;
}
bool gadget_cursor_valid(uint32_t obj){
    const auto mode=read_word(obj+0x498),col=read_word(obj+0x48c),row=read_word(obj+0x490);
    return (mode==0&&col<3&&row<2&&!(row==1&&col==0))||(mode==1&&col<3&&row<2)||(mode==3&&col<2&&row<2);
}
// ---- Native window chrome on Gadgets, Items and Quick Select ----
// The same hybrid as Weapons: the game keeps drawing icons, cursor, preview,
// bars and text. Native+ recolours the game's own window sprites through their
// colour words (as Weapons does with its background fill), hides the native
// slot frame and draws a Native+ slot border in its place. Layouts come from
// the RAC2 NTSC grid descriptors (rac2-decomp: DrawItemGrid, 00337210.c;
// menu_screen_draw_parts/menu_screen_large_draw_parts, 00345358.c;
// radial_menu_draw, 0033F030-draw.c). A cell is drawn at
// step*index + base + origin in the game's 512x416 HUD space.
// icon_step/icon_base: the descriptor's iconStep/iconOrigin (c/d, or the
// radial word pairs a/b); meter: the grid has XP bars, so Item_Colors sets
// the icon colour. icon_sprite: the one widget DrawItemGrid draws per cell.
struct NativeGridSpec{uint32_t cells,columns,rows,step,base;int fixed_columns,fixed_rows,set;bool highlight;uint32_t hidden;int mode;uint32_t icon_step,icon_base;bool meter;};
constexpr uint32_t help_items_size=0x338; // gui+0x3C108 .. gui+0x3C440
struct NativeLayout{const char* name;uint32_t size,origin,rim,column,row,mode;bool gate;std::vector<uint32_t> fills,rims;std::vector<NativeGridSpec> grids;uint32_t icon_sprite;};
const NativeLayout* native_layout(View view){
    static const NativeLayout gadgets_layout{"Gadgets",0x49c,0x400,0x130,0x48c,0x490,0x498,false,{0,0x4c,0x98,0xe4},{0x98,0xe4},{
        {0x259CE0,0x1AE440,0x1AE444,0x1AE458,0x1AE460,0,0,0,true,0x1AE0B0,0,0x1AE448,0x1AE450,false},
        {0x1AA898,0x1AE4A0,0x1AE4A4,0x1AE4B8,0x1AE4C0,0,0,1,true,0,1,0x1AE4A8,0x1AE4B0,false},
        {0x1AA7D8,0x1AE470,0x1AE474,0x1AE488,0x1AE490,0,0,3,true,0,3,0x1AE478,0x1AE480,false}},0x258};
    static const NativeLayout items_layout{"Items",0x44c,0x430,0x130,0x43c,0x440,0x448,false,{0,0x4c,0x98,0xe4},{0x98,0xe4},{
        {0x1AA810,0x1AE398,0x1AE39C,0x1AE3B0,0x1AE3B8,0,0,0,true,0,0,0x1AE3A0,0x1AE3A8,false},
        {0x1AA830,0x1AE338,0x1AE33C,0x1AE350,0x1AE358,0,0,0,true,0,1,0x1AE340,0x1AE348,false},
        {0x25E328,0x1AE304,0x1AE308,0x1AE320,0x1AE328,0,0,0,true,0,2,0x1AE310,0x1AE318,false},
        {0x1AA870,0x1AE368,0x1AE36C,0x1AE380,0x1AE388,0,0,0,true,0,3,0x1AE370,0x1AE378,false}},0x258};
    // Quick Select resets the frame's texture every draw, so it is hidden
    // through its visibility value instead. 0x340 + 0x4c*i are the eight
    // wheel slots; 0x2a8/0x2f4 the wheel links; 0x98 the grid slot backing.
    static const NativeLayout quick_layout{"Quick Select",0xa5c,0x80c,0x17c,0x814,0x818,0x81c,true,
        {0,0x4c,0xe4,0x130,0x98,0x2a8,0x2f4,0x340,0x38c,0x3d8,0x424,0x470,0x4bc,0x508,0x554},{0xe4,0x130},{
        {0x259F58,0,0,0x1AE078,0x1AE088,4,6,0,false,0,0,0x1AE078,0x1AE080,true},
        {0x259CE0,0,0,0x1AE098,0x1AE0A8,3,2,0,false,0x1AE0B0,1,0x1AE098,0x1AE0A0,false}},0x7D0};
    // Weapons/Gadgets Help (item_menu_draw, rac2-decomp 00343798.c): three
    // window sprites at 0, 0x4c, 0x98; no grid of slots.
    static const NativeLayout help_layout{"Help",help_items_size,0x288,0,0,0,0,false,{0,0x4c,0x98},{0x98},{},0};
    return view==View::gadgets?&gadgets_layout:view==View::items?&items_layout:view==View::quick_select?&quick_layout:view==View::help_items?&help_layout:nullptr;
}
struct ColourCell{uint32_t address=0,original=0,written=0;};
// A wheel icon hidden through the alpha byte of its own colour word.
struct WheelCell{uint32_t address=0,alpha=0;};
struct NativeChrome{uint32_t object=0,loads=0,gate=0,gate_original=0;int level=-1;View view=View::list;WeaponText rim{};std::array<WeaponText,2> rims{};std::vector<ColourCell> colours;uint32_t scale=0,scale_x=0,scale_y=0;std::array<WheelCell,8> wheel{};};
NativeChrome native_chrome;
bool quick_select_themed(){return native_chrome.object&&native_chrome.view==View::quick_select&&equipment_page_current(editor_source);}
View native_chrome_view(){return native_chrome.object?native_chrome.view:View::list;}
std::string native_chrome_sample;
constexpr float hud_to_overlay_x=.75f;
// Keep the hue family and alpha; dark fills take the colourway's own fill
// and shadow, bright trims keep their brightness in the colourway's edge hue.
uint32_t native_chrome_colour(uint32_t value,int theme){
    const unsigned r=value&255u,g=(value>>8)&255u,b=(value>>16)&255u,a=value>>24;
    // PS2 alpha runs to 0x80; anything else is not a colour word.
    if(theme<=0||theme>=theme_count||a<0x10||a>0x80||b<=r||g<r)return value;
    const auto& p=weapon_palettes[theme];
    const unsigned peak=std::max({r,g,b});
    if(peak<0x30)return (value&0xff000000u)|rgb_to_guest(p.shadow);
    if(peak<0x60)return (value&0xff000000u)|rgb_to_guest(p.underlay);
    return theme_guest_blue(value,p.classic_edge);
}
float finite_or(float v,float fallback){return std::isfinite(v)&&std::abs(v)<2048.f?v:fallback;}
// Cell centres in overlay reference units (the native 4:3 picture spans
// x 64..448 at 16:9; nx() widens it at draw time). Empty when any value
// is implausible: the native frame then stays.
std::vector<SlotMark> native_slot_marks(const NativeLayout& layout,uint32_t obj,std::string& sample){
    std::vector<SlotMark> marks;
    if(!api->relocate_data)return marks;
    const auto origin=read_word(obj+layout.origin);
    if(!guest_range(origin,8))return marks;
    const float ox=guest_float(origin),oy=guest_float(origin+4);
    if(finite_or(ox,1e9f)>1e8f||finite_or(oy,1e9f)>1e8f)return marks;
    const auto state=relocate(0x001F2840u);
    const int mode=int(read_word(obj+layout.mode)),selected_col=int(read_word(obj+layout.column)),selected_row=int(read_word(obj+layout.row));
    sample+=" origin="+std::to_string(ox)+","+std::to_string(oy);
    for(const auto& g:layout.grids){
        const int columns=g.fixed_columns?g.fixed_columns:int(read_word(relocate(g.columns)));
        const int rows=g.fixed_rows?g.fixed_rows:int(read_word(relocate(g.rows)));
        const auto step=relocate(g.step),base=relocate(g.base),cells=relocate(g.cells);
        if(columns<1||columns>8||rows<1||rows>8||!guest_range(step,8)||!guest_range(base,8)||!guest_range(cells,10u*columns*rows)){marks.clear();sample+=" grid"+std::to_string(g.mode)+"=invalid";return marks;}
        const float sx=guest_float(step),sy=guest_float(step+4),bx=guest_float(base),by=guest_float(base+4);
        if(finite_or(sx,1e9f)>1e8f||finite_or(sy,1e9f)>1e8f||finite_or(bx,1e9f)>1e8f||finite_or(by,1e9f)>1e8f){marks.clear();return marks;}
        std::array<int,2> hidden{-1,-1};
        if(g.hidden){const auto h=relocate(g.hidden);if(guest_range(h,8)){hidden[0]=int(read_word(h));if(hidden[0]>=0)hidden[1]=int(read_word(h+4));}}
        int equipped_item=-1;
        if(g.highlight&&g.set!=2&&guest_range(state,0x50))equipped_item=int(read_word(state+0x40+4u*unsigned(g.set)));
        sample+=" grid"+std::to_string(g.mode)+"="+std::to_string(columns)+"x"+std::to_string(rows)+" step="+std::to_string(sx)+","+std::to_string(sy)+" base="+std::to_string(bx)+","+std::to_string(by);
        for(int row=0;row<rows;++row)for(int col=0;col<columns;++col){
            const int index=row*columns+col;
            if(index==hidden[0]||index==hidden[1])continue;
            // The native cursor marks the selected cell; leave it uncovered.
            if(mode==g.mode&&col==selected_col&&row==selected_row)continue;
            const auto entry=cells+10u*unsigned(index);
            const int item=int(int16_t(uint16_t(api->memory[entry+6]|(api->memory[entry+7]<<8))));
            const float gx=sx*col+bx+ox,gy=sy*row+by+oy;
            if(std::abs(gx)>1024||std::abs(gy)>1024){marks.clear();return marks;}
            marks.push_back({64.f+gx*hud_to_overlay_x,gy*hud_down(),item>0&&item==equipped_item});
        }
    }
    if(!marks.empty())sample+=" first="+std::to_string(marks.front().x)+","+std::to_string(marks.front().y);
    return marks;
}
// The game's mouse grid seek found Items and Quick Select cells through the
// native slot frame, which Native+ now hides. Position the cursor here from
// the same layout instead; the built-in handler still owns confirm, as on
// Gadgets. Pointer x*512, y*416 is the game's HUD pixel (SDK 1.3).
bool native_grid_hit(const NativeLayout& layout,uint32_t obj,float hx,float hy,int& mode,int& col,int& row){
    if(!api->relocate_data)return false;
    const auto origin=read_word(obj+layout.origin);
    if(!guest_range(origin,8))return false;
    const float ox=guest_float(origin),oy=guest_float(origin+4);
    if(finite_or(ox,1e9f)>1e8f||finite_or(oy,1e9f)>1e8f)return false;
    for(const auto& g:layout.grids){
        const int columns=g.fixed_columns?g.fixed_columns:int(read_word(relocate(g.columns)));
        const int rows=g.fixed_rows?g.fixed_rows:int(read_word(relocate(g.rows)));
        const auto step=relocate(g.step),base=relocate(g.base);
        if(columns<1||columns>8||rows<1||rows>8||!guest_range(step,8)||!guest_range(base,8))return false;
        const float sx=guest_float(step),sy=guest_float(step+4),bx=guest_float(base),by=guest_float(base+4);
        if(finite_or(sx,1e9f)>1e8f||finite_or(sy,1e9f)>1e8f||finite_or(bx,1e9f)>1e8f||finite_or(by,1e9f)>1e8f)return false;
        std::array<int,2> hidden{-1,-1};
        if(g.hidden){const auto h=relocate(g.hidden);if(guest_range(h,8)){hidden[0]=int(read_word(h));if(hidden[0]>=0)hidden[1]=int(read_word(h+4));}}
        for(int r=0;r<rows;++r)for(int c=0;c<columns;++c){
            const int index=r*columns+c;
            if(index==hidden[0]||index==hidden[1])continue;
            // Slot border: 36x45.4 overlay units = 48x42 HUD pixels.
            if(std::abs(hx-(sx*c+bx+ox))<24.f&&std::abs(hy-(sy*r+by+oy))<21.f){mode=g.mode;col=c;row=r;return true;}
        }
    }
    return false;
}
// ---- Native+ text on Items and Quick Select (as on Gadgets) ----
// Static labels: the game sets their text once, so Native+ clears the text
// pointer and draws the same words in its own font. Names the game asks for
// every draw are blanked in equipment_text_lookup. The counters on Items are
// rewritten every draw, so they are hidden through their visibility value.
// Positions are traced from glawks's 16:9 captures (overlay reference units).
enum EditorKind { editor_centre=0, editor_prompt_equip=1, editor_prompt_exit=2, editor_prompt_circle=5 };
struct EditorLabelSpec{uint32_t offset;float x,y,size,maxw;int kind;const char* word;};
const std::vector<EditorLabelSpec>& editor_labels(View view){
    static const std::vector<EditorLabelSpec> quick{
        {0x828,quick_title_x,quick_title_y,20,132,editor_centre,nullptr},   // Quick Select
        {0x948,291.1f,39.8f,20,0,editor_centre,nullptr},   // L1
        {0x990,383.2f,39.8f,20,0,editor_centre,nullptr},   // R1
        {0x8b8,128.5f,405.f,0,76,editor_prompt_equip,"Equip"},
        {0x900,375.f,405.f,0,70,editor_prompt_exit,"Exit"}};
    static const std::vector<EditorLabelSpec> items{
        {0x1c8,134.4f,35.8f,20,100,editor_centre,nullptr},   // Items
        {0x298,281.6f,393.f,0,70,editor_prompt_exit,"Exit"}};
    // Weapons/Gadgets Help: title (+0x1B0, text at +0x120) and Exit (+0x240).
    // Centres traced from glawks's 2560x1440 captures.
    static const std::vector<EditorLabelSpec> help{
        {0x1b0,153.5f,36.9f,20,140,editor_centre,nullptr},
        {0x240,394.f,398.f,0,70,editor_prompt_exit,"Exit"}};
    // Help Log: the simple page frame (gui+0x3C440), prompt bar at +8:
    // title +0x198, Exit +0x1E0 (prompt_bar_set_texts A and C).
    static const std::vector<EditorLabelSpec> help_log{
        {0x1a0,159.5f,34.3f,20,140,editor_centre,nullptr},
        {0x1e8,333.f,357.3f,0,70,editor_prompt_exit,"Exit"}};
    static const std::vector<EditorLabelSpec> none;
    return view==View::quick_select?quick:view==View::items?items:view==View::help_items?help:view==View::help_log?help_log:none;
}
// ---- Items description (dev.85) ----
// The description box is a pause panel of the Items page, not part of the
// Items object. render_configured_text_label (002CC6B0) draws it and
// menu_set_object_panel_pointer (002CD878) puts the selected item's text id
// at +0x34 on every update. Panel: +0 update, +4 draw, +0x10 panel flags
// (4 = not drawn; menu_draw_pause_panels skips it, updates still run),
// +0x18/+0x1c/+0x20/+0x24 x, y, w, h, +0x30 label flags (1 centre lines,
// 2 centre the block, 4 text id at +0x34). Native wraps with
// FontPrintWindow: 0x01 breaks a line, 0x08..0x0F pick g_text_color_table
// (001A89B0) entry 0..7. When the text is taller than the box it loops
// upward 3/16 px a frame with three blank lines between copies.
bool level_function(uint32_t address,int level,const char* name);
constexpr uint32_t description_update_fn=0x002CD878u; // draw: 002CC6B0 (per level)
struct ItemDescription{uint32_t widget=0,update=0,draw=0,loads=0;int level=-1;bool hid=false;};
ItemDescription item_description;
std::string item_description_sample;
uint32_t description_survey_source=0;
void description_log(const std::string& sample){
    if(sample!=item_description_sample){item_description_sample=sample;log(OPENRAC_LOG_INFO,"Native+ Items description: "+sample);}
}
void restore_item_description(){
    auto& d=item_description;
    if(d.widget&&d.hid){
        openrac_play_status st{};
        if(status_now(st)&&st.level==d.level&&st.loads==d.loads&&guest_range(d.widget,0x48)&&
           read_word(d.widget)==d.update&&read_word(d.widget+4)==d.draw)
            write_word(d.widget+0x10,read_word(d.widget+0x10)&~hidden_bit);
    }
    d={};
}
// A boot function: fixed address, or the same function by its symbol.
bool native_function(uint32_t address,uint32_t native,const char* name){
    if(address==native)return true;
    if(!api->function_at||!api->function||!guest_range(address,4))return false;
    const auto at=api->function_at(address);
    const auto f=game_function(name);
    return at&&f&&at==f;
}
// The game's bytes as they are, control codes included.
std::string raw_game_text(uint32_t a,size_t cap){
    std::string out;if(!a)return out;
    a=guest_address(a);
    for(size_t i=0;i<cap;++i){
        if(!text_range((a+uint32_t(i))&~3u,4))return {};
        const unsigned char c=api->memory[a+i];if(!c)return out;out+=char(c);
    }
    return out;
}
uint32_t ps2_rgba(uint32_t w){
    // PS2 0xAABBGGRR, alpha 0x80 full.
    return ((w&255u)<<24)|(((w>>8)&255u)<<16)|(((w>>16)&255u)<<8)|255u;
}
// help_text: Help Log/Moves labels may name their text with +0x30 & 0x1000
// (same text id at +0x34, 0xFFFF none) instead of 4.
uint32_t help_label_text_id(uint32_t list);
void apply_item_description(uint32_t source,Snapshot& next,bool help_text=false,uint32_t help_list=0){
    const uint32_t id_flags=help_text?0x1004u:4u;
    openrac_play_status st{};
    if(!status_now(st)||!original_text_lookup||!api->relocate_data){restore_item_description();return;}
    auto& d=item_description;
    // Every text label on the page shares the draw function; the description
    // is the one fed by menu_set_object_panel_pointer, else the only text-id
    // label (+0x30 & 4) among them.
    std::vector<std::pair<uint32_t,int>> labels;
    const bool survey=description_survey_source!=source;description_survey_source=source;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xec+4*i);
        if(!guest_range(w,0x48))continue;
        if(survey)log(OPENRAC_LOG_INFO,"Native+ Items panel slot="+std::to_string(i)+" widget="+std::to_string(w)+" w0="+std::to_string(read_word(w))+" w4="+std::to_string(read_word(w+4))+" w8="+std::to_string(read_word(w+8))+" wc="+std::to_string(read_word(w+0xc))+" flags="+std::to_string(read_word(w+0x10))+" rect="+std::to_string(int32_t(read_word(w+0x18)))+","+std::to_string(int32_t(read_word(w+0x1c)))+","+std::to_string(int32_t(read_word(w+0x20)))+","+std::to_string(int32_t(read_word(w+0x24)))+" label="+std::to_string(read_word(w+0x30))+" data="+std::to_string(read_word(w+0x34)));
        if(std::any_of(labels.begin(),labels.end(),[&](const std::pair<uint32_t,int>& l){return l.first==w;}))continue;
        if(level_function(read_word(w+4),st.level,"func_002CC6B0"))labels.push_back({w,int(i)});
    }
    uint32_t widget=0;int slot=-1;unsigned found=0;
    for(const auto& l:labels)if(native_function(read_word(l.first),exe_address(description_update_fn),"func_002CD878")){widget=l.first;slot=l.second;++found;}
    if(found==0)for(const auto& l:labels)if(read_word(l.first+0x30)&id_flags){widget=l.first;slot=l.second;++found;}
    if(found!=1){restore_item_description();description_log("native (labels="+std::to_string(labels.size())+" matches="+std::to_string(found)+")");return;}
    if(d.widget&&(d.widget!=widget||d.level!=st.level||d.loads!=st.loads))restore_item_description();
    const auto flags=read_word(widget+0x30);
    const auto x=int32_t(read_word(widget+0x18)),y=int32_t(read_word(widget+0x1c)),w=int32_t(read_word(widget+0x20)),h=int32_t(read_word(widget+0x24));
    // On the pause pages the label's window starts at the panel centre
    // (originX = centre x + 1, originY = centre y; glawks's dev.86 log: rect
    // -68,156,200,150 is the box at 33..229 x 231..381 in HUD units).
    const int32_t cx=x+w/2,cy=y+h/2;
    if(!(flags&id_flags)||w<16||w>512||h<8||h>416||cx<0||cx+w-3>512||cy<0||cy+h>448){
        restore_item_description();
        description_log("native (flags="+std::to_string(flags)+" rect="+std::to_string(x)+","+std::to_string(y)+","+std::to_string(w)+","+std::to_string(h)+")");return;
    }
    const auto panel_flags=read_word(widget+0x10);
    if((panel_flags&hidden_bit)&&!(d.widget==widget&&d.hid)){description_log("hidden by the game");return;}
    if(!d.widget){d.widget=widget;d.update=read_word(widget);d.draw=read_word(widget+4);d.level=st.level;d.loads=st.loads;}
    if(!(panel_flags&hidden_bit)){write_word(widget+0x10,panel_flags|hidden_bit);d.hid=true;}
    const auto enabled=relocate(0x001AA450u)+4u*uint32_t(slot);
    if(guest_range(enabled,4)&&!read_word(enabled)){description_log("panel off");return;}
    // Flag 0x1000 (Help Log): the game picks the text in the label's own
    // draw, which is skipped while the label is hidden, so follow the list
    // here the same way (glawks's dev.101: the text never changed).
    if(help_text&&(flags&0x1000u)&&!(flags&4u)&&help_list){
        const auto picked=help_label_text_id(help_list);
        if(read_word(widget+0x34)!=picked)write_word(widget+0x34,picked);
    }
    const auto id=read_word(widget+0x34);
    DescriptionDraw out;
    out.id=id;out.x=float(cx);out.y=float(cy);out.w=float(w);out.h=float(h);
    out.centre_x=(flags&1u)!=0;out.centre_y=(flags&2u)!=0;
    const auto line_addr=relocate(0x001AB984u);
    const auto line=guest_range(line_addr,4)?int32_t(read_word(line_addr)):0;
    out.line=line>=8&&line<=32?float(line):14.f;
    const auto table=relocate(0x001A89B0u);
    for(unsigned i=0;i<8;++i){const auto c=guest_range(table+4*i,4)?read_word(table+4*i):0u;out.colours[i]=c?ps2_rgba(c):0u;}
    if(id&&id!=0xFFFFu)out.text=raw_game_text(uint32_t(original_text_lookup(int32_t(id))),2048);
    out.on=true;
    description_log("Native+ text="+std::to_string(id)+" rect="+std::to_string(x)+","+std::to_string(y)+","+std::to_string(w)+","+std::to_string(h)+" flags="+std::to_string(flags)+" line="+std::to_string(line)+" slot="+std::to_string(slot));
    next.description=std::move(out);
}
struct EditorText{uint32_t object=0,loads=0,name_item=0;int level=-1;View view=View::list;std::vector<WeaponText> labels;std::vector<std::pair<uint32_t,uint32_t>> gates;std::string name,panel;};
EditorText editor_text;
std::string editor_text_sample;
void restore_editor_text(){
    restore_item_description();
    auto& e=editor_text;
    if(e.object){
        openrac_play_status st{};
        if(status_now(st)&&st.level==e.level&&st.loads==e.loads){
            for(const auto& l:e.labels)if(l.field&&read_word(l.field-0x40)==l.position&&read_word(l.field)==0)write_word(l.field,l.original);
            for(const auto& g:e.gates)if(guest_range(g.first,4)&&read_word(g.first)==float_bits(0.f))write_word(g.first,g.second);
        }
    }
    editor_text={};editor_text_sample.clear();
}
// Weapons/Gadgets Help paragraph (+0x1F8): item_menu_draw sets its text to
// the selected record's description every draw, so the label is hidden
// through its own visibility value (never shared) and Native+ draws the same
// bytes, colour codes kept, in the traced description column.
bool help_paragraph_ok=false;
void apply_help_paragraph(uint32_t obj,Snapshot& next,std::string& sample){
    auto& e=editor_text;
    const auto label=obj+0x1f8,gate=read_word(label+0x10);
    unsigned refs=0;for(uint32_t o=0;o+4<=help_items_size;o+=4)if(read_word(obj+o)==gate)++refs;
    help_paragraph_ok=false;
    if(!guest_range(gate,4)||refs!=1){sample+=" paragraph=native(gate)";return;}
    auto g=std::find_if(e.gates.begin(),e.gates.end(),[&](const std::pair<uint32_t,uint32_t>& x){return x.first==gate;});
    if(g==e.gates.end()){
        const auto value=read_word(gate);
        help_paragraph_ok=true;
        if(value==float_bits(0.f)){sample+=" paragraph=off";return;}
        e.gates.push_back({gate,value});
    }
    help_paragraph_ok=true;
    write_word(gate,float_bits(0.f));
    const auto text=raw_game_text(read_word(label+0x40),2048);
    if(text.empty()){sample+=" paragraph=empty";return;}
    using namespace help_shell;
    DescriptionDraw d;
    d.on=true;d.id=read_word(label+0x40);d.text=text;
    d.x=hud_x(131.f);d.y=hud_y(104.f);d.w=hud_x(352.f)-d.x+3.f;d.h=hud_y(548.f)-d.y;
    const auto line_addr=api->relocate_data?relocate(0x001AB984u):0;
    const auto line=guest_range(line_addr,4)?int32_t(read_word(line_addr)):0;
    d.line=line>=8&&line<=32?float(line):16.f;
    const auto table=api->relocate_data?relocate(0x001A89B0u):0;
    for(unsigned i=0;i<8;++i){const auto c=guest_range(table+4*i,4)?read_word(table+4*i):0u;d.colours[i]=c?ps2_rgba(c):0u;}
    next.paragraph=std::move(d);
    sample+=" paragraph=Native+ ("+std::to_string(text.size())+" bytes)";
}
// Weapons/Gadgets Help icon column (menu_list_draw_entries, rac2-decomp
// 003427B0-selection-g8.c): the list at +0x298 draws each visible entry's
// record icon (+0x3C, frame 0) at position + (0, rowHeight*i + scroll), a
// square of iconSize HUD pixels, cut to the clip rows of g_menu_clip_rect
// (001B23B0, y 63..340). The selection box does not use iconSize, so a zero
// iconSize hides only the icons; Native+ draws the upscaled ones in their
// place. All or nothing: if any visible icon is not ready, the game's stay.
int page_icon_slot(unsigned icon,unsigned frame);
bool colour_owned(uint32_t obj,uint32_t size,uint32_t address,const std::vector<uint32_t>& sprites);
uint32_t guest_to_overlay(uint32_t v);
void apply_help_icons(uint32_t obj,Snapshot& next,std::string& sample){
    auto& e=editor_text;
    const auto list=obj+0x298,size_addr=list+4;
    auto g=std::find_if(e.gates.begin(),e.gates.end(),[&](const std::pair<uint32_t,uint32_t>& x){return x.first==size_addr;});
    const auto unhide=[&](const std::string& why){
        if(g!=e.gates.end()){if(read_word(size_addr)==float_bits(0.f))write_word(size_addr,g->second);e.gates.erase(g);}
        sample+=" icons=native("+why+")";
    };
    if(!api->setting_bool||!api->setting_bool(self,"weapons_hd_icons")||!api->relocate_data){unhide("off");return;}
    const auto pos=read_word(list);
    const auto count=read_word(list+0x10),sel=read_word(list+0x14);
    const int first=int32_t(read_word(list+0x20)),last=int32_t(read_word(list+0x24)),scroll=int32_t(read_word(list+0x90));
    float size=guest_float(size_addr);
    if(g!=e.gates.end()&&read_word(size_addr)==float_bits(0.f))std::memcpy(&size,&g->second,4);
    const float row=guest_float(list+0xc);
    if(!guest_range(pos,8)||count>25||(count&&sel>=count)||first>0||first<-25||last<0||last>25||std::abs(scroll)>64||
       !std::isfinite(size)||size<8||size>96||!std::isfinite(row)||std::abs(row)>128){unhide("list");return;}
    const float px=guest_float(pos),py=guest_float(pos+4);
    if(finite_or(px,1e9f)>1e8f||finite_or(py,1e9f)>1e8f){unhide("position");return;}
    const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u),clip=relocate(0x001B23B0u);
    const auto normal=relocate(0x001AE1D8u),alternate=relocate(0x001AE1E8u);
    if(!guest_range(map,128)||!guest_range(table,0xE0u*128)||!guest_range(normal,16)||!guest_range(alternate,16)){unhide("tables");return;}
    float y0=63,y1=340;
    if(guest_range(clip,16)){const auto a=int32_t(read_word(clip+8)),b=int32_t(read_word(clip+12));if(a>=0&&b>a&&b<=448){y0=float(a);y1=float(b);}}
    std::vector<IconDraw> draws;unsigned missing=0;std::string ids;
    {
        std::lock_guard<std::mutex> lock(runtime_icons_mutex);
        for(int i=first;i<=last&&count;++i){
            const int index=int(sel)+i;if(index<0||index>=int(count))continue;
            const auto item=read_word(list+0x28+4u*unsigned(index));if(item>=128){unhide("item");return;}
            const unsigned rec=api->memory[map+item];if(rec>=128){unhide("record");return;}
            const auto record=table+rec*0xE0u;
            const unsigned icon=unsigned(api->memory[record+0x3c])|(unsigned(api->memory[record+0x3d])<<8);
            const float top=py+row*float(i)+float(scroll),bottom=top+size;
            const float vt=std::max(top,y0),vb=std::min(bottom,y1);
            if(vb<=vt)continue;
            const int slot=page_icon_slot(icon,0);
            if(slot<0){++missing;ids+=" "+std::to_string(icon);continue;}
            const auto colour=read_word((read_word(record)&&api->memory[record+4])?alternate:normal);
            IconDraw d{};d.slot=slot;d.icon=icon;d.frame=0;
            d.x=64.f+(px+size*.5f)*hud_to_overlay_x;d.hw=size*.5f*hud_to_overlay_x;
            d.y=(vt+vb)*.5f*hud_down();d.hh=(vb-vt)*.5f*hud_down();
            d.v0=(vt-top)/size;d.v1=(vb-top)/size;
            d.tint=guest_to_overlay((colour&0xFFFFFFu)|0x80000000u);
            draws.push_back(d);
        }
    }
    if(missing){unhide("missing"+ids);return;}
    if(g==e.gates.end()){e.gates.push_back({size_addr,read_word(size_addr)});}
    write_word(size_addr,float_bits(0.f));
    for(auto& d:draws)next.icon_draws.push_back(d);
    sample+=" icons=Native+ "+std::to_string(draws.size());
}
// The Items counter rows: "Found:", "Used:", "Remain:" and their numbers.
constexpr uint32_t items_counter_labels[]={0x328,0x370,0x3b8};
std::string trailing_number(uint32_t address){
    std::string raw;if(!weapon_text(address,16,raw))return {};
    const auto end=raw.find_last_of("0123456789");if(end==std::string::npos)return {};
    auto start=end;while(start>0&&std::isdigit(static_cast<unsigned char>(raw[start-1])))--start;
    return raw.substr(start,end-start+1);
}
void apply_editor_text(View view,uint32_t obj,Snapshot& next){
    openrac_play_status st{};
    if(!status_now(st)||!blank_text){restore_editor_text();return;}
    auto& e=editor_text;
    if(e.object&&(e.object!=obj||e.view!=view||e.level!=st.level||e.loads!=st.loads))restore_editor_text();
    e.object=obj;e.view=view;e.level=st.level;e.loads=st.loads;
    std::string sample=view==View::items?"Items":view==View::help_items?"Help":view==View::help_log?"Help Log":view==View::help_moves?"Moves":view==View::help_controller?"Controller":view==View::help_ship?"Ship Help":view==View::help_monsterpedia?"Monsterpedia":specials_view(view)?"Specials":"Quick Select";
    for(const auto& spec:editor_labels(view)){
        const auto label=obj+spec.offset,field=label+0x40,pos=read_word(label);
        auto it=std::find_if(e.labels.begin(),e.labels.end(),[&](const WeaponText& w){return w.field==field;});
        uint32_t original=read_word(field);
        if(it!=e.labels.end()&&!original&&it->position==pos)original=it->original;
        std::string text;
        const bool prompt=spec.kind!=editor_centre;
        const bool valid=guest_range(pos,8)&&guest_range(read_word(label+0x10),4)&&read_word(label+0x44)<=2&&original&&
            (prompt?prompt_ok(original,spec.word):(weapon_text(original,48,text)&&!text.empty()));
        if(!valid){
            // Leave this label native; put back anything we cleared.
            if(it!=e.labels.end()){if(read_word(field)==0&&it->position==pos)write_word(field,it->original);e.labels.erase(it);}
            sample+=" "+std::to_string(spec.offset)+"=native";continue;
        }
        if(it==e.labels.end())e.labels.push_back({field,original,pos});else *it={field,original,pos};
        write_word(field,0);
        if(label_shown(label))next.editor_texts.push_back({spec.x,spec.y,spec.size,spec.maxw,spec.kind,text});
        sample+=" "+std::to_string(spec.offset)+"="+(prompt?spec.word:text);
    }
    // Names blanked by the text hook. Show them only where the game drew
    // the blank this frame.
    if(view==View::help_items){apply_help_paragraph(obj,next,sample);apply_help_icons(obj,next,sample);}
    else if(view==View::quick_select){
        // Shown exactly when the game shows it: the gadget group draws no name.
        if(!e.name.empty()&&read_word(obj+0x870+0x40)==blank_text&&label_shown(obj+0x870))next.editor_texts.push_back({255.2f,405.f,20,150,editor_centre,e.name});
    }else{
        if(!e.name.empty()&&read_word(obj+0x210+0x40)==blank_text&&label_shown(obj+0x210))next.editor_texts.push_back({163.8f,235.f,20,150,editor_centre,e.name});
        if(!e.panel.empty()&&read_word(obj+0x2e0+0x40)==blank_text&&label_shown(obj+0x2e0))next.editor_texts.push_back({380.7f,294.7f,18,110,editor_centre,e.panel});
        // Counter rows: hide the native labels through their own visibility
        // value (never shared) and draw word and number here.
        bool hidden=true;
        for(auto off:items_counter_labels){
            const auto gate=read_word(obj+off+0x10);
            auto g=std::find_if(e.gates.begin(),e.gates.end(),[&](const std::pair<uint32_t,uint32_t>& x){return x.first==gate;});
            unsigned refs=0;for(uint32_t o=0;o+4<=0x44c;o+=4)if(read_word(obj+o)==gate)++refs;
            if(!guest_range(gate,4)||refs!=1){hidden=false;continue;}
            if(g==e.gates.end()){const auto value=read_word(gate);if(value==float_bits(0.f)){hidden=false;continue;}e.gates.push_back({gate,value});}
            write_word(gate,float_bits(0.f));
        }
        if(hidden&&original_text_lookup){
            const auto mode=read_word(obj+0x448);
            const unsigned sel=mode==3?read_word(obj+0x43c)+2*read_word(obj+0x440):0;
            constexpr float rows[]={317.4f,338.9f,371.5f};
            for(unsigned i=0;i<(sel==0?3u:1u);++i){
                std::string word;weapon_text(uint32_t(original_text_lookup(int32_t(disc_text(0x2dbb)+i))),24,word);
                const auto count=trailing_number(obj+0x400+0x10*i);
                if(!word.empty())next.editor_texts.push_back({343.f,rows[i],20,56,3,word});
                if(!count.empty())next.editor_texts.push_back({418.6f,sel==0?rows[i]:rows[i]+17.2f,20,0,4,count});
            }
        }else if(!hidden){
            for(const auto& g:e.gates)if(guest_range(g.first,4)&&read_word(g.first)==float_bits(0.f))write_word(g.first,g.second);
            e.gates.clear();
        }
        sample+=hidden?" counters=Native+":" counters=native";
    }
    if(sample!=editor_text_sample){editor_text_sample=sample;log(OPENRAC_LOG_INFO,"Native+ editor text: "+sample);}
}
// Called from the game's text lookup while it draws. Blanks the selected
// item's name (and the Items panel title) and keeps the words for Native+.
bool editor_text_hook(int32_t text_id,int32_t result){
    auto& e=editor_text;
    if(!e.object||!editor_source||(e.view!=View::items&&e.view!=View::quick_select))return false;
    openrac_play_status st{};
    if(!equipment_page_current(editor_source)||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level!=e.level||st.loads!=e.loads)return false;
    const bool panel=e.view==View::items&&(text_id==disc_text(0xacf)||text_id==disc_text(0xad0)||text_id==disc_text(0xad1)||text_id==disc_text(0xad2));
    const auto item=read_word(e.object+(e.view==View::quick_select?0x820u:0x444u));
    if(!panel&&!gadget_text_id(item,text_id)&&!(item==7&&gadget_text_id(49,text_id)))return false;
    std::string name;
    if(!weapon_text(uint32_t(result),68,name)||name.empty())return false;
    if(panel)e.panel=name;else e.name_item=item;
    e.name=std::move(name);
    return true;
}
// Restore only values this mod still owns.
// What DrawItemGrid (rac2-decomp 00337210.c) shows in one cell: type-2
// cells their own icon and frame; owned items (and 7, 55 by their rules)
// the item record's HUD icon. Nothing for a cell the game leaves empty.
struct CellIcon { bool shown=false,disabled=false; unsigned icon=0,frame=0; int item=0; };
CellIcon native_cell_icon(uint32_t entry){
    CellIcon r;
    if(!api->relocate_data||!guest_range(entry&~3u,16))return r; // cells are 10 bytes: not word aligned
    auto u16=[&](uint32_t a){return unsigned(api->memory[a])|(unsigned(api->memory[a+1])<<8);};
    const unsigned cell_icon=u16(entry);const int frame=int(int16_t(u16(entry+2))),type=int(int16_t(u16(entry+4))),item=int(int16_t(u16(entry+6)));
    if(type==2){r.shown=cell_icon!=0;r.icon=cell_icon;r.frame=unsigned(std::max(0,frame));return r;}
    const auto owned=relocate(0x001A7AF8u),flags=relocate(0x001395B8u),map=relocate(0x00139568u),table=relocate(0x00239BA0u);
    if(item<0||item>=128||!guest_range(owned,128)||!guest_range(flags,0x90)||!guest_range(map,128)||!guest_range(table,0xE0u*128))return r;
    auto has=[&](int i){return api->memory[owned+unsigned(i)]!=0;};
    const bool clank_parts=api->memory[flags+0x84]||api->memory[flags+0x86]||api->memory[flags+0x89];
    if(!(has(item)||item==7||(item==55&&clank_parts)))return r;
    auto record_icon=[&](int i){const unsigned rec=api->memory[map+unsigned(i)];return rec<128?u16(table+rec*0xE0u+0x3c):0u;};
    r.item=item;r.shown=true;
    if(cell_icon==0xEA85)r.icon=0xEA85;
    else if(item==55){r.icon=record_icon(55);r.disabled=!has(55);}
    else if(item==7){r.icon=0xEA9A;if(!has(7)){if(has(49))r.icon=record_icon(49);else r.shown=false;}}
    else r.icon=record_icon(item);
    if(!r.icon||r.icon==0xffff)r.shown=false;
    return r;
}
struct GridGeometry { int columns=0,rows=0; float isx=0,isy=0,ibx=0,iby=0; std::array<int,2> hidden{{-1,-1}}; uint32_t cells=0; };
bool grid_geometry(const NativeGridSpec& g,GridGeometry& out){
    if(!api->relocate_data)return false;
    out.columns=g.fixed_columns?g.fixed_columns:int(read_word(relocate(g.columns)));
    out.rows=g.fixed_rows?g.fixed_rows:int(read_word(relocate(g.rows)));
    const auto step=relocate(g.icon_step),base=relocate(g.icon_base);out.cells=relocate(g.cells);
    if(out.columns<1||out.columns>8||out.rows<1||out.rows>8||!guest_range(step,8)||!guest_range(base,8)||!guest_range(out.cells,10u*out.columns*out.rows))return false;
    out.isx=guest_float(step);out.isy=guest_float(step+4);out.ibx=guest_float(base);out.iby=guest_float(base+4);
    for(float v:{out.isx,out.isy,out.ibx,out.iby})if(!std::isfinite(v)||std::abs(v)>1024.f)return false;
    if(g.hidden){const auto h=relocate(g.hidden);if(guest_range(h,8)){out.hidden[0]=int(read_word(h));if(out.hidden[0]>=0)out.hidden[1]=int(read_word(h+4));}}
    return true;
}
void collect_tab_icons(std::vector<PageIcon>& out);
bool hud_wanted(){return !api->setting_bool||api->setting_bool(self,"overhaul_hud");}
void collect_page_icons(std::vector<PageIcon>& out){
    out.clear();
    for(const auto& mod:mod_texts)out.push_back({mod_icon,mod.frame,0});
    for(View v:{View::gadgets,View::items,View::quick_select}){
        if((v==View::gadgets&&!overhaul_gadgets)||(v==View::items&&!overhaul_items)||(v==View::quick_select&&!overhaul_quick_select))continue;
        const auto* layout=native_layout(v);if(!layout)continue;
        for(const auto& g:layout->grids){
            GridGeometry geo;if(!grid_geometry(g,geo))continue;
            for(int index=0;index<geo.columns*geo.rows;++index){
                if(index==geo.hidden[0]||index==geo.hidden[1])continue;
                const auto c=native_cell_icon(geo.cells+10u*unsigned(index));
                if(!c.shown)continue;
                PageIcon k{c.icon,c.frame,c.item};
                if(std::find(out.begin(),out.end(),k)==out.end())out.push_back(k);
            }
        }
    }
    collect_tab_icons(out);
    // The bolts of the HUD in play, and the platinum ones it counts in their place.
    if(themed_pages()&&hud_wanted())for(unsigned icon:{0x7567u,0xEAA2u})if(const PageIcon k{icon,0u,0};std::find(out.begin(),out.end(),k)==out.end())out.push_back(k);
    // Weapons/Gadgets Help lists (dev.99): menu_list_build_ids keeps the owned
    // entries of g_menu_item_table_first/second (00259F58/00259CE0; 10-byte
    // entries, item at +6, ended by a negative item) and draws each record's
    // icon at frame 0.
    if(themed_pages()&&api->relocate_data){
        const auto owned=relocate(0x001A7AF8u),map=relocate(0x00139568u),table=relocate(0x00239BA0u);
        if(guest_range(owned,128)&&guest_range(map,128)&&guest_range(table,0xE0u*128))
        for(uint32_t list:{0x00259F58u,0x00259CE0u}){
            const auto base=relocate(list);
            for(unsigned i=0;i<25&&guest_range((base+10*i)&~3u,12);++i){
                const auto e=base+10*i;
                const int item=int(int16_t(unsigned(api->memory[e+6])|(unsigned(api->memory[e+7])<<8)));
                if(item<0)break;
                if(item>=128||!api->memory[owned+unsigned(item)])continue;
                const unsigned rec=api->memory[map+unsigned(item)];if(rec>=128)continue;
                const auto r=table+rec*0xE0u;
                const unsigned icon=unsigned(api->memory[r+0x3c])|(unsigned(api->memory[r+0x3d])<<8);
                if(!icon||icon==0xffffu)continue;
                PageIcon k{icon,0u,item};
                if(std::find(out.begin(),out.end(),k)==out.end())out.push_back(k);
            }
        }
    }
}
int page_icon_slot(unsigned icon,unsigned frame){
    for(int i=0;i<icon_slots;++i)if(hd_weapon_images[i]>0&&hd_weapon_ids[i]==icon&&hd_icon_frames[i]==frame)return i;
    return -1;
}
uint32_t guest_to_overlay(uint32_t v){return ((v&255u)<<24)|((v&0xff00u)<<8)|((v&0xff0000u)>>8)|std::min(255u,((v>>24)*255u+64u)/128u);}
// Quick Select wheel (rac2-decomp radial_menu_construct/draw and
// menu_update_eight_item_rows): eight icon widgets at +0x5EC + 0x3C*i, 32x32
// at their top-left position, visible through +0x10, icon and frame in the
// +0x34 pair, colour at +0xc. The game rewrites a widget's RGB every tick but
// keeps its alpha byte, so a zero alpha hides that icon alone. An icon Native+
// has no picture for (a custom weapon's own) stays the game's; before dev.125
// one such icon left the whole wheel native.
void release_wheel_cell(WheelCell& cell){
    if(cell.address&&guest_range(cell.address,4)){
        const auto colour=read_word(cell.address);
        if(!(colour>>24))write_word(cell.address,colour|cell.alpha);
    }
    cell={};
}
// Slot centres in the game's 512x416 HUD space, clockwise steps of 45 degrees
// from the top, measured on glawks's 2880x1800 capture. The slots are sprites
// with their places drawn in; the game's icons sit up to 1 px off them.
// Returns the icon's own centre when no slot is near.
constexpr float wheel_icon_size=30.f; // as large as on the grid beside it
std::pair<float,float> wheel_slot_centre(float x,float y){
    constexpr float cx=363.4f,cy=124.7f;
    constexpr float dx[]={0,57.5f,81.4f,57.5f,0,-57.5f,-81.4f,-57.5f},dy[]={-75.3f,-54.f,0,54.f,75.3f,54.f,0,-54.f};
    for(int i=0;i<8;++i)if(std::abs(x-cx-dx[i])<4.f&&std::abs(y-cy-dy[i])<4.f)return {cx+dx[i],cy+dy[i]};
    return {x,y};
}
void apply_wheel_icons(uint32_t obj,Snapshot& next,std::string& sample){
    auto& cells=native_chrome.wheel;
    const auto release_all=[&]{for(auto& cell:cells)release_wheel_cell(cell);};
    if(!api->setting_bool||!api->setting_bool(self,"weapons_hd_icons")||read_word(obj+0xa58)!=1){release_all();return;}
    const uint32_t scale=read_word(obj+0x5EC+4);
    if(!guest_range(scale,8)){release_all();sample+=" wheel=native(size)";return;}
    const float sx=guest_float(scale),sy=guest_float(scale+4);
    if(!std::isfinite(sx)||!std::isfinite(sy)||sx<=0||sy<=0||sx>256||sy>256){release_all();sample+=" wheel=native(size)";return;}
    const float hud_hw=sx<=4.f?16.f*sx:sx*.5f,hud_hh=sy<=4.f?16.f*sy:sy*.5f;
    unsigned drawn=0;std::string native;
    std::lock_guard<std::mutex> lock(runtime_icons_mutex);
    for(uint32_t i=0;i<8;++i){
        auto& cell=cells[i];
        const auto w=obj+0x5EC+0x3C*i,pos=read_word(w),flag=read_word(w+0x10),pair=read_word(w+0x34),colour=read_word(w+0xc);
        const auto keep=[&](const std::string& why){release_wheel_cell(cell);native+=(native.empty()?"":",")+std::to_string(i)+":"+why;};
        if(!guest_range(pos,8)||!guest_range(flag,4)||!guest_range(pair,8)||!guest_range(colour,4)){keep("widget");continue;}
        if(!(guest_float(flag)>0.f)){release_wheel_cell(cell);continue;} // empty slot
        if(!colour_owned(obj,0xa5c,colour,{0x5EC+0x3C*i})){keep("shared colour");continue;}
        const float fi=guest_float(pair),ff=guest_float(pair+4),px=guest_float(pos),py=guest_float(pos+4);
        if(!std::isfinite(fi)||!std::isfinite(ff)||fi<=0||fi>65535||ff<0||ff>15||finite_or(px,1e9f)>1e8f||finite_or(py,1e9f)>1e8f){keep("value");continue;}
        const unsigned icon=unsigned(fi),frame=unsigned(ff);
        const int slot=page_icon_slot(icon,frame);
        if(slot<0){keep(std::to_string(icon));continue;}
        if(cell.address!=colour)release_wheel_cell(cell);
        auto value=read_word(colour);
        if(value>>24)cell={colour,value&0xff000000u};
        else if(!cell.address)continue; // the game's own invisible icon
        write_word(colour,value&0x00ffffffu);
        value=(value&0x00ffffffu)|cell.alpha;
        const auto centre=wheel_slot_centre(px+hud_hw,py+hud_hh);
        const float size=wheel_icon_size/32.f;
        next.icon_draws.push_back({64.f+centre.first*hud_to_overlay_x,centre.second*hud_down(),hud_hw*size*hud_to_overlay_x,hud_hh*size*hud_down(),slot,icon,frame,guest_to_overlay(value),0,1,icon_outline(icon)});
        ++drawn;
    }
    sample+=" wheel=Native+ "+std::to_string(drawn);
    if(!native.empty())sample+=" native("+native+")";
}
// Replace every icon on the page or none: all cells share one sprite, which
// is hidden by zeroing its scale (restored on exit). Called with the chrome
// already applied; game thread.
void apply_page_icons(const NativeLayout& layout,uint32_t obj,Snapshot& next,std::string& sample){
    auto& c=native_chrome;
    auto unhide=[&]{if(c.scale&&guest_range(c.scale,8)&&read_word(c.scale)==0&&read_word(c.scale+4)==0){write_word(c.scale,c.scale_x);write_word(c.scale+4,c.scale_y);}c.scale=0;};
    if(!api->setting_bool||!api->setting_bool(self,"weapons_hd_icons")||!layout.icon_sprite){unhide();return;}
    const auto sprite=obj+layout.icon_sprite,scale=read_word(sprite+4),origin=read_word(obj+layout.origin);
    if(!guest_range(scale,8)||!guest_range(origin,8)){unhide();sample+=" icons=native(sprite)";return;}
    unsigned refs=0;for(uint32_t off=0;off+4<=layout.size;off+=4)refs+=read_word(obj+off)==scale;
    if(refs!=1||(c.scale&&c.scale!=scale)){unhide();sample+=" icons=native(shared scale)";return;}
    float sx=guest_float(scale),sy=guest_float(scale+4);
    if(c.scale==scale&&read_word(scale)==0&&read_word(scale+4)==0){std::memcpy(&sx,&c.scale_x,4);std::memcpy(&sy,&c.scale_y,4);}
    const float ox=guest_float(origin),oy=guest_float(origin+4);
    if(!std::isfinite(sx)||!std::isfinite(sy)||sx<=0||sy<=0||sx>256||sy>256||finite_or(ox,1e9f)>1e8f||finite_or(oy,1e9f)>1e8f){unhide();sample+=" icons=native(scale)";return;}
    // Scale is a factor on the 32 px HUD icon, or (above 4) a size in pixels.
    // The sprite's position is its top-left corner (glawks's dev.90 captures:
    // icons centred on it sat half an icon up and left of the cells).
    const float hud_hw=sx<=4.f?16.f*sx:sx*.5f,hud_hh=sy<=4.f?16.f*sy:sy*.5f;
    const float hw=hud_hw*hud_to_overlay_x,hh=hud_hh*hud_down();
    if(std::any_of(layout.grids.begin(),layout.grids.end(),[](const NativeGridSpec& g){return g.meter;}))refresh_item_colours();
    std::set<int> items;std::vector<IconDraw> draws;unsigned missing=0;
    {   std::lock_guard<std::mutex> lock(runtime_icons_mutex);
        for(const auto& g:layout.grids){
            GridGeometry geo;if(!grid_geometry(g,geo)){unhide();sample+=" icons=native(grid)";return;}
            // The game's icons sit about 1 px right of the slot frames; centre
            // them across. Their height is right for the bar under them.
            float nudge=0;
            const auto slot_step=relocate(g.step),slot_base=relocate(g.base);
            if(guest_range(slot_step,8)&&guest_range(slot_base,8)&&guest_float(slot_step)==geo.isx){
                const float off=guest_float(slot_base)-(geo.ibx+hud_hw);
                if(std::isfinite(off)&&std::abs(off)<3.f)nudge=off;
            }
            for(int row=0;row<geo.rows;++row)for(int col=0;col<geo.columns;++col){
                const int index=row*geo.columns+col;
                if(index==geo.hidden[0]||index==geo.hidden[1])continue;
                const auto cell=native_cell_icon(geo.cells+10u*unsigned(index));
                if(!cell.shown)continue;
                // Custom Weapon Framework's second page puts one item in many
                // cells and gives each its own icon as the game draws it.
                if(cell.item>0&&!items.insert(cell.item).second){unhide();sample+=" icons=native(repeated item)";return;}
                const int slot=page_icon_slot(cell.icon,cell.frame);
                if(slot<0){++missing;continue;}
                uint32_t tint=cell.disabled?0x80808080u:0x60F0F0B0u;
                if(g.meter&&cell.item>0&&cell.item<128&&item_icon_colour[cell.item])tint=item_icon_colour[cell.item];
                const float gx=geo.isx*col+geo.ibx+ox+hud_hw+nudge,gy=geo.isy*row+geo.iby+oy+hud_hh;
                draws.push_back({64.f+gx*hud_to_overlay_x,gy*hud_down(),hw,hh,slot,cell.icon,cell.frame,guest_to_overlay(tint),0,1,g.meter?icon_outline(cell.icon):0u});
            }
        }
    }
    if(missing||draws.empty()){unhide();sample+=" icons=native(missing "+std::to_string(missing)+")";return;}
    if(!c.scale){c.scale=scale;c.scale_x=read_word(scale);c.scale_y=read_word(scale+4);}
    write_word(scale,0);write_word(scale+4,0);
    char hex[96];std::snprintf(hex,sizeof hex," icons=Native+ %u scale=%.3f,%.3f first=%.1f,%.1f",unsigned(draws.size()),sx,sy,draws.front().x,draws.front().y);sample+=hex;
    next.icon_draws=std::move(draws);
}
// A sprite without a resource is not drawn (its +0x40, as on Weapons).
void restore_chrome_sprite(WeaponText& part){
    if(part.field&&read_word(part.field-0x40)==part.position&&read_word(part.field)==0)write_word(part.field,part.original);
    part={};
}
bool hide_chrome_sprite(uint32_t sprite,WeaponText& part){
    const auto field=sprite+0x40,pos=read_word(sprite);
    auto resource=read_word(field);
    if(!resource&&part.field==field&&part.position==pos)resource=part.original;
    if(!guest_range(pos,8)||!page_range(resource,4)){restore_chrome_sprite(part);return false;}
    part={field,resource,pos};write_word(field,0);return true;
}
void restore_native_chrome(){
    auto& c=native_chrome;
    if(c.object){
        openrac_play_status st{};
        if(status_now(st)&&st.level==c.level&&st.loads==c.loads){
            for(const auto& cell:c.colours)if(guest_range(cell.address,4)&&read_word(cell.address)==cell.written)write_word(cell.address,cell.original);
            restore_chrome_sprite(c.rim);
            for(auto& part:c.rims)restore_chrome_sprite(part);
            if(c.gate&&guest_range(c.gate,4)&&read_word(c.gate)==float_bits(0.f))write_word(c.gate,c.gate_original);
            if(c.scale&&guest_range(c.scale,8)&&read_word(c.scale)==0&&read_word(c.scale+4)==0){write_word(c.scale,c.scale_x);write_word(c.scale+4,c.scale_y);}
            for(auto& cell:c.wheel)release_wheel_cell(cell);
        }
    }
    native_chrome={};native_chrome_sample.clear();
}
// The colour word must belong only to the sprites named here: any other
// reference in the object (an icon, the cursor, a label) refuses it.
bool colour_owned(uint32_t obj,uint32_t size,uint32_t address,const std::vector<uint32_t>& sprites){
    unsigned expected=0,seen=0;
    for(auto off:sprites)if(read_word(obj+off+0xc)==address)++expected;
    for(uint32_t off=0;off+4<=size;off+=4)if(read_word(obj+off)==address)++seen;
    return expected&&seen==expected;
}
// The page's Native+ pictures; without them the game's frame stays.
bool chrome_art_ready(View view){
    const auto ready=[](const auto& images){return std::all_of(images.begin(),images.end(),[](int i){return i>0;});};
    return view==View::gadgets?ready(gadget_images):view==View::items?ready(items_images):view==View::quick_select?ready(quick_select_images):ready(help_page_images);
}
void apply_native_chrome(View view,uint32_t obj,Snapshot& next){
    const auto* layout=native_layout(view);
    openrac_play_status st{};
    if(!layout||!status_now(st)||!guest_range(obj,layout->size)){restore_native_chrome();return;}
    if(native_chrome.object&&(native_chrome.object!=obj||native_chrome.view!=view||native_chrome.level!=st.level||native_chrome.loads!=st.loads))restore_native_chrome();
    auto& c=native_chrome;
    c.object=obj;c.view=view;c.level=st.level;c.loads=st.loads;
    std::string sample=std::string(layout->name)+" theme="+std::to_string(weapon_theme_index);
    // Window colours.
    const bool recolour=equipment_native_tint&&weapon_theme_index>0;
    for(auto off:layout->fills){
        const auto address=read_word(obj+off+0xc);
        if(!guest_range(address,4))continue;
        auto it=std::find_if(c.colours.begin(),c.colours.end(),[&](const ColourCell& x){return x.address==address;});
        const auto current=read_word(address);
        if(it!=c.colours.end()){
            if(current!=it->written)it->original=current; // the game set a new colour
        }else{
            if(!colour_owned(obj,layout->size,address,layout->fills))continue;
            c.colours.push_back({address,current,current});it=c.colours.end()-1;
        }
        auto wanted=recolour?native_chrome_colour(it->original,weapon_theme_index):it->original;
        // The page's own fill shows in the slots and text windows: as solid
        // there as the Native+ panel round them (0x80 is opaque).
        const uint32_t solid=uint32_t((weapon_panel_opacity*128+50)/100);
        if(off==layout->fills.front()&&(it->original>>24)>=0x10&&(it->original>>24)<solid)wanted=(wanted&0x00FFFFFFu)|(solid<<24);
        if(read_word(address)!=wanted)write_word(address,wanted);
        it->written=wanted;
        if(off==layout->fills.front()||wanted!=it->original){char hex[40];std::snprintf(hex,sizeof hex," %x:%08x>%08x",unsigned(off),unsigned(it->original),unsigned(wanted));sample+=hex;}
    }
    // The light rims: Native+ draws its own, and theirs showed through the
    // panels as faint second lines. The dark fills stay: icons, bars, cursor
    // and preview are drawn on them.
    unsigned rims_hidden=0;
    for(size_t i=0;i<layout->rims.size();++i){
        if(chrome_art_ready(view))rims_hidden+=hide_chrome_sprite(obj+layout->rims[i],c.rims[i]);
        else restore_chrome_sprite(c.rims[i]);
    }
    sample+=" rims hidden="+std::to_string(rims_hidden);
    // Slot frames.
    auto marks=native_slot_marks(*layout,obj,sample);
    bool hidden=false;
    if(!marks.empty()&&native_ring_image>0){
        const auto sprite=obj+layout->rim;
        if(layout->gate){
            const auto gate=read_word(sprite+0x10);
            bool shared=false;
            for(uint32_t off=0;off+4<=layout->size;off+=4)if(off!=layout->rim+0x10&&read_word(obj+off)==gate)shared=true;
            if(guest_range(gate,4)&&!shared&&(c.gate==gate||c.gate==0)){
                if(!c.gate){c.gate=gate;c.gate_original=read_word(gate);}
                if(c.gate_original!=float_bits(0.f)){write_word(gate,float_bits(0.f));hidden=true;}
            }
        }else{
            const auto field=sprite+0x40,pos=read_word(sprite);
            auto resource=read_word(field);
            if(c.rim.field==field&&c.rim.position==pos&&!resource)resource=c.rim.original;
            if(guest_range(pos,8)&&page_range(resource,4)&&(!c.rim.field||(c.rim.field==field&&c.rim.position==pos&&c.rim.original==resource))){
                c.rim={field,resource,pos};write_word(field,0);hidden=true;
            }
        }
    }
    if(!hidden){
        // Put the native frame back if it is ours to restore.
        if(c.rim.field&&read_word(c.rim.field-0x40)==c.rim.position&&read_word(c.rim.field)==0)write_word(c.rim.field,c.rim.original);
        if(c.gate&&read_word(c.gate)==float_bits(0.f))write_word(c.gate,c.gate_original);
        c.rim={};c.gate=0;marks.clear();
    }
    sample+=hidden?" frame=Native+":" frame=native";
    sample+=" slots="+std::to_string(marks.size());
    next.slot_marks=std::move(marks);
    if(view==View::quick_select)refresh_icon_outlines();else icon_outlines.clear();
    apply_page_icons(*layout,obj,next,sample);
    if(view==View::quick_select)apply_wheel_icons(obj,next,sample);
    if(sample!=native_chrome_sample){native_chrome_sample=sample;log(OPENRAC_LOG_INFO,"Native+ equipment chrome: "+sample);}
}
// The menus whose rows OpenRAC leaves to Native+ now (port_menus.h). Taken only
// while Native+ draws the page round them, so that no page is without rows.
uint32_t port_rows_taken=0,port_rows_refused=0;
bool take_port_rows(uint32_t menu){
    if(port_rows_taken==menu)return true;
    if(!menu){port_menus::take(api,self,0);port_rows_taken=0;return true;}
    if(port_rows_refused==menu||!port_menus::has_rows(api))return false;
    if(!port_menus::take(api,self,menu)){
        // Another mod has them; asked again when a page opens.
        port_rows_refused=menu;log(OPENRAC_LOG_WARN,"Native+ menu rows: refused, OpenRAC or another mod draws them");return false;
    }
    log(OPENRAC_LOG_INFO,std::string("Native+ menu rows: drawing ")+(menu==port_menus::pages?"the page's rows":"the save labels"));
    port_rows_taken=menu;return true;
}
// The title screen's main menu and Options list, while Native+ draws them.
struct TitleList{uint32_t source=0,cursor=0,copy=0;int count=0;View view=View::list;std::array<bool,16> enabled{};};
TitleList title_list;
// One of the game's questions ("Are you sure you want to quit your current
// game?") that Native+ draws: where its answers are, for the mouse.
struct QuestionAnswer{float x=0,half=0,y=0,tall=16;uint16_t button=0;};
struct Question{bool active=false;uint32_t loads=0;std::vector<QuestionAnswer> answers;};
Question question;
constexpr float question_answers_y=256;
// A long one (Challenge Mode after the last boss) gets a wide window with one
// answer to a row. The rows stand still; the window grows upwards with its text.
constexpr float question_left=76,question_right=436,question_bottom=352,question_row=26,question_step=31;
constexpr float question_row_y(size_t i,size_t count){return question_bottom-27-question_step*float(count-1-i);}
void restore_options() {
    title_list={};
    if(question.active){question={};std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.view==View::question)snapshot={};}
    {std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.title_screen)snapshot={};}
    take_port_rows(0);port_rows_refused=0;save_mouse={};
    help_list_ids.clear();help_blank_ids.clear();help_text_source=0;restore_help_sprites();restore_shell_bar();
    if(editor_source){
        editor_source=0;
        restore_native_chrome();
        restore_editor_text();
        std::lock_guard<std::mutex> lock(snapshot_mutex);
        if(snapshot.view==View::items||snapshot.view==View::quick_select||help_page_view(snapshot.view))snapshot={};
    }
    restore_gadgets();
    restore_weapons();
    const bool was=root_active||options_active||camera_active||sound_active||controls_active||toggles_active||tab_active;tab_active=false;tab_index=-1;tab_source=tab_list=tab_count=0;root_active=false;root_source=root_object=0;toggles_active=false;toggles_source=0;submenu_cursor_addr=0;submenu_rows=0;options_active=false;camera_active=false;camera_source=0;sound_active=false;sound_source=0;controls_active=false;controls_source=0;controls_sample.clear();
    virtual_selected=false;up_to_virtual=false;pad_armed=false;blocked_pad=0;mouse_pulse=0;analog_seen=false;analog_dir=0;analog_pulse=0;options_list=options_source=options_table=options_count=0;
    openrac_play_status status{};
    if(!options_panels.empty() && status_now(status) && status.loads==options_loads) {
        for(const auto& p:options_panels) {
            if(!guest_range(p.address,0x28)||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw)continue;
            const auto f=read_word(p.address+0x10);
            write_word(p.address+0x10,p.was_hidden?f|hidden_bit:f&~hidden_bit);
        }
    }
    options_panels.clear();
    {std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.view==View::native_page)snapshot={};}
    if(was){options_log("restored");std::lock_guard<std::mutex> lock(snapshot_mutex);if(snapshot.view==View::pause_root||snapshot.view==View::options||snapshot.view==View::camera||snapshot.view==View::sound||snapshot.view==View::controls||snapshot.view==View::toggles)snapshot={};}
}
uint32_t title_widget(uint32_t source,uint32_t draw);
bool title_themed();
// The title screen's page for Video, Planets and every mod's page.
bool title_mod_page(uint32_t source){
    const auto game=relocate(0x001A8BB0u);
    return page_range(source,0x130)&&guest_range(game,4)&&read_word(game)==menu_mode&&title_widget(source,0x002D3290u);
}
// Pad reports are active-low little-endian. The left stick Y is byte 5.
int native_tab_page(uint32_t source,int level);
// OpenRAC's pages for mods only take the D-pad, but the movement keys (WASD)
// are the left stick. The stick becomes D-pad presses there, as elsewhere.
bool mod_stick_wait=false;
uint16_t mod_page_stick(uint8_t* report,int size,uint32_t tick,uint16_t held){
    if(size<6)return held;
    // A stick already pushed as the page opens moves nothing until it is let
    // go, and neither does a key pressed to be bound in the keys' pages.
    if(tick-weapon_stick.tick>2){weapon_stick={};mod_stick_wait=true;}
    port_menus::Menu menu;
    if(port_menus::read(api,self,port_menus::pages,menu))
        for(const auto& row:menu.rows)if((row.label+row.value).find("press a key")!=std::string::npos)mod_stick_wait=true;
    if(mod_stick_wait){
        if(std::max(std::abs(int(report[4])-128),std::abs(int(report[5])-128))<42)mod_stick_wait=false;
        report[4]=report[5]=128;weapon_stick={};weapon_stick.seen=true;weapon_stick.tick=tick;
        return held;
    }
    const auto out=weapon_stick_input(report,size,tick,held,false);
    weapon_stick.tick=tick;
    return out;
}
void render();
void publish();
// The game's own cursor sound: its lists and grids play sound 3 of the global
// bank (snd_play_from_global_bank) when a button moves the selection. Native+
// writes the selection for the mouse, which the game does not notice.
uint32_t level_function_address(int level,const char* name);
void play_hover_sound(int level){
    if(!hover_sound||!api->function_at)return;
    const auto at=level_function_address(level,"func_002E5E58");
    void* f=at?api->function_at(at):nullptr;
    static bool reported=false;
    if(!f){if(!reported){reported=true;log(OPENRAC_LOG_WARN,"Native+ hover sound: not found on level "+std::to_string(level));}return;}
    reinterpret_cast<int32_t(*)(int32_t,int32_t,uint32_t)>(f)(3,0,0);
}
// The mouse on a page whose rows Native+ draws for OpenRAC. OpenRAC finds rows by
// the texts the game prints; with none there, a click anywhere pressed Cross on
// the selected row. Native+'s own page takes a cursor; the others only take the
// D-pad, so the selection walks to the row and a click confirms it there.
struct RowWalk{uint32_t source=0,tick=0;int total=0,target=-1,steps=0,wait=0;bool seen=false,confirm=false,click=false;uint16_t pulse=0;std::string label;};
RowWalk row_walk;
uint16_t page_rows_mouse(const openrac_input& in,int level,uint32_t source,uint16_t held){
    port_menus::Menu menu;
    // No rows: a question, or a page that OpenRAC prints itself (Planets).
    if(!port_menus::read(api,self,port_menus::pages,menu)||menu.rows.empty()){row_walk={};return held;}
    // A key being bound may be a mouse button.
    for(const auto& row:menu.rows)if((row.label+row.value).find("press a key")!=std::string::npos){row_walk={};return held;}
    auto& w=row_walk;
    if(w.source!=source||w.total!=menu.total){w={};w.source=source;w.total=menu.total;}
    if(!w.seen||w.tick!=in.tick){
        w.seen=true;w.tick=in.tick;w.pulse=0;
        w.click=(in.mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
        const bool move=in.mouse_dx!=0||in.mouse_dy!=0;
        if(w.click)claim_click(in.tick);
        else if(held)w.target=-1; // a button or a key takes over
        int selected=-1;
        for(size_t i=0;i<menu.rows.size();++i)if(menu.rows[i].selected)selected=menu.first+int(i);
        // A click under way is not redirected by the pointer moving on.
        if(w.click||(move&&!(w.target>=0&&w.confirm))){
            w.target=-1;w.confirm=w.click;
            // The rows' places are on the picture, as the pointer is.
            const float x=in.pointer_x*512.f,y=in.pointer_y*448.f;
            if(in.pointer_inside&&std::isfinite(x)&&std::isfinite(y))for(size_t i=0;i<menu.rows.size();++i){
                const auto& row=menu.rows[i];
                if(row.kind==port_menus::text_row||x<row.x||x>=row.x+row.w||y<row.y||y>=row.y+row.h)continue;
                w.target=menu.first+int(i);w.label=row.label;w.wait=0;w.steps=std::abs(w.target-selected);
                break;
            }
        }
        if(w.target>=0&&page_visible){
            if(api->ui_cursor(self,page,w.target)==w.target){
                if(w.target!=selected)play_hover_sound(level);
                if(w.confirm)w.pulse=OPENRAC_PAD_CROSS;
            }
            w.target=-1;
        }else if(w.target>=0){
            const int at=w.target-menu.first;
            if(selected<0||(at>=0&&at<int(menu.rows.size())&&menu.rows[size_t(at)].label!=w.label))w.target=-1;
            else if(selected==w.target){if(w.confirm)w.pulse=OPENRAC_PAD_CROSS;w.target=-1;}
            else if(w.wait>0)--w.wait; // the rows are those of the last frame
            else if(w.steps--<=0)w.target=-1;
            else{w.pulse=w.target<selected?OPENRAC_PAD_UP:OPENRAC_PAD_DOWN;w.wait=2;}
        }
    }
    return uint16_t((w.click?held&~OPENRAC_PAD_CROSS:held)|w.pulse);
}
// Red, green and blue on the Appearance page: the mouse sets and drags a bar,
// a held direction keeps stepping. Both save once, on release. True while the
// mouse owns the page, so its click does not also step the value.
void show_custom_rgb(uint32_t rgb){
    if(rgb==custom_rgb)return;
    set_custom_rgb(rgb);custom_unsaved=true;render();publish();
}
bool custom_colour_input(const openrac_input& in,const uint8_t* report,int size,uint16_t held){
    auto& d=colour_drag;
    if(view!=View::appearance||weapon_theme_index!=custom_theme){save_custom_rgb();d={};return false;}
    const bool mouse=(in.mouse_held&OPENRAC_MOUSE_LEFT)!=0||(in.mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
    if(d.tick==in.tick&&d.tick)return d.channel>=0||d.released;
    d.tick=in.tick;
    const auto bar=slider_span;
    const auto row_of=[](int i){return i>=0&&i<int(rows.size())&&rows[i].action==Action::custom_colour;};
    const auto value=[&]{return int(std::lround(std::clamp((pointer_base_x(in)-bar.left)/(bar.right-bar.left),0.f,1.f)*255.f));};
    if(d.channel<0&&(in.mouse_pressed&OPENRAC_MOUSE_LEFT)){
        const int target=pointer_row(in,view,native_hidden,int(rows.size()),cursor);
        const float x=pointer_base_x(in);
        if(row_of(target)&&x>=bar.left-4&&x<=bar.right+4){d.channel=rows[target].arg;api->ui_cursor(self,page,target);cursor=target;}
    }
    if(d.channel>=0){
        if(mouse){if(std::isfinite(in.pointer_x))show_custom_rgb(with_channel(custom_rgb,d.channel,value()));return true;}
        d.channel=-1;d.released=true;d.release=in.tick;save_custom_rgb();return true;
    }
    // The keyboard and mouse mod can send its confirm just after the release.
    if(d.released&&in.tick-d.release<=2)return true;
    d.released=false;
    int direction=(held&OPENRAC_PAD_RIGHT?1:0)-(held&OPENRAC_PAD_LEFT?1:0);
    if(!direction&&size>=6)direction=report[4]>=208?1:report[4]<=48?-1:0;
    cursor=api->ui_cursor(self,page,-1);
    if(!row_of(cursor))direction=0;
    if(direction!=d.direction){d.direction=direction;d.held_since=in.tick;save_custom_rgb();}
    // The page itself takes the first step; the rest follow after a moment.
    const uint32_t age=in.tick-d.held_since;
    if(direction&&age>=20&&age%3==0){
        const int channel=rows[cursor].arg;
        show_custom_rgb(with_channel(custom_rgb,channel,custom_channel(custom_rgb,channel)+direction*custom_step));
    }
    return false;
}
constexpr uint32_t save_cursor_address=0x001A7C08u; // g_save_slot_cursor
bool save_slots_listed(){
    const auto card=relocate(0x001393E0u),pause=relocate(0x001F2840u);
    return guest_range(card,0x168)&&guest_range(pause,0x168)&&read_word(card+8)==2&&
        int32_t(read_word(card+0x15C))<3&&int32_t(read_word(card+0x164))<0&&int32_t(read_word(pause+0x164))>10;
}
int save_slot_at(float x,float y){
    if(x<save_shell::slot_left||x>=save_shell::slot_right)return -1;
    for(int i=0;i<4;++i){const float top=save_shell::slot_top+save_shell::slot_step_overlay*float(i);
        if(y>=top&&y<top+save_shell::slot_height)return i;}
    return -1;
}
// The buttons for this report.
uint16_t save_mouse_input(const openrac_input& in,int level,uint16_t held){
    if(!in.pointer_inside||!std::isfinite(in.pointer_x)||!std::isfinite(in.pointer_y))return held;
    const bool click=(in.mouse_pressed&OPENRAC_MOUSE_LEFT)!=0,move=in.mouse_dx!=0||in.mouse_dy!=0;
    if(!click&&!move)return held;
    const bool fresh=!mouse_seen||mouse_tick!=in.tick;
    if(fresh){mouse_seen=true;mouse_tick=in.tick;mouse_pulse=0;mouse_page_source=editor_source;}
    const float x=64.f+in.pointer_x*384.f,y=in.pointer_y*hud_lines()*hud_down();
    if(!save_mouse.answers.empty()){
        if(!click)return held;
        constexpr uint16_t answers=click_buttons|OPENRAC_PAD_CIRCLE|OPENRAC_PAD_TRIANGLE;
        if(fresh){
            claim_click(in.tick,answers);
            for(const auto& a:save_mouse.answers)if(std::abs(x-a.x)<a.half&&std::abs(y-a.y)<16.f)mouse_pulse=a.button;
        }
        return uint16_t((held&~answers)|(mouse_page_source==editor_source?mouse_pulse:0));
    }
    const auto list=save_mouse.list,cursor=relocate(save_cursor_address);
    if(!guest_range(list,0x44)||!guest_range(cursor,4)||!save_slots_listed())return held;
    if(fresh){
        // A click beside the slots must not save over the chosen one.
        if(click)claim_click(in.tick);
        if(const int slot=save_slot_at(x,y);slot>=0){
            if(read_word(cursor)!=uint32_t(slot))play_hover_sound(level);
            write_word(cursor,uint32_t(slot));write_word(list+0x40,uint32_t(slot));
            if(click)mouse_pulse=OPENRAC_PAD_CROSS;
        }
    }
    return uint16_t((held&~(OPENRAC_PAD_UP|OPENRAC_PAD_DOWN|OPENRAC_PAD_CROSS))|(mouse_page_source==editor_source?mouse_pulse:0));
}
// The pause menu, or the title screen's menus where Native+ may draw them.
bool menu_shown(const openrac_play_status& st){return st.phase==OPENRAC_PLAY_MENU||(title_overlay&&st.phase==OPENRAC_PLAY_FRONT_END);}
// At the title, OpenRAC's keyboard and mouse presses Start together with Cross
// (Enter, a click) when the game prints fewer than three texts, taking that for
// "Press START". Native+ blanks the texts of the menus, and Start closes those,
// so it is left out there until it is let go. A controller's Start alone stays.
bool title_start_held=false;
uint16_t title_start_press(uint16_t held){
    const bool start=(held&OPENRAC_PAD_START)!=0;
    openrac_play_status st{};
    if(!start||!title_overlay||!status_now(st)||st.phase!=OPENRAC_PLAY_FRONT_END){title_start_held=false;return held;}
    if(!title_start_held&&(held&OPENRAC_PAD_CROSS)){
        const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u);
        // A page on its way in has no texts yet either. "Press START" needs it.
        title_start_held=guest_range(game,4)&&(read_word(game)==menu_mode||read_word(game)==message_mode)&&(title_shown||(title_themed()&&guest_range(state,0x1c)&&read_word(state+4)&&read_word(state+0x18)));
    }
    return title_start_held?uint16_t(held&~OPENRAC_PAD_START):held;
}
// Only intercept input on a validated Options page or our own overlay page.
void sync_options();
bool question_waiting(){
    if(!themed_pages()||!frame_registered||!overlay_registered||!original_text_lookup||!api->relocate_data||!api->memory)return false;
    const auto game=relocate(0x001A8BB0u),modal=relocate(0x001BAC80u);
    return guest_range(game,4)&&guest_range(modal,0x98)&&read_word(game)==message_mode&&read_word(modal+0x40)==9u;
}
void options_pad(void*,int port,uint8_t* report,int size) {
    // A question's first draw comes after this read of the pad, not after an
    // on_frame that has seen the question: its box is held back from here.
    if(port==0&&!question.active&&question_waiting())sync_options();
    if(port!=0||!report||size<2)return;
    uint16_t raw_held=static_cast<uint16_t>(~(uint16_t(report[0])|(uint16_t(report[1])<<8)));
    const auto* in=api->input?api->input():nullptr;
    const bool input_ok=in&&in->size>=offsetof(openrac_input,pointer_inside)+sizeof(in->pointer_inside)&&in->focused&&!in->overlay;
    const auto output=[&](uint16_t value){const uint16_t raw=~value;report[0]=uint8_t(raw);report[1]=uint8_t(raw>>8);};
    const auto state=api->relocate_data?relocate(0x001F2840u):0;
    openrac_play_status st{};
    if(const auto left=title_start_press(raw_held);left!=raw_held){raw_held=left;output(raw_held);}
    if(click_guard.active){
        if(!input_ok||in->captured||!status_now(st)||!menu_shown(st))click_guard={};
        else if(const auto leftovers=click_leftovers(*in,raw_held)){raw_held&=~leftovers;output(raw_held);}
    }
    uint16_t held=raw_held;
    const bool expanded=own_pause_row()&&extra_options&&enhanced_hub&&!default_pages();
    const bool valid=options_active&&(expanded||coloured_default())&&pad_registered&&options_list&&
       status_now(st)&&st.phase==OPENRAC_PLAY_MENU&&st.level==options_level&&st.loads==options_loads&&
       guest_range(state,0x1c)&&read_word(state+0x14)==options_source&&!read_word(state+0x18)&&
       read_word(options_list+0x2FC)==1&&read_word(options_list+0x220)==1&&
       read_word(options_list+0x2F4)==options_table&&read_word(options_list+0x1CC)==options_count&&
       (!pause_registered||read_word(options_table+20u*mods_index+4)==(options_count>option_rows()?0x7e83u:0x7e82u));
    const uint16_t vertical=OPENRAC_PAD_UP|OPENRAC_PAD_DOWN;
    if(question.active){
        // The game reads the buttons itself; only the mouse needs Native+.
        last_held=raw_held;
        if(!input_ok||in->captured||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.loads!=question.loads||!in->pointer_inside||!(in->mouse_pressed&OPENRAC_MOUSE_LEFT))return;
        constexpr uint16_t buttons=click_buttons|OPENRAC_PAD_CIRCLE|OPENRAC_PAD_TRIANGLE;
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=0;
            claim_click(in->tick,buttons);
            const float x=pointer_base_x(*in),y=(pal_height(View::question,default_pages(),false)?pal_pointer(in->pointer_y):in->pointer_y)*448.f;
            for(const auto& a:question.answers)if(std::abs(x-a.x)<a.half&&std::abs(y-a.y)<a.tall)mouse_pulse=a.button;
        }
        output(uint16_t((held&~buttons)|mouse_pulse));
        return;
    }
    if(title_list.source){
        last_held=raw_held;
        const auto& t=title_list;
        if(!input_ok||!status_now(st)||st.phase!=OPENRAC_PLAY_FRONT_END||st.loads!=options_loads||!guest_range(state,0x1c)||!read_word(state+4)||
           read_word(state+0x14)!=t.source||read_word(state+0x18)||!guest_range(t.cursor,4)||options_panels.empty()||
           !(read_word(options_panels[0].address+0x10)&hidden_bit)){weapon_stick={};return;}
        const int selected=int32_t(read_word(t.cursor));
        if(selected<0||selected>=t.count){weapon_stick={};return;}
        const auto enabled=[&](int i){return i>=0&&i<t.count&&t.enabled[size_t(i)];};
        const bool click=!in->captured&&(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
        const bool wheel=!in->captured&&in->pointer_inside&&std::isfinite(in->wheel_y)&&std::abs(in->wheel_y)>=0.5f;
        const bool move=!in->captured&&in->pointer_inside&&(in->mouse_dx!=0||in->mouse_dy!=0);
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=t.source;
            if(click)claim_click(in->tick);
            int target=-1;
            if(wheel){const int step=in->wheel_y>0?-1:1;for(int i=selected+step;i>=0&&i<t.count;i+=step)if(enabled(i)){target=i;break;}}
            else if(click||move)target=pointer_row(*in,t.view,true,t.count,selected);
            if(enabled(target)){
                if(target!=selected)play_hover_sound(st.level);
                write_word(t.cursor,uint32_t(target));if(t.copy)write_word(t.copy,uint32_t(target));
                if(click&&!wheel)mouse_pulse=OPENRAC_PAD_CROSS;
            }
        }
        if(click||wheel||move){
            if(size>=6)report[4]=report[5]=128;
            output((raw_held&~(vertical|OPENRAC_PAD_CROSS))|(mouse_page_source==t.source?mouse_pulse:0));
            return;
        }
        output(weapon_stick_input(report,size,in->tick,held,false));
        return;
    }
    if(gadgets.source){
        if(!input_ok||in->captured||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||!gadget_identity(gadgets,st)||!guest_range(state,0x1c)||!read_word(state+4)||read_word(state+0x14)!=gadgets.source||read_word(state+0x18)){weapon_stick={};return;}
        const auto obj=gadgets.object;
        if(read_word(obj+0x488)!=1||!gadget_cursor_valid(obj)){weapon_stick={};return;}
        const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0,move=in->mouse_dx!=0||in->mouse_dy!=0;
        const auto* cell=(click||move)?gadget_hit(*in):nullptr;
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=gadgets.source;
            if(cell){
                if(read_word(obj+0x48c)!=uint32_t(cell->col)||read_word(obj+0x490)!=uint32_t(cell->row)||read_word(obj+0x498)!=uint32_t(cell->mode))play_hover_sound(st.level);
                write_word(obj+0x48c,uint32_t(cell->col));write_word(obj+0x490,uint32_t(cell->row));write_word(obj+0x498,uint32_t(cell->mode));
            }
        }
        // Single owner of confirm: the built-in keyboard/mouse handler can
        // queue Cross on release (or after grid seek). Never synthesize Cross
        // here, or suppress its later report: a foot item toggles twice.
        // Preserve native prompt clicks, physical controller and keyboard input.
        // The validated hit test only positions the cursor.
        // Left stick: discrete D-pad pulses in all four directions, as Weapons.
        output(weapon_stick_input(report,size,in->tick,held,cell!=nullptr));
        return;
    }
    if(editor_source&&(save_mouse.list||!save_mouse.answers.empty())){
        last_held=raw_held;
        if(!input_ok||in->captured||!status_now(st)||!menu_shown(st)||st.level!=save_mouse.level||st.loads!=save_mouse.loads||
           !guest_range(state,0x1c)||!read_word(state+4)||read_word(state+0x14)!=editor_source||read_word(state+0x18))return;
        output(save_mouse_input(*in,st.level,held));
        return;
    }
    if(editor_source&&(native_chrome.view==View::items||native_chrome.view==View::quick_select)&&native_chrome.object){
        const auto* layout=native_layout(native_chrome.view);
        if(!layout||!input_ok||in->captured||
           !status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level!=native_chrome.level||st.loads!=native_chrome.loads||
           !guest_range(state,0x1c)||!read_word(state+4)||read_word(state+0x14)!=editor_source||read_word(state+0x18)){weapon_stick={};return;}
        const auto obj=native_chrome.object;
        // Mouse only while the native cursor is on one of the grids (not the wheel).
        const auto current=read_word(obj+layout->mode);
        const bool on_grid=std::any_of(layout->grids.begin(),layout->grids.end(),[&](const NativeGridSpec& g){return uint32_t(g.mode)==current;});
        const bool pointer=on_grid&&in->pointer_inside&&std::isfinite(in->pointer_x)&&std::isfinite(in->pointer_y);
        const bool click=pointer&&(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0,move=pointer&&(in->mouse_dx!=0||in->mouse_dy!=0);
        int mode=0,col=0,row=0;
        const bool hit=(click||move)&&native_grid_hit(*layout,obj,in->pointer_x*512.f,in->pointer_y*hud_lines(),mode,col,row);
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=editor_source;
            if(hit){
                if(read_word(obj+layout->column)!=uint32_t(col)||read_word(obj+layout->row)!=uint32_t(row)||current!=uint32_t(mode))play_hover_sound(st.level);
                write_word(obj+layout->column,uint32_t(col));write_word(obj+layout->row,uint32_t(row));write_word(obj+layout->mode,uint32_t(mode));
            }
        }
        // Left stick: discrete D-pad pulses in all four directions, as Weapons,
        // on the grids and the Quick Select wheel alike.
        output(weapon_stick_input(report,size,in->tick,held,hit));
        return;
    }
    if(weapons.source){
        if(!input_ok||in->captured||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||!weapon_identity(weapons,st)||!guest_range(state,0x1c)||!read_word(state+4)||read_word(state+0x14)!=weapons.source||read_word(state+0x18)){weapon_stick={};return;}
        const auto obj=weapons.object;
        if(read_word(obj+0x4f8)!=1||read_word(obj+0x4fc)>=4||read_word(obj+0x500)>=6){weapon_stick={};return;}
        const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0,move=in->mouse_dx!=0||in->mouse_dy!=0;
        const int target=(click||move)?weapon_hit(*in):-1;
        if(click||move){
            if(!mouse_seen||mouse_tick!=in->tick){mouse_seen=true;mouse_tick=in->tick;if(target>=0){
                if(read_word(obj+0x4fc)!=uint32_t(target%4)||read_word(obj+0x500)!=uint32_t(target/4))play_hover_sound(st.level);
                write_word(obj+0x4fc,uint32_t(target%4));write_word(obj+0x500,uint32_t(target/4));}}
            // A click in Weapons selects only. Do not turn a mouse click into
            // an equip action or let native mouse geometry move a second time.
            if(click)held&=~OPENRAC_PAD_CROSS;
        }
        // Both axes use the native D-pad path, independent of shell and shift.
        output(weapon_stick_input(report,size,in->tick,held,target>=0));
        return;
    }
    if(root_active){
        last_held=raw_held;
        // Only select within the currently validated root. No action is called
        // directly: the native confirm handler still opens the selected page.
        if(!input_ok||in->captured||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level!=options_level||st.loads!=options_loads||
           !guest_range(state,0x1c)||!read_word(state+4)||read_word(state+0x14)!=root_source||read_word(state+0x18)||
           !guest_range(root_object,0x450)||read_word(root_object+0x444)!=7||read_word(root_object+0x440)!=1||
           read_word(root_object+0x44c)!=1||options_panels.size()!=1)return;
        const auto& p=options_panels[0];
        if(!guest_range(p.address,0x28)||read_word(root_source+0xec)!=p.address||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw||!(read_word(p.address+0x10)&hidden_bit))return;
        const auto gui_addr=relocate(0x001A8CFCu),game_addr=relocate(0x001A8BB0u);
        if(!guest_range(gui_addr,4)||!guest_range(game_addr,4)||read_word(game_addr)!=3||menu_object(read_word(gui_addr),0x39140u)!=root_object)return;
        const auto selected=read_word(root_object+0x43c);
        if(selected>=7)return;
        const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
        const bool wheel=in->pointer_inside&&std::isfinite(in->wheel_y)&&std::abs(in->wheel_y)>=0.5f;
        const bool move=in->pointer_inside&&(in->mouse_dx!=0||in->mouse_dy!=0);
        const auto enabled=[&](int i){return i>=0&&i<7&&read_word(root_object+0x418+4u*uint32_t(i))==1&&(i!=6||read_word(root_object+0x448)==1);};
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=root_source;
            if(click)claim_click(in->tick);
            int target=-1;
            if(wheel){const int step=in->wheel_y>0?-1:1;for(int i=int(selected)+step;i>=0&&i<7;i+=step)if(enabled(i)){target=i;break;}}
            else if(click||move)target=pointer_row(*in,View::pause_root,true,7,int(selected));
            if(enabled(target)){
                if(uint32_t(target)!=selected)play_hover_sound(st.level);
                write_word(root_object+0x43c,uint32_t(target));
                if(click&&!wheel&&read_word(root_object+0x43c)==uint32_t(target))mouse_pulse=OPENRAC_PAD_CROSS;
            }
        }
        if(click||wheel||move){
            // Prevent the hidden native geometry or a simultaneous stick move
            // from changing selection between our hit test and confirm.
            if(size>=6)report[5]=128;
            output((raw_held&~(vertical|OPENRAC_PAD_CROSS))|(mouse_page_source==root_source?mouse_pulse:0));
        }
        return;
    }
    if(tab_active){
        last_held=raw_held;
        if(!input_ok||!status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level!=options_level||st.loads!=options_loads||
           !guest_range(state,0x1c)||read_word(state+0x14)!=tab_source||read_word(state+0x18)||!guest_range(tab_list,0x300)||
           read_word(tab_list+0x2FC)!=uint32_t(tab_index)||read_word(tab_list+0x1CC)!=tab_count||read_word(tab_list+0x220)!=1||options_panels.empty()){weapon_stick={};return;}
        for(const auto& p:options_panels)if(!guest_range(p.address,0x28)||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw||!(read_word(p.address+0x10)&hidden_bit)){weapon_stick={};return;}
        const uint32_t cursor_addr=tab_list+0x1B8+4u*uint32_t(tab_index),child_cursor=tab_list+0x228+0x50;
        const auto selected=read_word(cursor_addr);
        if(selected>=tab_count||read_word(child_cursor)!=selected){weapon_stick={};return;}
        const bool click=!in->captured&&(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
        const bool wheel=!in->captured&&in->pointer_inside&&std::isfinite(in->wheel_y)&&std::abs(in->wheel_y)>=0.5f;
        const bool move=!in->captured&&in->pointer_inside&&(in->mouse_dx!=0||in->mouse_dy!=0);
        int target=-1;
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=tab_source;
            if(click)claim_click(in->tick);
            if(wheel)target=std::clamp(int(selected)+(in->wheel_y>0?-1:1),0,int(tab_count)-1);
            else if(click||move)target=pointer_row(*in,View::options,true,int(tab_count),int(selected),true);
            if(target>=0){
                if(uint32_t(target)!=selected)play_hover_sound(st.level);
                write_word(child_cursor,uint32_t(target));write_word(cursor_addr,uint32_t(target));
                if(click&&!wheel)mouse_pulse=OPENRAC_PAD_CROSS;
            }
        }
        if(click||wheel||move){
            if(size>=6)report[4]=report[5]=128;
            output((raw_held&~(vertical|OPENRAC_PAD_CROSS))|(mouse_page_source==tab_source?mouse_pulse:0));
            return;
        }
        // Left stick: discrete D-pad pulses in all four directions, with the
        // same deadzone and repeat as Weapons.
        output(weapon_stick_input(report,size,in->tick,held,false));
        return;
    }
    // Help or Specials left native (not validated for the redraw): the stick
    // still moves like the D-pad.
    if(!valid&&input_ok&&status_now(st)&&st.phase==OPENRAC_PLAY_MENU&&guest_range(state,0x1c)&&read_word(state+4)&&!read_word(state+0x18)&&
       native_tab_page(read_word(state+0x14),st.level)>=0){
        last_held=raw_held;
        output(weapon_stick_input(report,size,in->tick,held,false));
        return;
    }
    // The mouse on OpenRAC's rows that Native+ draws: Video, the keys, mods' pages.
    if(!valid&&!asking&&port_rows_taken==port_menus::pages&&input_ok&&!in->captured&&status_now(st)&&menu_shown(st)&&
       guest_range(state,0x1c)&&read_word(state+4)&&!read_word(state+0x18)&&read_word(state+0x14)==editor_source){
        const auto out=page_rows_mouse(*in,st.level,editor_source,raw_held);
        if(out!=raw_held){raw_held=held=out;output(out);}
    }else row_walk={};
    const bool mod_stick=!valid&&input_ok&&!in->captured&&status_now(st)&&guest_range(state,0x1c)&&read_word(state+4)&&!read_word(state+0x18)&&
       (st.phase==OPENRAC_PLAY_MENU?mod_page_shown(read_word(state+0x14)):st.phase==OPENRAC_PLAY_FRONT_END&&title_mod_page(read_word(state+0x14)));
    if(mod_stick&&!page_visible){
        last_held=raw_held;
        output(mod_page_stick(report,size,in->tick,held));
        return;
    }
    if(!valid){
        last_held=raw_held;
        if(camera_active||sound_active||controls_active||toggles_active){
            const auto source=camera_active?camera_source:sound_active?sound_source:controls_active?controls_source:toggles_source;
            const auto mode=camera_active?View::camera:sound_active?View::sound:controls_active?View::controls:View::toggles;
            if(!input_ok||in->captured||!status_now(st)||!menu_shown(st)||st.level!=options_level||st.loads!=options_loads||
               !guest_range(state,0x1c)||read_word(state+0x14)!=source||read_word(state+0x18)||
               !guest_range(submenu_cursor_addr,4)||submenu_rows<1||submenu_rows>3||options_panels.size()!=1)return;
            const auto& p=options_panels[0];
            if(!guest_range(p.address,0x28)||read_word(p.address)!=p.update||read_word(p.address+4)!=p.draw||!(read_word(p.address+0x10)&hidden_bit))return;
            const auto selected=read_word(submenu_cursor_addr);
            if(selected>=unsigned(submenu_rows))return;
            if(!mouse_seen||mouse_tick!=in->tick){
                mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=source;
                const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
                const bool wheel=in->pointer_inside&&std::isfinite(in->wheel_y)&&std::abs(in->wheel_y)>=0.5f;
                int target=-1;
                if(wheel)target=std::clamp(int(selected)+(in->wheel_y>0?-1:1),0,submenu_rows-1);
                else if(click||in->mouse_dx!=0||in->mouse_dy!=0)target=pointer_row(*in,mode,true,submenu_rows,int(selected));
                if(click)claim_click(in->tick);
                if(target>=0){
                    if(uint32_t(target)!=selected)play_hover_sound(st.level);
                    write_word(submenu_cursor_addr,uint32_t(target));
                    if(click&&!wheel&&(!sound_active||target==2))mouse_pulse=OPENRAC_PAD_CROSS;
                }
            }
            if((in->mouse_pressed&OPENRAC_MOUSE_LEFT)||in->wheel_y!=0||in->mouse_dx!=0||in->mouse_dy!=0){
                output((raw_held&~(vertical|OPENRAC_PAD_CROSS))|(mouse_page_source==source?mouse_pulse:0));
            }
            return;
        }
        // Our own SDK page: use its cursor API rather than any guest writes.
        const auto stick_presses=[&]{
            if(!mod_stick)return;
            auto moved=mod_page_stick(report,size,in->tick,raw_held);
            // A colour slider repeats by itself (custom_colour_input).
            const int at=api->ui_cursor(self,page,-1);
            if(st.phase==OPENRAC_PLAY_MENU&&weapon_stick.since!=in->tick&&at>=0&&at<int(rows.size())&&rows[at].action==Action::custom_colour)
                moved=uint16_t(raw_held|(moved&(OPENRAC_PAD_UP|OPENRAC_PAD_DOWN)));
            raw_held=moved;output(raw_held);
        };
        if(!custom_renderer||native_font_test||!overlay_registered||asking)stick_presses();
        if(!page_visible||!custom_renderer||native_font_test||!overlay_registered||asking||!input_ok||in->captured)return;
        if(!status_now(st))return;
        // At the title the rows are OpenRAC's: page_rows_mouse has the mouse.
        if(st.phase!=OPENRAC_PLAY_MENU){stick_presses();return;}
        if(custom_colour_input(*in,report,size,raw_held)){output(raw_held&~(vertical|OPENRAC_PAD_CROSS|OPENRAC_PAD_LEFT|OPENRAC_PAD_RIGHT));return;}
        stick_presses();
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=0;
            const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
            if(click)claim_click(in->tick);
            if(click||in->mouse_dx!=0||in->mouse_dy!=0){
                const int target=pointer_row(*in,view,native_hidden,static_cast<int>(rows.size()),cursor);
                if(target>=0&&rows[target].kind!=OPENRAC_UI_TEXT){
                    const int before=api->ui_cursor(self,page,-1);
                    if(api->ui_cursor(self,page,target)==target&&before!=target)play_hover_sound(st.level);
                    if(click&&api->ui_cursor(self,page,-1)==target)mouse_pulse=OPENRAC_PAD_CROSS;
                }
            }
        }
        if(in->mouse_pressed&OPENRAC_MOUSE_LEFT)output((raw_held&~(vertical|OPENRAC_PAD_CROSS))|(mouse_page_source==0?mouse_pulse:0));
        return;
    }
    uint32_t native=read_word(options_list+0x1BC);
    if(native>=options_count){last_held=raw_held;return;}
    // Translate stick deflection into discrete D-pad pulses, with a deadzone,
    // a release tick and controlled repeat. Neutralise the original Y input
    // so native analog navigation cannot skip the virtual row independently.
    if(size>=6&&input_ok){
        const int dir=report[5]<72?-1:report[5]>183?1:0;
        report[5]=128;
        if(!analog_seen||analog_tick!=in->tick){
            analog_seen=true;analog_tick=in->tick;analog_pulse=0;
            if(dir!=analog_dir){analog_dir=dir;analog_since=in->tick;if(dir)analog_pulse=dir<0?OPENRAC_PAD_UP:OPENRAC_PAD_DOWN;}
            else if(dir){const uint32_t elapsed=in->tick-analog_since;if(elapsed>=20&&(elapsed-20)%7==0)analog_pulse=dir<0?OPENRAC_PAD_UP:OPENRAC_PAD_DOWN;}
        }
        if(!(held&vertical))held|=analog_pulse;
    }
    // Mouse hover/click follows the overlay hitboxes, not the hidden native
    // text geometry. Both game cursor copies must agree before writing.
    if(input_ok&&!in->captured&&(in->pointer_inside||(in->mouse_pressed&OPENRAC_MOUSE_LEFT))){
        if(!mouse_seen||mouse_tick!=in->tick){
            mouse_seen=true;mouse_tick=in->tick;mouse_pulse=0;mouse_page_source=options_source;
            const bool click=(in->mouse_pressed&OPENRAC_MOUSE_LEFT)!=0;
            const bool wheel=in->pointer_inside&&std::isfinite(in->wheel_y)&&std::abs(in->wheel_y)>=0.5f;
            if(click)claim_click(in->tick);
            const int selected=int(native)+(expanded&&(native>mods_index||virtual_selected)?1:0);
            const int displayed_count=int(options_count)+int(expanded);
            int target=-1;
            if(wheel)target=std::clamp(selected+(in->wheel_y>0?-1:1),0,displayed_count-1);
            else if(click||in->mouse_dx!=0||in->mouse_dy!=0)target=pointer_row(*in,View::options,true,displayed_count,selected);
            const uint32_t child_cursor=options_list+0x228+0x50;
            if(target>=0&&guest_range(child_cursor,4)&&read_word(child_cursor)==native){
                const bool virt=expanded&&target==int(mods_index)+1;
                const uint32_t carrier=expanded&&target>int(mods_index)?uint32_t(target-1):uint32_t(target);
                if(carrier<options_count){
                    if(target!=selected)play_hover_sound(st.level);
                    write_word(child_cursor,carrier);write_word(options_list+0x1BC,carrier);native=carrier;
                    virtual_selected=virt;up_to_virtual=false;blocked_pad=0;config_pending=false;
                    if(click&&!wheel)mouse_pulse=OPENRAC_PAD_CROSS;
                }
            }
        }
        if((in->mouse_pressed&OPENRAC_MOUSE_LEFT)||in->wheel_y!=0||in->mouse_dx!=0||in->mouse_dy!=0){
            held &= ~(vertical|OPENRAC_PAD_CROSS);
            if(mouse_page_source==options_source)held|=mouse_pulse;
        }
    }
    if(!expanded){last_held=held;output(held);return;}
    const uint16_t edge=held&~last_held;last_held=held;
    if(!pad_armed){if(!(held&(vertical|OPENRAC_PAD_CROSS)))pad_armed=true;output(held&~(vertical|OPENRAC_PAD_CROSS));return;}
    blocked_pad &= held;
    if(native!=mods_index){if(virtual_selected&&(held&OPENRAC_PAD_CROSS))blocked_pad|=OPENRAC_PAD_CROSS;virtual_selected=false;}
    if(held&OPENRAC_PAD_TRIANGLE){virtual_selected=false;config_pending=false;up_to_virtual=false;}
    else if((edge&vertical)&&!(held&OPENRAC_PAD_CROSS)&&((held&vertical)==OPENRAC_PAD_UP||(held&vertical)==OPENRAC_PAD_DOWN)) {
        config_pending=false;up_to_virtual=false;
        if(native==mods_index){
            if(!virtual_selected&&(edge&OPENRAC_PAD_DOWN)){virtual_selected=true;blocked_pad|=OPENRAC_PAD_DOWN;}
            else if(virtual_selected&&(edge&OPENRAC_PAD_UP)){virtual_selected=false;blocked_pad|=OPENRAC_PAD_UP;}
            else if(virtual_selected&&(edge&OPENRAC_PAD_DOWN))virtual_selected=false;
        }else if(native==mods_index+1&&(edge&OPENRAC_PAD_UP))up_to_virtual=true;
    }
    if(edge&OPENRAC_PAD_CROSS){
        config_pending=virtual_selected&&native==mods_index&&!(held&(vertical|OPENRAC_PAD_TRIANGLE));config_age=0;
        if(config_pending)log(OPENRAC_LOG_INFO,"Native+ virtual Options: select configuration");
        else if(virtual_selected&&(held&vertical))blocked_pad|=OPENRAC_PAD_CROSS|vertical;
    }
    output(held&~blocked_pad);
}
// The original NTSC-U g_menu_page_options symbol is D_00259328.
// OpenRAC relocates executable globals to the loaded level's program. Keep
// the previously observed level-1 address as an additional exact identity.
uint32_t native_options_page(int level) {
    if(level==1)return disc->options_page;
    if(level<0||!api->relocate_data)return 0;
    const auto a=relocate(0x00259328u);
    return guest_range(a,0x124)?a:0;
}
void probe_menu(const openrac_play_status& st,uint32_t source,uint32_t list) {
    if(st.level!=observed_level||st.loads!=observed_loads){observed_pages.clear();observed_level=st.level;observed_loads=st.loads;}
    if(!page_range(source,0x124)||observed_pages.size()>=64||std::find(observed_pages.begin(),observed_pages.end(),source)!=observed_pages.end())return;
    observed_pages.push_back(source);
    std::string msg="level="+std::to_string(st.level)+" source="+std::to_string(source)+" expected_options="+std::to_string(native_options_page(st.level));
    if(guest_range(list,0x300)){
        const auto table=read_word(list+0x2f4),count=read_word(list+0x1cc);
        const auto links=options_links(table,count);
        msg+=" tab="+std::to_string(read_word(list+0x2FC))+" rows="+std::to_string(count)+" enabled="+std::to_string(read_word(list+0x220))+" table="+std::to_string(table)+" linked_parent="+std::to_string(links.parent);
        if(option_count(count)&&page_range(table,20u*(count+1)))for(unsigned i=0;i<count;++i){const auto child=read_word(table+20u*i+12);msg+=" row"+std::to_string(i)+"="+std::to_string(read_word(table+20u*i+4))+"/"+std::to_string(read_word(table+20u*i+8))+"/"+std::to_string(child)+"/"+std::to_string(page_range(child,0x130)?read_word(child+0xe0):0);}
    }
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xEC+4*i);if(guest_range(w,0x28))msg+=" slot="+std::to_string(i)+":"+std::to_string(w)+"/"+std::to_string(read_word(w))+"/"+std::to_string(read_word(w+4))+"/"+std::to_string(read_word(w+0x10));}
    log(OPENRAC_LOG_INFO,"Native+ menu survey: "+msg);
}
// Restyle the actual vanilla Camera page, keeping its original controls.
// Identify it through the live Options table, not by the last selected label.
bool sync_camera(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count) {
    if(table!=validated_options_table||st.loads!=validated_options_loads||st.level!=validated_options_level||!option_count(count)||!page_range(table,20u*(count+1))||!option_destination(table,count,disc_text(0x2d98),source)||!guest_range(source,0x124))return false;
    const auto object=menu_object(gui,0x3D060u);
    if(!guest_range(object,0x2AC))return false;
    const auto selected=read_word(object+0x2A8),vertical=read_word(exe_address(0x001A7BA4u)),horizontal=read_word(exe_address(0x001A7BA8u)),speed=read_word(exe_address(0x001A7BACu));
    if(selected>2||vertical>1||horizontal>1||speed>2)return false;
    std::vector<HiddenPanel> found;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xEC+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        const bool named=game_function("func_0033C590")&&game_function("func_0033C738")&&api->function_at(u)==game_function("func_0033C590")&&api->function_at(d)==game_function("func_0033C738");
        const bool observed=st.level==1&&w==exe_address(0x001AB400u)&&u==camera_update()&&d==camera_update()+camera_draw_delta();
        const auto links=options_links(table,count);
        const bool linked=links.camera!=0&&links.camera==source;
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||(!named&&!observed&&!linked)||f>0xffffu)return false;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(found.size()!=1)return false;
    if(camera_active){if(options_loads!=st.loads||options_level!=st.level||camera_source!=source||options_panels.size()!=1||options_panels[0].address!=found[0].address||options_panels[0].update!=found[0].update||options_panels[0].draw!=found[0].draw)return false;}
    else {restore_options();options_panels=std::move(found);options_loads=st.loads;options_level=st.level;camera_active=true;camera_source=source;options_log("Camera overlay active level="+std::to_string(st.level));}
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    submenu_cursor_addr=object+0x2A8;submenu_rows=3;
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::camera;next.title=say("Camera");next.hint="Camera settings";next.cursor=static_cast<int>(selected);
    auto add=[&](const char* label,std::string value){Row r{};r.label=label;r.kind=OPENRAC_UI_BUTTON;r.value=std::move(value);next.rows.push_back(std::move(r));};
    add("Up / Down",vertical?"Inverted":"Normal");add("Left / Right",horizontal?"Inverted":"Normal");add("Rotation speed",std::to_string(speed+1)+" / 3");
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// Original audio menu uses the resident GUI + 0x3D5C0 and a three-row cursor
// at +0x2A8 (0029BCC8.c, 0033D028-g8.c). The game changes the settings,
// updates mixer groups, and persists them; this adapter only reads them.
bool sync_sound(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count) {
    if(table!=validated_options_table||st.loads!=validated_options_loads||st.level!=validated_options_level||
       !option_count(count)||!page_range(table,20u*(count+1))||!guest_range(source,0x130)||
       !option_destination(table,count,disc_text(0x2d97),source))return false;
    const auto links=options_links(table,count);
    // Require the known Options parent and an original, distinct Sound page.
    if(!links.parent||source==links.camera||source==links.parent||read_word(source+0xe0)!=links.parent)return false;
    const auto object=menu_object(gui,0x3D5C0u);
    if(!guest_range(object,0x340))return false;
    const auto selected=read_word(object+0x2A8),mode=read_word(exe_address(0x001A7B98u)),music=read_word(exe_address(0x001A7B9Cu)),effects=read_word(exe_address(0x001A7BA0u));
    if(selected>2||mode>1||music>1024||effects>1024)return false;
    std::vector<HiddenPanel> found;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xec+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu)return false;
        // Never hide a Camera clone (including Video or another mod's page).
        for(unsigned j=0;j<14;++j)if(read_word(links.camera+0xec+4*j)==w)return false;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(found.size()!=1)return false;
    if(sound_active){if(options_loads!=st.loads||options_level!=st.level||sound_source!=source||options_panels.size()!=1||options_panels[0].address!=found[0].address||options_panels[0].update!=found[0].update||options_panels[0].draw!=found[0].draw)return false;}
    else {restore_options();options_panels=std::move(found);options_loads=st.loads;options_level=st.level;sound_active=true;sound_source=source;options_log("Sound overlay active level="+std::to_string(st.level));}
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    submenu_cursor_addr=object+0x2A8;submenu_rows=3;
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::sound;next.title=say("Sound");next.hint="Audio settings";next.cursor=static_cast<int>(selected);
    auto add=[&](const char* label,std::string value){Row r{};r.label=label;r.kind=OPENRAC_UI_BUTTON;r.value=std::move(value);next.rows.push_back(std::move(r));};
    auto percent=[](uint32_t v){return std::to_string((v*100u+512u)/1024u)+"%";};
    add("Sound effects",percent(effects));add("Music volume",percent(music));add("Playback mode",(mode!=0)!=pal_disc?"Mono":"Stereo");
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// Controls uses two_toggle_b (0029C6B0 / 0029C680), GUI+0x3CDB0.
// two_toggle_a at +0x3D310 reads unrelated flags and never tracks this page.
// 0033D970.c draws vibration from 0x1A7BB2 and quick-select pause from 0x1A7BB3.
bool sync_controls(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count) {
    if(table!=validated_options_table||st.loads!=validated_options_loads||st.level!=validated_options_level||
       !option_count(count)||!page_range(table,20u*(count+1))||!guest_range(source,0x130)||
       !option_destination(table,count,disc_text(0x2d61),source))return false;
    const auto links=options_links(table,count);
    // Require the known Options parent and an original, distinct Controls page.
    if(!links.parent||source==links.camera||source==links.parent||read_word(source+0xe0)!=links.parent)return false;
    const auto object=menu_object(gui,0x3CDB0u);
    if(!guest_range(object,0x2b0))return false;
    const auto selected=read_word(object+0x2A8);
    // Resolve each byte independently in the currently loaded program. The
    // executable addresses are not necessarily adjacent after relocation.
    const auto pause_addr=relocate(0x001A7BB3u);
    const auto vibration_addr=relocate(0x001A7BB2u);
    if(!guest_range(pause_addr&~3u,4)||!guest_range(vibration_addr&~3u,4)||pause_addr==vibration_addr)return false;
    const auto pause=uint32_t(api->memory[pause_addr]);
    const auto vibration=uint32_t(api->memory[vibration_addr]);
    if(selected>1||pause>1||vibration>1)return false;
    std::vector<HiddenPanel> found;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xec+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu)return false;
        // Never hide a Camera clone (including Video or another mod's page).
        for(unsigned j=0;j<14;++j)if(read_word(links.camera+0xec+4*j)==w)return false;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(found.size()!=1)return false;
    if(controls_active){if(options_loads!=st.loads||options_level!=st.level||controls_source!=source||options_panels.size()!=1||options_panels[0].address!=found[0].address||options_panels[0].update!=found[0].update||options_panels[0].draw!=found[0].draw)return false;}
    else {restore_options();options_panels=std::move(found);options_loads=st.loads;options_level=st.level;controls_active=true;controls_source=source;options_log("Controls overlay active level="+std::to_string(st.level));}
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    const std::string sample="level="+std::to_string(st.level)+" cursor="+std::to_string(selected)+
        " vibration@"+std::to_string(vibration_addr)+"="+std::to_string(vibration)+
        " pause@"+std::to_string(pause_addr)+"="+std::to_string(pause)+
        " raw="+std::to_string(api->memory[exe_address(0x001A7BB2u)])+"/"+std::to_string(api->memory[exe_address(0x001A7BB3u)]);
    if(sample!=controls_sample){controls_sample=sample;log(OPENRAC_LOG_INFO,"Native+ Controls state: "+sample);}
    submenu_cursor_addr=object+0x2A8;submenu_rows=2;
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::controls;next.title=say("Controls");next.hint="Controller settings";next.cursor=static_cast<int>(selected);
    auto add=[&](const char* label,std::string value){Row r{};r.label=label;r.kind=OPENRAC_UI_BUTTON;r.value=std::move(value);next.rows.push_back(std::move(r));};
    add("Vibration",vibration?"On":"Off");add("Quick Select Pause",pause?"On":"Off");
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// HelpDesk and Subtitles use distinct level-widget wrappers, not the
// executable menu_page_update/draw entry points. Identify the exact child
// of the validated Options table and verify the observed callback layout.
bool sync_toggles(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count){
    if(table!=validated_options_table||st.loads!=validated_options_loads||st.level!=validated_options_level||
       !option_count(count)||!page_range(table,20u*(count+1))||!guest_range(source,0x130))return false;
    const auto links=options_links(table,count);
    if(!links.parent||source==links.camera||source==links.parent||read_word(source+0xe0)!=links.parent)return false;
    const bool help=option_destination(table,count,disc_text(0x2d93),source);
    const bool subtitles=option_destination(table,count,disc_text(0x2d99),source);
    if(help==subtitles)return false;
    std::vector<HiddenPanel> found;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xec+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu)return false;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(found.size()!=1)return false;
    // Level 19 log: Camera update 0x34A178; HelpDesk 0x34A2E8/0x34A370;
    // Subtitles 0x34A3A0/0x34A428. Relative to Camera, allow the same
    // layout to move with the level program; unfamiliar layouts stay native.
    uint32_t camera_widget=0;
    for(unsigned j=0;j<14;++j){const auto w=read_word(links.camera+0xec+4*j);if(w)camera_widget=w;}
    if(!guest_range(camera_widget,0x28)||camera_widget==found[0].address)return false;
    const auto base=read_word(camera_widget);
    const auto delta=camera_draw_delta()+(help?0x30u:0xE8u);
    if(!guest_range(base,4)||found[0].update!=base+delta||found[0].draw!=found[0].update+0x88u)return false;
    const bool two=help;
    const uint32_t object=menu_object(gui,two?0x3D310u:0x3D900u);
    if(!guest_range(object,0x2b0))return false;
    const auto selected=read_word(object+0x2A8);
    const int n=two?2:1;
    if(selected>=unsigned(n))return false;
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::toggles;
    next.title=say(help?"HelpDesk":"Subtitles");next.help_desk=help;next.hint=help?"HelpDesk settings":"Subtitle settings";next.cursor=int(selected);
    for(int i=0;i<n;++i){
        const auto addr=relocate(two?(i?0x001A7B94u:0x001A7B95u):0x001A7B96u);
        if(!guest_range(addr&~3u,4)||api->memory[addr]>1)return false;
        const char* label=two?(i?"Voice":"Text"):"Subtitles";
        Row r{};r.label=label;r.kind=OPENRAC_UI_BUTTON;r.value=api->memory[addr]?"On":"Off";next.rows.push_back(std::move(r));
    }
    if(toggles_active){if(options_loads!=st.loads||options_level!=st.level||toggles_source!=source||options_panels.size()!=1||options_panels[0].address!=found[0].address||options_panels[0].update!=found[0].update||options_panels[0].draw!=found[0].draw)return false;}
    else{restore_options();if(found[0].was_hidden)return false;options_panels=std::move(found);options_loads=st.loads;options_level=st.level;toggles_active=true;toggles_source=source;options_log(next.title+" overlay active level="+std::to_string(st.level));}
    submenu_cursor_addr=object+0x2A8;submenu_rows=n;
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
uint32_t surveyed_submenu=0,surveyed_loads=0;
int surveyed_level=-1;
void survey_submenu(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count){
    if(table!=validated_options_table||st.loads!=validated_options_loads||st.level!=validated_options_level||!page_range(table,20u*(count+1))||!page_range(source,0x130))return;
    const auto links=options_links(table,count);if(!links.parent||read_word(source+0xe0)!=links.parent)return;
    const char* title=nullptr;unsigned row=0;
    for(const auto& known:game_rows){
        if(!option_destination(table,count,disc_text(known.text),source))continue;
        row=(option_entry(table,count,disc_text(known.text),3)-table)/20;
        title=known.label;
        break;
    }
    if(!title)return;
    if(surveyed_submenu==source&&surveyed_loads==st.loads&&surveyed_level==st.level)return;
    surveyed_submenu=source;surveyed_loads=st.loads;surveyed_level=st.level;
    std::string msg=std::string(title)+" level="+std::to_string(st.level)+" page="+std::to_string(source)+" row_id="+std::to_string(read_word(table+20u*row+4))+" parent="+std::to_string(links.parent)+" gui="+std::to_string(gui);
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xec+4*i);if(guest_range(w,0x28))msg+=" slot="+std::to_string(i)+":"+std::to_string(w)+"/"+std::to_string(read_word(w))+"/"+std::to_string(read_word(w+4))+"/"+std::to_string(read_word(w+0x10));}
    if(read_word(table+20u*row+4)==disc_text(0x2d97)){const auto o=menu_object(gui,0x3d5c0u);if(guest_range(o,0x340))msg+=" audio_cursor="+std::to_string(read_word(o+0x2a8))+" mode="+std::to_string(read_word(exe_address(0x001a7b98u)))+" music="+std::to_string(read_word(exe_address(0x001a7b9cu)))+" effects="+std::to_string(read_word(exe_address(0x001a7ba0u)));}
    log(OPENRAC_LOG_INFO,"Native+ submenu survey: "+msg);
}
// Root list: ConfigureMenuChoiceList / UpdateMenuChoiceListWidgets.
// All four observed layouts have identical callback spacing (draw +0x138).
// The original g_menu_page_options symbol actually resolves to the root
// on levels 18, 19 and 20, despite its misleading name. Validate the
// live root object and callback shape in addition to the page identity.
// In another language: the name the game's own list has for the row.
std::string root_label(uint32_t object,unsigned row,const char* english){
    std::string label;
    if(disc_words&&weapon_text(read_word(object+0x218u+0x48u*row+0x40u),48,label)&&!label.empty())return label;
    return say(english);
}
bool sync_root(const openrac_play_status& st,uint32_t source,uint32_t gui,const OptionsLinks& links){
    if(!guest_range(source,0x130)||!guest_range(gui,0x39590u))return false;
    struct RootSignature{int level;uint32_t page,update,draw;};
    constexpr RootSignature signatures[]={{1,0x282f78u,0x33c920u,0x33ca58u},{18,0x28b5a8u,0x362850u,0x362988u},{19,0x284f88u,0x344578u,0x3446b0u},{20,0x28d088u,0x35c5c8u,0x35c700u}};
    const RootSignature other_signature{1,disc->root_page,disc->root_update,disc->root_draw};
    const RootSignature* observed=nullptr;
    if(!first_disc()){if(st.level==other_signature.level&&source==other_signature.page)observed=&other_signature;}
    else for(const auto& sig:signatures)if(st.level==sig.level&&source==sig.page)observed=&sig;
    const bool known=observed!=nullptr;
    const bool linked=links.parent&&guest_range(links.parent,0x130)&&read_word(links.parent+0xe0)==source;
    const bool relocated=source!=links.parent&&source==relocate(0x00259328u);
    if(!known&&!linked&&!relocated)return false;
    const auto object=menu_object(gui,0x39140u);
    const auto count=read_word(object+0x444),selected=read_word(object+0x43c),enabled=read_word(object+0x440),special=read_word(object+0x448),mode=read_word(object+0x44c);
    std::vector<HiddenPanel> found;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xec+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu)return false;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(found.size()!=1||read_word(source+0xec)!=found[0].address)return false;
    const auto& w=found[0];
    const bool exact=observed&&w.update==observed->update&&w.draw==observed->draw;
    // Relocated page identity plus a single slot-zero widget and the root
    // callback shape is sufficient even before Options has been opened.
    const bool relocated_shape=relocated&&!known&&w.draw==w.update+0x138u;
    bool relative=false;
    if(linked&&guest_range(links.camera,0x130))for(unsigned i=0;i<14;++i){const auto c=read_word(links.camera+0xec+4*i);if(guest_range(c,0x28)&&read_word(c)==w.update+disc->root_to_camera&&read_word(c+4)==read_word(c)+camera_draw_delta())relative=true;}
    std::string sample="level="+std::to_string(st.level)+" page="+std::to_string(source)+" widget="+std::to_string(w.address)+" callbacks="+std::to_string(w.update)+"/"+std::to_string(w.draw)+" object="+std::to_string(object)+" count="+std::to_string(count)+" cursor="+std::to_string(selected)+" enabled="+std::to_string(enabled)+" special="+std::to_string(special)+" mode="+std::to_string(mode)+" flags=";
    bool flags_ok=true;std::array<uint32_t,7> flags{};
    for(unsigned i=0;i<7;++i){flags[i]=read_word(object+0x418+4*i);flags_ok&=flags[i]<=1;sample+=std::to_string(flags[i]);}
    if(sample!=root_sample){root_sample=sample;log(OPENRAC_LOG_INFO,"Native+ root state: "+sample);}
    // Restrict to the observed full list; special-context 2/3/5-row lists stay native.
    if((!exact&&!relative&&!relocated_shape)||w.draw!=w.update+0x138u||count!=7||selected>=7||enabled!=1||special>1||mode!=1||!flags_ok||!flags[selected]){
        const auto reason="identity="+std::to_string(exact)+"/"+std::to_string(relative)+"/"+std::to_string(relocated_shape)+" level="+std::to_string(st.level);
        if(reason!=root_rejection){root_rejection=reason;log(OPENRAC_LOG_INFO,"Native+ root fallback: "+reason);}
        return false;
    }
    root_rejection.clear();
    if(root_active){if(root_source!=source||root_object!=object||options_loads!=st.loads||options_level!=st.level||options_panels.size()!=1||options_panels[0].address!=w.address||options_panels[0].update!=w.update||options_panels[0].draw!=w.draw)return false;}
    else{restore_options();if(w.was_hidden)return false;options_panels=std::move(found);options_loads=st.loads;options_level=st.level;root_active=true;root_source=source;root_object=object;root_sample=sample;log(OPENRAC_LOG_INFO,"Native+ root overlay active level="+std::to_string(st.level)+" identity="+(exact?"observed":relative?"linked":"relocated"));}
    Snapshot next=menu_snapshot();next.visible=true;next.transparent=true;next.typeface=overlay_typeface;next.view=View::pause_root;next.title="PAUSED";next.cursor=int(selected);
    constexpr const char* labels[]={"Weapons","Gadgets","Quick Select","Items","Help","Options","Special"};
    for(unsigned i=0;i<7;++i){Row r{};r.label=root_label(object,i,labels[i]);r.kind=flags[i]&&(i!=6||special)?OPENRAC_UI_BUTTON:OPENRAC_UI_TEXT;next.rows.push_back(std::move(r));}
    write_word(options_panels[0].address+0x10,read_word(options_panels[0].address+0x10)|hidden_bit);
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
bool sync_weapons(const openrac_play_status& st,uint32_t source,uint32_t gui){
    if(!overhaul_weapons||!guest_range(source,0x130)||!guest_range(gui,0x39a94))return false;
    const auto obj=menu_object(gui,0x39590u),widget=read_word(source+0xf4),preview=read_word(source+0x114);
    if(!guest_range(widget,0x28)||!guest_range(preview,0x28)||widget==preview)return false;
    for(unsigned i=0;i<14;++i)if(i!=2&&i!=10&&read_word(source+0xec+4*i))return false;
    const auto u=read_word(widget),d=read_word(widget+4),pu=read_word(preview),pd=read_word(preview+4);
    if(!guest_range(u,4)||!guest_range(d,4)||!guest_range(pu,4)||!guest_range(pd,4)||!api->function_at(u)||!api->function_at(d)||!api->function_at(pu)||!api->function_at(pd)||d!=u+0x170u||pd!=pu+0x680u)return false;
    // Levels 1 and 16 have the same root -> Weapons descriptor and callback
    // spacing. Require the linked parent AND the unique slot-2/10 shape.
    const auto parent=read_word(source+0xe0);
    const auto report="level="+std::to_string(st.level)+" page="+std::to_string(source)+" parent="+std::to_string(parent)+" grid="+std::to_string(obj)+" cursor="+std::to_string(read_word(obj+0x4fc))+"/"+std::to_string(read_word(obj+0x500))+" enabled="+std::to_string(read_word(obj+0x4f8));
    const auto reject=[&](const std::string& reason){const auto msg=report+" reason="+reason;if(msg!=weapons_probe_sample){weapons_probe_sample=msg;log(OPENRAC_LOG_INFO,"Native+ Weapons fallback: "+msg);}return false;};
    if(!guest_range(parent,0x130)||source!=parent+0xa18u)return reject("root parent");
    const auto rw=read_word(parent+0xec);
    if(!guest_range(rw,0x28)||read_word(rw)+0x168u!=u||read_word(rw+4)!=read_word(rw)+0x138u)return reject("root callback");
    for(unsigned i=1;i<14;++i)if(read_word(parent+0xec+4*i))return false;
    if((read_word(widget+0x10)&hidden_bit)||read_word(obj+0x4f8)!=1||read_word(obj+0x4fc)>=4||read_word(obj+0x500)>=6)return reject("grid fields");
    WeaponsState candidate;candidate.source=source;candidate.object=obj;candidate.widget=widget;candidate.update=u;candidate.draw=d;candidate.preview=preview;candidate.preview_update=pu;candidate.preview_draw=pd;candidate.loads=st.loads;candidate.level=st.level;
    if(weapons.source&&!weapon_identity(weapons,st))restore_weapons();
    const bool existing=weapons.source==source;
    if(!existing)restore_options();
    constexpr uint32_t offsets[]={0x210,0x258,0x2a0};
    std::array<std::string,3> lines;
    std::string sample="level="+std::to_string(st.level)+" page="+std::to_string(source)+" parent="+std::to_string(parent)+" cursor="+std::to_string(read_word(obj+0x4fc))+"/"+std::to_string(read_word(obj+0x500));
    for(unsigned i=0;i<3;++i){
        const auto label=obj+offsets[i],field=label+0x40u,pos=read_word(label);
        uint32_t original=read_word(field);
        if(existing&&!original&&weapons.labels[i].field==field&&weapons.labels[i].position==pos)original=weapons.labels[i].original;
        if(!guest_range(pos,8)||!std::isfinite(guest_float(pos))||!std::isfinite(guest_float(pos+4))||read_word(label+0x44)>2||!original||(i==1&&original!=guest_address(obj+0x4a0u))||(i==2&&original!=guest_address(obj+0x4b8u))||!weapon_text(original,i==1?size_t(disc->weapon_text):i==2?68:40,lines[i]))return reject("label "+std::to_string(i)+" pointer="+std::to_string(original)+" position="+std::to_string(pos)+" align="+std::to_string(read_word(label+0x44)));
        candidate.labels[i]={field,original,pos};
        find_label_gate(label,candidate.labels[i],existing?weapons.labels[i]:WeaponText{});
        sample+=" label"+std::to_string(i)+"="+lines[i]+"@"+std::to_string(guest_float(pos))+","+std::to_string(guest_float(pos+4));
    }
    if(!disc_words&&lines[0]!="Weapons"&&lines[0]!="WEAPONS")return reject("title="+lines[0]); // an unknown title remains fully native
    Snapshot next=menu_snapshot();next.visible=true;next.transparent=true;next.typeface=overlay_typeface;next.view=View::weapons;next.title=lines[0];next.hint=lines[1];next.version=lines[2];next.cursor=int(read_word(obj+0x4fc)+4*read_word(obj+0x500));
    next.weapons_shell=custom_weapons_shell&&(!custom_weapon_classic||classic_ready())&&capture_weapon_shell(candidate,weapons,existing);
    next.weapons_classic=next.weapons_shell&&custom_weapon_classic;
    if(!next.weapons_shell&&existing)restore_weapon_shell(weapons);
    if(!custom_weapons_shell)weapon_shell_status.clear();
    if(next.weapons_shell){
        read_weapon_style();
        // The native fill sprite is drawn below all icon/XP widgets. An
        // optional theme-tinted underlay avoids darkening the icons with
        // a top-layer fill. Preserve the captured resource and restore it
        // even when switching from the all-custom shell on this page.
        next.weapons_underlay=next.weapons_classic&&classic_native_underlay&&tint_weapon_underlay(candidate,weapons,existing);
        if(!next.weapons_underlay&&existing)restore_weapon_underlay(weapons);
        for(size_t i=0;i<candidate.shell.size();++i){const auto& part=candidate.shell[i];write_word(part.field,i==0&&next.weapons_underlay?part.original:0);}

        next.weapons_slots=custom_weapon_slots&&capture_weapon_parts(obj,weapon_slot_offsets,candidate.slots,weapons.slots,existing,candidate.slots_conflict,weapons.slots_conflict);
        if(next.weapons_slots){
            if(next.weapons_classic){
                // Classic keeps the native backdrop underneath the new bevel.
                // Restore it if transitioning from the rectangular experiment.
                const auto& old=weapons.slots[1];
                if(existing&&old.field&&read_word(old.field-0x40)==old.position&&read_word(old.field)==0)write_word(old.field,old.original);
                candidate.slots[1]={};
            }
            for(const auto& part:candidate.slots)if(part.field)write_word(part.field,0);
            next.weapon_equipped=equipped_weapon_cell();
        }
        // Movement is independent and requires custom slots: the native per-cell frame uses a different origin expression.
        next.weapons_shift=next.weapons_slots&&!next.weapons_classic&&custom_weapon_shift&&capture_weapon_shift(candidate,weapons,existing);
        next.weapon_fill=(weapon_panel_rgb<<8)|uint32_t((weapon_panel_opacity*255+50)/100);
        next.weapon_edge=(weapon_border_rgb<<8)|0xffu;
        next.weapon_theme=weapon_theme_index;
        shell_log(std::string(next.weapons_classic?"active: Classic shell; slots=":"active: custom shell; slots=")+(next.weapons_slots?"custom":"native")+" underlay="+(next.weapons_underlay?"native":"off")+" shift="+(next.weapons_shift?"on":"off"));
    }else if(custom_weapons_shell)shell_log("fallback: shell resources invalid or changed");
    if(!next.weapons_slots&&existing)restore_weapon_slots(weapons);
    candidate.mods_themed=next.weapons_shell&&blank_text&&original_text_lookup&&(!next.weapons_classic||mod_rows_ready())&&
        capture_weapon_parts(obj,weapon_mod_offsets,candidate.mods,weapons.mods,existing,candidate.mods_conflict,weapons.mods_conflict);
    if(candidate.mods_themed){
        for(const auto& part:candidate.mods)write_word(part.field,0);
        if(mod_rows_drawn||!original_item_colors)mod_rows_shown=mod_rows_drawing;
        mod_rows_drawing={};mod_rows_drawn=false;
        next.weapon_mods=mod_rows_shown;
        std::string rows;for(const auto& row:mod_rows_shown)if(!row.name.empty())rows+=" \""+row.name+"\" icon="+(row.icon?"Native+":"native");
        if(rows!=mod_rows_sample){mod_rows_sample=rows;log(OPENRAC_LOG_INFO,"Native+ Weapons mods:"+(rows.empty()?" none":rows));}
    }else if(existing)restore_weapon_mods(weapons);
    if(!next.weapons_shift&&existing)restore_weapon_shift(weapons);
    const bool requested_hd=next.weapons_shell&&api->setting_bool&&api->setting_bool(self,"weapons_hd_icons")!=0;
    bool use_hd=false;
    if(requested_hd){
        std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
        // Latch once per Weapons visit. Never turn replacements on partway
        // through a visit; a quick pause before preload is done stays native.
        const bool ready=runtime_level==st.level&&runtime_loads==st.loads&&runtime_preload_complete;
        use_hd=ready&&(!existing||hd_weapon_icons.load());
        if(!existing)log(OPENRAC_LOG_INFO,std::string("Native+ Runtime menu: ")+(use_hd?"preloaded cache active":"native fallback; preload not complete"));
    }
    if(use_hd!=hd_weapon_icons||!existing)reset_hd_grid();
    hd_weapon_icons=use_hd;
    // The game draws the framework's page itself: page 1's icons must not
    // stay over it. They return as the game draws page 1's cells again.
    if(custom_weapon_page())hd_weapon_seen.store(0);
    if(use_hd&&hd_weapon_seen.load()){
        refresh_item_colours();refresh_icon_outlines();
        std::lock_guard<std::mutex> lock(runtime_icons_mutex);
        for(size_t i=0;i<preload_items.size();++i)hd_weapon_outlines[i]=icon_outline(hd_weapon_ids[i]);
        for(size_t i=0;i<preload_items.size();++i)if(const auto colour=item_icon_colour[unsigned(preload_items[i])];colour&&(hd_weapon_seen.load()&(1u<<i)))hd_weapon_tints[i]=guest_to_overlay(colour);
    }
    if(next.weapons_shell)next.page_line=take_page_line(ORW_SCREEN_WEAPONS);
    candidate.themed=next.weapons_shell;
    weapons=candidate;weapons_probe_sample.clear();
    if(sample!=weapons_sample){weapons_sample=sample;log(OPENRAC_LOG_INFO,"Native+ Weapons state: "+sample);}
    for(const auto& l:weapons.labels)hide_label(l);
    if(!existing)log(OPENRAC_LOG_INFO,"Native+ Weapons hybrid active level="+std::to_string(st.level));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
bool sync_gadgets(const openrac_play_status& st,uint32_t source,uint32_t gui){
    if(!overhaul_gadgets||!guest_range(source,0x130)||!guest_range(gui,0x39f34))return false;
    const auto obj=menu_object(gui,0x39a98u),widget=read_word(source+0xf8),preview=read_word(source+0xfc);
    if(!guest_range(widget,0x28)||!guest_range(preview,0x28)||widget==preview)return false;
    for(unsigned i=0;i<14;++i)if(i!=3&&i!=4&&read_word(source+0xec+4*i))return false;
    const auto u=read_word(widget),d=read_word(widget+4),pu=read_word(preview),pd=read_word(preview+4);
    if(!guest_range(u,4)||!guest_range(d,4)||!guest_range(pu,4)||!guest_range(pd,4)||!api->function_at(u)||!api->function_at(d)||!api->function_at(pu)||!api->function_at(pd)||d!=u+0x140u||pd!=pu+0x680u)return false;
    const auto parent=read_word(source+0xe0);
    const auto report="level="+std::to_string(st.level)+" page="+std::to_string(source)+" parent="+std::to_string(parent)+" grid="+std::to_string(obj)+" mode="+std::to_string(read_word(obj+0x498))+" cursor="+std::to_string(read_word(obj+0x48c))+"/"+std::to_string(read_word(obj+0x490));
    const auto reject=[&](const std::string& reason){const auto msg=report+" reason="+reason;if(msg!=gadget_rejection){gadget_rejection=msg;log(OPENRAC_LOG_INFO,"Native+ Gadgets fallback: "+msg);}return false;};
    if(!guest_range(parent,0x130)||source!=parent+0x820u)return reject("root parent");
    const auto rw=read_word(parent+0xec);
    if(!guest_range(rw,0x28)||read_word(rw)+disc->root_to_gadgets!=u||read_word(rw+4)!=read_word(rw)+0x138u)return reject("root callback");
    for(unsigned i=1;i<14;++i)if(read_word(parent+0xec+4*i))return reject("root widgets");
    if((read_word(widget+0x10)&hidden_bit)||read_word(obj+0x488)!=1||!gadget_cursor_valid(obj))return reject("grid fields");
    if(gadgets.source&&!gadget_identity(gadgets,st))restore_gadgets();
    const bool existing=gadgets.source==source;
    if(!existing)restore_options();
    GadgetState candidate;candidate.source=source;candidate.object=obj;candidate.widget=widget;candidate.update=u;candidate.draw=d;candidate.preview=preview;candidate.preview_update=pu;candidate.preview_draw=pd;candidate.loads=st.loads;candidate.level=st.level;
    constexpr uint32_t offsets[]={0x1c8,0x328,0x370,0x3b8};
    std::array<std::string,4> lines;std::array<bool,3> found{};
    std::string sample=report+" item="+std::to_string(read_word(obj+0x494));
    Snapshot next=menu_snapshot();next.visible=true;next.transparent=true;next.typeface=overlay_typeface;next.view=View::gadgets;
    read_weapon_style();
    next.weapon_theme=weapon_theme_index;
    next.weapon_fill=(weapon_panel_rgb<<8)|uint32_t((weapon_panel_opacity*255+50)/100);
    for(unsigned i=0;i<4;++i){
        const auto label=obj+offsets[i],field=label+0x40u,pos=read_word(label);
        uint32_t original=read_word(field);
        if(existing&&!original&&gadgets.labels[i].field==field&&gadgets.labels[i].position==pos)original=gadgets.labels[i].original;
        if(!guest_range(pos,8)||!std::isfinite(guest_float(pos))||!std::isfinite(guest_float(pos+4))||read_word(label+0x44)>2||!original||!weapon_text(original,40,lines[i]))return reject("label "+std::to_string(i)+" pointer="+std::to_string(original));
        candidate.labels[i]={field,original,pos};
        sample+=" label"+std::to_string(i)+"="+lines[i]+"@"+std::to_string(guest_float(pos))+","+std::to_string(guest_float(pos+4));
        if(i==0){if(!disc_words&&lines[i]!="Gadgets"&&lines[i]!="GADGETS")return reject("title="+lines[i]);next.title=lines[i];}
        else{
            std::string lower=lines[i];for(char& c:lower)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
            // The three headings come in this order on every disc.
            const int category=disc_words?int(i)-1:lower=="hand items"?0:(lower=="back packs"||lower=="backpacks")?1:lower=="foot items"?2:-1;
            if(category<0||found[category])return reject("category="+lines[i]);found[category]=true;
            next.rows.push_back({lines[i],OPENRAC_UI_TEXT,Action::none,category,0,"",""});
        }
    }
    // Retain the name captured by the draw hook until the top overlay pass.
    // A frame callback may run between native drawing and overlay submission.
    constexpr uint32_t prompt_offsets[]={0x2e0,0x298};
    constexpr const char* prompt_words[]={"Exit","Equip"};
    for(unsigned i=0;i<2;++i){
        const auto label=obj+prompt_offsets[i],field=label+0x40u,pos=read_word(label),gate=read_word(label+0x10u);
        uint32_t original=read_word(field);
        const auto& prior=gadgets.prompts[i];
        if(existing&&!original&&prior.field==field&&prior.position==pos)original=prior.original;
        if(guest_range(pos,8)&&guest_range(gate,4)&&std::isfinite(guest_float(pos))&&std::isfinite(guest_float(pos+4))&&read_word(label+0x44)<=2&&prompt_ok(original,prompt_words[i])){
            candidate.prompts[i]={field,original,pos};sample+=" prompt="+std::string(prompt_words[i]);
        }else if(existing&&prior.field==field&&prior.position==pos&&!read_word(field))write_word(field,prior.original);
    }
    std::string name;if(weapon_text(read_word(obj+0x250),68,name))sample+=" native_name="+name;
    gadgets=candidate;gadget_rejection.clear();
    if(sample!=gadget_sample){gadget_sample=sample;log(OPENRAC_LOG_INFO,"Native+ Gadgets state: "+sample);}
    for(const auto& l:gadgets.labels)write_word(l.field,0);
    for(const auto& l:gadgets.prompts)if(l.field)write_word(l.field,0);
    if(!existing)log(OPENRAC_LOG_INFO,"Native+ Gadgets hybrid active level="+std::to_string(st.level));
    apply_native_chrome(View::gadgets,obj,next);
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// The Items and Quick Select editors have different native callbacks.
bool editor_widget_matches(uint32_t source,uint32_t update_delta,uint32_t draw_delta){
    if(!guest_range(source,0x130))return false;
    const auto parent=read_word(source+0xe0);
    if(!guest_range(parent,0x130))return false;
    const auto root=read_word(parent+0xec);
    if(!guest_range(root,0x28))return false;
    const auto root_update=read_word(root),update=root_update+update_delta,draw=update+draw_delta;
    if(read_word(root+4)!=root_update+0x138u)return false;
    bool found=false;
    for(unsigned slot=0;slot<14&&!found;++slot){
        const auto widget=read_word(source+0xec+4*slot);
        found=guest_range(widget,0x28)&&read_word(widget)==update&&read_word(widget+4)==draw&&
              !(read_word(widget+0x10)&hidden_bit);
    }
    return found&&api->function_at(update)&&api->function_at(draw);
}
// Weapons/Gadgets Help (Help tab rows): the page widget, plus at most the
// second text label and the help video. Anything else stays native.
std::string help_items_status;
uint32_t help_refused_source=0;
void help_log(const std::string& msg){if(msg!=help_items_status){help_items_status=msg;log(OPENRAC_LOG_INFO,"Native+ Help page: "+msg);}}
bool help_items_page(uint32_t source,int level){
    if(!guest_range(source,0x130))return false;
    bool page=false;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xEC+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return false;
        const auto u=read_word(w),d=read_word(w+4);
        if(level_function(u,level,"func_002D3400")&&level_function(d,level,"func_L00_0034C8E8")){page=true;continue;}
        if(level_function(d,level,"func_002CC6B0")||(level_function(u,level,"func_002DA328")&&level_function(d,level,"func_002DA9A8")))continue;
        return false;
    }
    return page;
}
// Help Log and Moves (dev.100, glawks's dev.98 survey, level 2): a text
// list (UpdateMenuListActions 002D5EC0 / menu_text_list_draw_highlight
// 002D89D8) and its help text label (draw 002CC6B0). Help Log adds the
// simple page frame (L00_0034C038 / L00_0034C060 -> menu_draw_frame on
// gui+0x3C440) with the text loader 002D8338; Moves adds the popup box
// (no update, draw 002D4E48), label update 002D4FF0 and the help video.
struct HelpTextPage{View view=View::list;uint32_t list=0,label=0;};
HelpTextPage help_text_page(uint32_t source,int level){
    if(!guest_range(source,0x130))return {};
    HelpTextPage out;bool frame=false,popup=false,video=false,pad=false,picture=false,ship=false,stats=false,cheats=false,extras=false,toggle=false;unsigned lists=0;View special=View::list;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xEC+4*i);if(!w)continue;
        if(!guest_range(w,0x48))return {};
        const auto u=read_word(w),d=read_word(w+4);
        if(u&&level_function(u,level,"func_L00_0034C038")&&level_function(d,level,"func_L00_0034C060")){frame=true;continue;}
        if(!u&&level_function(d,level,"func_002D4E48")){popup=true;continue;}
        if(u&&level_function(u,level,"func_002D5EC0")&&level_function(d,level,"func_002D89D8")){out.list=w;++lists;continue;}
        if(u&&level_function(d,level,"func_002CC6B0")&&(level_function(u,level,"func_002D8338")||level_function(u,level,"func_002D4FF0")||level_function(u,level,"func_002CC490"))){if(out.label)return {};out.label=w;continue;}
        if(u&&level_function(u,level,"func_002D5048")&&level_function(d,level,"func_002D50F0")){pad=true;continue;}
        if(u&&level_function(u,level,"func_002DAD18")&&level_function(d,level,"func_002DAE90")){picture=true;continue;}
        if(u&&level_function(u,level,"func_002D36A0")&&level_function(d,level,"func_002D3FA0")){ship=true;continue;}
        if(u&&level_function(u,level,"func_002CDB30")&&level_function(d,level,"func_002CDD88")){stats=true;continue;}
        if(u&&level_function(u,level,"func_002DA328")&&level_function(d,level,"func_002DA9A8")){video=true;continue;}
        // Specials sub-pages (dev.113).
        if(u&&level_function(u,level,"func_002CF5B0")&&level_function(d,level,"func_002CF7F0")){cheats=true;continue;}
        if(u&&level_function(u,level,"func_002D16C8")&&level_function(d,level,"func_002D1970")){extras=true;continue;}
        if(u&&level_function(u,level,"func_002D2838")&&level_function(d,level,"func_002D2918")){toggle=true;continue;}
        const View found=u&&level_function(u,level,"func_002CFBE8")&&level_function(d,level,"func_002CFDA8")?View::special_skill_points:
                         u&&level_function(u,level,"func_002D01D0")&&level_function(d,level,"func_002D0568")?View::special_movies:
                         u&&level_function(u,level,"func_002D0FA0")&&level_function(d,level,"func_002D1228")?View::special_short_cuts:
                         u&&level_function(u,level,"func_002D0930")&&level_function(d,level,"func_002D0B98")?View::special_movie_list:View::list;
        if(found!=View::list){if(special!=View::list)return {};special=found;continue;}
        return {};
    }
    // Cheats and First Person Mode: their page widget alone. Random Stuff
    // may add its picture (a texture or video widget; not yet surveyed).
    // Skill Points (glawks's dev.95 log): page, help text label, preview.
    // Movies (same log): page and preview. Short Cuts, movie list: page and
    // at most the preview.
    if(special!=View::list){
        if(cheats||extras||toggle||frame||popup||pad||picture||ship||stats||lists)return {};
        if((special==View::special_skill_points)!=(out.label!=0))return {};
        out.view=special;return out;
    }
    if(cheats||extras||toggle){
        if(int(cheats)+int(extras)+int(toggle)!=1||frame||popup||pad||ship||stats||lists||out.label)return {};
        if((cheats||toggle)&&(picture||video))return {};
        out.view=cheats?View::special_cheats:extras?View::special_random:View::special_first_person;
        return out;
    }
    // Controller: popup and picture only. Ship Help: its page and the text.
    if(pad||picture){if(!pad||!picture||frame||popup||ship||video||lists||out.label)return {};out.view=View::help_controller;return out;}
    if(ship){if(stats||frame||popup||video||lists||!out.label)return {};out.view=View::help_ship;return out;}
    // Monsterpedia: the stats page, its help text and the monster picture.
    if(stats){if(frame||popup||lists||!out.label)return {};out.view=View::help_monsterpedia;return out;}
    if(lists!=1||frame==popup||(frame&&video))return {};
    out.view=frame?View::help_log:View::help_moves;
    return out;
}
// render_configured_text_label, flag 0x1000: the selected row's text id
// (list +0x34 rows, +0x40 selected) looked up as the first of a pair in
// g_text_pair_table (00254EC8, 170 pairs of shorts); 0xFFFF when absent.
uint32_t help_label_text_id(uint32_t list){
    const auto rows=read_word(list+0x34),sel=read_word(list+0x40);
    const auto table=api->relocate_data?relocate(0x00254EC8u):0u;
    if(sel>=64||!guest_range(rows+12u*sel,2)||!guest_range(table,170u*4u))return 0xFFFFu;
    const auto key=read_word(rows+12u*sel)&0xFFFFu;
    for(uint32_t i=0;i<170;++i){const auto pair=read_word(table+4u*i);if((pair&0xFFFFu)==key)return pair>>16;}
    return 0xFFFFu;
}
// Controller and Ship Help draw their frames from the resident sprite table
// (gui+0x8710: count +0x18, (id, record) pairs from +0x1C, records already
// absolute). gfx_draw_scaled_object multiplies by the record's scale (+12),
// which is small (dev.107 log: ~3.8e-4 to 4e-4, the sprites' own units);
// dev.103-110 refused anything under 0.01, so nothing was ever hidden.
// so a zero scale draws nothing; put back on leaving. Only the light rims
// are hidden: the dark fills stay under the openings (the model, icon and
// part row need them) and under the Native+ panels.
struct HiddenSprite{uint32_t scale=0,original=0;};
std::vector<HiddenSprite> help_hidden_sprites;
// Monsterpedia (dev.107) prints three texts through sprintf formats in the
// executable's small data (g_str_menu_line_fmt 001AB9C0, the plain value
// 001AB9C8, g_str_count_fmt 001AB9D8 "N enemies killed"): blanking the
// localized part would leave the number. While Native+ draws the page their
// first byte is 0 (an empty string); put back on leaving, like the sprites.
struct FormatPatch{uint32_t at=0,original=0;std::string text;};
std::vector<FormatPatch> help_format_patches;
void restore_hidden_sprites(std::vector<HiddenSprite>& hidden=help_hidden_sprites){
    for(const auto& h:hidden)if(guest_range(h.scale,4)&&read_word(h.scale)==float_bits(0.f))write_word(h.scale,h.original);
    hidden.clear();
}
uint32_t help_frame_logged=0;
void restore_help_formats(){
    for(const auto& f:help_format_patches)if(guest_range(f.at,4)&&read_word(f.at)==(f.original&~0xFFu))write_word(f.at,f.original);
    help_format_patches.clear();
}
void restore_help_sprites(){
    restore_hidden_sprites();help_frame_logged=0;restore_help_formats();
}
// The format's text as the game had it (from the patch once blanked).
bool help_format_text(uint32_t at,std::string& out){
    for(const auto& f:help_format_patches)if(f.at==at){out=f.text;return true;}
    return guest_range(at,4)&&!(at&3u)&&weapon_text(at,16,out)&&!out.empty();
}
bool blank_help_formats(std::initializer_list<uint32_t> at){
    std::vector<FormatPatch> found;
    for(const auto a:at){
        const auto mine=std::find_if(help_format_patches.begin(),help_format_patches.end(),[&](const FormatPatch& f){return f.at==a;});
        if(mine!=help_format_patches.end()){found.push_back(*mine);continue;}
        FormatPatch f;f.at=a;
        if(!help_format_text(a,f.text))return false;
        f.original=read_word(a);found.push_back(f);
    }
    for(const auto& f:found)write_word(f.at,f.original&~0xFFu);
    help_format_patches=std::move(found);
    return true;
}
// sprintf with only %s, %d and %%, as the three Monsterpedia formats use.
bool help_sprintf(const std::string& format,int number,const std::string& text,std::string& out){
    out.clear();bool used_d=false,used_s=false;
    for(size_t i=0;i<format.size();++i){
        if(format[i]!='%'){out+=format[i];continue;}
        if(++i>=format.size())return false;
        if(format[i]=='%')out+='%';
        else if(format[i]=='d'&&!used_d){out+=std::to_string(number);used_d=true;}
        else if(format[i]=='s'&&!used_s){out+=text;used_s=true;}
        else return false;
    }
    return true;
}
bool hide_help_sprites(uint32_t gui,std::initializer_list<uint32_t> ids,std::string& sample,std::vector<HiddenSprite>& hidden=help_hidden_sprites){
    const auto table=gui+0x8710u;
    const auto count=guest_range(table,0x1C)?read_word(table+0x18):0u;
    if(!count||count>1024||!guest_range(table+0x1C,8u*count)){sample="sprite table count="+std::to_string(count);return false;}
    std::vector<HiddenSprite> found;
    for(const auto id:ids){
        uint32_t record=0;
        for(uint32_t i=0;i<count;++i)if(read_word(table+0x1C+8*i)==id){record=read_word(table+0x1C+8*i+4);break;}
        if(!guest_range(record,0x10)){sample="sprite "+std::to_string(id)+" missing";return false;}
        const auto at=record+12;
        const auto mine=std::find_if(hidden.begin(),hidden.end(),[&](const HiddenSprite& h){return h.scale==at;});
        if(mine!=hidden.end()){found.push_back(*mine);continue;}
        float scale;const auto bits=read_word(at);std::memcpy(&scale,&bits,4);
        if(!std::isfinite(scale)||scale<=0.f||scale>100.f){sample="sprite "+std::to_string(id)+" scale "+std::to_string(bits);return false;}
        found.push_back({at,bits});
    }
    for(const auto& h:found)write_word(h.scale,float_bits(0.f));
    hidden=std::move(found);
    return true;
}
bool help_text_blanked(int32_t text_id){
    if(!help_text_source||!equipment_page_current(help_text_source))return false;
    if(std::find(help_blank_ids.begin(),help_blank_ids.end(),text_id)!=help_blank_ids.end())return true;
    return std::find(help_list_ids.begin(),help_list_ids.end(),text_id)!=help_list_ids.end();
}
// The list stays the game's: it still draws (blank rows), so selection,
// scrolling and input are native. Native+ draws the same rows where the game
// puts them: rows +0x34 (6 shorts: [0] text, [1] enabled, [4] second text,
// ending at text 0), +0x40 selected, +0x44 scroll, +0x30 flags (4 large font,
// 0x40000 taller, 16 fixed spacing, 0x400 centred), rect +0x18 x, +0x1C y,
// +0x20 w, +0x24 h in HUD units. Font height 12 (small) or 14 (large), +2
// with 0x40000; rows height + 10 apart, the first at y + spacing - height/2
// (spacing h / (rows + 1), or height + 3 with flag 16), centred on w / 2.
// glawks's dev.100 log: both Help Log and Moves use flags 0x410 (small font,
// fixed spacing), rects 0,62,276,310 and -35,65,270,310.
std::string help_list_sample;
bool apply_help_list(uint32_t list,View view,Snapshot& next,std::string& why){
    help_list_ids.clear();
    const auto flags=read_word(list+0x30),rows=read_word(list+0x34);
    if((flags&(2u|8u|0x200u|0x800u))||!(flags&0x400u)){why="list flags="+std::to_string(flags);return false;}
    const int32_t height=(flags&4u)?((flags&0x40000u)?18:14):((flags&0x40000u)?16:12);
    std::vector<std::pair<uint32_t,uint32_t>> entries;
    for(unsigned i=0;i<64;++i){
        const auto r=rows+12u*i;
        if(!guest_range(r,12)){why="list rows="+std::to_string(rows);return false;}
        const auto id=read_word(r)&0xFFFFu,enabled=read_word(r)>>16;
        if(!id)break;
        if(read_word(r+8)&0xFFFFu){why="list second text row="+std::to_string(i);return false;}
        entries.push_back({id,enabled});
    }
    const int n=int(entries.size());
    if(n==0||n>=64){why="list count="+std::to_string(n);return false;}
    const int32_t x=int32_t(read_word(list+0x18)),y=int32_t(read_word(list+0x1C)),w=int32_t(read_word(list+0x20)),h=int32_t(read_word(list+0x24));
    const int32_t sel=int32_t(read_word(list+0x40)),scroll=int32_t(read_word(list+0x44));
    const int32_t spacing=(flags&16u)?height+3:h/(n+1),first=y+spacing-height/2,pitch=height+10;
    // Traced from glawks's captures (canvas units): the list column and the
    // first row's centre with the list at its top.
    const bool log_page=view==View::help_log;
    const float column_top=help_shell::overlay_y(log_page?96.f:94.f),column_bottom=help_shell::overlay_y(604.f);
    const float traced_first=help_shell::overlay_y(log_page?127.9f:131.6f);
    const auto Y=[](float hud){return hud*hud_down();};
    // The game's rect must sit inside the traced column; otherwise use the
    // traced first row (the scroll still comes from the game).
    const bool native_rect=h>=40&&h<=416&&Y(float(y))>=column_top-24.f&&Y(float(y+h))<=column_bottom+24.f&&Y(float(first+height/2))<column_top+60.f;
    ListDraw out;out.on=true;out.size=19.f;
    // Across, the game centres the rows on w / 2 (Moves: x -35, w 270 puts
    // them at 135, as the capture shows).
    const float traced_x=help_shell::overlay_x(206.f),native_x=64.f+.75f*float(w/2);
    out.x=std::abs(native_x-traced_x)<20.f?native_x:traced_x;
    out.top=native_rect?std::max(column_top,Y(float(y+4))):column_top;
    out.bottom=native_rect?std::min(column_bottom,Y(float(y+h-4))):column_bottom;
    std::string text;
    for(int i=0;i<n;++i){
        ListRowDraw r;
        const float hud=float(i*pitch-scroll);
        r.y=native_rect?Y(float(first)+float(height+2)*.5f+1.f+hud):traced_first+Y(hud);
        r.state=(i==sel?1:0)|(entries[size_t(i)].second?0:2);
        const auto a=uint32_t(original_text_lookup(int32_t(entries[size_t(i)].first)));
        r.text=raw_game_text(a,96);
        if(r.text.empty()){why="list text row="+std::to_string(i);return false;}
        help_list_ids.push_back(int32_t(entries[size_t(i)].first));
        out.rows.push_back(std::move(r));
    }
    const auto sample="rows="+std::to_string(n)+" flags="+std::to_string(flags)+" rect="+std::to_string(x)+","+std::to_string(y)+","+std::to_string(w)+","+std::to_string(h)+" spacing="+std::to_string(spacing)+" scroll="+std::to_string(scroll)+" selected="+std::to_string(sel)+(native_rect?" native":" traced");
    if(sample.substr(0,sample.find(" scroll="))!=help_list_sample.substr(0,help_list_sample.find(" scroll="))||(sel==0&&sample!=help_list_sample)){help_list_sample=sample;log(OPENRAC_LOG_INFO,"Native+ Help list: "+sample);}
    next.help_list=std::move(out);
    return true;
}
// Specials sub-pages (dev.113): every text is printed by the page's draw
// itself, in HUD units (text x, top y). Native+ draws them at the same
// places: x 64 + .75x; centre y*448/416 + 8.5 (small font) or + 9.7
// (medium). Text ids and tables from rac2-decomp:
// DrawUnlockableOptionsMenu (Cheats): title 0x2E12, Toggle 0x2D4E, Exit
//   0x2D4F; g_unlockable_shop_table (001ABCD0, 12 x {short text, u8 index,
//   u8 limit}), limit 100 = absent, 90 = needs g_item_enabled_flags[0],
//   else that many skill points (g_item_enabled_flags 001A7A60, 32 bytes);
//   on/off by g_unlocked_item_flags[index] (001A7A40) 0x2DC6 / 0x2DC7;
//   locked rows "????" 0x2DC0 and "N <0x2E10>" (g_str_count_fmt) or 0x2E28.
//   Rows medium font, x 43 (values centred on 405), y 112 + 19 per shown
//   row; cursor g_unlockable_options_cursor (001AB9EC).
// extras_menu_draw (Random Stuff): title 0x320C, Select 0x2D75, five rows
//   centred on x 165, y 125 + 31 i, small font; text g_extras_menu_text_ids
//   (001ABD28) or 0x2DC0 if g_extras_menu_enabled_flags (001ABA40) is 0;
//   cursor g_extras_menu_cursor (001ABA3C).
// menu_toggle_option_draw (First Person Mode): title 0x323F, Toggle, Exit;
//   "<0x323F>:" (g_str_menu_line_fmt) left at 134,186 and the value
//   (g_str_localized_text_fmt) centred on 349,186 by g_menu_toggle_option
//   (001A7908).
// The five-row lists (dev.113): Skill Points (DrawFiveRowProgressMenu),
// Movies (menu_draw_extras_page_list), Short Cuts (menu_entry_list_draw) and
// the movie list (movie_list_draw). Rows centred on x 256, y 274 + 20 i
// (medium font), entry (i + cursor - 2) wrapped round the list; the outer
// rows fade (alpha 0x10, 0x50, 0x70 of 0x80). Title, Select and Exit small
// font at y 27 / 375. Skill Points: title 0x2E10 at 185, "N of 30" from the
// format text 0x2F2F at 146, Exit at 429, the level name (entry [2]) at
// 416,224; rows g_skill_text_entries (0026CF18, short[30][3]) in orange
// when earned (g_item_enabled_flags 001A7A60), cursor 001AB9FC. Movies:
// title 0x31FF, 5 rows: text ids 001ABD00 (short, every other), unlocked
// 001ABA08 (int), cursor 001ABA04. Short Cuts: title 0x3202, 8 rows: text
// ids 001ABD18 (short), collected 001ABA30 (byte), cursor 001ABA28. Movie
// list: title 0x2E13, 33 rows g_movie_entries (00261858, short[33][3],
// [2] available), cursor 001ABA20. Title 179, Select 0x2D75 181, Exit 353.
uint32_t page_widget(const openrac_play_status& st,uint32_t source,const char* draw,const char* update);
bool panel_has_picture(uint32_t w);
void apply_specials_list(View editor,std::vector<int32_t>& blank,Snapshot& next,std::string& why){
    const auto X=[](float x){return 64.f+.75f*x;};
    const auto Ys=[](float y){return y*hud_down()+8.5f;};
    const auto Ym=[](float y){return y*hud_down()+9.7f;};
    const auto data=[&](uint32_t a){return api->relocate_data?relocate(a):0u;};
    const auto text_of=[&](int32_t id,std::string& text){
        const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
        if(std::find(blank.begin(),blank.end(),id)==blank.end())blank.push_back(id);
        return id>0&&id<0xFFFF&&page_text(id,a,text);
    };
    const auto word_of=[&](int32_t id,std::string& word){
        const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
        if(std::find(blank.begin(),blank.end(),id)==blank.end())blank.push_back(id);
        return prompt_word(a,word);
    };
    const bool skill=editor==View::special_skill_points;
    std::string title,exit_word,select;
    const int32_t title_id=skill?disc_text(0x2E10):editor==View::special_movies?disc_text(0x31FF):editor==View::special_short_cuts?disc_text(0x3202):disc_text(0x2E13);
    if(!text_of(title_id,title)||!word_of(disc_text(0x2D4F),exit_word)||(!skill&&!word_of(disc_text(0x2D75),select))){why="Specials list title/prompt texts";return;}
    next.editor_texts.push_back({X(skill?185.f:179.f),Ys(27),20,205,editor_centre,title});
    next.editor_texts.push_back({X(skill?429.f:353.f),Ys(375),0,70,editor_prompt_exit,"Exit"});
    if(!skill)next.editor_texts.push_back({X(181),Ys(375),0,90,editor_prompt_equip,select});
    std::string locked;
    if(!skill&&!text_of(disc_text(0x2DC0),locked)){why="Specials list locked text";return;}
    // Each row: its text id and whether it shows in the earned colour.
    unsigned count=0;uint32_t cursor_at=0;
    std::function<bool(unsigned,int32_t&,bool&)> row;
    if(skill){
        const auto entries=data(0x0026CF18u),earned=data(0x001A7A60u);
        count=30;cursor_at=data(0x001AB9FCu);
        if(!guest_range(entries,6*30)||!guest_range(earned,32)){why="Skill Points tables";return;}
        row=[=](unsigned i,int32_t& id,bool& lit){id=int32_t(read_half(entries+6*i));lit=api->memory[earned+i]!=0;return true;};
    }else if(editor==View::special_movies){
        const auto ids=data(0x001ABD00u),open=data(0x001ABA08u);
        count=pal_disc?4:5;cursor_at=data(0x001ABA04u);
        if(!guest_range(ids,20)||!guest_range(open,20)){why="Movies tables";return;}
        row=[=](unsigned i,int32_t& id,bool& lit){id=read_word(open+4*i)?int32_t(read_half(ids+4*i)):disc_text(0x2DC0);lit=false;return true;};
    }else if(editor==View::special_short_cuts){
        const auto ids=data(0x001ABD18u),got=data(0x001ABA30u);
        count=8;cursor_at=data(0x001ABA28u);
        if(!guest_range(ids,16)||!guest_range(got,8)){why="Short Cuts tables";return;}
        row=[=](unsigned i,int32_t& id,bool& lit){id=api->memory[got+i]?int32_t(read_half(ids+2*i)):disc_text(0x2DC0);lit=false;return true;};
    }else{
        const auto entries=data(0x00261858u);
        count=33;cursor_at=data(0x001ABA20u);
        if(!guest_range(entries,6*33)){why="movie list table";return;}
        row=[=](unsigned i,int32_t& id,bool& lit){id=read_half(entries+6*i+4)?int32_t(read_half(entries+6*i)):disc_text(0x2DC0);lit=false;return true;};
    }
    const auto cursor=guest_range(cursor_at,4)?read_word(cursor_at):~0u;
    if(cursor>=count){why="Specials list cursor="+std::to_string(cursor);return;}
    constexpr int alpha[]={0x20,0xA0,0xFF,0xA0,0x20};
    bool locked_row=false;
    // PAL's Movies page shows three rows, further apart, round the same middle.
    const bool three=pal_disc&&editor==View::special_movies;
    for(unsigned i=three?1:0;i<(three?4u:5u);++i){
        const unsigned index=(i+cursor+count-2)%count;
        int32_t id=0;bool lit=false;std::string text;
        row(index,id,lit);
        if(i==2)locked_row=!skill&&id==disc_text(0x2DC0);
        if(!text_of(id,text)){why="Specials list row "+std::to_string(index)+" text="+std::to_string(id);return;}
        // The other rows sit a little further out, clear of the selection lane.
        const float gap=i<2?-1.5f:i>2?1.5f:0.f;
        EditorDraw d{256.f,Ym(three?266.f+24.f*float(i):274.f+20.f*float(i))+gap,18,245,editor_centre,text};d.ink=(alpha[i]<<8)|(lit?1:0);
        next.editor_texts.push_back(std::move(d));
    }
    // The scroll box and, while the game shows no picture, the picture window
    // get the theme's fill: the game's own there is a fixed blue (dev.128).
    openrac_play_status st{};
    if(status_now(st)){
        const auto window=[](float l,float t,float r,float b){return BarDraw{64.f+l*.5f,64.f+r*.5f,t/1.5f,b/1.5f};};
        next.fills.push_back(window(specials_shell::scroll_left,specials_shell::scroll_top,specials_shell::scroll_right,specials_shell::scroll_bottom));
        const auto pad=data(0x00138180u);
        next.scroll_held=guest_range(pad,0x1C4)?int(read_word(pad+0x1C0)&0x5000u):0;
        if(const auto picture=page_widget(st,next.equipment_source,"func_002DA9A8",nullptr);picture?!panel_has_picture(picture):locked_row)
            next.fills.push_back(skill?window(40.5f,99.5f,504.5f,388.5f):window(149.f,98.5f,614.5f,388.5f));
    }
    if(!skill)return;
    // "N of 30 Skill Points": the game prints the format text with the
    // earned count (save_count_nonzero_flags: g_item_enabled_flags, 32
    // bytes, at most 30) and 30.
    std::string format,line,level;
    if(!text_of(disc_text(0x2F2F),format)){why="Skill Points count text";return;}
    int earned=0;for(unsigned i=0;i<32;++i)if(api->memory[data(0x001A7A60u)+i])++earned;
    earned=std::min(earned,30);
    unsigned numbers=0;
    for(size_t i=0;i<format.size();++i){
        if(format[i]!='%'){line+=format[i];continue;}
        if(++i>=format.size()){why="Skill Points count format";return;}
        if(format[i]=='%')line+='%';
        else if(format[i]=='d'&&numbers<2)line+=std::to_string(numbers++?30:earned);
        else{why="Skill Points count format "+format;return;}
    }
    next.editor_texts.push_back({X(146),Ys(375),19,190,editor_centre,line});
    const int32_t level_id=int32_t(int16_t(read_half(data(0x0026CF18u)+6*cursor+4)));
    if(level_id!=-1){
        if(!text_of(level_id&0xFFFF,level)){why="Skill Points level text "+std::to_string(level_id);return;}
        next.editor_texts.push_back({X(416),Ys(224),19,96,editor_centre,level});
    }
}
void apply_specials_texts(View editor,std::vector<int32_t>& blank,Snapshot& next,std::string& why){
    const auto X=[](float x){return 64.f+.75f*x;};
    const auto Ys=[](float y){return y*hud_down()+8.5f;};
    const auto Ym=[](float y){return y*hud_down()+9.7f;};
    const auto data=[&](uint32_t a){return api->relocate_data?relocate(a):0u;};
    const auto text_of=[&](int32_t id,std::string& text){
        const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
        if(std::find(blank.begin(),blank.end(),id)==blank.end())blank.push_back(id);
        return page_text(id,a,text);
    };
    const auto word_of=[&](int32_t id,std::string& word){
        const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
        if(std::find(blank.begin(),blank.end(),id)==blank.end())blank.push_back(id);
        return prompt_word(a,word);
    };
    if(specials_list_view(editor)){apply_specials_list(editor,blank,next,why);return;}
    const bool cheats=editor==View::special_cheats,random=editor==View::special_random;
    std::string title,action,exit_word;
    if(!text_of(cheats?disc_text(0x2E12):random?disc_text(0x320C):disc_text(0x323F),title)||!word_of(random?disc_text(0x2D75):disc_text(0x2D4E),action)||!word_of(disc_text(0x2D4F),exit_word)){why="Specials title/prompt texts";return;}
    next.editor_texts.push_back({256.f,Ys(65),20,165,editor_centre,title});
    next.editor_texts.push_back({256.f,Ys(321),0,90,editor_prompt_equip,action});
    next.editor_texts.push_back({256.f,Ys(346),0,70,editor_prompt_exit,"Exit"});
    std::string on,off,locked;
    if(!random&&(!text_of(disc_text(0x2DC6),on)||!text_of(disc_text(0x2DC7),off))){why="Specials on/off texts";return;}
    if(!random&&!cheats){
        std::string line_fmt,value_fmt,line,value;
        const auto flag=data(0x001A7908u);
        if(!help_format_text(data(0x001AB9C0u),line_fmt)||!help_format_text(data(0x001AB9F8u),value_fmt)){why="First Person Mode formats";return;}
        if(!guest_range(flag,4)){why="First Person Mode flag";return;}
        if(!help_sprintf(line_fmt,0,title,line)||!help_sprintf(value_fmt,0,read_word(flag)?on:off,value)){why="First Person Mode format "+line_fmt+" / "+value_fmt;return;}
        next.editor_texts.push_back({X(134),Ys(186),19,140,3,line});
        next.editor_texts.push_back({X(349),Ys(186),19,70,editor_centre,value});
        return;
    }
    if(!text_of(disc_text(0x2DC0),locked)){why="Specials locked text";return;}
    if(random){
        const auto ids=data(0x001ABD28u),flags=data(0x001ABA40u),cursor_at=data(0x001ABA3Cu);
        if(!guest_range(ids,20)||!guest_range(flags,20)||!guest_range(cursor_at,4)){why="Random Stuff tables";return;}
        const auto cursor=read_word(cursor_at);
        for(unsigned i=0;i<5;++i){
            std::string row;
            const auto id=read_word(flags+4*i)?int32_t(read_word(ids+4*i)):disc_text(0x2DC0);
            if(id<=0||id>=0xFFFF||!text_of(id,row)){why="Random Stuff row "+std::to_string(i);return;}
            EditorDraw d{X(165),Ys(125.f+31.f*float(i)),19,190,editor_centre,row};d.ink=i==cursor?1:0;
            next.editor_texts.push_back(std::move(d));
        }
        return;
    }
    // Cheats.
    const auto table=data(0x001ABCD0u),enabled=data(0x001A7A60u),unlocked=data(0x001A7A40u),cursor_at=data(0x001AB9ECu);
    if(!guest_range(table,48)||!guest_range(enabled,32)||!guest_range(unlocked,32)||!guest_range(cursor_at,4)){why="Cheats tables";return;}
    std::string count_fmt,value_fmt,needed,special;
    if(!help_format_text(data(0x001AB9D8u),count_fmt)||!help_format_text(data(0x001AB9F8u),value_fmt)){why="Cheats formats";return;}
    if(!text_of(disc_text(0x2E10),needed)||!text_of(disc_text(0x2E28),special)){why="Cheats locked texts";return;}
    int available=0;for(unsigned i=0;i<32;++i)if(api->memory[enabled+i])++available;
    available=std::min(available,30);
    const auto cursor=read_word(cursor_at);
    float y=112.f;
    for(unsigned i=0;i<12;++i){
        const auto entry=read_word(table+4*i);
        const int32_t id=int32_t(entry&0xFFFFu);const unsigned index=(entry>>16)&0xFFu,limit=entry>>24;
        if(limit==100)continue;
        const bool open=limit==90?api->memory[enabled]!=0:available>=int(limit);
        std::string name,value;
        if(open){
            if(index>=32||id<=0||id>=0xFFFF||!text_of(id,name)){why="Cheats row "+std::to_string(i);return;}
            value=api->memory[unlocked+index]?on:off;
        }else{
            name=locked;
            if(limit==90?!help_sprintf(value_fmt,0,special,value):!help_sprintf(count_fmt,int(limit),needed,value)){why="Cheats format "+count_fmt;return;}
        }
        const int ink=i==cursor?1:open?0:2;
        EditorDraw a{X(43),Ym(y),19,195,3,name};a.ink=ink;
        EditorDraw b{X(405),Ym(y),19,126,editor_centre,value};b.ink=ink;
        next.editor_texts.push_back(std::move(a));next.editor_texts.push_back(std::move(b));
        y+=19.f;
    }
}
bool sync_equipment_editor(uint32_t source,uint32_t gui){
    View editor;uint32_t obj=0;
    openrac_play_status help_st{};
    const bool help=themed_pages()&&status_now(help_st)&&help_items_page(source,help_st.level);
    HelpTextPage text_page;
    if(!help&&themed_pages()&&status_now(help_st))text_page=help_text_page(source,help_st.level);
    if(!help&&text_page.view==View::list)help_refused_source=0;
    if(overhaul_quick_select&&editor_widget_matches(source,disc->root_to_quick_select,0x90u)){
        // InitRadialMenu attaches this object to the resident UI root.
        // These fields identify the active editor independently of selection.
        obj=menu_object(gui,0x3a388u);
        if(read_word(obj+0xa58)!=1||read_word(obj+0x810)!=gui+0x36f10u)return false;
        editor=View::quick_select;
    }else if(overhaul_items&&editor_widget_matches(source,disc->root_to_items,0x1a0u)){
        obj=menu_object(gui,0x39f38u);
        if(read_word(obj+0x438)!=1||read_word(obj+0x368)!=guest_address(obj+0x400)||
           read_word(obj+0x3b0)!=guest_address(obj+0x410)||read_word(obj+0x3f8)!=guest_address(obj+0x420))return false;
        editor=View::items;
    }else if(help){
        if(help_refused_source==source)return false;
        obj=menu_object(gui,0x3C108u);
        // item_menu_draw draws only while +0x290 is set; +0x294 is the
        // mode (Weapons, Gadgets, or the third list), the title buffer +0x120.
        if(!read_word(obj+0x290)||read_word(obj+0x294)>2||(read_word(obj+0x1b0+0x40)&&read_word(obj+0x1b0+0x40)!=guest_address(obj+0x120u))){
            help_log("native: object mode="+std::to_string(read_word(obj+0x294))+" title="+std::to_string(read_word(obj+0x1b0+0x40)));return false;}
        editor=View::help_items;
    }else if(text_page.view!=View::list){
        if(help_refused_source==source)return false;
        editor=text_page.view;
        obj=editor==View::help_log?menu_object(gui,0x3C440u):source;
        // menu_draw_frame draws the title only while +0x298 is set.
        if(editor==View::help_log&&(!guest_range(obj,0x2B0)||!read_word(obj+0x298))){help_log("native: Help Log frame off");return false;}
    }else return false;
    if(editor_source!=source){
        restore_options();
        editor_source=source;
        const char* name=editor==View::items?"Items":editor==View::help_items?"Help sub-page":editor==View::help_log?"Help Log":editor==View::help_moves?"Moves":editor==View::help_controller?"Controller":editor==View::help_ship?"Ship Help":editor==View::help_monsterpedia?"Monsterpedia":editor==View::special_cheats?"Cheats":editor==View::special_random?"Random Stuff":editor==View::special_first_person?"First Person Mode":editor==View::special_skill_points?"Skill Points":editor==View::special_movies?"Movies":editor==View::special_short_cuts?"Short Cuts":editor==View::special_movie_list?"Movie list":"Quick Select";
        log(OPENRAC_LOG_INFO,std::string("Native+ ")+name+" overlay active page="+std::to_string(source));
    }
    read_weapon_style();
    Snapshot next=menu_snapshot();next.visible=true;next.transparent=true;next.typeface=overlay_typeface;next.view=editor;
    next.equipment_source=source;next.weapon_theme=weapon_theme_index;
    if(editor!=View::items&&editor!=View::quick_select){ensure_help_images(editor);next.help_images=help_page_images;}
    next.weapon_fill=uint32_t((weapon_panel_opacity*255+50)/100);
    apply_native_chrome(editor,obj,next);
    apply_editor_text(editor,obj,next);
    if(editor==View::quick_select)for(auto& text:next.editor_texts)if(text.x==quick_title_x&&text.y==quick_title_y){
        next.page_line=take_page_line(ORW_SCREEN_QUICK_SELECT);
        if(!next.page_line.empty())text.x-=page_line_room;
        break;
    }
    if(editor==View::items||editor==View::help_items)apply_item_description(source,next);
    else if(editor==View::help_log||editor==View::help_moves||editor==View::help_ship||editor==View::help_monsterpedia||editor==View::special_skill_points)apply_item_description(source,next,true,text_page.list);
    else restore_item_description();
    if(editor==View::help_log||editor==View::help_moves||editor==View::help_controller||editor==View::help_ship||editor==View::help_monsterpedia||specials_view(editor)){
        // All or nothing, as on Weapons Help: every text under the Native+
        // window must be Native+ (or not drawn by the game).
        std::string why;
        if(editor==View::help_log){
            const auto& e=editor_text;
            const auto owned=[&](uint32_t off){return std::any_of(e.labels.begin(),e.labels.end(),[&](const WeaponText& l){return l.field==obj+off+0x40;});};
            if(!owned(0x1a0)||!owned(0x1e8))why="labels title="+std::to_string(owned(0x1a0))+" exit="+std::to_string(owned(0x1e8))+" ("+editor_text_sample+")";
        }
        // The other pages print their texts themselves every draw (Moves:
        // menu_popup_box_draw 0x2D62; Controller: menu_popup_box_draw_simple
        // 0x2D61; Ship Help: options_menu_draw "Ship Help" from 0x3213 and
        // 0x2D55, "Rotate"/"Ship" 0x3212/0x3213; all Exit 0x2D4F): the text
        // hook blanks those ids on the page and Native+ draws them.
        std::vector<int32_t> blank;
        const auto game=[&](int32_t id,std::string& text){
            const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
            blank.push_back(id);
            return a&&weapon_text(a,48,text)&&!text.empty();
        };
        const auto exit_ok=[&]{
            const auto a=original_text_lookup?uint32_t(original_text_lookup(disc_text(0x2D4F))):0u;
            blank.push_back(disc_text(0x2D4F));
            return a&&prompt_ok(a,"Exit");
        };
        std::string title,second,third;
        if(editor==View::help_moves){
            if(!game(disc_text(0x2D62),title)||!exit_ok())why="Moves title/Exit texts";
            else{next.editor_texts.push_back({153.5f,34.3f,20,130,editor_centre,title});next.editor_texts.push_back({398.f,398.7f,0,70,editor_prompt_exit,"Exit"});}
        }else if(editor==View::help_controller){
            if(!game(disc_text(0x2D61),title)||!exit_ok())why="Controller title/Exit texts";
            else{next.editor_texts.push_back({256.5f,78.f,20,165,editor_centre,title});next.editor_texts.push_back({256.5f,368.f,0,70,editor_prompt_exit,"Exit"});}
        }else if(editor==View::help_ship){
            if(!game(disc_text(0x3213),title)||!game(disc_text(0x2D55),second)||!game(disc_text(0x3212),third)||!exit_ok())why="Ship Help texts";
            else{
                next.editor_texts.push_back({183.f,28.f,20,165,editor_centre,first_disc()?title+" "+second:title}); // later discs: "Ship"
                next.editor_texts.push_back({397.5f,133.3f,20,62,editor_centre,third});
                next.editor_texts.push_back({397.5f,152.7f,20,62,editor_centre,title});
                next.editor_texts.push_back({398.f,210.f,0,70,editor_prompt_exit,"Exit"});
            }
        }else if(editor==View::help_monsterpedia){
            // DrawItemStatsMenu (002CDD88) prints every text itself in HUD
            // units (text left x, top y); Native+ draws them at the same
            // places: x 64 + .75x, centre y*448/416 + 8.5 (title + 7.3).
            const auto X=[](float x){return 64.f+.75f*x;};
            const auto Y=[](float y){return y*hud_down()+8.5f;};
            const auto text_of=[&](int32_t id,std::string& text){
                const auto a=original_text_lookup?uint32_t(original_text_lookup(id)):0u;
                blank.push_back(id);
                return a&&weapon_text(a,64,text)&&!text.empty();
            };
            // "exit" followed by the button glyph: the word alone, any case.
            const auto exit_word=[&]{
                const auto a=original_text_lookup?uint32_t(original_text_lookup(disc_text(0x2F42))):0u;
                blank.push_back(disc_text(0x2F42));
                if(!a)return false;
                // In another language: any short readable word beside the button.
                if(disc_words){
                    auto raw=raw_game_text(a,32);
                    raw.erase(std::remove_if(raw.begin(),raw.end(),[](char c){return static_cast<unsigned char>(c)<=32;}),raw.end());
                    return !raw.empty()&&std::all_of(raw.begin(),raw.end(),[](char c){return game_letter(static_cast<unsigned char>(c));});
                }
                std::string letters;unsigned other=0;
                for(unsigned i=0;i<32;++i){
                    if(!page_range((a+i)&~3u,4))return false;
                    const auto c=api->memory[a+i];if(!c)return letters=="exit"&&other<=8;
                    if((c>='A'&&c<='Z')||(c>='a'&&c<='z'))letters+=char(c|0x20);else ++other;
                }
                return false;
            };
            const auto data=[&](uint32_t a){return api->relocate_data?relocate(a):0u;};
            const auto cursor_at=data(0x001AB9B0u),next_at=data(0x001AB9B8u),table=data(0x00264630u),kills=data(0x00188510u);
            const auto line_at=data(0x001AB9C0u),plain_at=data(0x001AB9C8u),count_at=data(0x001AB9D8u);
            const auto cursor=guest_range(cursor_at,4)?read_word(cursor_at):~0u;
            std::string heading,health,armor,tough,damage,size,planet,killed,prev,nextw,line_fmt,plain_fmt,count_fmt;
            const std::pair<int32_t,std::string*> fixed[]={{disc_text(0x31C6),&heading},{disc_text(0x31F3),&health},{disc_text(0x31F4),&armor},{disc_text(0x31F2),&tough},{disc_text(0x31F5),&damage},
                                                           {disc_text(0x31F6),&size},{disc_text(0x31F7),&planet},{disc_text(0x2F61),&killed},{disc_text(0x2F40),&prev},{disc_text(0x2F41),&nextw}};
            for(const auto& f:fixed)if(!text_of(f.first,*f.second))why+=(why.empty()?"Monsterpedia texts":"")+std::string(" ")+std::to_string(f.first);
            if(!exit_word())why+=(why.empty()?"Monsterpedia texts":"")+std::string(" exit 0x2F42");
            if(!why.empty()){}
            else if(!help_format_text(line_at,line_fmt)||!help_format_text(plain_at,plain_fmt)||!help_format_text(count_at,count_fmt))why="Monsterpedia formats";
            else if(cursor>=512||!guest_range(next_at,4)||!guest_range(table+24u*cursor,24)||!guest_range(kills+4u*cursor,4))why="Monsterpedia cursor="+std::to_string(cursor);
            else{
                std::string size_line,planet_line;
                if(!help_sprintf(line_fmt,0,size,size_line)||!help_sprintf(line_fmt,0,planet,planet_line))why="Monsterpedia line format "+line_fmt;
                next.editor_texts.push_back({X(154),26*hud_down()+7.3f,20,180,editor_centre,heading});
                next.editor_texts.push_back({X(31),Y(62)-3.2f,16,180,3,health});
                next.editor_texts.push_back({X(31),Y(92)-3.2f,16,180,3,armor});
                next.editor_texts.push_back({X(31),Y(122)-3.2f,16,180,3,tough});
                next.editor_texts.push_back({X(31),Y(152)-3.2f,16,180,3,damage});
                next.editor_texts.push_back({X(31),Y(184),16,88,3,size_line});
                next.editor_texts.push_back({X(31),Y(201),16,88,3,planet_line});
                // The rest only once the monster has been met (kill counts).
                const auto met=read_word(kills+4u*cursor);
                if(why.empty()&&met){
                    const auto entry=table+24u*cursor;
                    const auto name_id=int32_t(read_word(entry+8)&0xFFFFu),value_id=int32_t(read_word(entry+12)&0xFFFFu),detail_id=int32_t(read_word(entry+12)>>16);
                    std::string name,value,detail,count;
                    if(!text_of(name_id,name)||!text_of(value_id,value))why="Monsterpedia entry "+std::to_string(cursor);
                    else if(detail_id==0xFFFF?!help_sprintf(plain_fmt,0,"",detail):!text_of(detail_id,detail))why="Monsterpedia detail "+std::to_string(cursor);
                    else if(!help_sprintf(count_fmt,int(met&0xFFFFu),killed,count))why="Monsterpedia count format "+count_fmt;
                    else{
                        // The arrows go with their words; 2 while held (left 0x8000, right 0x2000).
                        const auto pad=data(0x00138180u),held=guest_range(pad,0x1C4)?read_word(pad+0x1C0):0u;
                        if(cursor>=2)next.page_arrows[0]=held&0x8000u?2:1;
                        if(cursor<read_word(next_at))next.page_arrows[1]=held&0x2000u?2:1;
                        if(cursor<read_word(next_at))next.editor_texts.push_back({X(432),Y(276),16,30,3,nextw});
                        if(cursor>=2)next.editor_texts.push_back({X(55),Y(276),16,70,3,prev});
                        next.editor_texts.push_back({256.f,Y(276),16,170,editor_centre,name});
                        next.editor_texts.push_back({X(156),Y(185),16,90,3,value});
                        next.editor_texts.push_back({X(156),Y(202),16,90,3,detail});
                        next.editor_texts.push_back({X(152),Y(228),16,190,editor_centre,count});
                        // dev.112: the game's frame (and the dark tracks under
                        // its bars) is hidden, so Native+ draws the four bars on
                        // its own tracks: width stat * 2.44 HUD units, at most
                        // 244, from x 31, as DrawItemStatsMenu does.
                        constexpr float tops[]={125.5f,173.5f,223.5f,272.5f};
                        for(unsigned b=0;b<4;++b){
                            const auto word=read_word(entry+16+4*(b/2));
                            const auto stat=int16_t((b&1)?word>>16:word&0xFFFFu);
                            const float w=std::min(244.f,std::max(0.f,float(int(float(stat)*2.44f))));
                            if(w>0)next.help_bars.push_back({X(31),X(31+w),(tops[b]+1.5f)/1.5f,(tops[b]+10.5f)/1.5f});
                        }
                    }
                }
                next.editor_texts.push_back({394.f,410.f,0,70,editor_prompt_exit,"Exit"});
            }
        }
        else if(specials_view(editor))apply_specials_texts(editor,blank,next,why);
        if(why.empty()&&text_page.label&&!(read_word(text_page.label+0x10)&hidden_bit))why="help text native ("+item_description_sample+")";
        if(why.empty()&&text_page.list)apply_help_list(text_page.list,editor,next,why);
        if(!why.empty()){help_log("native: "+why);restore_options();help_refused_source=source;return false;}
        if(editor!=View::help_log)help_blank_ids=std::move(blank);
        if(editor==View::help_monsterpedia&&!blank_help_formats({relocate(0x001AB9C0u),relocate(0x001AB9C8u),relocate(0x001AB9D8u)})){
            help_log("native: Monsterpedia formats not blanked");restore_options();help_refused_source=source;return false;}
        // Cheats and First Person Mode print their row line and value
        // through sprintf formats (count, "%s:" line, plain value): blank
        // them like Monsterpedia's while the page is on screen.
        if(editor==View::special_cheats||editor==View::special_first_person){
            const auto fmt_ok=editor==View::special_cheats?blank_help_formats({relocate(0x001AB9D8u),relocate(0x001AB9F8u)}):
                                                           blank_help_formats({relocate(0x001AB9C0u),relocate(0x001AB9F8u)});
            if(!fmt_ok){help_log("native: Specials formats not blanked");restore_options();help_refused_source=source;return false;}
        }
        if(specials_view(editor)){
            // The popup frame (0x8B fill, 0x8C rims, 0x8D banner): all three
            // go, the Native+ window replaces them. If they cannot be found
            // the frame stays under the window, as on the Help pages.
            std::string sprites;
            // dev.113: the preview pages keep their dark fills (0xD7/0xD8)
            // under the openings and lose only their light rims.
            const bool hidden=editor==View::special_skill_points?hide_help_sprites(gui,{0xD9,0xDA},sprites):
                              specials_list_view(editor)?hide_help_sprites(gui,{0xD9,0xDD},sprites):hide_help_sprites(gui,{0x8B,0x8C,0x8D},sprites);
            if(!hidden){restore_hidden_sprites();if(help_frame_logged!=source){help_frame_logged=source;log(OPENRAC_LOG_INFO,"Native+ Specials page: game frame kept: "+sprites);}}
        }
        if(editor==View::help_log){
            // The same window as Save and Load: its light rims only.
            std::string sprites,kept;
            if(!apply_shell_sprites(editor,obj+8u,sprites,kept)&&help_frame_logged!=source){help_frame_logged=source;log(OPENRAC_LOG_INFO,"Native+ Help Log: game frame kept: "+kept);}
        }
        if(editor==View::help_controller||editor==View::help_moves||editor==View::help_ship||editor==View::help_monsterpedia){
            // The game's rim sprites; if they cannot be found the frame
            // stays drawn under the Native+ window as in dev.103.
            // Monsterpedia: 0xAE/0xAF its dark fills, 0xB0/0xB1 its light
            // rims; all four go (dev.112), the bars are drawn by Native+.
            std::string sprites;
            const bool hidden=editor==View::help_controller?hide_help_sprites(gui,{0x8C},sprites):editor==View::help_moves?hide_help_sprites(gui,{0x98},sprites):editor==View::help_ship?hide_help_sprites(gui,{0xD2,0xD3},sprites):hide_help_sprites(gui,{0xAE,0xAF,0xB0,0xB1},sprites);
            // dev.108: glawks's dev.107 log shows the scale test failing on
            // all three pages (+12 holds ~3e-4, so it is not the scale): the
            // frame stays drawn under the Native+ window (whose trims cover the
            // rims). Log once per page, and keep the Monsterpedia formats.
            if(!hidden){restore_hidden_sprites();if(help_frame_logged!=source){help_frame_logged=source;log(OPENRAC_LOG_INFO,"Native+ Help page: game frame kept: "+sprites);}}
        }
        help_text_source=source;
        help_log(std::string("Native+ ")+(editor==View::help_log?"Help Log":editor==View::help_moves?"Moves":editor==View::help_controller?"Controller":editor==View::help_ship?"Ship Help":editor==View::special_cheats?"Cheats":editor==View::special_random?"Random Stuff":editor==View::special_first_person?"First Person Mode":editor==View::special_skill_points?"Skill Points":editor==View::special_movies?"Movies":editor==View::special_short_cuts?"Short Cuts":editor==View::special_movie_list?"Movie list":"Monsterpedia")+" page="+std::to_string(source)+" level="+std::to_string(help_st.level));
    }
    if(editor==View::help_items){
        // All or nothing: the title, Exit and paragraph must all be Native+,
        // or the Native+ window would cover a native text.
        const auto& e=editor_text;
        const auto owned=[&](uint32_t off){return std::any_of(e.labels.begin(),e.labels.end(),[&](const WeaponText& l){return l.field==obj+off+0x40;});};
        if(!owned(0x1b0)||!owned(0x240)||!help_paragraph_ok){
            help_log("native: labels title="+std::to_string(owned(0x1b0))+" exit="+std::to_string(owned(0x240))+" paragraph="+std::to_string(help_paragraph_ok)+" ("+editor_text_sample+")");
            restore_options();help_refused_source=source;return false;
        }
        help_log("Native+ mode="+std::to_string(read_word(obj+0x294))+" page="+std::to_string(source)+" level="+std::to_string(help_st.level));
    }
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// The pause pages call the level program's own copy of each menu function,
// not the executable's: a widget's callback is a level address, and the
// SDK's function(name) does not name those copies (dev.94 log: Help and
// Specials refused as "unknown widget slot=0"). Per-level addresses from
// rac2-decomp config/levels/functions.tsv (NTSC-U; 0 = not in that level).
constexpr LevelFunction level_functions[]={
{"func_L00_00346DB0",0x00346DB0u,{0x00346DB0,0x0033D188,0x0034DD28,0x00348488,0x0036A800,0x00359308,0x00388230,0x0033CE90,0x003552E8,0x00344118,0x0035B118,0x0035B6C8,0x0034C800,0x00350858,0x003514D8,0x0035FA78,0x0033EC90,0x0034A3C0,0x003630B8,0x00344DE0,0x0035CE30,0,0x0034A740,0x0034EE58,0x0033E418,0x00353348,0x003467A0,0,0,0,0x003477B8}},
    {"func_002CDA20",0x002CDA20u,{0x00346E80,0x0033D258,0x0034DDF8,0x00348558,0x0036A8D0,0x003593D8,0x00388300,0x0033CF60,0x003553B8,0x003441E8,0x0035B1E8,0x0035B798,0x0034C8D0,0x00350928,0x003515A8,0x0035FB48,0x0033ED60,0x0034A490,0x00363188,0x00344EB0,0x0035CF00,0,0x0034A810,0x0034EF28,0x0033E4E8,0x00353418,0x00346870,0,0,0,0x00347888}},
    {"func_002CF1D0",0x002CF1D0u,{0x00348630,0x0033EA08,0x0034F5A8,0x00349D08,0x0036C080,0x0035AB88,0x00389AB0,0x0033E710,0x00356B68,0x00345998,0x0035C998,0x0035CF48,0x0034E080,0x003520D8,0x00352D58,0x003612F8,0x00340510,0x0034BC40,0x00364938,0x00346660,0x0035E6B0,0,0x0034BFC0,0x003506D8,0x0033FC98,0x00354BC8,0x00348020,0,0,0,0x00349038}},
    {"func_002CF2B8",0x002CF2B8u,{0x00348718,0x0033EAF0,0x0034F690,0x00349DF0,0x0036C168,0x0035AC70,0x00389B98,0x0033E7F8,0x00356C50,0x00345A80,0x0035CA80,0x0035D030,0x0034E168,0x003521C0,0x00352E40,0x003613E0,0x003405F8,0x0034BD28,0x00364A20,0x00346748,0x0035E798,0,0x0034C0A8,0x003507C0,0x0033FD80,0x00354CB0,0x00348108,0,0,0,0x00349120}},
    // Weapons/Gadgets Help page (glawks's dev.95 log, level 2 pages 2653624
    // and 2654136): page update menu_page_update_pass_message (002D3400),
    // draw item_menu_draw via module_l00_call_handler_14 (L00_0034C8E8);
    // second text label update 002D35B8; help video menu_panel_draw
    // (002DA9A8) with UpdateMenuResourceStream (002DA328).
    {"func_002D3400",0x002D3400u,{0x0034C860,0x00342C38,0x003537D8,0x0034DF38,0x003702B0,0x0035EDB8,0x0038DCE0,0x00342940,0x0035AD98,0x00349BC8,0x00360BC8,0x00361178,0x003522B0,0x00356308,0x00356F88,0x00365528,0x00344740,0x0034FE70,0x00368B68,0x0034A890,0x003628E0,0,0x003501F0,0x00354908,0x00343EC8,0x00358DF8,0x0034C250,0,0,0,0x0034D268}},
    {"func_L00_0034C8E8",0u,{0x0034C8E8,0x00342CC0,0x00353860,0x0034DFC0,0x00370338,0x0035EE40,0x0038DD68,0x003429C8,0x0035AE20,0x00349C50,0x00360C50,0x00361200,0x00352338,0x00356390,0x00357010,0x003655B0,0x003447C8,0x0034FEF8,0x00368BF0,0x0034A918,0x00362968,0,0x00350278,0x00354990,0x00343F50,0x00358E80,0x0034C2D8,0,0,0,0x0034D2F0}},
    {"func_002D35B8",0x002D35B8u,{0x0034CA18,0x00342DF0,0x00353990,0x0034E0F0,0x00370468,0x0035EF70,0x0038DE98,0x00342AF8,0x0035AF50,0x00349D80,0x00360D80,0x00361330,0x00352468,0x003564C0,0x00357140,0x003656E0,0x003448F8,0x00350028,0x00368D20,0x0034AA48,0x00362A98,0,0x003503A8,0x00354AC0,0x00344080,0x00358FB0,0x0034C408,0,0,0,0x0034D420}},
    {"func_002DA328",0x002DA328u,{0x00353788,0x00349B60,0x0035A700,0x00354E60,0x003771D8,0x00365CE0,0x00394C08,0x00349868,0x00361CC0,0x00350AF0,0x00367AF0,0x003680A0,0x003591D8,0x0035D230,0x0035DEB0,0x0036C450,0x0034B668,0x00356D98,0x0036FA90,0x003517B8,0x00369808,0,0x00357118,0x0035B830,0x0034ADF0,0x0035FD20,0x00353178,0,0,0,0x00354190}},
    {"func_002DA9A8",0x002DA9A8u,{0x00353E08,0x0034A1E0,0x0035AD80,0x003554E0,0x00377858,0x00366360,0x00395288,0x00349EE8,0x00362340,0x00351170,0x00368170,0x00368720,0x00359858,0x0035D8B0,0x0035E530,0x0036CAD0,0x0034BCE8,0x00357418,0x00370110,0x00351E38,0x00369E88,0,0x00357798,0x0035BEB0,0x0034B470,0x003603A0,0x003537F8,0,0,0,0x00354810}},
    // Help Log and Moves (dev.100, glawks's dev.98 survey, level 2).
    {"func_L00_0034C038",0u,{0x0034C038,0x00342410,0x00352FB0,0x0034D710,0x0036FA88,0x0035E590,0x0038D4B8,0x00342118,0x0035A570,0x003493A0,0x003603A0,0x00360950,0x00351A88,0x00355AE0,0x00356760,0x00364D00,0x00343F18,0x0034F648,0x00368340,0x0034A068,0x003620B8,0,0x0034F9C8,0x003540E0,0x003436A0,0x003585D0,0x0034BA28,0,0,0,0x0034CA40}},
    {"func_L00_0034C060",0u,{0x0034C060,0x00342438,0x00352FD8,0x0034D738,0x0036FAB0,0x0035E5B8,0x0038D4E0,0x00342140,0x0035A598,0x003493C8,0x003603C8,0x00360978,0x00351AB0,0x00355B08,0x00356788,0x00364D28,0x00343F40,0x0034F670,0x00368368,0x0034A090,0x003620E0,0,0x0034F9F0,0x00354108,0x003436C8,0x003585F8,0x0034BA50,0,0,0,0x0034CA68}},
    {"func_002D4E48",0x002D4E48u,{0x0034E2A8,0x00344680,0x00355220,0x0034F980,0x00371CF8,0x00360800,0x0038F728,0x00344388,0x0035C7E0,0x0034B610,0x00362610,0x00362BC0,0x00353CF8,0x00357D50,0x003589D0,0x00366F70,0x00346188,0x003518B8,0x0036A5B0,0x0034C2D8,0x00364328,0,0x00351C38,0x00356350,0x00345910,0x0035A840,0x0034DC98,0,0,0,0x0034ECB0}},
    {"func_002D4FF0",0x002D4FF0u,{0x0034E450,0x00344828,0x003553C8,0x0034FB28,0x00371EA0,0x003609A8,0x0038F8D0,0x00344530,0x0035C988,0x0034B7B8,0x003627B8,0x00362D68,0x00353EA0,0x00357EF8,0x00358B78,0x00367118,0x00346330,0x00351A60,0x0036A758,0x0034C480,0x003644D0,0,0x00351DE0,0x003564F8,0x00345AB8,0x0035A9E8,0x0034DE40,0,0,0,0x0034EE58}},
    {"func_002D5EC0",0x002D5EC0u,{0x0034F320,0x003456F8,0x00356298,0x003509F8,0x00372D70,0x00361878,0x003907A0,0x00345400,0x0035D858,0x0034C688,0x00363688,0x00363C38,0x00354D70,0x00358DC8,0x00359A48,0x00367FE8,0x00347200,0x00352930,0x0036B628,0x0034D350,0x003653A0,0,0x00352CB0,0x003573C8,0x00346988,0x0035B8B8,0x0034ED10,0,0,0,0x0034FD28}},
    {"func_002D8338",0x002D8338u,{0x00351798,0x00347B70,0x00358710,0x00352E70,0x003751E8,0x00363CF0,0x00392C18,0x00347878,0x0035FCD0,0x0034EB00,0x00365B00,0x003660B0,0x003571E8,0x0035B240,0x0035BEC0,0x0036A460,0x00349678,0x00354DA8,0x0036DAA0,0x0034F7C8,0x00367818,0,0x00355128,0x00359840,0x00348E00,0x0035DD30,0x00351188,0,0,0,0x003521A0}},
    {"func_002D89D8",0x002D89D8u,{0x00351E38,0x00348210,0x00358DB0,0x00353510,0x00375888,0x00364390,0x003932B8,0x00347F18,0x00360370,0x0034F1A0,0x003661A0,0x00366750,0x00357888,0x0035B8E0,0x0035C560,0x0036AB00,0x00349D18,0x00355448,0x0036E140,0x0034FE68,0x00367EB8,0,0x003557C8,0x00359EE0,0x003494A0,0x0035E3D0,0x00351828,0,0,0,0x00352840}},
    // Controller and Ship Help (dev.103, glawks's dev.98 survey, level 2).
    // Monsterpedia (dev.107): menu_handle_item_list_input / DrawItemStatsMenu.
    {"func_002CDB30",0x002CDB30u,{0x00346F90,0x0033D368,0x0034DF08,0x00348668,0x0036A9E0,0x003594E8,0x00388410,0x0033D070,0x003554C8,0x003442F8,0x0035B2F8,0x0035B8A8,0x0034C9E0,0x00350A38,0x003516B8,0x0035FC58,0x0033EE70,0x0034A5A0,0x00363298,0x00344FC0,0x0035D010,0,0x0034A920,0x0034F038,0x0033E5F8,0x00353528,0x00346980,0,0,0,0x00347998}},
    {"func_002CDD88",0x002CDD88u,{0x003471E8,0x0033D5C0,0x0034E160,0x003488C0,0x0036AC38,0x00359740,0x00388668,0x0033D2C8,0x00355720,0x00344550,0x0035B550,0x0035BB00,0x0034CC38,0x00350C90,0x00351910,0x0035FEB0,0x0033F0C8,0x0034A7F8,0x003634F0,0x00345218,0x0035D268,0,0x0034AB78,0x0034F290,0x0033E850,0x00353780,0x00346BD8,0,0,0,0x00347BF0}},
    {"func_002CC490",0x002CC490u,{0x003458F0,0x0033BCC8,0x0034C868,0x00346FC8,0x00369340,0x00357E48,0x00386D70,0x0033B9D0,0x00353E28,0x00342C58,0x00359C58,0x0035A208,0x0034B340,0x0034F398,0x00350018,0x0035E5B8,0x0033D7D0,0x00348F00,0x00361BF8,0x00343920,0x0035B970,0,0x00349280,0x0034D998,0x0033CF58,0x00351E88,0x003452E0,0,0,0,0x003462F8}},
    {"func_002D36A0",0x002D36A0u,{0x0034CB00,0x00342ED8,0x00353A78,0x0034E1D8,0x00370550,0x0035F058,0x0038DF80,0x00342BE0,0x0035B038,0x00349E68,0x00360E68,0x00361418,0x00352550,0x003565A8,0x00357228,0x003657C8,0x003449E0,0x00350110,0x00368E08,0x0034AB30,0x00362B80,0,0x00350490,0x00354BA8,0x00344168,0x00359098,0x0034C4F0,0,0,0,0x0034D508}},
    {"func_002D3FA0",0x002D3FA0u,{0x0034D400,0x003437D8,0x00354378,0x0034EAD8,0x00370E50,0x0035F958,0x0038E880,0x003434E0,0x0035B938,0x0034A768,0x00361768,0x00361D18,0x00352E50,0x00356EA8,0x00357B28,0x003660C8,0x003452E0,0x00350A10,0x00369708,0x0034B430,0x00363480,0,0x00350D90,0x003554A8,0x00344A68,0x00359998,0x0034CDF0,0,0,0,0x0034DE08}},
    {"func_002D5048",0x002D5048u,{0x0034E4A8,0x00344880,0x00355420,0x0034FB80,0x00371EF8,0x00360A00,0x0038F928,0x00344588,0x0035C9E0,0x0034B810,0x00362810,0x00362DC0,0x00353EF8,0x00357F50,0x00358BD0,0x00367170,0x00346388,0x00351AB8,0x0036A7B0,0x0034C4D8,0x00364528,0,0x00351E38,0x00356550,0x00345B10,0x0035AA40,0x0034DE98,0,0,0,0x0034EEB0}},
    {"func_002D50F0",0x002D50F0u,{0x0034E550,0x00344928,0x003554C8,0x0034FC28,0x00371FA0,0x00360AA8,0x0038F9D0,0x00344630,0x0035CA88,0x0034B8B8,0x003628B8,0x00362E68,0x00353FA0,0x00357FF8,0x00358C78,0x00367218,0x00346430,0x00351B60,0x0036A858,0x0034C580,0x003645D0,0,0x00351EE0,0x003565F8,0x00345BB8,0x0035AAE8,0x0034DF40,0,0,0,0x0034EF58}},
    {"func_002DAD18",0x002DAD18u,{0x00354178,0x0034A550,0x0035B0F0,0x00355850,0x00377BC8,0x003666D0,0x003955F8,0x0034A258,0x003626B0,0x003514E0,0x003684E0,0x00368A90,0x00359BC8,0x0035DC20,0x0035E8A0,0x0036CE40,0x0034C058,0x00357788,0x00370480,0x003521A8,0x0036A1F8,0,0x00357B08,0x0035C220,0x0034B7E0,0x00360710,0x00353B68,0,0,0,0x00354B80}},
    {"func_002DAE90",0x002DAE90u,{0x003542F0,0x0034A6C8,0x0035B268,0x003559C8,0x00377D40,0x00366848,0x00395770,0x0034A3D0,0x00362828,0x00351658,0x00368658,0x00368C08,0x00359D40,0x0035DD98,0x0035EA18,0x0036CFB8,0x0034C1D0,0x00357900,0x003705F8,0x00352320,0x0036A370,0,0x00357C80,0x0035C398,0x0034B958,0x00360888,0x00353CE0,0,0,0,0x00354CF8}},
    // Specials sub-pages (dev.113). Cheats: glawks's dev.95 log (level 2,
    // 0034F988/0034FBC8). Random Stuff and First Person Mode from rac2-decomp
    // (extras_menu_*, menu_handle_page_toggle_input/menu_toggle_option_draw).
    {"func_002CF5B0",0x002CF5B0u,{0x00348A10,0x0033EDE8,0x0034F988,0x0034A0E8,0x0036C460,0x0035AF68,0x00389E90,0x0033EAF0,0x00356F48,0x00345D78,0x0035CD78,0x0035D328,0x0034E460,0x003524B8,0x00353138,0x003616D8,0x003408F0,0x0034C020,0x00364D18,0x00346A40,0x0035EA90,0,0x0034C3A0,0x00350AB8,0x00340078,0x00354FA8,0x00348400,0,0,0,0x00349418}},
    {"func_002CF7F0",0x002CF7F0u,{0x00348C50,0x0033F028,0x0034FBC8,0x0034A328,0x0036C6A0,0x0035B1A8,0x0038A0D0,0x0033ED30,0x00357188,0x00345FB8,0x0035CFB8,0x0035D568,0x0034E6A0,0x003526F8,0x00353378,0x00361918,0x00340B30,0x0034C260,0x00364F58,0x00346C80,0x0035ECD0,0,0x0034C5E0,0x00350CF8,0x003402B8,0x003551E8,0x00348640,0,0,0,0x00349658}},
    {"func_002D16C8",0x002D16C8u,{0x0034AB28,0x00340F00,0x00351AA0,0x0034C200,0x0036E578,0x0035D080,0x0038BFA8,0x00340C08,0x00359060,0x00347E90,0x0035EE90,0x0035F440,0x00350578,0x003545D0,0x00355250,0x003637F0,0x00342A08,0x0034E138,0x00366E30,0x00348B58,0x00360BA8,0,0x0034E4B8,0x00352BD0,0x00342190,0x003570C0,0x0034A518,0,0,0,0x0034B530}},
    {"func_002D1970",0x002D1970u,{0x0034ADD0,0x003411A8,0x00351D48,0x0034C4A8,0x0036E820,0x0035D328,0x0038C250,0x00340EB0,0x00359308,0x00348138,0x0035F138,0x0035F6E8,0x00350820,0x00354878,0x003554F8,0x00363A98,0x00342CB0,0x0034E3E0,0x003670D8,0x00348E00,0x00360E50,0,0x0034E760,0x00352E78,0x00342438,0x00357368,0x0034A7C0,0,0,0,0x0034B7D8}},
    {"func_002D2838",0x002D2838u,{0x0034BC98,0x00342070,0x00352C10,0x0034D370,0x0036F6E8,0x0035E1F0,0x0038D118,0x00341D78,0x0035A1D0,0x00349000,0x00360000,0x003605B0,0x003516E8,0x00355740,0x003563C0,0x00364960,0x00343B78,0x0034F2A8,0x00367FA0,0x00349CC8,0x00361D18,0,0x0034F628,0x00353D40,0x00343300,0x00358230,0x0034B688,0,0,0,0x0034C6A0}},
    {"func_002D2918",0x002D2918u,{0x0034BD78,0x00342150,0x00352CF0,0x0034D450,0x0036F7C8,0x0035E2D0,0x0038D1F8,0x00341E58,0x0035A2B0,0x003490E0,0x003600E0,0x00360690,0x003517C8,0x00355820,0x003564A0,0x00364A40,0x00343C58,0x0034F388,0x00368080,0x00349DA8,0x00361DF8,0,0x0034F708,0x00353E20,0x003433E0,0x00358310,0x0034B768,0,0,0,0x0034C780}},
    // Skill Points and Movies: glawks's dev.95 log (level 2, 0034FFC0/00350180
    // and 003505A8/00350940). Short Cuts and the movie list from rac2-decomp.
    {"func_002CFBE8",0x002CFBE8u,{0x00349048,0x0033F420,0x0034FFC0,0x0034A720,0x0036CA98,0x0035B5A0,0x0038A4C8,0x0033F128,0x00357580,0x003463B0,0x0035D3B0,0x0035D960,0x0034EA98,0x00352AF0,0x00353770,0x00361D10,0x00340F28,0x0034C658,0x00365350,0x00347078,0x0035F0C8,0,0x0034C9D8,0x003510F0,0x003406B0,0x003555E0,0x00348A38,0,0,0,0x00349A50}},
    {"func_002CFDA8",0x002CFDA8u,{0x00349208,0x0033F5E0,0x00350180,0x0034A8E0,0x0036CC58,0x0035B760,0x0038A688,0x0033F2E8,0x00357740,0x00346570,0x0035D570,0x0035DB20,0x0034EC58,0x00352CB0,0x00353930,0x00361ED0,0x003410E8,0x0034C818,0x00365510,0x00347238,0x0035F288,0,0x0034CB98,0x003512B0,0x00340870,0x003557A0,0x00348BF8,0,0,0,0x00349C10}},
    {"func_002D01D0",0x002D01D0u,{0x00349630,0x0033FA08,0x003505A8,0x0034AD08,0x0036D080,0x0035BB88,0x0038AAB0,0x0033F710,0x00357B68,0x00346998,0x0035D998,0x0035DF48,0x0034F080,0x003530D8,0x00353D58,0x003622F8,0x00341510,0x0034CC40,0x00365938,0x00347660,0x0035F6B0,0,0x0034CFC0,0x003516D8,0x00340C98,0x00355BC8,0x00349020,0,0,0,0x0034A038}},
    {"func_002D0568",0x002D0568u,{0x003499C8,0x0033FDA0,0x00350940,0x0034B0A0,0x0036D418,0x0035BF20,0x0038AE48,0x0033FAA8,0x00357F00,0x00346D30,0x0035DD30,0x0035E2E0,0x0034F418,0x00353470,0x003540F0,0x00362690,0x003418A8,0x0034CFD8,0x00365CD0,0x003479F8,0x0035FA48,0,0x0034D358,0x00351A70,0x00341030,0x00355F60,0x003493B8,0,0,0,0x0034A3D0}},
    {"func_002D0FA0",0x002D0FA0u,{0x0034A400,0x003407D8,0x00351378,0x0034BAD8,0x0036DE50,0x0035C958,0x0038B880,0x003404E0,0x00358938,0x00347768,0x0035E768,0x0035ED18,0x0034FE50,0x00353EA8,0x00354B28,0x003630C8,0x003422E0,0x0034DA10,0x00366708,0x00348430,0x00360480,0,0x0034DD90,0x003524A8,0x00341A68,0x00356998,0x00349DF0,0,0,0,0x0034AE08}},
    {"func_002D1228",0x002D1228u,{0x0034A688,0x00340A60,0x00351600,0x0034BD60,0x0036E0D8,0x0035CBE0,0x0038BB08,0x00340768,0x00358BC0,0x003479F0,0x0035E9F0,0x0035EFA0,0x003500D8,0x00354130,0x00354DB0,0x00363350,0x00342568,0x0034DC98,0x00366990,0x003486B8,0x00360708,0,0x0034E018,0x00352730,0x00341CF0,0x00356C20,0x0034A078,0,0,0,0x0034B090}},
    {"func_002D0930",0x002D0930u,{0x00349D90,0x00340168,0x00350D08,0x0034B468,0x0036D7E0,0x0035C2E8,0x0038B210,0x0033FE70,0x003582C8,0x003470F8,0x0035E0F8,0x0035E6A8,0x0034F7E0,0x00353838,0x003544B8,0x00362A58,0x00341C70,0x0034D3A0,0x00366098,0x00347DC0,0x0035FE10,0,0x0034D720,0x00351E38,0x003413F8,0x00356328,0x00349780,0,0,0,0x0034A798}},
    {"func_002D0B98",0x002D0B98u,{0x00349FF8,0x003403D0,0x00350F70,0x0034B6D0,0x0036DA48,0x0035C550,0x0038B478,0x003400D8,0x00358530,0x00347360,0x0035E360,0x0035E910,0x0034FA48,0x00353AA0,0x00354720,0x00362CC0,0x00341ED8,0x0034D608,0x00366300,0x00348028,0x00360078,0,0x0034D988,0x003520A0,0x00341660,0x00356590,0x003499E8,0,0,0,0x0034AA00}},
    // Save and Load (dev.118), rac2-decomp: the slot list's draw 002DDA10 with
    // the update of Save (002DCB58, or 002DD400 with its confirm page) or
    // Load (002DCFE8).
    {"func_002DCB58",0x002DCB58u,{0x00355FB8,0x0034C390,0x0035CF30,0x00357690,0x00379A08,0x00368510,0x00397438,0x0034C098,0x003644F0,0x00353320,0x0036A320,0x0036A8D0,0x0035BA08,0x0035FA60,0x003606E0,0x0036EC80,0x0034DE98,0x003595C8,0x003722C0,0x00353FE8,0x0036C038,0,0x00359948,0x0035E060,0x0034D620,0x00362550,0x003559A8,0,0,0,0x003569C0}},
    {"func_002DCFE8",0x002DCFE8u,{0x00356448,0x0034C820,0x0035D3C0,0x00357B20,0x00379E98,0x003689A0,0x003978C8,0x0034C528,0x00364980,0x003537B0,0x0036A7B0,0x0036AD60,0x0035BE98,0x0035FEF0,0x00360B70,0x0036F110,0x0034E328,0x00359A58,0x00372750,0x00354478,0x0036C4C8,0,0x00359DD8,0x0035E4F0,0x0034DAB0,0x003629E0,0x00355E38,0,0,0,0x00356E50}},
    {"func_002DD400",0x002DD400u,{0x00356860,0x0034CC38,0x0035D7D8,0x00357F38,0x0037A2B0,0x00368DB8,0x00397CE0,0x0034C940,0x00364D98,0x00353BC8,0x0036ABC8,0x0036B178,0x0035C2B0,0x00360308,0x00360F88,0x0036F528,0x0034E740,0x00359E70,0x00372B68,0x00354890,0x0036C8E0,0,0x0035A1F0,0x0035E908,0x0034DEC8,0x00362DF8,0x00356250,0,0,0,0x00357268}},
    {"func_002DDA10",0x002DDA10u,{0x00356E70,0x0034D248,0x0035DDE8,0x00358548,0x0037A8C0,0x003693C8,0x003982F0,0x0034CF50,0x003653A8,0x003541D8,0x0036B1D8,0x0036B788,0x0035C8C0,0x00360918,0x00361598,0x0036FB38,0x0034ED50,0x0035A480,0x00373178,0x00354EA0,0x0036CEF0,0,0x0035A800,0x0035EF18,0x0034E4D8,0x00363408,0x00356860,0,0,0,0x00357878}},
    // Save: the overwrite question (dev.128) and the place name.
    {"func_002DBB78",0x002DBB78u,{0x00354FD8,0x0034B3B0,0x0035BF50,0x003566B0,0x00378A28,0x00367530,0x00396458,0x0034B0B8,0x00363510,0x00352340,0x00369340,0x003698F0,0x0035AA28,0x0035EA80,0x0035F700,0x0036DCA0,0x0034CEB8,0x003585E8,0x003712E0,0x00353008,0x0036B058,0,0x00358968,0x0035D080,0x0034C640,0x00361570,0x003549C8,0,0,0,0x003559E0}},
    {"func_002DBC10",0x002DBC10u,{0x00355070,0x0034B448,0x0035BFE8,0x00356748,0x00378AC0,0x003675C8,0x003964F0,0x0034B150,0x003635A8,0x003523D8,0x003693D8,0x00369988,0x0035AAC0,0x0035EB18,0x0035F798,0x0036DD38,0x0034CF50,0x00358680,0x00371378,0x003530A0,0x0036B0F0,0,0x00358A00,0x0035D118,0x0034C6D8,0x00361608,0x00354A60,0,0,0,0x00355A78}},
    {"func_002C9B88",0x002C9B88u,{0x00342FE8,0x003393C0,0x00349F60,0x003446C0,0x00366A38,0x00355540,0x00384468,0x003390C8,0x00351520,0x00340350,0x00357350,0x00357900,0x00348A38,0x0034CA90,0x0034D710,0x0035BCB0,0x0033AEC8,0x003465F8,0x0035F2F0,0x00341018,0x00359068,0,0x00346978,0x0034B090,0x0033A650,0x0034F580,0x003429D8,0,0,0,0x003439F0}},
    {"func_002DC900",0x002DC900u,{0x00355D68,0x0034C140,0x0035CCE0,0x00357440,0x003797B8,0x003682C0,0x003971E8,0x0034BE48,0x003642A0,0x003530D0,0x0036A0D0,0x0036A680,0x0035B7B8,0x0035F810,0x00360490,0x0036EA30,0x0034DC48,0x00359378,0x00372070,0x00353D98,0x0036BDE8,0,0x003596F8,0x0035DE10,0x0034D3D0,0x00362300,0x00355758,0,0,0,0x00356770}},
    {"func_002CC6B0",0x002CC6B0u,{0x00345B10,0x0033BEE8,0x0034CA88,0x003471E8,0x00369560,0x00358068,0x00386F90,0x0033BBF0,0x00354048,0x00342E78,0x00359E78,0x0035A428,0x0034B560,0x0034F5B8,0x00350238,0x0035E7D8,0x0033D9F0,0x00349120,0x00361E18,0x00343B40,0x0035BB90,0,0x003494A0,0x0034DBB8,0x0033D178,0x003520A8,0x00345500,0,0,0,0x00346518}},
    // snd_play_from_global_bank, for the mouse.
    {"func_002E5E58",0x002E5E58u,{0x0035F508,0x003558E0,0x00366C90,0x00360BE0,0x00382F58,0x00371A60,0x003A0AA8,0x003555E8,0x0036DA40,0x0035C990,0x00373870,0x00373E20,0x00364F58,0x00368FB0,0x00369C30,0x003781D0,0x003573E8,0x00362B18,0x0037B810,0x0035D538,0x003755E0,0,0x00362E98,0x003675B0,0x00356B70,0x0036BAA0,0x0035EEF8,0,0,0,0x0035FF10}},
    // DrawFramebufferRect: a plain box among the game's own 2D, for the vendor.
    {"func_00285548",0x00285548u,{0x002F0B40,0x002E5EA8,0x002F4A48,0x002F1A48,0x00311888,0x00309068,0x00330018,0x002E6D60,0x002FC828,0x002ECEC0,0x0030B580,0x00302FF0,0x002F4398,0x002FB190,0x002F86C8,0x00309668,0x002E9F38,0x002F19B0,0x0030B348,0x002EE378,0x00304CB8,0,0x002F64D0,0x002FABF0,0x002EF280,0x00303638,0x002F0DA0,0,0,0,0x002F78A0}},
    // The vendors: an icon of a set, an icon drawn with four corner colours, the
    // drawing's limits, and the platinum bolts left to spend.
    {"func_0028E588",0x0028E588u,{0x002F9E78,0x002EF408,0x002FDFA8,0x002FAFA8,0x0031ABC0,0x003123B8,0x00339350,0x002F0098,0x00305E10,0x002F61F8,0x003148D0,0x0030C550,0x002FD6D0,0x003044C8,0x00301A00,0x003129B8,0x002F3270,0x002FACE8,0x00314680,0x002F7738,0x0030DFF0,0,0x002FF808,0x00303F28,0x002F85B8,0x0030C988,0x002FA0D8,0,0,0,0x00300BD8}},
    {"func_0028EA58",0x0028EA58u,{0x002FA348,0x002EF8D8,0x002FE478,0x002FB478,0x0031B090,0x00312888,0x00339820,0x002F0568,0x003062E0,0x002F66C8,0x00314DA0,0x0030CA20,0x002FDBA0,0x00304998,0x00301ED0,0x00312E88,0x002F3740,0x002FB1B8,0x00314B50,0x002F7C08,0x0030E4C0,0,0x002FFCD8,0x003043F8,0x002F8A88,0x0030CE58,0x002FA5A8,0,0,0,0x003010A8}},
    {"func_002FC620",0x002FC620u,{0x0037B5C8,0x00371888,0x00382D78,0x0037CB38,0x0039F060,0x003907B8,0x003BCA20,0x003716A0,0x00389C78,0x00378AF0,0x00392498,0x0038FE30,0x00380E40,0x00384F28,0x00385D78,0x00397120,0x00373290,0x0037EBF0,0x00397770,0x00379720,0x00391470,0,0x0037ED48,0x00383460,0x00372850,0x0038A660,0x0037AD70,0,0,0,0x0037BCF8}},
    {"func_002B0D70",0x002B0D70u,{0x003269A8,0x0031C698,0x0032BA88,0x003275D0,0x00348F70,0x0033D238,0x00366D10,0x0031D0A0,0x00335680,0x003231D8,0x0033EF98,0x00338DA8,0x0032A308,0x0032F818,0x0032E7E0,0x0033E938,0x0031EF70,0x00328C58,0x003411F0,0x00323E40,0x0033BDC8,0,0x0032B358,0x0032FA70,0x003224B0,0x003373E0,0x00325DE0,0,0,0,0x0032B2F0}},
};
const LevelFunction* level_function_entry(const char* name){
    const auto first=first_disc()?std::begin(level_functions):disc->level_functions;
    const auto last=first_disc()?std::end(level_functions):disc->level_functions_end;
    const auto found=std::find_if(first,last,[&](const LevelFunction& f){return !std::strcmp(f.name,name);});
    return found==last?nullptr:found;
}
uint32_t level_function_address(int level,const char* name){
    const auto* f=level_function_entry(name);
    // The title screen runs the executable itself.
    return !f?0:level<0?(title_page?f->exe:0):level<31?f->at[level]:0;
}
bool level_function(uint32_t address,int level,const char* name){
    const auto at=level_function_address(level,name);
    if(at&&address==at)return true;
    const auto* f=level_function_entry(name);
    return native_function(address,f?f->exe:0,name);
}
// The page on screen is Help (tab 0) or Specials (tab 2) by its own widget,
// whether Native+ draws it or it stays native. Returns the tab, or -1.
int native_tab_page(uint32_t source,int level){
    if(!api->relocate_data||!guest_range(source,0x130))return -1;
    const auto gui_addr=relocate(0x001A8CFCu);
    const auto gui=guest_range(gui_addr,4)?read_word(gui_addr):0;
    if(!guest_range(gui,0x3C108u))return -1;
    const auto list=menu_object(gui,0x3BE08u),tab=read_word(list+0x2FC);
    if((tab!=0&&tab!=2)||read_word(list+0x220)!=1||read_word(list+0x1CC)!=(tab==0?7u:6u))return -1;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xEC+4*i);
        if(!guest_range(w,0x28))continue;
        if(level_function(read_word(w),level,tab==0?"func_L00_00346DB0":"func_002CF1D0")&&level_function(read_word(w+4),level,tab==0?"func_002CDA20":"func_002CF2B8"))return int(tab);
    }
    return -1;
}
// Help and Specials: tabs 0 and 2 of the shared tab menu (rac2-decomp
// 0033F030-g8 tab_menu_switch_tab, 00341A88 tab_menu_draw_icons). Options is
// tab 1. Same Default-theme redraw as Options; the row icons are the game's
// own HUD icons, upscaled by the runtime icon pipeline. All or nothing: if
// any icon is not ready the page stays native.
// tab_menu_draw_icons: Help (mode 0) and Options (1) records are frames of
// the tab's icon (Help 6 = icon 60055); Specials (2) records are icon ids
// drawn at frame 0, except 5 = icon 60062 frame 5 (glawks's dev.96 log:
// Specials "icons not ready 5/6" when its ids were read as frames).
PageIcon tab_icon(unsigned tab,uint32_t id,uint32_t record){
    if(tab==2){
        if(record==5)return {60062u,5u,0};
        if(!record||record>=0xffffu)return {};
        return {unsigned(record),0u,0};
    }
    if(tab==0&&record==6)return {60055u,0u,0};
    if(!id||id>=0xffffu||record>15)return {};
    return {unsigned(id),unsigned(record),0};
}
void collect_tab_icons(std::vector<PageIcon>& out){
    if(!api->relocate_data||!themed_pages())return;
    const auto ids=relocate(0x001AE0C8u),records=relocate(0x002652F0u);
    for(unsigned tab:{0u,2u}){
        if(!guest_range(ids+4*tab,4)||!guest_range(records+0x20*tab,0x20))continue;
        for(unsigned i=0;i<(tab?6u:7u);++i){
            const auto k=tab_icon(tab,read_word(ids+4*tab),read_word(records+0x20*tab+4*i));
            if(k.icon&&std::find(out.begin(),out.end(),k)==out.end())out.push_back(k);
        }
    }
}
// Game text without control codes: line breaks become spaces.
std::string plain_text(const std::string& raw);
std::string plain_game_text(int32_t id,size_t cap){
    if(!original_text_lookup||id<=0||id>=0xffff)return {};
    return plain_text(raw_game_text(uint32_t(original_text_lookup(id)),cap));
}
// A text as the game's menus show it. OpenRAC's own rows (Mods, Planets, Video
// in place of 16:9) are answered above the hook, so the hook's original does
// not know them: this asks the game's lookup itself, by its address.
std::string shown_game_text(int32_t id,size_t cap){
    const auto at=exe_address(0x00288FB8u);
    if(void* const f=at&&api->function_at&&id>0&&id<0xffff?api->function_at(at):nullptr){
        auto text=plain_text(raw_game_text(uint32_t(reinterpret_cast<TextLookup>(f)(id)),cap));
        if(!text.empty())return text;
    }
    return plain_game_text(id,cap);
}
std::string plain_text(const std::string& raw){
    std::string out;
    for(unsigned char c:raw){if(c==1||c=='\n'){if(!out.empty()&&out.back()!=' ')out+=' ';}else if(game_letter(c))out+=char(c);else odd_byte(c);}
    while(!out.empty()&&out.back()==' ')out.pop_back();
    return out;
}
void tab_log(const std::string& msg){if(msg!=tab_status){tab_status=msg;log(OPENRAC_LOG_INFO,"Native+ tab page: "+msg);}}
bool sync_tab_page(const openrac_play_status& st,uint32_t source,uint32_t list){
    if(!guest_range(source,0x130)||!guest_range(list,0x300))return false;
    const auto tab=read_word(list+0x2FC);
    if(tab!=0&&tab!=2)return false;
    const char* name=tab==0?"Help":"Specials";
    // dev.108: these were silent (glawks's dev.107 log has no tab line).
    if(!themed_pages()||!original_text_lookup||!api->setting_bool||!api->setting_bool(self,"weapons_hd_icons")){
        tab_log(std::string(name)+" native: themed="+std::to_string(themed_pages())+" text="+std::to_string(original_text_lookup!=nullptr)+
                " hd_icons="+std::to_string(api->setting_bool&&api->setting_bool(self,"weapons_hd_icons")));return false;}
    const unsigned count=tab==0?7u:6u;
    const auto fail=[&](const std::string& why){tab_log(std::string(name)+" native: "+why);return false;};
    if(read_word(list+0x1CC)!=count||read_word(list+0x220)!=1)return fail("list count="+std::to_string(read_word(list+0x1CC))+" enabled="+std::to_string(read_word(list+0x220)));
    const auto selected=read_word(list+0x1B8+4*tab);
    if(selected>=count||read_word(list+0x228+0x50)!=selected)return fail("cursor="+std::to_string(selected)+"/"+std::to_string(read_word(list+0x228+0x50)));
    const auto table=read_word(list+(tab==0?0x2F0u:0x2F8u));
    if(!page_range(table,20u*count+8))return fail("table="+std::to_string(table));
    // The page's own widget (glawks's dev.95 log, level 2): Help update
    // pad_update_input_callback_with_request (L00_00346DB0) / draw
    // menu_draw_centered_prompt (002CDA20); Specials update
    // menu_handle_input_send_selection_or_refuse (002CF1D0) / draw 002CF2B8.
    // The description label (002CC6B0) may sit beside it; nothing else.
    const char* update_name=tab==0?"func_L00_00346DB0":"func_002CF1D0";
    const char* draw_name=tab==0?"func_002CDA20":"func_002CF2B8";
    std::vector<HiddenPanel> found;bool main_widget=false;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xEC+4*i);if(!w)continue;
        if(!guest_range(w,0x28))return fail("widget address");
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if(!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu)return fail("widget callbacks");
        if(std::any_of(found.begin(),found.end(),[&](const HiddenPanel& p){return p.address==w;}))continue;
        const bool page=level_function(u,st.level,update_name)&&level_function(d,st.level,draw_name);
        const bool label=level_function(d,st.level,"func_002CC6B0");
        if(!page&&!label){
            char msg[200];std::snprintf(msg,sizeof msg,"unknown widget slot=%u update=%08X draw=%08X expected %08X/%08X or label draw %08X (level %d)",i,u,d,
                level_function_address(st.level,update_name),level_function_address(st.level,draw_name),level_function_address(st.level,"func_002CC6B0"),st.level);
            return fail(msg);
        }
        main_widget|=page;
        found.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(!main_widget||found.size()>2)return fail("widgets="+std::to_string(found.size())+" main="+std::to_string(main_widget));
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::options;next.cursor=int(selected);
    next.title=plain_game_text(tab==0?disc_text(0x2D55):disc_text(0x31FE),64);
    if(next.title.empty())next.title=say(tab==0?"Help":"Specials Menu");
    // Description: tab_menu_get_selected_value (00341558); locked Specials
    // rows (3+) have none until the game unlocks them.
    const auto values=relocate(0x00265290u),unlocked=relocate(0x001A7A0Au);
    for(unsigned i=0;i<count;++i){
        Row r{};r.kind=OPENRAC_UI_BUTTON;
        r.label=plain_game_text(int32_t(read_word(table+20u*i+4)),64);
        if(r.label.empty())return fail("row "+std::to_string(i)+" text="+std::to_string(read_word(table+20u*i+4)));
        uint32_t text=guest_range(values+32*tab+4*i,4)?read_word(values+32*tab+4*i):0;
        if(tab==2&&i>=3&&guest_range(unlocked&~3u,4)&&api->memory[unlocked]==0)text=0;
        r.full_label=plain_game_text(int32_t(text),1024);
        next.rows.push_back(std::move(r));
    }
    const auto icon_id=read_word(list+0x1C4),frames=read_word(list+0x1C8);
    if(!guest_range(frames,4*count))return fail("icon records");
    {   std::lock_guard<std::mutex> lock(runtime_icons_mutex);
        unsigned missing=0;
        for(unsigned i=0;i<count;++i){
            const auto k=tab_icon(tab,icon_id,read_word(frames+4*i));
            const int slot=k.icon?page_icon_slot(k.icon,k.frame):-1;
            if(slot<0){++missing;continue;}
            IconDraw d{};d.slot=slot;d.icon=k.icon;d.frame=k.frame;
            d.tint=guest_to_overlay(i==selected?0x70FFFEEDu:0x60F0F0B0u);
            next.icon_draws.push_back(d);
        }
        if(missing)return fail("icons not ready "+std::to_string(missing)+"/"+std::to_string(count));
    }
    if(tab_active){
        if(st.loads!=options_loads||st.level!=options_level||source!=tab_source||list!=tab_list||int(tab)!=tab_index||found.size()!=options_panels.size())return fail("page changed");
        for(size_t i=0;i<found.size();++i)if(found[i].address!=options_panels[i].address||found[i].update!=options_panels[i].update||found[i].draw!=options_panels[i].draw)return fail("widgets changed");
    }else{
        restore_options();
        if(std::any_of(found.begin(),found.end(),[](const HiddenPanel& p){return p.was_hidden;}))return fail("hidden by the game");
        options_panels=std::move(found);options_loads=st.loads;options_level=st.level;
        tab_active=true;tab_index=int(tab);tab_source=source;tab_list=list;tab_count=count;
        tab_log(std::string(name)+" Native+ level="+std::to_string(st.level)+" page="+std::to_string(source)+" widgets="+std::to_string(options_panels.size()));
    }
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// Keyboard and mouse, Video, Save and Load (dev.118). All four stand on the
// game's prompt bar (prompt_bar_init, rac2-decomp list_screen_init.c): five
// resident sprites at +0x0C + 0x4C*i, drawn while their short at +0x188 + 2*i
// is not 0 (colour word pointer at sprite +0x0C); three text elements, the
// string pointer at +0x40: title +0x198, first hint +0x228, second +0x1E0.
// Texts are on by +0x290, the hints by +0x294, each hint by +0x29C / +0x298.
// Keyboard and mouse and Video are the port's rows on the Camera object
// (gui+0x3D060, bar at +8): the port prints the rows itself and gives mods no
// way to read them, so they stay the game's and show through an opening. The
// dark sprites stay under the openings in the theme's fill colour; the light
// ones (the native rims) are not drawn, Native+'s rims take their place.
struct ShellBar{
    uint32_t bar=0,loads=0;int level=-1;View view=View::list;
    std::array<uint32_t,5> flags{};            // the hidden sprites' ids, else 0
    std::vector<ColourCell> colours;
    std::array<WeaponText,3> texts{};
    std::array<bool,3> kept{};                 // shown, but left to the game
};
ShellBar shell_bar;
uint32_t shell_refused_source=0;
std::string menu_window_status;
void menu_window_log(const std::string& msg){if(msg!=menu_window_status){menu_window_status=msg;log(OPENRAC_LOG_INFO,"Native+ menu window: "+msg);}}
constexpr uint32_t shell_bar_size=0x2A0,shell_text_at[]={0x198u,0x228u,0x1E0u};
uint32_t shell_flag(uint32_t bar,unsigned i){const auto at=bar+0x188u+2u*i;return (read_word(at&~3u)>>((at&2u)*8u))&0xFFFFu;}
void set_shell_flag(uint32_t bar,unsigned i,uint32_t value){
    const auto at=bar+0x188u+2u*i;const unsigned shift=(at&2u)*8u;
    write_word(at&~3u,(read_word(at&~3u)&~(0xFFFFu<<shift))|((value&0xFFFFu)<<shift));
}
void restore_shell_bar(){
    auto& b=shell_bar;openrac_play_status st{};
    if(b.bar&&status_now(st)&&st.level==b.level&&st.loads==b.loads&&guest_range(b.bar,shell_bar_size)){
        for(unsigned i=0;i<5;++i)if(b.flags[i]&&!shell_flag(b.bar,i))set_shell_flag(b.bar,i,b.flags[i]);
        for(const auto& c:b.colours)if(guest_range(c.address,4)&&read_word(c.address)==c.written)write_word(c.address,c.original);
        for(const auto& t:b.texts)if(t.field&&read_word(t.field)==blank_text)write_word(t.field,t.original);
    }
    shell_bar={};
}
// A hint is the game's button byte (0x10 Cross, 0x12 Triangle) and a word;
// the port also writes plain ones ("Left/Right Scroll") and empty ones.
bool shell_text(uint32_t address,std::string& text,int& button){
    auto raw=raw_game_text(address,64);button=0;
    if(!raw.empty()&&static_cast<unsigned char>(raw[0])<32){button=static_cast<unsigned char>(raw[0]);raw.erase(0,1);}
    raw.erase(0,raw.find_first_not_of(' '));
    if(raw.empty()||(button&&button!=0x10&&button!=0x12))return false;
    for(const unsigned char c:raw)if(!game_letter(c)){odd_byte(c);return false;}
    text=std::move(raw);return true;
}
// The window's sprites: rims off, fills in the colourway's own fill.
bool apply_shell_sprites(View view,uint32_t bar,std::string& sample,std::string& why){
    openrac_play_status st{};
    if(!status_now(st)||!guest_range(bar,shell_bar_size)||!guest_range(read_word(bar),8)){why="bar not ready";return false;}
    auto& b=shell_bar;
    if(b.bar&&(b.bar!=bar||b.view!=view||b.level!=st.level||b.loads!=st.loads))restore_shell_bar();
    // Sort the sprites by their own colour: dark fills and light rims.
    struct Part{uint32_t id=0,cell=0,colour=0;bool dark=false;};
    std::array<Part,5> parts{};unsigned dark=0,light=0;
    for(unsigned i=0;i<5;++i){
        auto& p=parts[i];
        p.id=shell_flag(bar,i);if(!p.id)p.id=b.flags[i];
        if(!p.id)continue;
        p.cell=read_word(bar+0x0Cu+0x4Cu*i+0x0Cu);
        if(!guest_range(p.cell,4)){why="sprite "+std::to_string(i)+" colour";return false;}
        const auto mine=std::find_if(b.colours.begin(),b.colours.end(),[&](const ColourCell& c){return c.address==p.cell;});
        const auto now=read_word(p.cell);
        p.colour=mine!=b.colours.end()&&now==mine->written?mine->original:now;
        p.dark=std::max({p.colour&255u,(p.colour>>8)&255u,(p.colour>>16)&255u})<0x60u;
        ++(p.dark?dark:light);
        char hex[48];std::snprintf(hex,sizeof hex," %u:%x/%08x%s",i,unsigned(p.id),unsigned(p.colour),p.dark?" fill":" rim");sample+=hex;
    }
    if(!dark&&!light){why="no sprites";return false;}
    b.bar=bar;b.view=view;b.level=st.level;b.loads=st.loads;
    // Without a dark sprite there would be nothing behind the rows: then the
    // native window stays whole under the Native+ rims.
    for(unsigned i=0;i<5;++i){
        const auto& p=parts[i];if(!p.id)continue;
        if(!p.dark){if(dark){b.flags[i]=p.id;set_shell_flag(bar,i,0);}continue;}
        const auto wanted=equipment_native_tint?(p.colour&0xFF000000u)|rgb_to_guest(weapon_palettes[weapon_theme_index].underlay):p.colour;
        auto it=std::find_if(b.colours.begin(),b.colours.end(),[&](const ColourCell& c){return c.address==p.cell;});
        if(it==b.colours.end()){b.colours.push_back({p.cell,p.colour,wanted});it=b.colours.end()-1;}
        it->original=p.colour;it->written=wanted;
        if(read_word(p.cell)!=wanted)write_word(p.cell,wanted);
    }
    if(!dark)sample+=" (kept, no fill)";
    return true;
}
bool apply_shell_bar(View view,uint32_t bar,bool prompt,Snapshot& next,std::string& why){
    if(!blank_text||!guest_range(bar,shell_bar_size)){why="bar not ready";return false;}
    // The hint switches +0x298/+0x29C are not set on every page: they keep the
    // pool's 0xCDCDCDCD, which the game reads as on (glawks's dev.126 log:
    // Keyboard and mouse, Video, Save and Load all stayed native for it).
    for(const auto on:{0x290u,0x294u})if(read_word(bar+on)>1){why="bar flag "+std::to_string(on)+"="+std::to_string(read_word(bar+on));return false;}
    std::string sample;
    if(!apply_shell_sprites(view,bar,sample,why))return false;
    auto& b=shell_bar;
    // Texts: each one Native+ can draw is blanked and drawn in its font; any
    // other (a new button, an empty hint over the port's own footer) stays.
    const bool on=read_word(bar+0x290)!=0,extras=on&&read_word(bar+0x294)!=0;
    // The overwrite question turns them all off; its title is still set.
    const bool shown[]={on||prompt,extras&&read_word(bar+0x29C)!=0,extras&&read_word(bar+0x298)!=0};
    // Centres in overlay units: title, first hint, second hint. The game
    // draws Exit above Select file on Save and Load.
    struct Place{float x,y;};
    static constexpr Place submenu_at[]={{256.f,64.6f},{256.f,341.8f},{256.f,369.4f}};
    static constexpr Place save_at[]={{304.f,60.3f},{264.f,383.4f},{264.f,343.8f}};
    const auto* at=view==View::shell_save?save_at:submenu_at;
    for(unsigned i=0;i<3;++i){
        const auto field=bar+shell_text_at[i]+0x40u;
        const auto now=read_word(field);
        const auto original=now==blank_text&&b.texts[i].field==field?b.texts[i].original:now;
        std::string text;int button=0;
        if(!shell_text(original,text,button)){
            if(now==blank_text&&b.texts[i].field==field)write_word(field,original);
            b.texts[i]={};b.kept[i]=shown[i]&&!raw_game_text(original,64).empty();continue;
        }
        b.kept[i]=false;
        b.texts[i].field=field;b.texts[i].original=original;
        if(now!=blank_text)write_word(field,blank_text);
        if(!shown[i])continue;
        if(!i)next.title=text;
        const int kind=button==0x10?editor_prompt_equip:button==0x12?editor_prompt_exit:editor_centre;
        next.editor_texts.push_back({at[i].x,at[i].y,i?18.f:!disc_words&&text.size()>20?17.f:20.f,disc_words?(i?140.f:165.f):110.f,kind,text});
    }
    menu_window_log(next.title+" sprites"+sample);
    return true;
}
// sprintf for the save slots' number formats: %d, %x and %% with an optional
// zero and width ("%02d:%02d"). The formats come from the game's memory, so
// they never reach the C library's own.
bool number_format(const std::string& format,std::initializer_list<int> values,std::string& out){
    out.clear();auto value=values.begin();
    for(size_t i=0;i<format.size();++i){
        if(format[i]!='%'){out+=format[i];continue;}
        if(++i<format.size()&&format[i]=='%'){out+='%';continue;}
        const bool zero=i<format.size()&&format[i]=='0';size_t width=0;
        for(;i<format.size()&&format[i]>='0'&&format[i]<='9';++i)width=std::min<size_t>(width*10+size_t(format[i]-'0'),16);
        if(i>=format.size()||value==values.end())return false;
        char digits[16];
        if(format[i]=='d')std::snprintf(digits,sizeof digits,"%d",*value++);
        else if(format[i]=='x')std::snprintf(digits,sizeof digits,"%x",unsigned(*value++));
        else return false;
        const std::string text(digits);
        if(text.size()<width)out.append(width-text.size(),zero?'0':' ');
        out+=text;
    }
    return value==values.end();
}
// The four slots' texts (save_slot_list_draw, dev.130): time, a count, bolts
// and date, or "EMPTY". The game keeps drawing its icons; its texts are
// blanked through their formats and the text id, and Native+ prints the same
// values at the same places. If one cannot be read, all stay the game's.
std::string save_slots_status;
bool apply_save_slots(uint32_t source,uint32_t list,Snapshot& next,std::string& why){
    const auto data=[](uint32_t a){return relocate(a);};
    // Later discs print the bolts as one number, right-aligned, and its
    // separators over it from formats of their own ("," and ".") in the places
    // of the thousands and millions formats here; PAL's date is day first.
    const bool one_number=disc->save_right!=0;
    const uint32_t formats[]={data(0x001ABC28u),data(0x001ABAF0u),one_number?api->relocate_data(disc->save_comma):data(0x001ABB20u),
        one_number?api->relocate_data(disc->save_stop):data(0x001ABC38u),data(0x001ABC48u)};
    std::string time_fmt,plain_fmt,thousands_fmt,millions_fmt,date_fmt,empty;
    if(!help_format_text(formats[0],time_fmt)||!help_format_text(formats[1],plain_fmt)||!help_format_text(formats[2],thousands_fmt)||
       !help_format_text(formats[3],millions_fmt)||!help_format_text(formats[4],date_fmt)){why="formats";return false;}
    if(!original_text_lookup||!page_text(disc_text(0x2F14),uint32_t(original_text_lookup(disc_text(0x2F14))),empty)){why="empty text";return false;}
    // Line height, gap, icon width and height, count offset, text x and y.
    const auto layout=data(0x001ABBF0u),card=data(0x001393E0u),pause=data(0x001F2840u),screen=data(0x001A7420u);
    if(!guest_range(layout,28)||!guest_range(card,0x168)||!guest_range(pause,0x168)||!guest_range(screen,4)||!guest_range(list,0x44)){why="tables";return false;}
    int at[7];for(unsigned i=0;i<7;++i){at[i]=int32_t(read_word(layout+4*i));if(at[i]<-512||at[i]>512){why="layout "+std::to_string(i)+"="+std::to_string(at[i]);return false;}}
    const int line=at[0],gap=at[1],icon_h=at[3],count_x=at[4],text_x=at[5],text_y=at[6];
    const int left=int32_t(read_word(list+0x18)),top=int32_t(read_word(list+0x1C)),wide=int32_t(read_word(list+0x20));
    if(left<-512||left>512||top<-512||top>512||wide<0||wide>1024){why="slot list place";return false;}
    // How far right of the text's start the one number ends.
    const auto right_at=one_number?api->relocate_data(disc->save_right):0u;
    const int right=guest_range(right_at,4)?int32_t(read_word(right_at)):0;
    if(one_number&&(right<16||right>512)){why="score place="+std::to_string(right);return false;}
    std::vector<EditorDraw> texts;
    const auto put=[&](float x,int y,int kind,std::string text){texts.push_back({64.f+.75f*x,float(y+text_y)*hud_down()+9.7f,18.f,0,kind,std::move(text)});};
    const bool listed=read_word(screen)!=10&&save_slots_listed();
    if(listed)for(int slot=0;slot<4;++slot){
        const uint32_t row=card+0x30u+28u*unsigned(slot);
        const int y=top+slot*(3*line+gap);
        if(read_word(row)==~0u){put(float(left)+float(wide/2),y+line,editor_centre,empty);continue;}
        const int ticks=int32_t(read_word(row+12)),count=std::min(int(int32_t(read_word(row+8))),99),bolts=int32_t(read_word(row+4));
        int hours=ticks/216000,minutes=ticks/3600-hours*60;if(hours>99){hours=99;minutes=59;}
        const auto day=[&](unsigned i){return int(api->memory[row+20+i]);};
        std::string time,number,date,extra;
        // Past the game's own cap of 9,999,999 OpenRAC writes millions, cut to
        // a tenth ("87.4M"); so does Native+.
        const int language=disc_words?int(api->memory[pal_language]):0;
        const bool compact=bolts>9999999;
        if(compact)number=std::to_string(bolts/1000000)+(language?",":".")+std::to_string(bolts%1000000/100000)+"M";
        if(!number_format(time_fmt,{hours,minutes},time)||
           !(compact||(one_number||bolts<1000?number_format(plain_fmt,{bolts},number):bolts<1000000?number_format(thousands_fmt,{bolts/1000,bolts%1000},number):
             number_format(millions_fmt,{bolts/1000000,bolts%1000000/1000,bolts%1000},number)))||
           !number_format(date_fmt,{day(pal_disc?1:2),day(pal_disc?2:1),day(3)},date)||(count&&!number_format(plain_fmt,{count},extra))){why="slot "+std::to_string(slot)+" values";return false;}
        const float x=float(text_x+icon_h+6);
        put(x,y,3,time);if(count)put(float(text_x+icon_h+2+count_x),y,3,extra);
        if(one_number){
            // French writes no separator; German, Spanish and Italian a full stop.
            if(!compact&&language!=words::french)for(int i=int(number.size())-3;i>0;i-=3)number.insert(size_t(i),language?millions_fmt:thousands_fmt);
            put(x+float(right),y+line,4,number);
        }else put(x,y+line,3,number);
        put(x,y+2*line,3,date);
    }
    if(!blank_help_formats({formats[0],formats[1],formats[2],formats[3],formats[4]})){why="formats not blanked";return false;}
    help_blank_ids={disc_text(0x2F14)};help_text_source=source;
    for(auto& t:texts)next.editor_texts.push_back(std::move(t));
    return true;
}
// A page's widget by its draw function (and update function, if given), or 0.
uint32_t page_widget(const openrac_play_status& st,uint32_t source,const char* draw,const char* update){
    if(!guest_range(source,0x130))return 0;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xECu+4*i);
        if(!guest_range(w,0x5C)||!read_word(w+4)||!level_function(read_word(w+4),st.level,draw))continue;
        if(!update||level_function(read_word(w),st.level,update))return w;
    }
    return 0;
}
// menu_panel_draw shows a picture only while its widget is on, has an active
// entry (+0x58) and holds a loaded picture (+0x44 at least 2).
bool panel_has_picture(uint32_t w){return !(read_word(w+0x10)&hidden_bit)&&int32_t(read_word(w+0x58))>=0&&int32_t(read_word(w+0x44))>=2;}
// Save and Load (dev.128): the title, hint, place name and message windows are
// closed with the theme's fill, because the game's own fill there is another
// shade or, behind a message, a fixed blue. A window stays open while it shows
// a text that Native+ cannot draw. Positions are in save_shell.h's units.
constexpr BarDraw save_window(float l,float t,float r,float b,bool over_rims=false){return {64.f+l*.25f,64.f+r*.25f,t*7.f/18.f,b*7.f/18.f,over_rims};}
DescriptionDraw save_message(uint32_t id,float t,float b,std::string text){
    // The description painter's HUD units: a third of the width, 13/36 down.
    DescriptionDraw d;d.on=d.centre_x=d.centre_y=true;d.id=id;d.line=16.f;
    d.x=522.f/3.f;d.w=902.f/3.f+3.f;d.y=t*13.f/36.f;d.h=(b-t)*13.f/36.f;d.text=std::move(text);return d;
}
// A text and the button prompts after it, 0x11 "Yes" for one; 0x10..0x12 are
// the button pictures of Cross, Circle and Triangle.
struct PromptChoice{int kind;std::string word;};
bool split_prompt(const std::string& raw,std::string& body,std::vector<PromptChoice>& choices){
    body.clear();choices.clear();bool letters=false;
    for(const char ch:raw){
        const unsigned char c=static_cast<unsigned char>(ch);
        if(c>=0x10&&c<=0x12){choices.push_back({c==0x10?editor_prompt_equip:c==0x11?editor_prompt_circle:editor_prompt_exit,{}});continue;}
        if((c>=0x13&&c<32)||(c>126&&!game_letter(c)))return false;
        if(choices.empty()){body+=ch;letters|=c>32;}
        else if(c>=32)choices.back().word+=ch;
    }
    const auto trim=[](std::string& s){
        const auto blank=[](char c){return c==' '||c==1;};
        while(!s.empty()&&blank(s.back()))s.pop_back();
        s.erase(0,size_t(std::find_if_not(s.begin(),s.end(),blank)-s.begin()));};
    trim(body);
    for(auto& c:choices){trim(c.word);if(c.word.empty())return false;}
    return letters&&choices.size()<=3;
}
std::string save_question_status;
// "Select file", "Continue without saving" and "Exit": the Save page after New
// Game has three hints outside the prompt bar. What its buttons do is known from
// save_slot_menu_update_with_confirm (002DD400), so Native+ writes them itself.
// False leaves that window as the game draws it.
bool title_save_hints(const openrac_play_status& st,uint32_t list,Snapshot& next){
    if(!level_function(read_word(list),st.level,"func_002DD400")||(read_word(list+0x30)&0x2000u)){
        static uint32_t reported=0;const auto update=read_word(list);
        if(update!=reported){reported=update;char hex[16];std::snprintf(hex,sizeof hex,"%08x",unsigned(update));log(OPENRAC_LOG_INFO,std::string("Native+ menu window: title hints kept: ")+hex);}
        return false;
    }
    struct Line{int kind=editor_centre;std::string text;};
    const auto word=[&](int32_t id,const char* english){auto text=plain_game_text(disc_text(id),64);text.erase(0,std::min(text.size(),text.find_first_not_of(' ')));return text.empty()?say(english):text;};
    std::vector<Line> lines{{editor_prompt_equip,word(0x2D9C,"Select file")},{editor_prompt_circle,say("Continue without saving")},{editor_prompt_exit,word(0x2D4F,"Exit")}};
    // Long ones on two lines, as the game has them.
    for(size_t k=0;k<lines.size();++k){
        const std::string whole=lines[k].text;
        if(whole.size()<=16)continue;
        size_t cut=std::string::npos;
        for(size_t at=whole.find(' ');at!=std::string::npos;at=whole.find(' ',at+1))
            if(cut==std::string::npos||std::max(at+3,whole.size()-at)<std::max(cut+3,whole.size()-cut))cut=at;
        if(cut==std::string::npos)continue;
        lines[k].text=whole.substr(0,cut);
        lines.insert(lines.begin()+std::ptrdiff_t(k)+1,Line{editor_centre,whole.substr(cut+1)});++k;
    }
    const float pitch=std::min(24.f,104.f/float(lines.size()));
    for(size_t k=0;k<lines.size();++k)
        next.editor_texts.push_back({264.f,361.f+(float(k)-float(lines.size()-1)*.5f)*pitch,lines.size()>4?15.f:18.f,124.f,lines[k].kind,lines[k].text});
    return true;
}
void apply_save_windows(const openrac_play_status& st,uint32_t source,uint32_t list,bool prompt,Snapshot& next){
    const auto data=[](uint32_t a){return relocate(a);};
    const auto game=[](int32_t id){return original_text_lookup&&id>0&&id<0xFFFF?raw_game_text(uint32_t(original_text_lookup(id)),512):std::string();};
    const auto name=[&](int32_t id,std::string& text){return id>0&&id<0xFFFF&&original_text_lookup&&page_text(id,uint32_t(original_text_lookup(id)),text);};
    const auto& kept=shell_bar.kept;
    if(!kept[0])next.fills.push_back(save_window(511,113,1436,194));
    // The title screen's Save has three hints of its own.
    const bool hints=prompt||!next.title_screen||std::any_of(next.editor_texts.begin(),next.editor_texts.end(),[](const EditorDraw& t){return t.kind==editor_prompt_equip||t.kind==editor_prompt_exit;});
    if(!kept[1]&&!kept[2]&&(hints||title_save_hints(st,list,next)))next.fills.push_back(save_window(538,777,1062,1079));
    if(prompt){
        // menu_prompt_box_draw: g_prompt_box_kind picks the text.
        const auto kind_at=data(0x001F2924u);
        const auto kind=guest_range(kind_at,4)?read_word(kind_at):~0u;
        const int32_t id=kind<3?disc_text(0x2DF9):kind==3?disc_text(0x2DFC):0;
        const auto raw=id?game(id):raw_game_text(data(0x001ABB78u),8);
        std::string body;std::vector<PromptChoice> choices;
        if(!split_prompt(raw,body,choices)){
            const auto msg="Native+ menu window: question kept: kind="+std::to_string(int(kind))+" length="+std::to_string(raw.size());
            if(msg!=save_question_status){save_question_status=msg;log(OPENRAC_LOG_INFO,msg);}
            return;
        }
        // The answers are a widget of their own (menu_draw_item_side_icons):
        // text 4412 at its left end, 4408 at its right.
        if(const auto answers=page_widget(st,source,"func_002C9B88",nullptr);choices.empty()&&answers&&!(read_word(answers+0x10)&hidden_bit)){
            for(const int32_t answer:{4412,4408}){
                std::string none;std::vector<PromptChoice> one;
                if(!split_prompt("?"+game(disc_text(answer)),none,one)||one.size()!=1){
                    const auto msg="Native+ menu window: question kept: answer "+std::to_string(answer);
                    if(msg!=save_question_status){save_question_status=msg;log(OPENRAC_LOG_INFO,msg);}
                    return;
                }
                choices.push_back(std::move(one[0]));
            }
        }
        // One window: over the rule between picture and place name too.
        next.fills.push_back(save_window(511,307,1436,692));
        next.fills.push_back(save_window(513.8f,585,1482.2f,596,true));
        next.description=save_message(uint32_t(id),318,choices.empty()?682.f:622.f,body);
        const float middle=973.f,step=choices.size()>2?300.f:460.f;
        for(size_t i=0;i<choices.size();++i){
            const float x=middle+(float(i)-float(choices.size()-1)*.5f)*step;
            next.editor_texts.push_back({64.f+x*.25f,655.f*7.f/18.f,18.f,step*.24f,choices[i].kind,choices[i].word});
            save_mouse.answers.push_back({64.f+x*.25f,655.f*7.f/18.f,step*.12f,uint16_t(choices[i].kind==editor_prompt_equip?OPENRAC_PAD_CROSS:choices[i].kind==editor_prompt_circle?OPENRAC_PAD_CIRCLE:OPENRAC_PAD_TRIANGLE)});
        }
        return;
    }
    const auto card=data(0x001393E0u),pause=data(0x001F2840u);
    if(!guest_range(card,0x168)||!guest_range(pause,0x168))return;
    // The slots are listed; until then the picture window holds a message.
    const bool ready=read_word(card+8)==2;
    const bool listed=save_slots_listed();
    if(const auto picture=page_widget(st,source,"func_002DA9A8",nullptr);picture&&!panel_has_picture(picture)){
        const auto id=read_word(pause+0x138)?int32_t(read_word(pause+0x13C)):disc_text(0x2E00);
        const bool message=ready&&!listed&&(read_word(picture+0x34)&0x100u)&&int32_t(read_word(picture+0x58))>=0&&!(read_word(picture+0x10)&hidden_bit);
        const auto text=message?game(id):std::string();
        if(!message||!text.empty())next.fills.push_back(save_window(511,307,1436,587));
        if(!text.empty())next.description=save_message(uint32_t(id),311,585,text);
    }
    const auto place_text=page_widget(st,source,"func_002DC900",nullptr);
    if(!place_text||(read_word(place_text+0x10)&hidden_bit))return;
    // save_slot_location_text_draw: a place, and for most a second line.
    std::vector<std::string> lines;
    const auto slot=read_word(list+0x40),table=data(0x00258D70u);
    if(listed){
        if(slot>3||!guest_range(table,8*28))return;
        const int place=int32_t(read_word(card+0x30u+28u*slot))%28;
        std::string first,second;
        if(place==-1){if(!name(disc_text(0x2F14),first))return;}
        else{
            if(place<0||!name(int32_t(read_word(table+8u*unsigned(place))),first))return;
            const bool plain=place==2||place==5||place==10||(place>=23&&place<=26);
            if(!plain){std::string planet;if(!name(0xB44,planet))return;first=planet+" "+first;}
            const auto more=int32_t(read_word(table+8u*unsigned(place)+4u));
            if(more>=0&&!name(more,second))return;
        }
        lines.push_back(std::move(first));if(!second.empty())lines.push_back(std::move(second));
    }
    next.fills.push_back(save_window(511,595,1436,692));
    for(size_t i=0;i<lines.size();++i)
        next.editor_texts.push_back({64.f+973.f*.25f,249.5f+(float(i)-float(lines.size()-1)*.5f)*18.f,18.f,220,editor_centre,lines[i]});
}
// Which of these pages is on screen, if any.
View shell_page(const openrac_play_status& st,uint32_t source,uint32_t gui,uint32_t table,uint32_t count,const OptionsLinks& links,uint32_t& bar,uint32_t& list,bool& prompt){
    bar=list=0;prompt=false;
    if(!themed_pages()||native_font_test||!guest_range(gui,0x3D310u))return View::list;
    // Keyboard and mouse is the first mod row; the last one is Native+'s own
    // or the port's mod list, which stay as they are.
    if(links.parent&&table==validated_options_table&&st.loads==validated_options_loads&&st.level==validated_options_level&&
       source!=links.mods&&source!=links.camera&&page_range(source,0x130)&&read_word(source+0xE0)==links.parent&&
       (option_destination(table,count,0x7f02,source)||option_destination(table,count,0x7e82,source))){
        bar=menu_object(gui,0x3D060u)+8u;return View::shell_submenu;
    }
    if(!guest_range(source,0x130))return View::list;
    prompt=page_widget(st,source,"func_002DBC10","func_002DBB78")!=0;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xECu+4*i);
        if(!guest_range(w,0x48)||(read_word(w+0x10)&hidden_bit))continue;
        const auto u=read_word(w),d=read_word(w+4);
        if(!d||!level_function(d,st.level,"func_002DDA10"))continue;
        // Under the overwrite question the slot list has no update function.
        if(!(prompt&&!u)&&!level_function(u,st.level,"func_002DCB58")&&!level_function(u,st.level,"func_002DD400")&&!level_function(u,st.level,"func_002DCFE8"))continue;
        list=w;bar=menu_object(gui,0x3CAA8u)+8u;return View::shell_save;
    }
    return View::list;
}
int first_setting_row();
bool sync_shell_page(const openrac_play_status& st,View view,uint32_t source,uint32_t gui,uint32_t bar,uint32_t list,bool prompt){
    if(shell_refused_source==source)return false;
    if(editor_source!=source){restore_options();editor_source=source;}
    read_weapon_style();
    Snapshot next=menu_snapshot();next.visible=true;next.transparent=true;next.typeface=overlay_typeface;next.view=view;
    next.equipment_source=source;next.weapon_theme=weapon_theme_index;
    next.weapon_fill=uint32_t((weapon_panel_opacity*255+50)/100);
    std::string why;
    if(!ensure_help_images(view))why="window images";
    next.help_images=help_page_images;
    if(why.empty())apply_shell_bar(view,bar,prompt,next,why);
    if(!why.empty()){
        std::string widgets;
        for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xECu+4*i);if(guest_range(w,0x28)){char hex[64];std::snprintf(hex,sizeof hex," %u:%08x/%08x",i,unsigned(read_word(w)),unsigned(read_word(w+4)));widgets+=hex;}}
        menu_window_log("native: "+why+widgets);restore_options();shell_refused_source=source;return false;
    }
    // Native+'s own page on the title screen: its hints, as OpenRAC would print
    // the footer that show() leaves out. The bar's own are dropped: after a
    // level OpenRAC leaves the 16:9 page's "Toggle" and "Exit" in it.
    if(next.title_screen&&page_visible){
        auto& texts=next.editor_texts;
        texts.erase(std::remove_if(texts.begin(),texts.end(),[](const EditorDraw& t){return t.kind==editor_prompt_equip||t.kind==editor_prompt_exit;}),texts.end());
        const bool change=::view==View::preferences||::view==View::appearance||first_setting_row();
        texts.push_back({256.f,341.8f,18.f,140.f,editor_prompt_equip,say(asking?"Yes":change?"Change":"Select")});
        texts.push_back({256.f,369.4f,18.f,140.f,editor_prompt_exit,say(asking?"No":"Back")});
    }
    if(view==View::shell_save){
        next.save_slot=int(read_word(list+0x40));
        save_mouse={0,st.loads,st.level,{}};
        apply_save_windows(st,source,list,prompt,next);
        std::string slots;
        if(apply_save_slots(source,list,next,slots)){if(!prompt)save_mouse.list=list;}
        else{restore_help_formats();help_blank_ids.clear();help_text_source=0;}
        if(slots!=save_slots_status){save_slots_status=slots;if(!slots.empty())log(OPENRAC_LOG_INFO,"Native+ menu window: slot texts kept: "+slots);}
        // The game's highlight (resident sprite 214) lies under the frames.
        std::string sprites;
        if(!hide_help_sprites(gui,{0xD6},sprites)&&help_frame_logged!=source){help_frame_logged=source;log(OPENRAC_LOG_INFO,"Native+ menu window: slot highlight kept: "+sprites);}
    }
    const uint32_t menu=view==View::shell_save?port_menus::save_marks:port_menus::pages;
    if(take_port_rows(menu))next.port_rows=menu;
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// ---- The words of a PAL disc in another language ----
// The game's own words come first: they are read from its text table once a
// level is loaded. Native+'s translations (words.hpp) stand in for the rest.
// Where the number of one of the game's values stands in a table (Camera's
// Normal/Reversed and Slow/Medium/Fast), the table names it.
struct WordValue{const char* english;uint32_t at;};
constexpr WordValue camera_values[]={{"Normal",0x1ADE98},{"Reversed",0x1ADE9C},{"Slow",0x1ADEA0},{"Medium",0x1ADEA4},{"Fast",0x1ADEA8}};
std::string game_word(int32_t id){
    if(!original_text_lookup||id<=0||id>=0xFFFF)return {};
    std::string word;
    for(const unsigned char c:raw_game_text(uint32_t(original_text_lookup(id)),96)){
        if(c<32)continue; // the button of a prompt, a colour
        if(!game_letter(c)){odd_byte(c);return {};}
        word+=char(c);
    }
    const auto edge=[](char c){return c==' '||c==':';};
    while(!word.empty()&&edge(word.back()))word.pop_back();
    word.erase(0,size_t(std::find_if_not(word.begin(),word.end(),edge)-word.begin()));
    return std::any_of(word.begin(),word.end(),[](char c){return words::letter(static_cast<unsigned char>(c));})?word:std::string();
}
struct WordsKey{int language=0;bool game=false;uint32_t loads=0;};
WordsKey words_key;
// Returns whether the words changed.
bool sync_words(){
    WordsKey now;
    now.language=pal_disc&&api->memory?api->memory[pal_language]:0;
    if(now.language<words::french||now.language>words::italian)now={};
    openrac_play_status st{};
    if(now.language&&status_now(st)&&api->relocate_data){
        // Read in the pause menu, and kept until another level is loaded.
        now.game=st.phase==OPENRAC_PLAY_MENU||(words_key.game&&words_key.loads==st.loads);
        now.loads=now.game?st.loads:0;
    }
    if(now.language==words_key.language&&now.game==words_key.game&&now.loads==words_key.loads)return false;
    words_key=now;
    if(!now.language){disc_words=nullptr;return true;}
    auto next=words::translations(now.language);
    unsigned read=0,asked=0;
    if(now.game){
        const auto take=[&](const char* english,int32_t id){
            ++asked;
            if(auto word=game_word(id);!word.empty()){++read;next[english]=std::move(word);}
        };
        for(const auto& e:words::table)if(e.text)take(e.english,e.text);
        for(const auto& value:camera_values){
            const auto at=api->relocate_data(value.at);
            const auto id=guest_range(at,4)?read_word(at):0;
            if(id>0&&id<0x2000)take(value.english,int32_t(id));
        }
    }
    disc_words=std::make_shared<const words::Words>(std::move(next));
    log(OPENRAC_LOG_INFO,"Native+ PAL language "+std::to_string(now.language)+": game words "+std::to_string(read)+"/"+std::to_string(asked));
    return true;
}
// ---- The game's questions ----
// "Are you sure you want to quit your current game?" and others like it: game
// mode 4 with message 9 of g_modal_state (UpdateModalState). The game's box
// (menu_draw_message_panel) is not drawn while the record's timer runs, which
// counts down by itself, so it comes back a few frames after Native+ stops.
std::string question_status;
void question_log(const std::string& msg){if(msg!=question_status){question_status=msg;log(OPENRAC_LOG_INFO,"Native+ question: "+msg);}}
bool sync_question(const openrac_play_status& st){
    const auto modal=relocate(0x001BAC80u);
    if(!original_text_lookup||!guest_range(modal,0x98)||read_word(modal+0x40)!=9u||read_word(modal+0x58)>1u)return false;
    const auto text=[&](uint32_t pointer,int32_t id){
        const auto at=relocate(pointer),given=guest_range(at,4)?read_word(at):0;
        return given?raw_game_text(given,1024):id?raw_game_text(uint32_t(original_text_lookup(disc_text(id))),1024):std::string();
    };
    const auto own=relocate(0x001A8A54u);
    const bool quit=guest_range(own,4)&&!read_word(own);
    std::string body;std::vector<PromptChoice> choices;
    if(!split_prompt(text(0x001A8A54u,0x2DCD),body,choices)||!choices.empty()){question_log("kept: message");return false;}
    for(const auto& raw:{text(0x001A8A4Cu,0x113B),text(0x001A8A50u,0x1138),text(0x001A8A58u,0)}){
        if(raw.empty())continue;
        std::string none;std::vector<PromptChoice> one;
        if(!split_prompt("a"+raw,none,one)||one.size()!=1){question_log("kept: answer");return false;}
        choices.push_back(std::move(one[0]));
    }
    if(choices.empty()){question_log("kept: no answers");return false;}
    std::string message;
    for(const char c:body){const char out=static_cast<unsigned char>(c)<32?' ':c;if(out!=' '||(!message.empty()&&message.back()!=' '))message+=out;}
    if(!question.active)restore_options();
    ensure_custom_art();read_weapon_style();
    question={true,st.loads,{}};
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=next.transparent=true;next.view=View::question;
    if(quit)next.title=say("Quit Game");
    next.long_question=message.size()>80||std::any_of(choices.begin(),choices.end(),[](const PromptChoice& c){return c.word.size()>12;});
    next.note=std::move(message);
    const float step=choices.size()>2?84.f:124.f;
    for(size_t i=0;i<choices.size();++i){
        const auto& c=choices[i];const bool tall=next.long_question;
        const float x=tall?256.f:256.f+(float(i)-float(choices.size()-1)*.5f)*step,y=tall?question_row_y(i,choices.size()):question_answers_y;
        const float room=tall?question_right-question_left-36.f:step;
        next.editor_texts.push_back({x,y,18.f,room-(tall?30.f:8.f),c.kind,c.word});
        question.answers.push_back({x,room*.5f,y,tall?question_row*.5f:16.f,uint16_t(c.kind==editor_prompt_equip?OPENRAC_PAD_CROSS:c.kind==editor_prompt_circle?OPENRAC_PAD_CIRCLE:OPENRAC_PAD_TRIANGLE)});
    }
    write_half(modal+0x7Cu,3);
    question_log("Native+ answers="+std::to_string(choices.size())+(quit?" quit":"")+(next.long_question?" long":""));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// ---- The title screen's menus ----
// The same menu system as in a level, run by the executable itself (level -1).
// A page is told by the draw function of its widget (rac2-decomp names).
bool title_themed(){return title_overlay&&frame_registered&&custom_renderer&&transparency_test&&themed_pages()&&!native_font_test;}
std::string title_status;
void title_log(const std::string& msg){if(msg!=title_status){title_status=msg;log(OPENRAC_LOG_INFO,"Native+ title menu: "+msg);}}
uint32_t title_widget(uint32_t source,uint32_t draw){
    const auto at=exe_address(draw);
    if(!at)return 0;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xECu+4*i);
        if(guest_range(w,0x28)&&read_word(w+4)==at)return w;
    }
    return 0;
}
// Hides the page's widget, whose update goes on. False when it is not free.
bool title_hide(const openrac_play_status& st,uint32_t widget){
    const auto flags=read_word(widget+0x10);
    const bool mine=options_panels.size()==1&&options_panels[0].address==widget&&options_loads==st.loads&&options_level==st.level;
    if(!mine){
        restore_options();
        if((flags&hidden_bit)||flags>0xffffu||!guest_range(read_word(widget),4))return false;
        options_panels.push_back({widget,read_word(widget),read_word(widget+4),false});
        options_loads=st.loads;options_level=st.level;
    }
    write_word(widget+0x10,read_word(widget+0x10)|hidden_bit);
    return true;
}
struct TitleRow{uint32_t text;const char *label,*help;};
constexpr TitleRow title_rows[]={
    {0x31E4,"Video","Open OpenRAC video settings."},{0x31E5,"Progressive Scan","Show the picture without interlacing."},
    {0x2D9A,"Vibration","Turn the controller's vibration on or off."},{0x2D99,"Subtitles","Change subtitle settings."},
    {0x7F01,"Planets","Start on a planet of your choice."},{0x7F02,"Video","Open OpenRAC video settings."},
};
// Reads the rows of a list: 20 bytes each (scale, text, action, argument),
// ended by one without a text. OpenRAC gives it a copy with the mods' rows.
bool title_list_page(const openrac_play_status& st,uint32_t source,uint32_t widget,uint32_t list,uint32_t table,uint32_t copy,View view){
    const auto count=read_word(list+0xB0),selected=read_word(list+0x50);
    const auto sample="view="+std::to_string(int(view))+" count="+std::to_string(count)+" cursor="+std::to_string(selected)+" table="+std::to_string(table);
    if(!guest_range(list,0xC8)||!count||count>16||selected>=count||!page_range(table,20u*(count+1))||read_word(table+20u*count+4)){title_log("native: "+sample);return false;}
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=next.transparent=true;next.view=view;next.cursor=int(selected);
    TitleList now;now.source=source;now.cursor=list+0x50;now.copy=copy;now.count=int(count);now.view=view;
    for(unsigned i=0;i<count;++i){
        const auto id=read_word(table+20u*i+4);
        Row r{};r.kind=OPENRAC_UI_BUTTON;r.label=shown_game_text(int32_t(id),64);
        now.enabled[i]=read_word(list+0x5C+4u*i)!=0;
        if(!now.enabled[i])r.kind=OPENRAC_UI_TEXT;
        for(const auto& known:title_rows)if(uint32_t(disc_text(int32_t(known.text)))==id){
            r.value=known.label;r.full_label=known.help;
            if(r.label.empty())r.label=say(known.label);
        }
        if(r.label.empty()){title_log("native: row "+std::to_string(i)+" text="+std::to_string(id));return false;}
        next.rows.push_back(std::move(r));
    }
    if(!title_hide(st,widget)){title_log("native: widget in use");return false;}
    title_list=now;title_log("Native+ view="+std::to_string(int(view))+" rows="+std::to_string(count));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// Vibration, Subtitles and Progressive Scan: one row on a prompt bar page.
struct TitleToggle{uint32_t draw,object;int32_t text,note;uint32_t flag;bool word;};
constexpr TitleToggle title_toggles[]={
    {0x002D3050u,0x3E5A8u,0x2D9A,0,0x001A7BB2u,false},{0x002D2F98u,0x3D900u,0x2D99,0,0x001A7B96u,false},
    {0x002D31D8u,0x3DBB0u,0x31E5,0x32A8,0x001A7BB8u,true},
};
bool title_toggle_page(const openrac_play_status& st,uint32_t source,uint32_t widget,uint32_t gui,const TitleToggle& t){
    const auto object=menu_object(gui,t.object),flag=relocate(t.flag);
    if(!guest_range(object,0x2B0)||!guest_range(flag&~3u,4)||read_word(object+0x2A8)!=0){title_log("native: setting page");return false;}
    Row r{};r.kind=OPENRAC_UI_BUTTON;r.label=plain_game_text(disc_text(t.text),64);
    if(r.label.empty()){title_log("native: setting text");return false;}
    r.value=(t.word?read_word(flag)!=0:api->memory[flag]!=0)?"On":"Off";
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=next.transparent=true;next.view=View::toggles;
    int button=0;
    if(!shell_text(read_word(object+8u+0x198u+0x40u),next.title,button))next.title=r.label;
    if(t.note)next.note=plain_game_text(disc_text(t.note),128);
    next.rows.push_back(std::move(r));
    if(!title_hide(st,widget)){title_log("native: widget in use");return false;}
    toggles_active=true;toggles_source=source;submenu_cursor_addr=object+0x2A8;submenu_rows=1;
    title_log("Native+ setting "+next.title);
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);return true;
}
// The title gives its menus up after 1800 ticks without a button and goes back
// to "Press START", but the menu system keeps the page it was on. OpenRAC then
// takes a mod's page for shown and keeps the whole pad, Start with it. The page
// is put back to its parent there; the game chooses it anew when it opens.
void leave_timed_out_page(){
    const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u);
    if(!guest_range(state,0x1c)||!guest_range(game,4)||read_word(game)>1u)return;
    const auto source=read_word(state+0x14);
    if(!page_range(source,0x130)||!title_widget(source,0x002D3290u))return;
    const auto parent=read_word(source+0xE0u);
    if(parent==source||!page_range(parent,0x130))return;
    write_word(state+0x14,parent);
    if(read_word(state+0x18))write_word(state+0x18,parent);
    log(OPENRAC_LOG_INFO,"Native+ title menu: page left open at \"Press START\" closed");
}
bool sync_title(const openrac_play_status& st){
    const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u),gui_addr=relocate(0x001A8CFCu);
    if(!guest_range(state,0x1c)||!guest_range(game,4)||!guest_range(gui_addr,4)||!read_word(state+4)||read_word(state+0x18)||read_word(game)!=menu_mode)return false;
    if(pal_disc&&api->memory[pal_language]>words::italian)return false;
    const auto source=read_word(state+0x14),gui=read_word(gui_addr);
    if(!page_range(source,0x130)||!guest_range(gui,0x3EF00u))return false;
    ensure_custom_art();read_weapon_style();
    if(const auto w=title_widget(source,0x002D3290u)){
        // The 16:9 page: Video, Planets and every mod's page. OpenRAC draws the
        // rows from its draw function, so it is not hidden.
        return sync_shell_page(st,View::shell_submenu,source,gui,menu_object(gui,0x3DE60u)+8u,0,false);
    }
    uint32_t bar=0,list=0;bool prompt=false;
    if(shell_page(st,source,gui,0,0,{},bar,list,prompt)==View::shell_save)return sync_shell_page(st,View::shell_save,source,gui,bar,list,prompt);
    shell_refused_source=0;
    if(editor_source)restore_options();
    if(const auto w=title_widget(source,0x002D5718u)){
        const auto menu=menu_object(gui,0x3E430u);
        return title_list_page(st,source,w,menu+0x10u,read_word(menu+0xD8u),0,View::title_menu);
    }
    if(const auto w=title_widget(source,0x002D5870u)){
        const auto menu=menu_object(gui,0x3E1D8u);
        return title_list_page(st,source,w,menu+0x188u,read_word(menu+0x250u),menu+0x16Cu,View::options);
    }
    for(const auto& t:title_toggles)if(const auto w=title_widget(source,t.draw))return title_toggle_page(st,source,w,gui,t);
    return false;
}
// ---- A page's first draw (0.3.2-dev.2) ----
// The game draws a new page before on_frame has seen it open: one tick of its
// own art on every menu. The tick before, the page is already the current one
// but not entered (+0x04 is 0) and nothing is drawn. Its widgets are hidden
// there, and given back in the next on_frame, where the page's own sync hides
// what Native+ replaces. Their updates run all the same. The pause menu's page
// is hidden behind a question too, for the tick it comes back in.
struct FirstDraw{std::vector<HiddenPanel> panels;uint32_t source=0,loads=0;int level=-1;};
FirstDraw first_draw;
// Whether Native+ drew a page the last time, for this load.
struct PageLooks{std::map<uint32_t,bool> themed;uint32_t loads=0,source=0;int level=-1,native_ticks=0;};
PageLooks page_looks;
uint32_t release_first_draw(){
    const auto f=std::move(first_draw);first_draw={};
    openrac_play_status st{};
    if(!f.source||!status_now(st)||st.loads!=f.loads||st.level!=f.level)return 0;
    for(const auto& p:f.panels)if(guest_range(p.address,0x28)&&read_word(p.address)==p.update&&read_word(p.address+4)==p.draw)
        write_word(p.address+0x10,read_word(p.address+0x10)&~hidden_bit);
    return f.source;
}
void hide_first_draw(const openrac_play_status& st,uint32_t source){
    FirstDraw f;f.source=source;f.loads=st.loads;f.level=st.level;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xECu+4*i);
        if(!w)continue;
        if(!guest_range(w,0x28))return;
        const auto u=read_word(w),d=read_word(w+4),flags=read_word(w+0x10);
        if(flags>0xffffu||(u&&!guest_range(u,4))||(d&&!guest_range(d,4)))return;
        // The Help Log's text hides itself from its enter until it is read.
        if(!d||(flags&hidden_bit)||level_function(u,st.level,"func_002D8338"))continue;
        if(std::none_of(f.panels.begin(),f.panels.end(),[&](const HiddenPanel& p){return p.address==w;}))f.panels.push_back({w,u,d,false});
    }
    for(const auto& p:f.panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    first_draw=std::move(f);
}
// A page Native+ is about to draw. One not seen yet in this load is taken for
// one while the colours cover every page; if it stays native it is remembered.
bool page_to_theme(const openrac_play_status& st,uint32_t source,uint32_t opened_as){
    const auto known=page_looks.themed.find(source);
    if(known!=page_looks.themed.end())return known->second;
    if(!title_page)return themed_pages()&&!native_font_test&&opened_as!=2u&&opened_as!=4u; // not the map or the planets
    for(const uint32_t draw:{0x002D3290u,0x002D5718u,0x002D5870u,0x002D3050u,0x002D2F98u,0x002D31D8u})if(title_widget(source,draw))return true;
    for(unsigned i=0;i<14;++i){const auto w=read_word(source+0xECu+4*i);if(guest_range(w,0x28)&&level_function(read_word(w+4),st.level,"func_002DDA10"))return true;}
    return false;
}
void sync_pages();
void sync_options() {
    const auto first=release_first_draw();
    sync_pages();
    // What a page reads may only be there after its first draw: ask again.
    if(first)help_refused_source=shell_refused_source=0;
    openrac_play_status st{};
    if(!custom_renderer||!transparency_test||!overlay_registered||!api->relocate_data||!api->memory||!status_now(st))return;
    if(title_page?!title_themed():st.phase!=OPENRAC_PLAY_MENU||st.level<0)return;
    if(pal_disc&&api->memory[pal_language]>words::italian)return;
    const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u);
    if(!guest_range(state,0x1c)||!guest_range(game,4))return;
    const auto source=read_word(state+0x14),mode=read_word(game);
    if(!page_range(source,0x130)||read_word(state+0x18))return;
    auto& looks=page_looks;
    if(looks.loads!=st.loads||looks.level!=st.level){looks={};looks.loads=st.loads;looks.level=st.level;}
    const bool question=mode==message_mode,opening=!read_word(state+4);
    if(!question&&mode!=menu_mode)return;
    if(question||opening){
        if(opening==question)return; // a message before the page has opened
        if(page_to_theme(st,source,read_word(state+8)))hide_first_draw(st,source);
        return;
    }
    if(looks.source!=source){looks.source=source;looks.native_ticks=0;}
    bool themed;{std::lock_guard<std::mutex> lock(snapshot_mutex);themed=snapshot.visible;}
    if(themed){looks.themed[source]=true;looks.native_ticks=0;}
    else if(looks.native_ticks<3&&++looks.native_ticks==3)looks.themed[source]=false;
}
void sync_pages() {
    if(config_pending && ++config_age>90)config_pending=false;
    if(expanded_parent && ++parent_age>90)expanded_parent=false;
    openrac_play_status st{};
    const bool have=status_now(st);
    // Read-only front-end survey, for the log.
    if(have&&st.phase==OPENRAC_PLAY_FRONT_END&&api->relocate_data&&api->memory){
        const auto state=relocate(0x001F2840u);
        if(guest_range(state,0x1c)&&read_word(state+4)&&!read_word(state+0x18))probe_menu(st,read_word(state+0x14),0);
    }
    title_page=have&&st.phase==OPENRAC_PLAY_FRONT_END;title_shown=false;
    if(title_page&&api->relocate_data&&api->memory)leave_timed_out_page();
    if(title_page&&title_themed()&&api->relocate_data&&api->memory){
        config_pending=expanded_parent=false;handoff={};
        title_sync=true;title_shown=sync_title(st);title_sync=false;
        if(!title_shown)restore_options();
        return;
    }
    if(!have||st.phase!=OPENRAC_PLAY_MENU||st.level<0||(options_level>=0&&options_level!=st.level)){config_pending=false;expanded_parent=false;}
    // Leaving the pause menu closes the other mod's page as well.
    if(handoff.active&&(!have||st.phase!=OPENRAC_PLAY_MENU))handoff={};
    if(page_visible||!custom_renderer||!transparency_test||!overlay_registered||!api->relocate_data||!api->function_at||!have||st.phase!=OPENRAC_PLAY_MENU||st.level<0) {restore_options();return;}
    const auto state=relocate(0x001F2840u),game=relocate(0x001A8BB0u);
    if(guest_range(game,4)&&read_word(game)==message_mode&&themed_pages()&&!native_font_test&&!(pal_disc&&api->memory[pal_language]>words::italian)&&sync_question(st))return;
    if(question.active)restore_options();
    if(!guest_range(state,0x1c)||!guest_range(game,4)||read_word(game)!=3u||!read_word(state+4)||read_word(state+0x18)) {
        restore_options();
        // Log a distinct guard failure without touching unvalidated memory.
        options_log("waiting: level="+std::to_string(st.level)+" state="+std::to_string(state)+" game="+std::to_string(read_word(game))+" active="+std::to_string(read_word(state+4))+" next="+std::to_string(read_word(state+0x18)));return;
    }
    ensure_custom_art();
    const auto source=read_word(state+0x14);
    const auto refuse=[](const std::string& msg){restore_options();options_log("fallback: "+msg);};
    // PAL has five languages, one byte (0 = English); sync_words has their words.
    if(pal_disc&&api->memory[pal_language]>words::italian){refuse("PAL language "+std::to_string(api->memory[pal_language])+" is not known");return;}
    const auto gui_addr=relocate(0x001A8CFCu);
    const auto gui=read_word(gui_addr);
    if(!guest_range(gui_addr,4)||!guest_range(gui,0x3C108u)){refuse("GUI not ready");return;}
    const auto list=menu_object(gui,0x3BE08u);
    const auto which=read_word(list+0x2FC), count=read_word(list+0x1CC), selected=read_word(list+0x1BC), table=read_word(list+0x2F4);
    probe_menu(st,source,list);
    const auto links=options_links(table,count);
    uint32_t shell_at=0,shell_list=0;bool shell_prompt=false;
    const auto shell=shell_page(st,source,gui,table,count,links,shell_at,shell_list,shell_prompt);
    if(shell==View::list)shell_refused_source=0;
    if(shell!=View::list){if(sync_shell_page(st,shell,source,gui,shell_at,shell_list,shell_prompt))return;}
    else if(sync_equipment_editor(source,gui))return;
    if(editor_source)restore_options();
    if(sync_gadgets(st,source,gui))return;
    if(gadgets.source)restore_gadgets();
    if(sync_weapons(st,source,gui))return;
    if(weapons.source)restore_weapons();
    if(native_font_test||(pause_theme==PauseTheme::original&&!coloured_default())){restore_options();return;}
    if(sync_root(st,source,gui,links))return;
    if(root_active)restore_options();
    if(!themed_pages()){restore_options();return;}
    if(!source||(source!=native_options_page(st.level)&&source!=links.parent)){
        if(sync_tab_page(st,source,list))return;
        if(tab_active)restore_options();
        if(sync_camera(st,source,gui,table,count))return;
        if(sync_sound(st,source,gui,table,count))return;
        if(sync_controls(st,source,gui,table,count))return;
        if(sync_toggles(st,source,gui,table,count))return;
        survey_submenu(st,source,gui,table,count);
        restore_options();
        options_log("fallback: page identity level="+std::to_string(st.level)+" source="+std::to_string(source)+" relocated="+std::to_string(native_options_page(st.level))+" linked="+std::to_string(links.parent));return;
    }
    if(camera_active||sound_active||controls_active||toggles_active||tab_active)restore_options();
    if(which!=1||!option_count(count)||selected>=count||!page_range(table,20u*(count+1))||read_word(list+0x220)!=1) {
        refuse("list fields which="+std::to_string(which)+" count="+std::to_string(count)+" cursor="+std::to_string(selected)+" table="+std::to_string(table));return;
    }
    // Only render layouts whose extra rows match the known SDK IDs. The built-in
    // keyboard/mouse slot precedes Native+ on this build. Do not relabel unknown mods.
    for(const auto& known:game_rows){
        if(!option_row_missing(known)&&!option_entry(table,count,disc_text(known.text),known.action)){refuse("unexpected row IDs");return;}
    }
    const auto first_mod=option_entry(table,count,0x7e82,3);
    const auto mods=count>option_rows()?option_entry(table,count,0x7e83,3):first_mod;
    if(!first_mod||!mods){refuse("unexpected registered rows");return;}
    bool keyboard=false;
    for(int i=0,n=api->mod_count();i<n;++i){openrac_mod_entry e{};e.size=sizeof e;if(api->mod_entry(i,&e)==OPENRAC_HOOK_OK&&safe(e.id)=="keyboard-mouse")keyboard=true;}
    if((count>option_rows())!=keyboard){refuse("unrecognized extra mod layout");return;}
    // OpenRAC has one row for the mods beside its keyboard and mouse. When
    // another mod loaded first, `mods` is that mod's row, not Native+'s. From
    // interface 1.43 several mods share the row, which opens a list of them.
    pause_shared=!pause_list_taken&&port_menus::pause_items(api,self).size()>1;
    std::string other_mod;
    if(!pause_registered&&(!original_text_lookup||!page_text(0x7e83,uint32_t(original_text_lookup(0x7e83)),other_mod))){refuse("no name for the other mod's row");return;}
    std::vector<HiddenPanel> candidate;
    bool first=false,second=false;
    for(unsigned i=0;i<14;++i){
        const auto w=read_word(source+0xEC+4*i);if(!w)continue;
        if(!guest_range(w,0x28)){refuse("widget address");return;}
        const auto u=read_word(w),d=read_word(w+4),f=read_word(w+0x10);
        if((st.level==1&&u!=disc->options_first&&u!=disc->options_second)||!guest_range(u,4)||!guest_range(d,4)||!api->function_at(u)||!api->function_at(d)||f>0xffffu){refuse("widget callback update="+std::to_string(u)+" draw="+std::to_string(d)+" flags="+std::to_string(f));return;}
        if(std::any_of(candidate.begin(),candidate.end(),[&](const HiddenPanel& p){return p.address==w;})){refuse("duplicate widget");return;}
        first|=u==disc->options_first;second|=u==disc->options_second;
        candidate.push_back({w,u,d,(f&hidden_bit)!=0});
    }
    if(candidate.size()!=2||(st.level==1&&(!first||!second))||(candidate.size()==2&&candidate[0].update==candidate[1].update)){refuse("expected two Options widgets");return;}
    if(options_active){
        if(st.loads!=options_loads||st.level!=options_level||source!=options_source||candidate.size()!=options_panels.size()){restore_options();return;}
        for(size_t i=0;i<candidate.size();++i)if(candidate[i].address!=options_panels[i].address||candidate[i].update!=options_panels[i].update||candidate[i].draw!=options_panels[i].draw){restore_options();return;}
    } else {
        options_panels=std::move(candidate);options_loads=st.loads;options_level=st.level;options_active=true;
        options_log("active level="+std::to_string(st.level)+" identity="+(source==links.parent?"table parent":"relocation")+" rows="+std::to_string(count)+" list="+std::to_string(list));
    }
    validated_options_table=table;validated_options_loads=st.loads;validated_options_level=st.level;
    options_list=list;options_source=source;options_table=table;options_count=count;mods_index=(mods-table)/20;
    const bool expanded=own_pause_row()&&!default_pages()&&extra_options&&enhanced_hub&&pad_registered;
    expanded_parent=expanded;parent_age=0;
    if(!expanded){virtual_selected=false;up_to_virtual=false;}
    else if(up_to_virtual&&selected==mods_index){virtual_selected=true;up_to_virtual=false;blocked_pad|=last_held&OPENRAC_PAD_UP;}
    else if(selected!=mods_index)virtual_selected=false;
    // An abandoned
    // upward edge must not activate the virtual entry on a later visit.
    if(!(last_held&OPENRAC_PAD_UP))up_to_virtual=false;
    for(const auto& p:options_panels)write_word(p.address+0x10,read_word(p.address+0x10)|hidden_bit);
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;next.visible=true;next.transparent=true;next.view=View::options;next.title="Options";next.cursor=static_cast<int>(selected);
    auto add=[&](const char* label,const char* desc){Row r{};r.label=label;r.full_label=desc;r.kind=OPENRAC_UI_BUTTON;next.rows.push_back(std::move(r));};
    for(unsigned i=0;i<count;++i){
        const auto entry=table+20u*i;
        if(entry==mods&&!pause_registered)add(other_mod.c_str(),"Open this mod's menu.");
        else if(entry==mods){
            add("Mods","Browse installed mods and Native+ settings.");
            if(expanded)add("Native+","Configure appearance and Native+ preferences.");
        }else if(entry==first_mod)add("Keyb. and Mouse","Configure keyboard and mouse.");
        else for(const auto& known:game_rows)if(!option_row_missing(known)&&uint32_t(disc_text(known.text))==read_word(entry+4)){add(known.label,known.help);break;}
    }
    if(expanded&&(selected>mods_index||virtual_selected))++next.cursor;
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);
}
// ---- The armour vendor (0.3.3-dev.3) ----
// Game mode 5 with vendor mode 3 (rac2-decomp, VendorState). Native+ hides the
// four shell sprites and draws frames and texts; the icons, the highlight, the
// model, the bolt and every button stay the game's. Other mods can change what it
// sells and says, so every text is asked for as they leave it. The level shows through where the sprites were:
// plain boxes in the theme's fill go in under the game's icons and model, from
// the first text the game looks up for the page.
struct ArmourVendor{
    bool active=false,shown=false,filled=false;uint32_t loads=0;int level=-1,missed=0;
    std::vector<HiddenSprite> rims,fills;std::vector<int32_t> blanked;
};
ArmourVendor armour_vendor;
// Set when the boxes never came: a mod loaded later answered the page's texts
// itself. The game's two dark fills then stay, behind Native+'s frames.
bool armour_boxes_missing=false;
// Tetrafiber to Carbonox. Their descriptions are others, from 0x2FD2. An armour a
// mod adds has the row of the armour worn, which can be none.
constexpr int32_t armour_names=0xAAD,no_armour_name=0xAB2;
constexpr uint32_t vendor_state_at=0x0021F240u,vendor_mode=5,vendor_armour=3;
std::string armour_vendor_status;
void armour_vendor_log(const std::string& msg){if(msg!=armour_vendor_status){armour_vendor_status=msg;log(OPENRAC_LOG_INFO,"Native+ armour vendor: "+msg);}}
// Opening or open (not closing), by the game's own state.
bool armour_vendor_open(){
    if(!api->relocate_data||!api->memory)return false;
    const auto game=relocate(0x001A8BB0u),state=relocate(vendor_state_at);
    return guest_range(game,4)&&read_word(game)==vendor_mode&&guest_range(state,0x760)&&read_word(state+0x50)==vendor_armour&&read_word(state)<2u;
}
// The game draws texts, icons and model once its frame has faded in.
bool armour_vendor_shown(){
    const auto fade=relocate(0x001AD230u);
    return armour_vendor_open()&&guest_range(fade,4)&&guest_float(fade)>=1.f&&read_word(relocate(vendor_state_at)+8)!=0;
}
void leave_armour_vendor(){
    if(!armour_vendor.active)return;
    openrac_play_status st{};
    if(status_now(st)&&st.loads==armour_vendor.loads){restore_hidden_sprites(armour_vendor.rims);restore_hidden_sprites(armour_vendor.fills);}
    armour_vendor={};
    std::lock_guard<std::mutex> lock(snapshot_mutex);
    if(snapshot.view==View::armour_vendor)snapshot={};
}
void fill_armour_vendor(){
    const auto at=level_function_address(armour_vendor.level,"func_00285548");
    void* const f=at&&api->function_at?api->function_at(at):nullptr;
    if(!f)return;
    const auto colour=rgb_to_guest(weapon_palettes[weapon_theme_index].classic_fill)|0x80000000u;
    const float lines=hud_lines();
    for(const auto& w:{vendor_shell::icons,vendor_shell::model,vendor_shell::bolt})
        reinterpret_cast<void(*)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t)>(f)(
            int32_t(std::floor(w.l/1.5f))-1,int32_t(std::floor(w.t/672.f*lines))-1,int32_t(std::ceil(w.r/1.5f))+1,int32_t(std::ceil(w.b/672.f*lines))+1,512,int32_t(lines),colour);
    armour_vendor.filled=true;
}
// The box behind the selected armour (0.3.3-dev.5): glawks wants it lighter, in
// the theme's colour. Its dark blue is fixed in the game's code, which draws the
// box only for a row with a price. So after the last text that needs the price,
// Native+ draws the box itself and takes the price out of the row: the game then
// draws just the icons, on top. The price is back before the game's next update
// (after this tick, or at its next text), so nothing is ever sold without it.
uint32_t lent_price_at=0,lent_price=0;
void give_back_price(){
    if(!lent_price_at)return;
    if(guest_range(lent_price_at,4)&&read_word(lent_price_at)==0)write_word(lent_price_at,lent_price);
    lent_price_at=0;
}
uint32_t highlight_rgb(){const auto& p=weapon_palettes[weapon_theme_index];return mix_rgb(p.classic_fill,p.light,2,5);}
void draw_armour_highlight(int32_t text_id){
    const auto state=relocate(vendor_state_at);
    const auto selected=read_word(state+0x80),step=read_word(state+0x84);
    const auto price_at=state+0x144u+12u*selected;
    if(selected>=128u||selected>=read_word(state+0x740)||int32_t(read_word(price_at))<=0)return;
    if(step?text_id!=disc_text(0x1129)&&text_id!=disc_text(0x1128):text_id!=disc_text(0x2D4F))return;
    const auto at=level_function_address(armour_vendor.level,"func_00285548");
    void* const f=at&&api->function_at?api->function_at(at):nullptr;
    if(!f)return;
    // The game's own places and pulse (shop_draw_item_icon_strip).
    const float lines=hud_lines();
    const auto box=[&](int l,int t,int r,int b,uint32_t colour){
        const auto y=[&](int v){return int32_t(float(v)*lines/416.f+.5f)+(pal_disc?4:0);};
        reinterpret_cast<void(*)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t)>(f)(l,y(t),r,y(b),512,int32_t(lines),colour|0x80000000u);};
    const int wave=int((read_word(state+4)*4u)&63u)-32;
    box(101,123,157,179,uint32_t(std::abs(wave)+64)*0x10202u);
    box(103,125,155,177,rgb_to_guest(highlight_rgb()));
    lent_price=read_word(price_at);lent_price_at=price_at;write_word(price_at,0);
}
bool armour_vendor_text(int32_t text_id){
    auto& v=armour_vendor;
    if(!v.active||std::find(v.blanked.begin(),v.blanked.end(),text_id)==v.blanked.end()||!armour_vendor_shown())return false;
    // The first text of the page: the cost, or the name of a row without one.
    if(text_id==v.blanked[0]||text_id==v.blanked[1])fill_armour_vendor();
    draw_armour_highlight(text_id);
    return true;
}
std::string separated_number(int value){
    auto number=std::to_string(value);
    const int language=disc_words?int(api->memory[pal_language]):0;
    if(language!=words::french)for(int i=int(number.size())-3;i>0;i-=3)number.insert(size_t(i),language?".":",");
    return number;
}
// ---- Slim's Cosmetics Station (0.3.3-dev.4) ----
// His mod opens the armour vendor and draws a page of its own over it. Asked each
// tick (claim), it leaves out its frames, texts and colour grid, and fills the
// strip and the model's window with the theme's colour under its icons and the
// game's model. A tick without the call brings his own page back, so Native+ asks
// only once everything it needs is there.
struct Station{bool active=false;std::string key;float age=0;} station;
std::string station_status;
void station_log(const std::string& msg){if(msg!=station_status){station_status=msg;log(OPENRAC_LOG_INFO,"Native+ cosmetics station: "+msg);}}
void leave_station(){
    if(!station.active)return;
    station={};
    std::lock_guard<std::mutex> lock(snapshot_mutex);
    if(snapshot.view==View::cosmetics)snapshot={};
}
// The vendor is still on screen, by the game's own state (also while it closes).
bool station_on_screen(){
    if(!api->relocate_data||!api->memory)return false;
    const auto game=relocate(0x001A8BB0u),state=relocate(vendor_state_at);
    return guest_range(game,4)&&read_word(game)==vendor_mode&&guest_range(state,0x760)&&read_word(state+0x50)==vendor_armour;
}
// True while a station has the vendor: its rows are not the game's then.
bool sync_station(){
    namespace cs=cosmetics_station;
    if(!station_service||station_service->station()==cs::none){leave_station();return false;}
    leave_armour_vendor();
    openrac_play_status st{};
    cs::State s{};s.size=sizeof s;
    if(!custom_renderer||!transparency_test||!overlay_registered||native_font_test||!themed_pages()||page_visible||
       !status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level<0||!station_on_screen()){leave_station();return true;}
    const auto step=station_service->state(&s);
    if(!cs::drawn(step)||!s.shown){leave_station();return true;}
    const auto refuse=[](const std::string& why){leave_station();station_log("native: "+why);return true;};
    Snapshot next=menu_snapshot();next.view=View::cosmetics;next.visible=next.transparent=true;next.typeface=overlay_typeface;
    auto& d=next.station;
    const auto plain=[](const char* t){return t?plain_text(t):std::string();};
    d.fade=std::isfinite(s.fade)?std::clamp(s.fade,0.f,1.f):0.f;
    d.tabs=cs::tabbed(step);
    d.title=plain(d.tabs?s.tab_current:s.title);
    if(d.tabs){d.prev=plain(s.tab_prev);d.next=plain(s.tab_next);}
    d.name=plain(s.name);d.note=plain(s.note);
    if(s.about)d.about=s.about;
    for(const char* text:s.prompt){
        if(!text||!*text)continue;
        std::string body;std::vector<PromptChoice> some;
        if(!split_prompt("a"+std::string(text),body,some)||some.empty()||body!="a")return refuse("prompt \""+plain(text)+"\"");
        for(const auto& c:some)d.prompts.push_back({c.kind,c.word});
    }
    d.grid=d.tabs||s.cells>0;
    if(d.grid){
        d.in_grid=s.grid!=0;d.cells=std::clamp(s.cells,0,cs::max_cells);d.cell=s.cell;d.worn=s.cell_worn;
        for(int i=0;i<d.cells;++i){d.kind[size_t(i)]=s.cell_kind[i];d.colour[size_t(i)]={s.cell_colour[i][0]&0xFFFFFFu,s.cell_colour[i][1]&0xFFFFFFu};}
    }else{
        constexpr const char* labels[]={"","Protection: ","Helmet: "};
        for(int i=0;i<3;++i)if(const auto picked=plain(s.picked[i]);!picked.empty())d.picked+=(d.picked.empty()?"":"\x01\x01")+std::string(labels[i])+picked;
    }
    ensure_custom_art();read_weapon_style();
    next.weapon_theme=weapon_theme_index;next.custom_rgb=custom_rgb;
    if(station_image<=0||!ensure_help_images(View::cosmetics))return refuse("window images");
    next.help_images=help_page_images;
    if(!station_service->claim(self,(weapon_palettes[weapon_theme_index].classic_fill<<8)|255u))return refuse("not handed over");
    const bool lighter=station_service->size>=offsetof(cs::Table,highlight)+sizeof station_service->highlight&&station_service->highlight&&
        station_service->highlight(self,(highlight_rgb()<<8)|255u);
    // A new text starts at the top, as his own does.
    const auto key=std::to_string(step)+"/"+std::to_string(s.tab)+"/"+d.about;
    if(key!=station.key){station.key=key;station.age=0;}else station.age+=1;
    d.age=station.age;station.active=true;
    if(d.fade>=1.f)station_log("Native+ step="+std::to_string(step)+" tab="+std::to_string(s.tab)+" cells="+std::to_string(d.cells)+" items="+std::to_string(s.items)+(lighter?"":" his highlight"));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);
    return true;
}
void sync_armour_vendor(){
    if(sync_station())return;
    openrac_play_status st{};
    auto& v=armour_vendor;
    if(!custom_renderer||!transparency_test||!overlay_registered||native_font_test||!themed_pages()||page_visible||!original_text_lookup||!blank_text||
       !status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level<0||(pal_disc&&api->memory[pal_language]>words::italian)||!armour_vendor_open()||
       (v.active&&(v.loads!=st.loads||v.level!=st.level))){leave_armour_vendor();return;}
    const auto refuse=[](const std::string& why){leave_armour_vendor();armour_vendor_log("native: "+why);};
    const auto state=relocate(vendor_state_at),bolts_at=relocate(0x001A79F8u),gui_at=relocate(0x001A8CFCu);
    const auto selected=read_word(state+0x80),count=read_word(state+0x740),step=read_word(state+0x84);
    if(!guest_range(bolts_at,4)||!guest_range(gui_at,4)||selected>=128u||count>128u){refuse("state selected="+std::to_string(selected)+" rows="+std::to_string(count));return;}
    const auto row=state+0x140u+12u*selected;
    const auto price=int32_t(read_word(row+4)),armour=int32_t(read_word(row+8)),bolts=int32_t(read_word(bolts_at));
    // Everything the game sells has a price. Rows without one are another mod's,
    // with a page of its own: Slim's stations before their service (3.7.0).
    if(selected<count&&price<=0){leave_armour_vendor();armour_vendor_log("native: another mod's rows, without a price");return;}
    const int32_t cost_id=disc_text(0x114E),none_id=disc_text(0x3188),name_id=price<=0?none_id:armour?disc_text(armour_names)+armour-1:disc_text(no_armour_name);
    if(price>0&&(armour<0||armour>4)){refuse("armour "+std::to_string(armour));return;}
    const auto ask=text_entry();
    const auto raw=[&](int32_t id){asking_names=true;const auto at=uint32_t(ask(id));asking_names=false;return raw_game_text(at,512);};
    Snapshot next=menu_snapshot();next.view=View::armour_vendor;next.visible=next.transparent=true;next.typeface=overlay_typeface;
    auto& d=next.vendor;
    d.priced=price>0;d.poor=price>bolts;d.asking=step!=0;
    d.name=plain_text(raw(name_id));
    if(d.name.empty()){refuse("no name for text "+std::to_string(name_id));return;}
    if(d.priced){d.cost=plain_text(raw(cost_id));d.price=separated_number(price);}
    // The prompts, each with the button's picture before its word.
    std::vector<int32_t> prompts;
    if(d.asking){if(d.poor)prompts={0x1124};else prompts={0x113B,0x1138};}
    else if(d.priced)prompts={0x1125,0x2D4F};
    else prompts={0x2D4F};
    std::vector<PromptChoice> choices;
    for(const auto id:prompts){
        std::string body;std::vector<PromptChoice> some;
        const auto text=raw(disc_text(id));
        if(!split_prompt("a"+text,body,some)||some.empty()||body!="a"){refuse("prompt "+std::to_string(id)+" \""+plain_text(text)+"\"");return;}
        choices.insert(choices.end(),some.begin(),some.end());
    }
    const size_t places=std::max<size_t>(2,choices.size());
    for(size_t i=0;i<choices.size();++i){
        const float step_x=209.f/float(places),x=84.5f+step_x*(float(places-choices.size()+i)+.5f);
        next.editor_texts.push_back({x,vendor_shell::prompt_y,18.f,step_x-8.f,choices[i].kind,choices[i].word});
    }
    if(d.asking)d.question=plain_text(raw(disc_text(d.poor?0x1128:0x1129)));
    if(const auto about=read_word(state+0x3C))d.about=raw_game_text(about,1024);
    d.scroll=float(int32_t(read_word(state+0x64)));
    ensure_custom_art();read_weapon_style();
    next.weapon_theme=weapon_theme_index;next.custom_rgb=custom_rgb;
    if(!ensure_help_images(View::armour_vendor)){refuse("window images");return;}
    next.help_images=help_page_images;
    // Whether the boxes came since the last tick.
    const bool shown=armour_vendor_shown();
    if(v.filled)armour_boxes_missing=false;
    if(!shown||v.filled)v.missed=0;
    else if(v.shown&&++v.missed==6)armour_boxes_missing=true;
    v.filled=false;v.shown=shown;
    std::string why;const auto gui=read_word(gui_at);
    if(!hide_help_sprites(gui,{0x77u,0x78u},why,v.rims)||(!armour_boxes_missing&&!hide_help_sprites(gui,{0x75u,0x76u},why,v.fills))){
        v.active=true;v.loads=st.loads;refuse(why);return;
    }
    if(armour_boxes_missing)restore_hidden_sprites(v.fills);
    v.active=true;v.loads=st.loads;v.level=st.level;
    // none_id is also such a row's description: blank only when it is the name.
    v.blanked={cost_id,price>0?cost_id:none_id,disc_text(no_armour_name),disc_text(0x1125),disc_text(0x2D4F),disc_text(0x1124),disc_text(0x113B),disc_text(0x1138),disc_text(0x1128),disc_text(0x1129)};
    for(int i=0;i<4;++i)v.blanked.push_back(disc_text(armour_names)+i);
    if(shown)armour_vendor_log("Native+ rows="+std::to_string(count)+" price="+std::to_string(price)+" name=\""+d.name+"\" prompts="+std::to_string(choices.size())+(armour_boxes_missing?" game's fill":""));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);
}
// ---- The weapon shop, the weapon mods and the ship parts (0.3.3-dev.8) ----
// The same screen with vendor modes 0, 1 and 2 (rac2-decomp). As on the armour
// vendor the shell sprites go, plain boxes come in under what the game still
// draws, and Native+'s frames and texts cover the game's texts. Only a question
// over the open window is blanked. The names are those the game itself looked up.
enum : uint32_t {shop_weapons=0,shop_mods=1,shop_ship=2};
struct Shop{
    bool active=false,shown=false,filled=false,marked=false;uint32_t mode=0,loads=0;int level=-1,missed=0;
    std::vector<HiddenSprite> rims,fills;std::vector<int32_t> first,blanked,seen;int32_t name=0,second=0;int row=-1;
};
Shop shop;
bool shop_boxes_missing=false;
std::string shop_status;
void shop_log(const std::string& msg){if(msg!=shop_status){shop_status=msg;log(OPENRAC_LOG_INFO,"Native+ shop: "+msg);}}
bool shop_open(uint32_t& mode){
    if(!api->relocate_data||!api->memory)return false;
    const auto game=relocate(0x001A8BB0u),state=relocate(vendor_state_at);
    if(!guest_range(game,4)||read_word(game)!=vendor_mode||!guest_range(state,0x760)||read_word(state)>=2u)return false;
    mode=read_word(state+0x50);return mode<vendor_armour;
}
bool shop_shown(){
    uint32_t mode=0;const auto fade=relocate(0x001AD230u);
    return shop_open(mode)&&mode==shop.mode&&guest_range(fade,4)&&guest_float(fade)>=1.f&&read_word(relocate(vendor_state_at)+8)!=0;
}
bool shop_view(View v){return v==View::weapon_shop||v==View::mod_shop||v==View::ship_shop;}
void leave_shop(){
    if(!shop.active)return;
    openrac_play_status st{};
    if(status_now(st)&&st.loads==shop.loads){restore_hidden_sprites(shop.rims);restore_hidden_sprites(shop.fills);}
    shop={};
    std::lock_guard<std::mutex> lock(snapshot_mutex);
    if(shop_view(snapshot.view))snapshot={};
}
using GuestRect=void(*)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t);
template<class F> F shop_function(const char* name){
    const auto at=level_function_address(shop.level,name);
    return at&&api->function_at?reinterpret_cast<F>(api->function_at(at)):nullptr;
}
void fill_shop(){
    const auto f=shop_function<GuestRect>("func_00285548");
    if(!f)return;
    const auto colour=rgb_to_guest(weapon_palettes[weapon_theme_index].classic_fill)|0x80000000u;
    const float lines=hud_lines();
    const auto box=[&](const vendor_shell::Window& w){
        f(int32_t(std::floor(w.l/1.5f))-1,int32_t(std::floor(w.t/672.f*lines))-1,int32_t(std::ceil(w.r/1.5f))+1,int32_t(std::ceil(w.b/672.f*lines))+1,512,int32_t(lines),colour);};
    if(shop.mode==shop_weapons)for(const auto& w:{vendor_shell::shop_icons,vendor_shell::shop_model,vendor_shell::shop_bolt})box(w);
    else if(shop.mode==shop_mods)for(const auto& w:{vendor_shell::mod_icons,vendor_shell::mod_model,vendor_shell::mod_cost,vendor_shell::mod_got})box(w);
    else for(const auto& w:{vendor_shell::ship_icons,vendor_shell::ship_model,vendor_shell::ship_pad,vendor_shell::ship_rarity})box(w);
    shop.filled=true;
}
// The game's own rounding of a line, for the strip (MY in its code).
int32_t strip_line(int v){return int32_t(float(v)*hud_lines()/416.f+.5f)+(pal_disc?4:0);}
// The lighter box behind the selected item. The game's pulsing edge stays; its
// dark blue middle is covered before the icons go on.
using VersionColour=uint32_t(*)(int32_t);
VersionColour original_version_colour=nullptr;
void mark_shop_item(){
    if(!shop.active||!shop.filled||shop.marked||shop.mode>shop_mods||!shop_shown())return;
    const auto f=shop_function<GuestRect>("func_00285548");
    if(!f)return;
    shop.marked=true;
    const auto colour=rgb_to_guest(highlight_rgb())|0x80000000u;
    if(shop.mode==shop_weapons)f(231,strip_line(327),283,strip_line(379),512,int32_t(hud_lines()),colour);
    else f(229,strip_line(314),285,strip_line(377),512,int32_t(hud_lines()),colour);
}
uint32_t vendor_version_colour(int32_t kind){
    mark_shop_item();
    return original_version_colour?original_version_colour(kind):0;
}
// The ship's list asks no mod for anything. Its box is covered after the list,
// at the next text the game looks up, and the icons over it are drawn again as
// the game drew them (shop_draw_vendor_item_list), kept inside the box.
void mark_ship_item(){
    if(shop.marked||!api->stack_push||!api->stack_pop)return;
    const auto f=shop_function<GuestRect>("func_00285548");
    const auto icon=shop_function<int32_t(*)(int32_t,int32_t)>("func_0028E588");
    const auto draw=shop_function<void(*)(int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t)>("func_0028EA58");
    const auto limits=shop_function<void(*)(int32_t,int32_t,int32_t,int32_t)>("func_002FC620");
    const auto state=relocate(vendor_state_at);
    if(!f||!icon||!draw||!limits)return;
    const int count=int(read_word(state+0x740)),selected=int(read_word(state+0x80)),scroll=int(read_word(state+0x6C));
    if(count<0||count>54||selected<0||selected>54||std::abs(scroll)>112)return;
    uint32_t saved=0;const auto colours=api->stack_push(16,&saved);
    if(!item_color_output(colours)||!item_color_output(colours+12)){api->stack_pop(saved);return;}
    shop.marked=true;
    const int lines=int(hud_lines());
    limits(231,282,strip_line(327),strip_line(379)-1);
    f(231,strip_line(327),283,strip_line(379),512,lines,rgb_to_guest(highlight_rgb())|0x80000000u);
    // The paints' colours, by the text each row has.
    const auto paints=api->relocate_level_data?api->relocate_level_data(0,pal_disc?0x0028E770u:first_disc()?0x0028E9F0u:0x0028E9B0u):0;
    const int size=int(40.f*hud_lines()/416.f+.5f);
    for(int i=-5;i<7;++i){
        const int at=i+selected,x=scroll-47+56*(i+5)+2;
        if(at<0||at>=count||x+40<=231||x>=283)continue;
        const auto row=state+0x140u+28u*uint32_t(at);
        const auto frame=int32_t(read_word(row));
        const auto put=[&](int32_t picture,uint32_t rgb){
            const auto shade=[](int from){return uint32_t(std::max(0,128-int(std::abs(256.0-from)*.75)))<<24;};
            const uint32_t left=shade(x)|rgb,right=shade(x+38)|rgb;
            const uint32_t corners[]={left,right,left,right};std::memcpy(api->memory+colours,corners,16);
            draw(icon(0xEA97,picture),x,strip_line(332),40,size,colours);
        };
        if(frame==0){
            uint32_t rgb=0xF0F0B0u;
            if(guest_range(paints,18*8))for(unsigned k=0;k<18&&read_word(paints+8*k);++k)if(read_word(paints+8*k)==read_word(row+0x18)){rgb=read_word(paints+8*k+4)&0xFFFFFFu;break;}
            put(1,rgb);
        }
        put(frame,0xF0F0B0u);
    }
    limits(0,511,0,lines-1);
    api->stack_pop(saved);
}
bool shop_text(int32_t text_id){
    auto& v=shop;
    if(!v.active||!shop_shown())return false;
    if(v.seen.size()<24)v.seen.push_back(text_id);
    if(!v.filled&&std::find(v.first.begin(),v.first.end(),text_id)!=v.first.end())fill_shop();
    if(v.mode==shop_ship&&v.filled&&text_id==disc_text(0x318C))mark_ship_item();
    return std::find(v.blanked.begin(),v.blanked.end(),text_id)!=v.blanked.end();
}
// As the game measures its middle font (measure_text_width).
int game_text_width(const std::string& raw){
    const auto glyphs=relocate(0x00263EF0u);
    if(!guest_range(glyphs,1024))return -1;
    int width=0;for(unsigned char c:raw)width+=int8_t(api->memory[glyphs+4u*c+3u]);
    return width;
}
void sync_shop(){
    openrac_play_status st{};
    auto& v=shop;uint32_t mode=0;
    if(!custom_renderer||!transparency_test||!overlay_registered||native_font_test||!themed_pages()||page_visible||!original_text_lookup||!blank_text||
       !status_now(st)||st.phase!=OPENRAC_PLAY_MENU||st.level<0||(pal_disc&&api->memory[pal_language]>words::italian)||!shop_open(mode)||
       (v.active&&(v.loads!=st.loads||v.level!=st.level||v.mode!=mode))){leave_shop();return;}
    constexpr const char* titles[]={"weapons","weapon mods","ship parts"};
    const auto refuse=[&](const std::string& why){leave_shop();shop_log(std::string(titles[mode])+" native: "+why);};
    const auto state=relocate(vendor_state_at),bolts_at=relocate(0x001A79F8u),gui_at=relocate(0x001A8CFCu);
    const auto selected=read_word(state+0x80),count=read_word(state+0x740),step=read_word(state+0x84);
    constexpr uint32_t row_sizes[]={24,16,28},row_limits[]={64,96,54};
    if(!guest_range(bolts_at,8)||!guest_range(gui_at,4)||selected>=row_limits[mode]||count>row_limits[mode]){refuse("state selected="+std::to_string(selected)+" rows="+std::to_string(count));return;}
    const auto row=state+0x140u+row_sizes[mode]*selected;
    const auto bolts=int32_t(read_word(bolts_at));
    const auto ask=text_entry();
    const auto raw=[&](int32_t id){asking_names=true;const auto at=uint32_t(ask(id));asking_names=false;return raw_game_text(at,512);};
    const auto text=[&](int32_t ntsc){return plain_text(raw(disc_text(ntsc)));};
    Snapshot next=menu_snapshot();next.view=mode==shop_weapons?View::weapon_shop:mode==shop_mods?View::mod_shop:View::ship_shop;
    next.visible=next.transparent=true;next.typeface=overlay_typeface;
    auto& d=next.shop;
    d.asking=step!=0;
    // What the game looked up for the name since the last tick.
    const auto place=[&](int32_t ntsc){return std::find(v.seen.begin(),v.seen.end(),disc_text(ntsc));};
    // The prompts: {text, left or right; above or below for the ship}.
    std::vector<std::pair<int32_t,bool>> prompts;
    std::string key;
    if(mode==shop_weapons){
        const auto item=read_word(row),ammo=read_word(row+4);
        const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u),held=relocate(0x00139688u);
        if(item>=256u||!guest_range(map,256)||!guest_range(held,1024)){refuse("item "+std::to_string(item));return;}
        const auto record=table+0xE0u*api->memory[map+item];
        if(!guest_range(record,0xE0)){refuse("record of item "+std::to_string(item));return;}
        const auto half=[&](uint32_t at){return int(api->memory[at])|int(api->memory[at+1])<<8;};
        int price=0;
        if(ammo==1){price=half(record+0x88);d.maxed=int32_t(read_word(held+4*item))>=half(record+0x8E);}
        else{
            static const openrac_api* asked=nullptr;static int32_t(*entry)()=nullptr;
            if(asked!=api){asked=api;entry=api->function?reinterpret_cast<int32_t(*)()>(api->function("Vendor_Price")):nullptr;}
            if(!entry){refuse("no price");return;}
            price=entry();
        }
        d.poor=price>bolts;
        // As the game names a row (DrawVendorPurchasePrompt): by the weapon's record,
        // but for the next version of a weapon the player has, by the text it looks up
        // before the price. A custom weapon's is never seen in the lookups: OpenRAC or
        // its mod answers for it.
        if(ammo==1||!read_word(row+20)){
            d.name=plain_text(raw(int32_t(read_word(record+8))));
            if(ammo==1)d.name+="-"+text(0x2DC9);
        }else{
            const auto end=std::min(place(0x114E),place(0x1126));
            if(end!=v.seen.end()&&end!=v.seen.begin()){v.name=*(end-1);v.row=int(selected);}
            if(v.row==int(selected)&&v.name)d.name=plain_text(raw(v.name));
        }
        d.cost=text(d.maxed?0x1126:0x114E);
        if(!d.maxed)d.price=separated_number(price);
        const bool can=!d.maxed&&!d.poor;
        if(!d.asking){if(can)prompts.push_back({0x1125,false});prompts.push_back({0x2D4F,true});}
        else if(!can)prompts.push_back({0x1124,true});
        else if(ammo==1)prompts={{0x1125,false},{0x1124,true}};
        else prompts={{0x113B,false},{0x1138,true}};
        if(d.asking){
            d.question=text(d.poor?0x1128:ammo==1?0x1127:0x1129);
            if(const auto at=relocate(0x001B2248u);ammo==1&&!d.poor&&guest_range(at,4)){
                const auto number=int32_t(read_word(at));
                d.counting=true;d.count=std::to_string(number);d.total=separated_number(number*price);
            }
        }
        key="price="+std::to_string(price)+(d.maxed?" full":"")+(d.name.empty()?" no name for text "+std::to_string(read_word(record+8)):"");
    }else if(mode==shop_mods){
        const auto item=read_word(row+4);const auto price=int32_t(read_word(row+8));
        const auto map=relocate(0x00139568u),table=relocate(0x00239BA0u);
        const auto left=shop_function<int32_t(*)()>("func_002B0D70");
        v.level=v.active?v.level:st.level;
        const auto counted=left?left:[&]{const auto at=level_function_address(st.level,"func_002B0D70");return at&&api->function_at?reinterpret_cast<int32_t(*)()>(api->function_at(at)):nullptr;}();
        if(item>=256u||!guest_range(map,256)||!counted){refuse(counted?"item "+std::to_string(item):"no count of platinum bolts");return;}
        const auto record=table+0xE0u*api->memory[map+item];
        if(!guest_range(record,0xE0)){refuse("record of item "+std::to_string(item));return;}
        const int have=counted();
        d.poor=price>have;
        const auto weapon=int32_t(read_word(record+8));
        const auto end=place(0x114E);
        if(item&&end-v.seen.begin()>=2&&end!=v.seen.end()){
            // In either order, as the compiler left it.
            const auto a=*(end-2),b=*(end-1);
            v.name=a==weapon?b:a;v.second=weapon;v.row=int(selected);
        }
        if(item&&v.row==int(selected)&&v.name)d.name=plain_text(raw(v.name))+" for "+plain_text(raw(v.second));
        // The game's own lines, for where its bolts end up.
        const auto platinum=raw(disc_text(0x3262));
        const auto cost=raw(disc_text(0x114E))+" "+separated_number(price)+" "+platinum,got=raw(disc_text(0x2F2D))+" "+std::to_string(have)+" "+platinum;
        const int cost_wide=game_text_width(cost),got_wide=game_text_width(got);
        if(cost_wide<=0||got_wide<=0){refuse("font widths");return;}
        d.cost=plain_text(cost);d.got=plain_text(got);
        d.cost_bolt=float(256+(cost_wide>>1)+4);d.got_bolt=float(250+(got_wide>>1)+4);
        const auto owned=relocate(0x001A7AF8u)-0x78u,which=read_word(row);
        if(guest_range(owned,256)&&which<3u&&(api->memory[owned+item]&(1u<<(2*which)))){d.cost.clear();d.got.clear();d.name.clear();}
        if(!d.asking)prompts={{0x1125,false},{0x2D4F,true}};
        else if(price<=bolts)prompts={{0x113B,false},{0x1138,true}};
        else prompts={{0x1124,true}};
        if(d.asking)d.question=text(d.poor?0x1128:0x1129);
        key="price="+std::to_string(price)+" have="+std::to_string(have)+" bolts at "+std::to_string(int(d.cost_bolt))+","+std::to_string(int(d.got_bolt));
    }else{
        const auto have=int32_t(read_word(bolts_at+4));
        if(const auto at=read_word(row+0x14);selected<count&&at)d.name=plain_text(raw_game_text(at,128));
        // Slim's mod can sell paints for bolts: its label says so, and puts the price in.
        d.cost=text(0x318C);
        const auto price=int32_t(read_word(row+4));
        const bool in_bolts=d.cost.find("Bolts")!=std::string::npos;
        d.poor=price>(in_bolts?bolts:have);
        d.price=separated_number(price);d.rarity=separated_number(have);
        d.rotate=text(0x3212);d.ship=text(0x3213);
        if(!d.asking)prompts={{0x1125,false},{0x2D4F,true}};
        else if(d.poor)prompts={{0x1124,true}};
        else prompts={{0x113B,false},{0x1138,true}};
        if(d.asking)d.question=text(d.poor?0x1128:0x1129);
        key="price="+std::to_string(price)+(in_bolts?" bolts":"");
    }
    for(const auto& [id,second]:prompts){
        std::string body;std::vector<PromptChoice> some;
        const auto said=raw(disc_text(id));
        if(!split_prompt("a"+said,body,some)||some.size()!=1||body!="a"){refuse("prompt "+std::to_string(id)+" \""+plain_text(said)+"\"");return;}
        if(mode==shop_ship)next.editor_texts.push_back({399.f,(second?361.f:327.f)/1.5f,18.f,62.f,some[0].kind,some[0].word});
        else next.editor_texts.push_back({second?390.f:122.f,278.f/1.5f,18.f,74.f,some[0].kind,some[0].word});
    }
    if(const auto about=read_word(state+0x3C))d.about=raw_game_text(about,1024);
    d.scroll=float(int32_t(read_word(state+0x64)));
    ensure_custom_art();read_weapon_style();
    next.weapon_theme=weapon_theme_index;next.custom_rgb=custom_rgb;
    if(!ensure_help_images(next.view)){refuse("window images");return;}
    next.help_images=help_page_images;
    v.mode=mode;
    const bool shown=shop_shown();
    if(v.filled)shop_boxes_missing=false;
    if(!shown||v.filled)v.missed=0;
    else if(v.shown&&++v.missed==6)shop_boxes_missing=true;
    v.filled=v.marked=false;v.shown=shown;v.seen.clear();
    std::string why;const auto gui=read_word(gui_at);
    const auto sprites=mode==shop_weapons?std::array<uint32_t,4>{0x67,0x68,0x69,0x6A}:mode==shop_mods?std::array<uint32_t,4>{0x79,0x7A,0x7B,0x7B}:std::array<uint32_t,4>{0x7C,0x7D,0x7E,0x7F};
    const bool rims=mode==shop_mods?hide_help_sprites(gui,{sprites[2]},why,v.rims):hide_help_sprites(gui,{sprites[2],sprites[3]},why,v.rims);
    if(!rims||(!shop_boxes_missing&&!hide_help_sprites(gui,{sprites[0],sprites[1]},why,v.fills))){
        v.active=true;v.loads=st.loads;refuse(why);return;
    }
    if(shop_boxes_missing)restore_hidden_sprites(v.fills);
    v.active=true;v.loads=st.loads;v.level=st.level;
    v.first.clear();for(const auto id:{0x114E,0x1126,0x1125,0x2D4F,0x1124,0x113B,0x1138})v.first.push_back(disc_text(id));
    v.blanked={disc_text(0x1127),disc_text(0x1128),disc_text(0x1129)};
    if(shown)shop_log(std::string(titles[mode])+" Native+ rows="+std::to_string(count)+" "+key+" name=\""+d.name+"\" prompts="+std::to_string(next.editor_texts.size())+(shop_boxes_missing?" game's fill":""));
    std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot=std::move(next);
}
void publish() {
    if(page_visible)ensure_custom_art();
    sync_suppression();
    if(title_page&&title_themed())return; // sync_title draws the page from OpenRAC's rows
    Snapshot next=menu_snapshot();next.typeface=overlay_typeface;
    next.visible=page_visible && custom_renderer && overlay_registered;
    next.asking=asking; next.transparent=transparency_test && (native_hidden||native_font_active); next.native_font=native_font_active; next.native_body_fill=native_panel_active; next.view=view; next.cursor=cursor; next.title=screen_title; next.hint=screen_hint; next.rows=rows;
    auto it=std::find_if(entries.begin(),entries.end(),[](const Entry& e){return e.id==selected_id;});
    if(it!=entries.end()) next.version=it->version;
    std::lock_guard<std::mutex> lock(snapshot_mutex); snapshot=std::move(next);
}
int first_setting_row();
void show(const std::string& title, const std::string& foot1, const std::string& foot2) {
    openrac_play_status status{}; status.size=sizeof status;
    std::vector<openrac_ui_item> items; items.reserve(rows.size());
    // Kept until ui_set has copied them; a list never moves its elements.
    std::list<std::vector<const char*>> option_names;std::list<std::vector<std::string>> option_texts;
    std::list<std::string> labels;
    for (auto& r : rows) {
        labels.push_back(ui_text(r.label));
        openrac_ui_item item{}; item.kind=r.kind; item.label=labels.back().c_str();
        if(r.kind==OPENRAC_UI_CHOICE) {
            option_names.emplace_back();auto& names=option_names.back();
            option_texts.emplace_back();auto& kept=option_texts.back();
            const auto offer=[&]{
                for(const auto& n:kept)names.push_back(n.c_str());
                item.choices=names.data();item.choice_count=uint32_t(names.size());item.choice=r.choice;
            };
            if(r.action==Action::mod_setting){
                for(const auto& o:r.options)kept.push_back(ui_text(fit(o.second)));
                offer();
            }else if(r.action!=Action::custom_colour){
                const char* const* const list=r.action==Action::font?font_styles:r.action==Action::typeface?typefaces:r.action==Action::weapon_theme?weapon_theme_names:r.action==Action::pause_style?pause_styles:switches;
                const int count=(r.action==Action::typeface||r.action==Action::pause_style)?3:r.action==Action::weapon_theme?theme_count:2;
                for(int i=0;i<count;++i)kept.push_back(ui_text(say(list[i])));
                offer();
            }
            if(r.action==Action::custom_colour){
                // Steps of five; the current step shows the exact value.
                static std::array<std::array<std::string,custom_choices>,3> text;static std::array<std::array<const char*,custom_choices>,3> list;
                for(int i=0;i<custom_choices;++i){auto& t=text[r.arg][i];t=uint32_t(i)==r.choice?r.value:std::to_string(i*custom_step);list[r.arg][i]=t.c_str();}
                item.choices=list[r.arg].data();item.choice_count=custom_choices;item.choice=r.choice;
            } }
        items.push_back(item);
    }
    const std::string t=ui_text(fit(title)), f2=ui_text(foot2);
    const std::string change=ui_text(OPENRAC_UI_CROSS " "+say("Change")),select=ui_text(OPENRAC_UI_CROSS " "+say("Select")),leave=ui_text(OPENRAC_UI_TRIANGLE " "+say("Back"));
    // The port's Camera wrapper supplies the native title and blanks its original
    // Toggle/Exit strings. Its mod page renderer draws SDK footer lines in the
    // game's font, with input glyphs translated by the active control scheme.
    const bool title_screen=api->play_status(&status)==OPENRAC_HOOK_OK && status.phase==OPENRAC_PLAY_FRONT_END;
    const bool native_requested=native_font_test && !title_screen;
    const char* footer[]={title_screen ? (title_themed()&&!asking&&port_menus::has_rows(api)?" ":f2.c_str()) : native_requested ?
        ((view==View::preferences||view==View::appearance||first_setting_row()) ? change.c_str() : select.c_str()) : " ",
        leave.c_str()};
    openrac_ui_content content{}; content.size=sizeof content; content.title=t.c_str();
    content.items=items.data(); content.item_count=static_cast<uint32_t>(items.size());
    content.footer=footer; content.footer_count=native_requested?2u:1u;
    if (api->ui_set(self,page,&content)!=OPENRAC_HOOK_OK) log(OPENRAC_LOG_WARN,"ui_set refused");
    screen_title=title; screen_hint=foot1;
}
void render() {
    rows.clear();
    const std::string select_change=OPENRAC_UI_CROSS " "+say("Change")+"   ",select_open=OPENRAC_UI_CROSS " "+say("Select")+"   ",leave=OPENRAC_UI_TRIANGLE " "+say("Back");
    if(view==View::hub) {
        button(say("Installed mods"),Action::browse);
        button(say("Appearance"),Action::appearance);
        button(say("Native+ Options"),Action::prefs);
        button(say("Runtime information"),Action::diagnostics);
        button(say("Help"),Action::help);
        button(say(config_session?"Back to settings":direct_session?"Back to mods":"Back to Options"),Action::back);
        show("Native+", say("Enhanced menu")+"  |  "+std::to_string(entries.size())+" "+say("loaded mods"), select_open+leave); return;
    }
    if(view==View::appearance) {
        read_weapon_style();
        choice(say("Pause menu theme"),Action::pause_style,false); rows.back().choice=static_cast<unsigned>(pause_theme);
        choice(say("Menu colourway"),Action::weapon_theme,false); rows.back().choice=static_cast<uint32_t>(weapon_theme_index);
        if(weapon_theme_index==custom_theme)for(int i=0;i<3;++i){
            constexpr const char* names[]={"Red","Green","Blue"};
            const int value=custom_channel(custom_rgb,i);
            choice(say(names[i]),Action::custom_colour,false);
            rows.back().arg=i;rows.back().choice=uint32_t((value+custom_step/2)/custom_step);rows.back().value=std::to_string(value);
        }
        choice(say("Font style"),Action::font,native_font_test);
        choice(say("Overlay typeface"),Action::typeface,false); rows.back().choice=static_cast<uint32_t>(overlay_typeface);
        button(say(appearance_from_prefs?"Back to settings":"Back to Native+"),Action::back);
        show(say("Appearance"),say("Visual settings for Native+"),select_change+leave);return;
    }
    if(view==View::diagnostics) {
        openrac_play_status status{};const bool known=status_now(status);
        line(std::string("Native+ ")+version);
        line(say("SDK interface")+": "+std::to_string(api->api_minor));
        line(say("Loaded mods")+": "+std::to_string(entries.size()));
        line(say("Current level")+": "+(known?std::to_string(status.level):say("unknown")));
        line(say("Font preference")+": "+say(native_font_test?"Native":typefaces[overlay_typeface]));
        line(say("Custom renderer")+": "+say(overlay_registered?"Available":"Unavailable"));
        line(say("Hub shares a single SDK page"));
        button(say("Back to Native+"),Action::back);
        show(say("Runtime information"),say("Read-only session information"),leave);return;
    }
    if(view==View::help) {
        line(say("Up / Down: move selection"));
        line(say("Select: open or change a setting"));
        line(say("Back: return to the previous page"));
        line(say(port_menus::has_settings(api)?"Left / Right: change a mod's setting":"Other mod settings are read-only"));
        line(say("Exit hub to return to game Options"));
        button(say("Back to Native+"),Action::back);
        show(say("Help"),say("Enhanced menu controls"),leave);return;
    }
    if(view==View::preferences) {
        choice(say("Alphabetical list"),Action::sort,alphabetical);
        choice(say("Mark default values"),Action::defaults,mark_defaults);
        choice(say("Enable Native+ overlay"),Action::renderer,custom_renderer);
        choice(say("Replace native pause panels"),Action::transparency,transparency_test);
        choice(say("Menu hover sound"),Action::hover_sound,hover_sound);
        button(say("Appearance"),Action::appearance);
        button(say("Reset browser preferences"),Action::reset);
        if(config_session&&!prefs_from_hub)button(say("Native+ hub"),Action::hub);
        button(say(config_session&&!prefs_from_hub?"Back to Options":prefs_from_hub?"Back to Native+":"Back to mods"),Action::back);
        show(say("Native+ Options"),say("Changes apply to Native+ only"),select_change+leave); return;
    }
    if(view==View::detail) {
        auto it=std::find_if(entries.begin(),entries.end(),[](const Entry& e){return e.id==selected_id;});
        if(it==entries.end()) { view=View::list; render(); return; }
        int total=pages(it->count); detail_page=std::clamp(detail_page,0,total-1);
        const size_t version_row=rows.size();
        line(say("Version")+": "+it->version);
        if(it->count==0) line(say("No declared settings"));
        bool editable=false,restart=false;
        for(int n=detail_page*chunk;n<std::min(it->count,(detail_page+1)*chunk);++n) {
            const auto s=read_setting(*it,n);
            if(s.name.empty()) continue;
            std::string value=s.value,shown=s.shown;
            bool is_default=s.is_default;
            if(const auto wait=pending_settings.find({it->id,s.key});s.editable&&wait!=pending_settings.end()){value=wait->second;shown=port_menus::option_name(s,value);is_default=value==s.fallback;}
            const std::string name=mark_defaults&&is_default?"* "+s.name:s.name;
            if(s.editable){
                editable=true;restart|=!s.live;
                auto options=port_menus::options(s,value);
                if(s.type==port_menus::Type::boolean)for(auto& o:options.list)o.second=say(o.second);
                choice(name,Action::mod_setting,false);
                auto& row=rows.back();row.arg=n;row.choice=options.now;row.options=std::move(options.list);
                row.value=row.options[row.choice].second;row.full_label=name;
                continue;
            }
            line(setting_line(name,shown));
            rows.back().value=shown; rows.back().full_label=name;
        }
        if(restart)rows[version_row].label=fit(say("Version")+": "+it->version+"  "+say("(changes need a restart)"),disc_words?47:40);
        pagination(detail_page,total); button(say("Back to mods"),Action::back);
        const std::string state=!setting_refused.empty()?setting_refused+" "+say("was not changed"):say(!editable?"Settings read-only":restart?"Changes need a restart":"Changes apply at once");
        std::string foot=mark_defaults?"* = "+say("default")+"   "+leave:leave;
        if(editable)foot=select_change+foot;
        show(it->name,state+"  "+std::to_string(detail_page+1)+"/"+std::to_string(total),foot); return;
    }
    int total=pages(static_cast<int>(entries.size())); list_page=std::clamp(list_page,0,total-1);
    if(entries.empty()) line(say("No other mods loaded"));
    for(int n=list_page*chunk;n<std::min(static_cast<int>(entries.size()),(list_page+1)*chunk);++n) button(entries[n].name,Action::mod,n);
    pagination(list_page,total); if(!separate_session)button(say("Native+ Options"),Action::prefs);
    if(direct_session&&!hub_session&&!separate_session)button(say("Native+ hub"),Action::hub);
    if(hub_session)button(say("Back to Native+"),Action::back);
    show(say("Mods"),std::to_string(entries.size())+" "+say("loaded mods")+"  |  "+say("Page")+" "+std::to_string(list_page+1)+"/"+std::to_string(total),select_open+leave);
}
// A mod's page starts on its first setting that can be changed.
int first_setting_row(){
    for(size_t i=0;i<rows.size();++i)if(rows[i].action==Action::mod_setting)return int(i);
    return 0;
}
void back() {
    save_custom_rgb();
    if(view==View::appearance&&appearance_from_prefs){
        appearance_from_prefs=false;view=View::preferences;render();
        api->ui_cursor(self,page,appearance_return_cursor);return;
    }
    if(config_session&&view==View::hub){hub_session=false;prefs_from_hub=false;view=View::preferences;render();api->ui_cursor(self,page,0);return;}
    if(config_session&&view==View::preferences&&!prefs_from_hub){restore_panels();if(api->ui_open(self,OPENRAC_UI_GO_BACK)==OPENRAC_HOOK_OK){page_visible=false;config_session=false;}return;}
    if(direct_session&&view==View::hub){hub_session=false;view=View::list;refresh();render();api->ui_cursor(self,page,0);return;}
    if(hub_session && (view==View::list||view==View::appearance||view==View::diagnostics||view==View::help||(view==View::preferences&&prefs_from_hub))) {
        view=View::hub;refresh();render();api->ui_cursor(self,page,hub_cursor);return;
    }
    if(view==View::list||view==View::hub) { restore_panels(); if(api->ui_open(self,OPENRAC_UI_GO_BACK)==OPENRAC_HOOK_OK) page_visible=false; return; }
    view=View::list; refresh(); render(); api->ui_cursor(self,page,return_cursor);
}
// Opens the mod's own menu in place of its settings. It draws and takes the
// input until the player leaves it; this page's next SHOW is the way back.
bool open_mod_menu(const Entry& mod,int row) {
    openrac_play_status status{};
    if(mod.menu<0||!status_now(status))return false;
    if(!port_menus::open_pause_item(api,self,mod.menu)){log(OPENRAC_LOG_WARN,"Native+ mod menu: "+mod.id+" refused, showing its settings");return false;}
    handoff={true,separate_session,config_session,row,status.level,status.loads};
    restore_panels();
    log(OPENRAC_LOG_INFO,"Native+ mod menu: "+mod.id+" opened");
    return true;
}
void event(void*, int p, const openrac_ui_event* e) {
    if(!e || p!=page) return;
    // Publish after processing the event, including early returns. Native API is game-thread only.
    struct Guard { ~Guard(){ cursor=api->ui_cursor(self,page,-1); publish(); } } guard;
    if(e->kind==OPENRAC_UI_HIDE) { save_custom_rgb();page_visible=false; asking=false; config_session=false;separate_session=false; return; }
    if(e->kind==OPENRAC_UI_FRAME) return;
    if(e->kind==OPENRAC_UI_SHOW&&handoff.active) {
        // The other mod's menu closed: the browser is where the player left it.
        const auto from=handoff;handoff={};
        openrac_play_status status{};
        if(status_now(status)&&status.phase==OPENRAC_PLAY_MENU&&status.level==from.level&&status.loads==from.loads){
            restore_options();restore_panels();font_status.clear();font_faulted=false;owned_source=0;last_probe_source=0;
            page_visible=true;asking=false;separate_session=from.separate;config_session=from.config;
            read_prefs();sync_words();refresh();render();api->ui_cursor(self,page,from.cursor);
            log(OPENRAC_LOG_INFO,"Native+ mod menu: closed");return;
        }
    }
    if(e->kind==OPENRAC_UI_SHOW) { const bool from_expanded=expanded_parent&&extra_options&&pad_registered;expanded_parent=false;
        const bool wants_config=config_pending&&config_age<=90; config_pending=false;
        restore_options();restore_panels();font_status.clear();font_faulted=false;owned_source=0;last_probe_source=0;page_visible=true; asking=false; view=View::list; list_page=0; read_prefs();
        openrac_play_status status{};hub_session=enhanced_hub&&custom_renderer&&overlay_registered&&!native_font_test&&status_now(status)&&status.phase==OPENRAC_PLAY_MENU;
        direct_session=hub_session&&!default_pages(); if(direct_session)hub_session=false;
        prefs_from_hub=false;hub_cursor=0;if(hub_session)view=View::hub;
        config_session=wants_config&&direct_session&&status.level>=0&&status.level==options_level&&status.loads==options_loads;
        separate_session=(from_expanded||config_session)&&direct_session;
        if(config_session){view=View::preferences;log(OPENRAC_LOG_INFO,"Native+ virtual Options: opened configuration");}
        sync_words(); refresh(); render(); api->ui_cursor(self,page,0); return; }
    if(e->kind==OPENRAC_UI_BACK) { back(); return; }
    if(e->kind==OPENRAC_UI_ANSWER && e->tag==reset_tag) {
        asking=false; if(e->value!=1) return;
        api->setting_set_bool(self,"alphabetical",0); api->setting_set_bool(self,"mark_defaults",1); api->setting_set_bool(self,"custom_renderer",1); api->setting_set_bool(self,"native_panel_suppression",1); api->setting_set_bool(self,"hover_sound",1); api->setting_set_bool(self,"native_font_experiment",0); if(api->setting_set_int)api->setting_set_int(self,"overlay_typeface",1); read_prefs(); render(); return;
    }
    if(e->kind!=OPENRAC_UI_CHOOSE && e->kind!=OPENRAC_UI_CHANGE) return;
    if(e->item<0 || static_cast<size_t>(e->item)>=rows.size()) return;
    Row r=rows[static_cast<size_t>(e->item)];
    if(e->kind==OPENRAC_UI_CHANGE) {
        if(r.action==Action::mod_setting){
            const auto mod=std::find_if(entries.begin(),entries.end(),[](const Entry& x){return x.id==selected_id;});
            if(mod!=entries.end()&&e->value>=0&&size_t(e->value)<r.options.size()&&uint32_t(e->value)!=r.choice){
                const auto s=read_setting(*mod,r.arg);const auto& value=r.options[size_t(e->value)].first;
                const bool saved=s.editable&&port_menus::set(api,self,mod->index,s.key,value)==port_menus::Set::saved;
                setting_refused=saved?std::string():s.name;
                if(saved&&!s.live)pending_settings[{mod->id,s.key}]=value;
                log(saved?OPENRAC_LOG_INFO:OPENRAC_LOG_WARN,"Native+ mod setting: "+mod->id+" "+s.key+"="+value+(saved?s.live?" set":" set for the next start":" refused"));
            }
            render();return;
        }
        if(r.action==Action::custom_colour){
            if(e->value>=0&&e->value<custom_choices){
                set_custom_rgb(with_channel(custom_rgb,r.arg,e->value*custom_step));
                custom_unsaved=true;save_custom_rgb();
            }
            render();return;
        }
        if(r.action==Action::weapon_theme){
            if(api->setting_set_int && e->value>=0 && e->value<theme_count){
                const int result=api->setting_set_int(self,"weapon_theme_v2",e->value);
                read_weapon_style();
                log(result==OPENRAC_HOOK_OK?OPENRAC_LOG_INFO:OPENRAC_LOG_WARN,"Native+ in-game Weapons theme: requested="+std::to_string(e->value)+" actual="+std::to_string(weapon_theme_index)+" result="+std::to_string(result));
            }
            render();return;
        }
        if(r.action==Action::typeface){if(api->setting_set_int && e->value>=0 && e->value<=2){const int result=api->setting_set_int(self,"overlay_typeface",e->value);if(result!=OPENRAC_HOOK_OK)log(OPENRAC_LOG_WARN,"typeface change refused");}read_prefs();render();return;}
        if(r.action==Action::pause_style){
            if(e->value<0||e->value>2||!api->setting_set_string)return;
            if(api->setting_set_string(self,"pause_theme",pause_values[e->value])!=OPENRAC_HOOK_OK)
                log(OPENRAC_LOG_WARN,"Pause theme change refused");
            read_pause_theme();render();return;
        }
        const char* key=r.action==Action::sort?"alphabetical":r.action==Action::defaults?"mark_defaults":r.action==Action::renderer?"custom_renderer":r.action==Action::transparency?"native_panel_suppression":r.action==Action::hover_sound?"hover_sound":r.action==Action::font?"native_font_experiment":nullptr;
        if(key) { if(r.action==Action::font){font_faulted=false;font_status.clear();} const int result=api->setting_set_bool(self,key,e->value!=0); if(result!=OPENRAC_HOOK_OK) log(OPENRAC_LOG_WARN,"setting change refused"); read_prefs();
            log(OPENRAC_LOG_INFO,std::string("Native+ setting: ")+key+" requested="+std::to_string(e->value)+" actual="+std::to_string(api->setting_bool(self,key))+" result="+std::to_string(result));render(); }
        return;
    }
    switch(r.action) {
    case Action::mod:
        if(r.arg>=0 && static_cast<size_t>(r.arg)<entries.size()) {
            if(open_mod_menu(entries[r.arg],e->item))break;
            selected_id=entries[r.arg].id; return_cursor=e->item; view=View::detail; detail_page=0; setting_refused.clear(); refresh(); render(); api->ui_cursor(self,page,first_setting_row());} break;
    case Action::prefs: prefs_from_hub=view==View::hub;if(prefs_from_hub)hub_cursor=e->item;return_cursor=e->item; view=View::preferences; read_prefs(); render(); api->ui_cursor(self,page,0); break;
    case Action::hub: hub_session=true;hub_cursor=0;view=View::hub;render();api->ui_cursor(self,page,0);break;
    case Action::browse: if(direct_session&&!config_session)hub_session=false;hub_cursor=e->item;view=View::list;list_page=0;refresh();render();api->ui_cursor(self,page,0);break;
    case Action::appearance:
        appearance_from_prefs=view==View::preferences;
        if(appearance_from_prefs)appearance_return_cursor=e->item;
        else hub_cursor=e->item;
        view=View::appearance;render();api->ui_cursor(self,page,0);break;
    case Action::diagnostics: case Action::help:
        hub_cursor=e->item;view=r.action==Action::diagnostics?View::diagnostics:View::help;
        render();api->ui_cursor(self,page,(view==View::diagnostics||view==View::help)?static_cast<int>(rows.size())-1:0);break;
    case Action::prev: case Action::next: {int d=r.action==Action::prev?-1:1; if(view==View::detail) detail_page+=d; else list_page+=d; setting_refused.clear(); refresh(); render(); api->ui_cursor(self,page,view==View::detail?first_setting_row():0); break;}
    case Action::back: back(); break;
    case Action::reset: asking=api->ui_confirm(self,page,ui_text(say("Reset mod browser and font preferences?")).c_str(),reset_tag)==OPENRAC_HOOK_OK; break;
    default: break;
    }
}
// The host still draws its native Camera template. Mask only the three native
// panel footprints, not the entire screen; the exposed gaps retain the scene.
// Procedural RGBA skins: no game assets redistributed. Nine-slice keeps corner
// geometry consistent instead of stretching it with the panel's width.
int make_skin(bool row, bool selected,int theme) {
    constexpr int side=128;
    std::vector<uint8_t> pixels(side*side*4);
    auto color=[&](float x,float y)->uint32_t {
        float dx=std::min(x,side-x), dy=std::min(y,side-y);
        float bevel=row?16.f:24.f;
        float d=std::min(std::min(dx,dy),(dx+dy-bevel)*0.70710678f);
        if(d<0) return 0;
        if(d<(row?3.f:6.f)) return selected?0xC4E8F6FF:0x5894B4FF;
        if(d<(row?5.f:10.f)) return 0x082B40FF;
        if(d<(row?7.f:13.f)) return selected?0x91D0E8FF:0x80B5CEFF;
        return selected?0x245B76FF:row?0x0B3349FF:0x092D43FF;
    };
    for(int y=0;y<side;++y) for(int x=0;x<side;++x) {
        // Supersample edges; accumulate premultiplied, then convert to straight RGBA.
        unsigned a=0, r=0,g=0,b=0;
        for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){uint32_t c=menu_colour(color(x+(sx+.5f)/4,y+(sy+.5f)/4),theme);unsigned al=c&255; a+=al;r+=((c>>24)&255)*al;g+=((c>>16)&255)*al;b+=((c>>8)&255)*al;}
        auto* v=&pixels[(y*side+x)*4];v[0]=a?r/a:0;v[1]=a?g/a:0;v[2]=a?b/a:0;v[3]=a/16;
    }
    openrac_overlay_image img{}; img.size=sizeof img; img.width=side;img.height=side;img.rgba=pixels.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create?api->overlay_image_create(self,&img):-1;
}
int create_font(const npfonts::Atlas& a) {
    if(!a.glyphs||!a.runs||a.w<=0||a.h<=0||a.line<=0||!api->overlay_image_create)return -1;
    const size_t n=static_cast<size_t>(a.w)*a.h;
    std::vector<uint8_t> rgba(n*4,255);size_t pos=0;
    for(size_t i=0;i+1<a.size;i+=2){const unsigned count=a.runs[i];if(!count||pos+count>n)return -1;for(unsigned j=0;j<count;++j){rgba[4*pos+3]=a.runs[i+1];++pos;}}
    if(pos!=n)return -1;
    openrac_overlay_image img{};img.size=sizeof img;img.width=a.w;img.height=a.h;img.rgba=rgba.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create(self,&img);
}
void create_classic_images(){
    if(!api->overlay_image_create)return;
    using namespace classic_weapons;
    const auto base=shell(),cells=slots(),margins=slot_margins();
    // Drawn panel, trim, light, shadow; the last three are close to opaque.
    constexpr unsigned over[]={bit(trim)|bit(light)|bit(shadow),bit(light)|bit(shadow),bit(shadow),0,0,0};
    const auto base_cover=coverage(base),cell_cover=coverage(cells),margin_cover=coverage(margins);
    for(int i=0;i<6;++i){const auto data=rgba(i==5?margin_cover:i==4?cell_cover:base_cover,width,height,i==5?shadow:i==4?trim:Ink(i+1),over[i]);
        openrac_overlay_image img{};img.size=sizeof img;img.width=width;img.height=height;img.rgba=data.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
        classic_images[i]=api->overlay_image_create(self,&img);
    }
    for(int open=0;open<2;++open){const auto cover=coverage(mod_row::mask(open!=0));
        for(int i=0;i<4;++i){const auto data=rgba(cover,mod_row::w,mod_row::h,Ink(i+1),over[i]);
            openrac_overlay_image img{};img.size=sizeof img;img.width=mod_row::w;img.height=mod_row::h;img.rgba=data.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
            mod_row_images[open][i]=api->overlay_image_create(self,&img);
        }
    }
}
template<size_t N> void equipment_pixels(const classic_weapons::Mask& mask,bool under_rims,std::array<std::vector<uint8_t>,N>& out);
// Draw order of a page's panel, trim, light and shadow images.
constexpr unsigned equipment_layers[]={3,0,1,2};
// The window pictures of the Help and Specials sub-pages, Keyboard and Mouse,
// Video, Save and Load. The overlay's picture budget has room for one page's
// set, and drawing a set takes about 18 ms, a tick in which the game's page
// stayed on screen (0.3.2-dev.2). So a thread draws every set once, as runs of
// equal pixels, and opening a page only uploads its own.
struct WindowRun{uint32_t count=0,pixel=0;};
using WindowLayers=std::array<std::vector<WindowRun>,4>;
View window_set(View view){return view==View::special_short_cuts||view==View::special_movie_list?View::special_movies:view;}
constexpr View window_sets[]={View::help_items,View::help_log,View::help_moves,View::help_controller,View::help_ship,View::help_monsterpedia,
    View::special_cheats,View::special_random,View::special_first_person,View::special_skill_points,View::special_movies,View::shell_submenu,View::shell_save,View::armour_vendor,View::cosmetics,View::weapon_shop,View::mod_shop,View::ship_shop};
bool draw_window(View view,WindowLayers& out){
    const auto make=[&](const classic_weapons::Mask& mask,bool under_rims=true){
        std::array<std::vector<uint8_t>,4> pixels;
        equipment_pixels(mask,under_rims,pixels);
        for(size_t i=0;i<out.size();++i){
            out[i].clear();
            for(size_t at=0;at+4<=pixels[i].size();at+=4){
                uint32_t pixel;std::memcpy(&pixel,&pixels[i][at],4);
                if(out[i].empty()||out[i].back().pixel!=pixel)out[i].push_back({0,pixel});
                ++out[i].back().count;
            }
            out[i].shrink_to_fit();
        }
        return true;
    };
    switch(window_set(view)){
        case View::help_items:return make(help_shell::items_help());
        case View::help_log:return make(help_shell::help_log());
        case View::help_moves:return make(help_shell::help_moves());
        case View::help_controller:return make(help_shell::help_controller());
        case View::help_ship:return make(help_shell::help_ship());
        case View::help_monsterpedia:return make(help_shell::help_monsterpedia());
        case View::special_cheats:return make(specials_shell::popup(specials_shell::cheats_left));
        case View::special_random:return make(specials_shell::popup(specials_shell::random_left,true));
        case View::special_first_person:return make(specials_shell::popup(specials_shell::first_person_left));
        case View::special_skill_points:return make(specials_shell::preview(true));
        case View::special_movies:return make(specials_shell::preview(false));
        case View::shell_submenu:return make(save_shell::submenu());
        case View::shell_save:return make(save_shell::save(),false);
        case View::armour_vendor:return make(vendor_shell::armour());
        case View::cosmetics:return make(vendor_shell::station());
        case View::weapon_shop:return make(vendor_shell::weapon_shop());
        case View::mod_shop:return make(vendor_shell::mod_shop());
        case View::ship_shop:return make(vendor_shell::ship_shop());
        default:return false;
    }
}
struct WindowArt{std::atomic<bool> cancel{false};std::mutex mutex;std::map<View,std::shared_ptr<const WindowLayers>> sets;};
struct WindowThread{std::thread thread;~WindowThread(){if(thread.joinable())thread.detach();}};
std::shared_ptr<WindowArt> window_art;
WindowThread window_thread;
void stop_window_art(){
    if(window_art)window_art->cancel=true;
    if(window_thread.thread.joinable())window_thread.thread.join();
    window_art.reset();
}
void start_window_art(){
    stop_window_art();
    const auto art=window_art=std::make_shared<WindowArt>();
    // Without the thread each set is drawn when its page first opens.
    try{window_thread.thread=std::thread([art]{
        try{
            for(const View view:window_sets){
                if(art->cancel)return;
                auto layers=std::make_shared<WindowLayers>();
                if(!draw_window(view,*layers))continue;
                std::lock_guard<std::mutex> lock(art->mutex);art->sets.emplace(view,std::move(layers));
            }
        }catch(...){}
    });}catch(...){}
}
std::shared_ptr<const WindowLayers> window_layers(View view){
    const View set=window_set(view);
    if(window_art){
        std::lock_guard<std::mutex> lock(window_art->mutex);
        const auto it=window_art->sets.find(set);
        if(it!=window_art->sets.end())return it->second;
    }
    auto layers=std::make_shared<WindowLayers>();
    if(!draw_window(set,*layers))return nullptr;
    if(window_art){std::lock_guard<std::mutex> lock(window_art->mutex);window_art->sets.emplace(set,layers);}
    return layers;
}
bool ensure_help_images(View view){
    if(window_set(view)==help_page_images_view)return std::all_of(help_page_images.begin(),help_page_images.end(),[](int i){return i>0;});
    if(!api->overlay_image_create)return false;
    const auto layers=window_layers(view);
    if(!layers)return false;
    for(auto& image:help_page_images){if(image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,image);image=-1;}
    help_page_images_view=window_set(view);
    std::vector<uint32_t> pixels(size_t(gadget_shell::w)*gadget_shell::h);
    for(size_t i=0;i<help_page_images.size();++i){
        size_t at=0;
        for(const auto& run:(*layers)[i]){std::fill_n(pixels.begin()+std::ptrdiff_t(at),run.count,run.pixel);at+=run.count;}
        openrac_overlay_image img{};
        img.size=sizeof img;img.width=gadget_shell::w;img.height=gadget_shell::h;img.rgba=reinterpret_cast<const uint8_t*>(pixels.data());img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
        help_page_images[i]=api->overlay_image_create(self,&img);
    }
    const bool ok=std::all_of(help_page_images.begin(),help_page_images.end(),[](int i){return i>0;});
    if(!ok)log(OPENRAC_LOG_WARN,"Native+ Help page: window images not uploaded");
    return ok;
}
template<size_t N> void equipment_pixels(const classic_weapons::Mask& mask,bool under_rims,std::array<std::vector<uint8_t>,N>& out){
    using namespace gadget_shell;
    static_assert(N==3||N==4,"panel, trim, light and, where a page has it, shadow");
    // Drawn in equipment_layers order: the translucent fills, then the
    // opaque trim and light over them. The panel layer of Save and Load is the
    // slot frame, drawn last: it must not run on under the rims beside it
    // (glawks: an overhang at each slot's top right corner).
    const unsigned over[]={under_rims?bit(trim)|bit(light):0u,bit(light),0,bit(trim)|bit(light)};
    const auto cover=coverage(mask);
    for(unsigned i=0;i<out.size();++i)out[i]=rgba(cover,w,h,Ink(i+1),over[i]);
}
template<size_t N> void upload_equipment_images(const classic_weapons::Mask& mask,std::array<int,N>& images){
    std::array<std::vector<uint8_t>,N> pixels;
    equipment_pixels(mask,true,pixels);
    for(unsigned i=0;i<images.size();++i){
        openrac_overlay_image img{};
        img.size=sizeof img;img.width=gadget_shell::w;img.height=gadget_shell::h;img.rgba=pixels[i].data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
        images[i]=api->overlay_image_create(self,&img);
    }
}
int upload_rgba(const std::vector<uint8_t>& pixels,int w,int h);
// One slot border at twice the Weapons reference size (116x94 px): the
// same eight-sided outline, with a clear centre so the native icon shows.
int make_native_ring(){
    if(!api->overlay_image_create)return -1;
    using namespace classic_weapons;
    constexpr int w=232,h=188;
    Mask mask(w,h);
    polygon_on(mask,w,h,{{38,0},{192,0},{232,38},{232,150},{196,188},{36,188},{0,150},{0,38}},trim);
    polygon_on(mask,w,h,{{42,10},{190,10},{222,42},{222,146},{190,178},{42,178},{10,146},{10,42}},clear);
    const auto pixels=rgba(coverage(mask),w,h,trim);
    openrac_overlay_image img{};
    img.size=sizeof img;img.width=w;img.height=h;img.rgba=pixels.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create(self,&img);
}
int make_arrow_image(){
    if(!api->overlay_image_create)return -1;
    using namespace classic_weapons;
    constexpr int w=96,h=56;
    Mask mask(w,h);
    polygon_on(mask,w,h,{{48,3},{94,53},{2,53}},trim);
    const auto pixels=rgba(coverage(mask),w,h,trim);
    openrac_overlay_image img{};
    img.size=sizeof img;img.width=w;img.height=h;img.rgba=pixels.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create(self,&img);
}
int make_station_image(){
    if(!api->overlay_image_create)return -1;
    using namespace classic_weapons;
    const Mask mask=vendor_shell::station_marks();
    return upload_rgba(rgba(coverage(mask),mask.w,mask.h,trim),mask.w,mask.h);
}
// A white box with cut corners for Paint::chamfer: each cut fills the outer
// quarter of a side, so the nine-slice renderer can scale it to any size.
int make_chamfer_image(){
    if(!api->overlay_image_create)return -1;
    using namespace classic_weapons;
    constexpr int side=128;constexpr float s=128.f,c=32.f;
    Mask mask(side,side);
    polygon_on(mask,side,side,{{c,0},{s-c,0},{s,c},{s,s-c},{s-c,s},{c,s},{0,s-c},{0,c}},panel);
    return upload_rgba(rgba(coverage(mask),side,side,panel),side,side);
}
void create_gadget_images(){
    if(!api->overlay_image_create)return;
    using namespace gadget_shell;
    upload_equipment_images(artwork(),gadget_images);
}
template<class Images> void release_images(Images& images){
    for(auto& image:images){if(image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,image);image=-1;}
}
void release_equipment_art(){
    release_images(classic_images);for(auto& set:mod_row_images)release_images(set);release_images(gadget_images);release_images(items_images);
    release_images(quick_select_images);release_images(help_page_images);
    help_page_images_view=View::list;
}
// The page windows, the same in every pause theme.
void create_equipment_art(){
    if(!api->overlay_image_create)return;
    release_equipment_art();
    create_gadget_images();
    upload_equipment_images(items_shell::artwork(),items_images);
    upload_equipment_images(quick_select_shell::artwork(),quick_select_images);
    create_classic_images();
}
int make_proto_row(bool selected,int theme){
    if(!api->overlay_image_create)return -1;
    const auto pixels=proto_menu::artwork(selected,[theme](uint32_t c){return menu_colour(c,theme);});
    return upload_rgba(pixels,proto_menu::width,proto_menu::row);
}
int make_proto_link(int theme){
    const auto pixels=proto_menu::link([theme](uint32_t c){return menu_colour(c,theme);});
    return upload_rgba(pixels,proto_menu::link_width,proto_menu::link_height);
}
int upload_rgba(const std::vector<uint8_t>& pixels,int w,int h){
    if(!api->overlay_image_create||pixels.size()!=size_t(w)*h*4)return -1;
    openrac_overlay_image img{};img.size=sizeof img;img.width=w;img.height=h;img.rgba=pixels.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create(self,&img);
}
// Nine-slice panel for the Default screens: the first pause menu's double
// rim (outer rim, dark line, inner line) with the pop-ups' 45-degree corners,
// so it matches Frame::twin. A corner cell is default_skin_corner high: 60
// pixels here for 27 canvas units.
int make_default_skin(int theme){
    constexpr int side=240;
    const auto& p=weapon_palettes[theme];
    std::vector<uint8_t> pixels(side*side*4);
    const auto ink=[&](float x,float y)->uint32_t{
        const float dx=std::min(x,side-x),dy=std::min(y,side-y);
        const float d=std::min(std::min(dx,dy),(dx+dy-51.f)*0.70710678f)*27.f/60.f;
        if(d<0)return 0;
        if(d<5.f)return (p.classic_edge<<8)|0xFFu;
        if(d<7.5f)return (p.shadow<<8)|0xFFu;
        if(d<9.5f)return (p.classic_edge<<8)|0xFFu;
        return (p.classic_fill<<8)|0xFFu;
    };
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        unsigned a=0,r=0,g=0,b=0;
        for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){const uint32_t c=ink(x+(sx+.5f)/4,y+(sy+.5f)/4);const unsigned al=c&255u;a+=al;r+=((c>>24)&255u)*al;g+=((c>>16)&255u)*al;b+=((c>>8)&255u)*al;}
        auto* v=&pixels[(y*side+x)*4];v[0]=uint8_t(a?r/a:0);v[1]=uint8_t(a?g/a:0);v[2]=uint8_t(a?b/a:0);v[3]=uint8_t(a/16);
    }
    return upload_rgba(pixels,side,side);
}
void release_default_art(DefaultArt& art){
    for(int image:{art.banner,art.row[0],art.row[1],art.box[0],art.box[1],art.tab,art.skin,art.prompt})
        if(image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,image);
    art={};
}
void make_default_art(int theme){
    using namespace native_menu;
    constexpr float scale=1.3f; // 2560-wide display of the 2000-wide reference
    int w=0,h=0;
    const auto& p=weapon_palettes[theme];
    auto& art=default_art[theme];
    release_default_art(art);
    const auto colours=[&](bool selected){
        const uint32_t rim=selected?0xF3F3F4FFu:(p.classic_edge<<8)|0xFFu;
        return std::array<uint32_t,6>{0u,(p.classic_fill<<8)|0xE8u,rim,(p.classic_edge<<8)|0xFFu,(p.shadow<<8)|0xFFu,
            selected?0xFFFFFFFFu:(p.light<<8)|0xFFu};
    };
    auto pixels=render(banner(),banner_w,banner_h,scale,colours(false),w,h);art.banner=upload_rgba(pixels,w,h);
    for(int sel=0;sel<2;++sel){
        pixels=render(row(),row_w,row_h,scale,colours(sel),w,h);art.row[sel]=upload_rgba(pixels,w,h);
        pixels=render(box(),box_w,box_h,scale,colours(sel),w,h);art.box[sel]=upload_rgba(pixels,w,h);
    }
    pixels=render(tab(),tab_w,tab_h,scale,colours(false),w,h);art.tab=upload_rgba(pixels,w,h);
    const auto prompt=popup_shell::prompt_box();
    art.prompt=upload_rgba(classic_weapons::resolve(prompt,{0u,(p.classic_fill<<8)|0xE8u,(p.classic_edge<<8)|0xFFu,(p.light<<8)|0xFFu,(p.shadow<<8)|0xFFu}),prompt.w,prompt.h);
    art.skin=make_default_skin(theme);
}
void create_default_art(){
    if(!api->overlay_image_create)return;
    using namespace native_menu;
    int w=0,h=0;
    for(int t=0;t<custom_theme;++t)make_default_art(t);
    // Icons are white masks, tinted when drawn.
    const std::array<uint32_t,6> white{0u,0u,0xFFFFFFFFu,0u,0u,0u};
    for(int i=1;i<icon_count;++i){
        const auto pixels=render(icon(Icon(i)),128,128,1.5f,white,w,h);
        default_icons[i]=upload_rgba(pixels,w,h);
    }
}
int make_native_row(const classic_weapons::Mask& mask,int theme,bool selected){
    if(!api->overlay_image_create)return -1;
    const auto& p=weapon_palettes[theme];
    const std::array<uint32_t,5> inks{0u,(p.fill<<8)|218u,((selected?p.icon:p.edge)<<8)|245u,
                          ((selected?0xF3F3F4u:p.edge)<<8)|230u,(p.shadow<<8)|252u};
    const auto pixels=classic_weapons::resolve(mask,inks);
    openrac_overlay_image img{};img.size=sizeof img;img.width=pause_row::width;img.height=pause_row::height;
    img.rgba=pixels.data();img.flags=OPENRAC_OVERLAY_IMAGE_SMOOTH;
    return api->overlay_image_create(self,&img);
}
void release_menu_art(MenuArt& art){
    for(int image:{art.frame,art.row,art.selected,art.proto[0],art.proto[1],art.proto_link,art.native[0],art.native[1]})
        if(image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,image);
    art={};
}
void make_menu_art(int theme){
    auto& art=menu_art[theme];
    release_menu_art(art);
    art.frame=make_skin(false,false,theme);art.row=make_skin(true,false,theme);
    art.selected=make_skin(true,true,theme);
    if(theme){const auto mask=pause_row::artwork();art.native[0]=make_native_row(mask,theme,false);art.native[1]=make_native_row(mask,theme,true);}
    art.proto[0]=make_proto_row(false,theme);art.proto[1]=make_proto_row(true,theme);
    art.proto_link=make_proto_link(theme);
}
// The Custom colourway's pictures: made when it is in use and remade when its
// colour changes.
constexpr uint32_t no_art=0xFFFFFFFFu;
int custom_art_wait=0;
uint32_t custom_menu_art=no_art,custom_default_art=no_art;
void ensure_custom_art(){
    if(weapon_theme_index!=custom_theme||!overlay_registered||!api->overlay_image_create)return;
    // About 20 ms: while a bar is dragged, frames and rows follow at intervals.
    // The page publishes every tick, so the last colour always arrives.
    if(custom_art_wait>0)--custom_art_wait;
    const bool due=!custom_unsaved||!custom_art_wait;
    if(due&&custom_menu_art!=custom_rgb){make_menu_art(custom_theme);custom_menu_art=custom_rgb;custom_art_wait=8;}
    if(due&&custom_default_art!=custom_rgb){make_default_art(custom_theme);custom_default_art=custom_rgb;custom_art_wait=8;}
}
// Scroll clock of the Items description: restarts when the text changes.
struct DescriptionScroll{uint32_t id=0;std::string text;std::chrono::steady_clock::time_point start{};};
DescriptionScroll description_scroll,paragraph_scroll;
struct Paint {
    const openrac_overlay* o;
    int theme=0;
    bool transparent=false;
    float aspect=16.f/9.f;
    const npfonts::Atlas* atlas=nullptr;
    const words::Words* disc_words=nullptr;
    std::string say(const std::string& english) const {return words::say(disc_words,english);}
    int font_image=-1;
    std::string select_label=OPENRAC_UI_CROSS, back_label=OPENRAC_UI_TRIANGLE;
    static std::string input_label(uint32_t button,const char* token) {
        if(!api||!api->button_label)return token;
        char buf[96]{};
        const int scheme=api->button_label(self,button,buf,sizeof buf);
        buf[sizeof buf-1]=0;
        // Keep genuine PlayStation icons; keyboard and lettered pads use the atlas.
        if(scheme!=OPENRAC_BUTTONS_KEYS&&scheme!=OPENRAC_BUTTONS_LETTERS)return token;
        bool complete=false;
        std::string label=words::from_utf8(buf,&complete);
        if(!complete||label.empty()||std::any_of(label.begin(),label.end(),[](unsigned char c){return c<32||c==127;}))return token;
        if(label.front()!='['||label.back()!=']')label="["+label+"]";
        // One spelling on every page, short enough for the footers.
        std::string key;for(char ch:label)if(ch!=' ')key+=ch>='a'&&ch<='z'?char(ch-'a'+'A'):ch;
        return key=="[BACKSPACE]"?"[Bksp]":key=="[ENTER]"?"[Enter]":label;
    }
    void resolve_buttons() {
        if(!custom_font())return;
        select_label=input_label(OPENRAC_PAD_CROSS,OPENRAC_UI_CROSS);
        back_label=input_label(OPENRAC_PAD_TRIANGLE,OPENRAC_UI_TRIANGLE);
    }
    std::string expand_buttons(const std::string& s) const {
        if(!custom_font())return s;
        std::string out;
        for(char c:s){if(c==OPENRAC_UI_CROSS[0])out+=select_label;else if(c==OPENRAC_UI_TRIANGLE[0])out+=back_label;else out+=c;}
        return out;
    }
    bool skin(int id,float x,float y,float w,float h,bool row=false, bool clear_center=false, float corner=10.f) const {
        if(id<1 || o->size<offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad) || !o->image_quad)return false;
        const float cy=std::min(row?4.f:corner,h*.45f),cx=std::min(cy*512.f/(448.f*aspect),w*.45f);
        const float xs[]={x,x+cx,x+w-cx,x+w},ys[]={y,y+cy,y+h-cy,y+h};
        constexpr float uv[]={0,0.25f,0.75f,1};
        for(int j=0;j<3;++j)for(int i=0;i<3;++i){
            const float xy[]={xs[i],ys[j],xs[i+1],ys[j],xs[i],ys[j+1],xs[i+1],ys[j+1]};
            const float tex[]={uv[i],uv[j],uv[i+1],uv[j],uv[i],uv[j+1],uv[i+1],uv[j+1]};
            if(clear_center && i==1 && j==1)continue;
            // One opacity for every part: the fill continues from the edge
            // cells into the centre, so a second one shows as a step (dev.117).
            const uint32_t tint=transparent?0xFFFFFFE8u:0xFFFFFFFFu;
            o->image_quad(o->context,id,xy,tex,tint);
        }
        return true;
    }
    void rect(float x,float y,float w,float h,uint32_t c) const { if(w>0&&h>0) o->rect(o->context,x,y,w,h,menu_colour(c,theme)); }
    void chamfer(float x,float y,float w,float h,int cut,uint32_t c) const {
        if(w<=0||h<=0)return;
        if(chamfer_image>0&&w>2*cut&&h>2*cut&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad){
            const float k=float(cut),xs[]={x,x+k,x+w-k,x+w},ys[]={y,y+k,y+h-k,y+h};
            constexpr float uv[]={0,.25f,.75f,1};
            for(int j=0;j<3;++j)for(int i=0;i<3;++i){
                const float xy[]={xs[i],ys[j],xs[i+1],ys[j],xs[i],ys[j+1],xs[i+1],ys[j+1]};
                const float tex[]={uv[i],uv[j],uv[i+1],uv[j],uv[i],uv[j+1],uv[i+1],uv[j+1]};
                o->image_quad(o->context,chamfer_image,xy,tex,menu_colour(c,theme));
            }
            return;
        }
        // No picture support: stacked one-unit strips.
        rect(x,y+cut,w,h-2*cut,c);
        for(int i=0;i<cut;++i){float inset=float(cut-i);rect(x+inset,y+i,w-2*inset,1,c);rect(x+inset,y+h-i-1,w-2*inset,1,c);}
    }
    void proto_row(float x,float y,float w,float h,bool selected,float link=0) const {
        const int image=menu_art[theme].proto[selected?1:0];
        if(image<=0||o->size<offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)||!o->image_quad){
            chamfer(x,y,w,h,4,selected?0x91E1F9FF:0x153B50FF);return;
        }
        // The link hangs behind the row and ends where the next row starts.
        if(link>0){
            using namespace proto_menu;
            const float sx=w/proto_menu::width,sy=h/row;
            quad(menu_art[theme].proto_link,x+link_left*sx,y+link_top*sy,x+(link_left+link_width)*sx,y+h+link);
        }
        quad(image,x,y,x+w,y+h);
    }
    void panel(float x,float y,float w,float h,bool selected=false,uint32_t fill=0x092D43FF) const {
        if(skin(selected?menu_art[theme].selected:menu_art[theme].frame,x,y,w,h))return;
        chamfer(x,y,w,h,7,selected?0xC8F3FFFF:0x75ADC8FF);
        chamfer(x+2,y+2,w-4,h-4,6,0x092A3BFF);
        chamfer(x+4,y+4,w-8,h-8,5,selected?0x225C77FF:fill);
    }
    bool custom_font() const {return atlas&&atlas->glyphs&&font_image>0&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad;}
    float glyph_scale(float h) const {return h/static_cast<float>(atlas->line);}
    float xscale(float h) const {return glyph_scale(h)*512.f/(448.f*aspect);}
    const npfonts::Glyph& glyph(unsigned char c) const {return atlas->glyphs[words::accented(c)?95+c-words::first_letter:(c>=32&&c<=126?c:'?')-32];}
    bool control(unsigned char c) const {return c>0&&c<32;}
    float advance(unsigned char c,float h) const {if(control(c)){char t[]={static_cast<char>(c),0};return o->text_width(o->context,h,t);}return glyph(c).advance*xscale(h);}
    float width(const std::string& s,float h) const {if(!custom_font())return o->text_width(o->context,h,words::to_utf8(s).c_str());float w=0;for(unsigned char c:expand_buttons(s))w+=advance(c,h);return w;}
    void draw_string(float x,float y,float h,uint32_t c,const std::string& s,float icon_y=-1.f) const {
        c=menu_colour(c,theme);
        if(!custom_font()){o->text(o->context,x,y,h,c,words::to_utf8(s).c_str());return;}
        const float sx=xscale(h),sy=glyph_scale(h);
        for(unsigned char ch:expand_buttons(s)){
            if(control(ch)){char t[]={static_cast<char>(ch),0};o->text(o->context,x,icon_y>=0.f?icon_y:y,h,c,t);}
            else {const auto& g=glyph(ch);if(g.w&&g.h){
                float l=x+g.left*sx,t=y+g.top*sy,r=l+g.w*sx,b=t+g.h*sy;
                if(l>=0&&t>=0&&r<=512&&b<=448){
                    const float xy[]={l,t,r,t,l,b,r,b};
                    const float u=static_cast<float>(g.x)/atlas->w,v=static_cast<float>(g.y)/atlas->h,u2=static_cast<float>(g.x+g.w)/atlas->w,v2=static_cast<float>(g.y+g.h)/atlas->h;
                    const float uv[]={u,v,u2,v,u,v2,u2,v2};o->image_quad(o->context,font_image,xy,uv,c);
                }
            }}x+=advance(ch,h);
        }
    }
    // Another language's words can be longer than the English a place was made
    // for: they get smaller, down to `least` of the size.
    float fitted(const std::string& s,float h,float room,float least=.6f) const {
        if(!disc_words||room<=0)return h;
        const float w=width(s,h);
        return w>room?h*std::max(least,room/w):h;
    }
    void text(float x,float y,float h,uint32_t c,std::string s,float max=0,bool right=false) const {
        if(const float size=fitted(s,h,max,.72f);size<h){y+=(h-size)*.5f;h=size;}
        if(max>0 && width(s,h)>max) {while(s.size()>1&&width(s+"...",h)>max)s.pop_back();s+="...";}
        if(right)x-=width(s,h);
        draw_string(x,y,h,c,s);
    }
    // Whole words on lines `pitch` apart, until `bottom`.
    void wrapped(float x,float y,float h,uint32_t c,std::string rest,float room,float pitch,float bottom) const {
        while(!rest.empty()&&y<bottom){
            size_t k=rest.size();while(k>1&&width(rest.substr(0,k),h)>room)--k;
            if(k<rest.size()){const auto space=rest.rfind(' ',k);if(space!=std::string::npos&&space>0)k=space;}
            text(x,y,h,c,rest.substr(0,k),room);rest.erase(0,k);
            while(!rest.empty()&&rest.front()==' ')rest.erase(0,1);
            y+=pitch;
        }
    }
    void center(float x,float y,float h,uint32_t c,const std::string& s) const {text(x-width(s,h)/2,y,h,c,s);}
    // Centre actual glyph extents, not the atlas line box (which contains
    // ascender/descender space). Keep a single baseline within each text run;
    // SDK controller symbols are independently centred at their own line height.
    float ink_midpoint(const std::string& s,float h) const {
        if(!custom_font())return h*.5f;
        int top=atlas->line,bottom=0;bool any=false;
        for(unsigned char ch:expand_buttons(s)){
            if(control(ch))continue;
            // An accent does not move its line.
            const auto& g=glyph(words::accented(ch)?static_cast<unsigned char>(words::base_letter(ch)):ch);
            if(g.w&&g.h){top=std::min(top,g.top);bottom=std::max(bottom,g.top+g.h);any=true;}
        }
        return any?(top+bottom)*.5f*glyph_scale(h):h*.5f;
    }
    void equipment_center(float x,float cy,float h,uint32_t c,const std::string& s,float room=0) const {
        h=fitted(s,h,room);
        draw_string(x-width(s,h)*.5f,cy-ink_midpoint(s,h),h,c,s,cy-h*.5f);
    }
    void equipment_right(float x,float cy,float h,uint32_t c,const std::string& s,float room=0) const {
        h=fitted(s,h,room);
        draw_string(x-width(s,h),cy-ink_midpoint(s,h),h,c,s,cy-h*.5f);
    }
    // ---- The game's own text bytes (Items description) ----
    float game_char_width(unsigned char c,float h) const {
        if(!game_letter(c))return 0.f;
        if(custom_font())return glyph(c).advance*xscale(h);
        return o->text_width(o->context,h,words::to_utf8(std::string(1,char(c))).c_str());
    }
    float game_line_width(const std::string& s,float h) const {float w=0;for(unsigned char c:s)w+=game_char_width(c,h);return w;}
    // Word wrap: spaces and 0x01 break; colour codes have no width and stay
    // in the line so the colour carries on as it does natively.
    std::vector<std::string> wrap_game_text(const std::string& s,float h,float maxw) const {
        std::vector<std::string> lines;std::string line,word;float lw=0,ww=0;bool any=false;
        const float space=game_char_width(' ',h);
        const auto place=[&]{
            if(word.empty())return;
            if(ww>0&&any&&lw+space+ww>maxw){lines.push_back(line);line.clear();lw=0;any=false;}
            if(ww>0&&any){line+=' ';lw+=space;}
            line+=word;lw+=ww;if(ww>0)any=true;
            word.clear();ww=0;
        };
        for(unsigned char c:s){
            if(c==' '){place();continue;}
            if(c==1){place();lines.push_back(line);line.clear();lw=0;any=false;continue;}
            word+=static_cast<char>(c);ww+=game_char_width(c,h);
        }
        place();if(any||!line.empty())lines.push_back(line);
        return lines;
    }
    // One line, each glyph cut to [top, bottom] so scrolling text stays
    // inside its box. `colour` carries the current colour code.
    void game_line(float x,float y,float h,const std::array<uint32_t,8>& colours,uint32_t base,int& colour,const std::string& s,float top,float bottom) const {
        for(unsigned char c:s){
            if(c>=8&&c<16){colour=c-8;continue;}
            if(!game_letter(c))continue;
            const uint32_t rgba=colour==0||!colours[colour]?base:colours[colour];
            if(custom_font()){
                const auto& g=glyph(c);
                if(g.w&&g.h){
                    const float sx=xscale(h),sy=glyph_scale(h);
                    const float l=x+g.left*sx,r=l+g.w*sx,t=y+g.top*sy,b=t+g.h*sy;
                    const float ct=std::max(t,top),cb=std::min(b,bottom);
                    if(cb>ct&&l>=0&&r<=512&&ct>=0&&cb<=448){
                        const float u=static_cast<float>(g.x)/atlas->w,u2=static_cast<float>(g.x+g.w)/atlas->w;
                        const float v=(g.y+(ct-t)/sy)/atlas->h,v2=(g.y+(cb-t)/sy)/atlas->h;
                        const float xy[]={l,ct,r,ct,l,cb,r,cb};
                        const float uv[]={u,v,u2,v,u,v2,u2,v2};
                        o->image_quad(o->context,font_image,xy,uv,rgba);
                    }
                }
            }else if(y>=top&&y+h<=bottom)o->text(o->context,x,y,h,rgba,words::to_utf8(std::string(1,char(c))).c_str());
            x+=game_char_width(c,h);
        }
    }
    // The vendor's line, moving from right to left: each letter shows by how
    // near the middle it is, as the game's own do (gone 171 of 512 away).
    void vendor_line(const std::string& s,float x,float cy,float h,float middle,float reach,uint32_t rgba) const {
        const float y=cy-ink_midpoint("x",h);
        for(unsigned char c:s){
            if(!game_letter(c))continue;
            const float w=game_char_width(c,h),off=std::abs(x+w*.5f-middle)/reach;
            if(off<1.f)draw_string(x,y,h,(rgba&~255u)|uint32_t(float(rgba&255u)*(1.f-off)),std::string(1,char(c)));
            x+=w;
        }
    }
    bool has_images() const {return o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad;}
    // A whole image over (l,t)-(r,b); `flip` turns it upside down.
    bool quad(int id,float l,float t,float r,float b,uint32_t c=0xFFFFFFFFu,bool flip=false) const {
        if(id<=0||!has_images()||r<=l||b<=t)return false;
        const float xy[]={l,t,r,t,l,b,r,b};
        const float v0=flip?1.f:0.f,v1=flip?0.f:1.f;
        const float uv[]={0,v0,1,v0,0,v1,1,v1};
        o->image_quad(o->context,id,xy,uv,c);return true;
    }
    void default_panel(float x,float y,float w,float h) const {
        if(!skin(default_art[theme].skin,x,y,w,h,false,false,default_skin_corner))panel(x,y,w,h);
    }
    // The Default title banner, its text centred in the pointed plate.
    void default_banner(float l,float t,float r,float b,const std::string& s,float size=20.f) const {
        if(!quad(default_art[theme].banner,l,t,r,b))panel(l,t,r-l,b-t);
        const float room=(r-l)*.76f,wide=width(s,size);
        equipment_label((l+r)*.5f,t+(b-t)*popup_shell::banner_middle,wide>room?size*room/wide:size,0xE3F5FFFF,s);
    }
    // An Options row at any width: the pointed ends keep their angle.
    void default_row(float x,float y,float w,float h,bool selected) const {
        const int id=default_art[theme].row[selected?1:0];
        if(id<=0||!has_images()){chamfer(x,y,w,h,3,selected?0x245B76FF:0x0A3349FF);return;}
        constexpr float cap=40.f/native_menu::row_w;
        const float e=std::min(w*.45f,h*40.f/native_menu::row_h*512.f/(448.f*aspect));
        const float xs[]={x,x+e,x+w-e,x+w},us[]={0,cap,1-cap,1};
        for(int i=0;i<3;++i){
            const float xy[]={xs[i],y,xs[i+1],y,xs[i],y+h,xs[i+1],y+h},uv[]={us[i],0,us[i+1],0,us[i],1,us[i+1],1};
            o->image_quad(o->context,id,xy,uv,0xFFFFFFFFu);
        }
    }
    // A fixed cap-height reference keeps the main lettering at the same
    // vertical position as the selected name changes (e.g. Dynamo vs
    // Tractor Beam). Centre the cap body, reserving a little descender room.
    // Unlike per-string bounds, this never raises a name containing g/y/p.
    void equipment_label(float x,float cy,float h,uint32_t c,const std::string& s,float room=0) const {
        h=fitted(s,h,room);
        if(!custom_font()){equipment_center(x,cy,h,c,s);return;}
        const float baseline_center=cy-h*.035f;
        draw_string(x-width(s,h)*.5f,baseline_center-ink_midpoint("H",h),h,c,s,cy-h*.5f);
    }
    // The weapon's name beside Exit: centred on x while it fits between l and r,
    // then moved as far as needed, and smaller only when it is wider than both.
    void weapon_name(float x,float cy,float l,float r,uint32_t c,const std::string& s) const {
        float h=20.f;
        for(int i=0;i<8;++i){const float w=width(s,h);if(w<=r-l)break;h*=std::min(.98f,(r-l)/w);}
        const float half=width(s,h)*.5f;
        equipment_label(std::max(l+half,std::min(x,r-half)),cy,h,c,s);
    }
    void gadget_prompt(float x,float cy,float maxw,uint32_t color,bool exit,const std::string& custom={},bool circle=false) const {
        const std::string word=say(!custom.empty()?custom:exit?"Exit":"Equip");
        const auto binding=circle?input_label(OPENRAC_PAD_CIRCLE,OPENRAC_UI_CIRCLE):input_label(exit?OPENRAC_PAD_TRIANGLE:OPENRAC_PAD_CROSS,exit?OPENRAC_UI_TRIANGLE:OPENRAC_UI_CROSS);
        const float gap=2.f;
        float action_height=18.f,key_height=15.f;
        // A longer word than the English takes the button down with it, as does
        // one that leaves the button no room at all.
        if(const float whole=width(binding,key_height)+gap+width(word,action_height),room=maxw-gap-4.f;whole>room&&(disc_words||width(word,action_height)+gap+3.f>=maxw)){
            const float k=std::max(.5f,room/whole);action_height*=k;key_height*=k;
        }
        const float action_width=width(word,action_height);
        const float available=maxw-action_width-gap-3.f;
        if(available<=0)return;
        const float key_width=width(binding,key_height);
        if(key_width>available)key_height*=available/key_width;
        for(int i=0;i<8&&width(binding,key_height)>available;++i)key_height*=.95f;
        const float fitted=width(binding,key_height);
        if(fitted>available)return;
        const float left=x-(fitted+gap+action_width)*.5f;
        equipment_center(left+fitted*.5f,cy,key_height,color,binding);
        equipment_label(left+fitted+gap+action_width*.5f,cy,action_height,color,word);
    }
    void equipment_prompt(float x,float cy,float h,float maxw,uint32_t c,const char* token,const char* word) const {
        // Resolve keyboard and lettered controller tokens BEFORE measuring.
        // Both the binding and action use the same chosen font. Genuine PS
        // symbol tokens remain SDK icons, not approximated by ASCII letters.
        const bool back=token[0]==OPENRAC_UI_TRIANGLE[0];
        const std::string binding=input_label(back?OPENRAC_PAD_TRIANGLE:OPENRAC_PAD_CROSS,token);
        const std::string line=binding+" "+say(word);
        // Measure the very same literal string that will be rendered. Reserve
        // a small margin for atlas bearings/filter padding. Fit even unusual
        // remapped keys without truncation or overflowing the native border.
        const float available=std::max(1.f,maxw-3.f);
        const float measured=width(line,h);
        if(measured>available)h*=available/measured;
        if(!std::isfinite(h)||h<=0.f)return;
        // SDK pixel metrics can round differently at smaller sizes.
        for(int i=0;i<8&&width(line,h)>available;++i)h*=.95f;
        if(width(line,h)>available)return;
        equipment_center(x,cy,h,c,line);
    }
};
// A Default pop-up on the body (l,t)-(r,b): banner, body and prompt box in the
// proportions of the game's Camera page, which popup_shell.h follows too.
// `mid` is their centre line and `u` one overlay unit across.
void default_popup(const Paint& p,float l,float t,float r,float b,float mid,float u,const std::string& title){
    const auto& art=default_art[p.theme];
    p.quad(art.tab,mid-51*u,t-10,mid+51*u,t+2);
    p.default_banner(mid-104.5f*u,t-51,mid+104.5f*u,t-5.8f,title);
    p.default_panel(l,t,r-l,b-t);
    constexpr float half=popup_shell::prompt_w*.25f,lift=popup_shell::prompt_lift/1.5f,down=popup_shell::prompt_h/1.5f;
    if(!p.quad(art.prompt,mid-half*u,b+8.8f-lift,mid+half*u,b+8.8f+down))p.default_panel(mid-half*u,b+8.8f,2*half*u,down);
}
// The weapon shop, the weapon mods and the ship parts on their vendor_shell
// masks. Solid where the game's own texts are; its icons, models, bolts and the
// controller show through.
void draw_shop(const Paint& p,const Snapshot& s,const openrac_overlay* o){
    constexpr uint32_t white=0xFFFFFFFFu;
    const float native_scale=std::min(1.f,(4.f/3.f)/p.aspect)/.75f;
    const auto nx=[&](float x){return 256.f+(x-256.f)*native_scale;};
    const auto hx=[&](float x){return nx(64.f+.75f*x);};
    const auto cx=[&](float x){return nx(64.f+.5f*x);};
    const auto& palette=weapon_palettes[s.weapon_theme];
    const auto& d=s.shop;
    const uint32_t colours[]={(palette.classic_fill<<8)|255u,(palette.classic_edge<<8)|255u,(palette.light<<8)|255u,(palette.shadow<<8)|255u};
    // Closes a part of an opening, under the frames.
    const auto close=[&](float l,float t,float r,float b){if(r>l&&b>t)o->rect(o->context,cx(l),t/1.5f,cx(r)-cx(l),(b-t)/1.5f,colours[0]);};
    const auto close_round=[&](const vendor_shell::Window& w,float l,float t,float r,float b){
        close(w.l-1,w.t-1,w.r+1,t);close(w.l-1,b,w.r+1,w.b+1);close(w.l-1,t,l,b);close(r,t,w.r+1,b);};
    const auto shut=[&](const vendor_shell::Window& w){close(w.l-1,w.t-1,w.r+1,w.b+1);};
    const bool mods=s.view==View::mod_shop,ship=s.view==View::ship_shop;
    if(!ship){
        if(mods){
            // Each row open from the end of its text to its right end.
            const auto bolt=[&](const vendor_shell::Window& w,float x,bool on){if(on)close_round(w,x*1.5f-2,w.t,x*1.5f+26,w.b);else shut(w);};
            bolt(vendor_shell::mod_cost,d.cost_bolt,!d.cost.empty());bolt(vendor_shell::mod_got,d.got_bolt,!d.got.empty());
            if(d.asking)shut(vendor_shell::mod_model);
        }else{
            if(d.maxed)shut(vendor_shell::shop_bolt);
            if(d.asking){
                if(d.counting)close_round(vendor_shell::shop_model,388.5f,vendor_shell::game_y(179.5f),415.5f,vendor_shell::game_y(196.5f));
                else shut(vendor_shell::shop_model);
            }
        }
    }
    const float xy[]={nx(64),0,nx(448),0,nx(64),448,nx(448),448};
    constexpr float uv[]={0,0,1,0,0,1,1,1};
    for(unsigned i:equipment_layers)o->image_quad(o->context,s.help_images[i],xy,uv,colours[i]);
    const auto shrink=[&](const std::string& t,float size,float room){const float w=p.width(t,size);return w>room?size*room/w:size;};
    const auto label=[&](float x,float y,float size,const std::string& t,float room,uint32_t c=0xFFFFFFFFu){if(!t.empty())p.equipment_label(x,y,shrink(t,size,room),c,t);};
    constexpr uint32_t red=0xF03030FFu;
    namespace vs=vendor_shell;
    if(ship)p.vendor_line(d.about,hx(-d.scroll),vs::banner_y(vs::ship_title_t,vs::ship_title_b),17.5f,hx(215),96.f*native_scale,(palette.light<<8)|255u);
    else p.vendor_line(d.about,hx(-d.scroll),vs::banner_y(vs::title_t,vs::title_b),26.f,256.f,128.f*native_scale,(palette.light<<8)|255u);
    const float name_t=ship?vs::ship_name_t:mods?vs::mod_name_t:vs::shop_name_t,name_b=ship?vs::ship_name_b:mods?vs::mod_name_b:vs::shop_name_b;
    label(256,vs::banner_y(name_t,name_b),20,d.name,200*native_scale);
    for(const auto& t:s.editor_texts)p.gadget_prompt(nx(t.x),t.y,t.maxw*native_scale,white,t.kind==editor_prompt_exit,t.text,t.kind==editor_prompt_circle);
    const auto lines=[&](float x,float y,float room){
        const auto parts=p.wrap_game_text(d.question,18.f,room*native_scale);
        for(size_t i=0;i<parts.size();++i)p.equipment_center(x,y+(float(i)-float(parts.size()-1)*.5f)*21.6f,18.f,white,parts[i]);
    };
    if(ship){
        // The label, then the price, together in the middle of their plate.
        const float size=shrink(d.cost+" "+d.price,18,250*native_scale),gap=p.width(" ",size),a=p.width(d.cost,size),b=p.width(d.price,size),left=cx(311)-(a+gap+b)*.5f;
        p.equipment_label(left+a*.5f,368/1.5f,size,white,d.cost);
        p.equipment_label(left+a+gap+b*.5f,368/1.5f,size,d.poor?red:white,d.price);
        const float wide=p.width(d.rarity,18);
        p.equipment_label(hx(444)-std::min(wide,40*native_scale)*.5f,50/1.5f,shrink(d.rarity,18,40*native_scale),white,d.rarity);
        label(cx(666),222/1.5f,18,d.rotate,62*native_scale);label(cx(666),254/1.5f,18,d.ship,62*native_scale);
        if(!d.question.empty())lines(hx(209),vs::game_y(112)/1.5f,220);
        return;
    }
    if(mods){
        // Each line ends at its bolt, where the game's own does.
        const auto line=[&](float y,const std::string& t,float bolt,uint32_t c){
            if(t.empty())return;
            const float end=hx(bolt-5),size=shrink(t,18,end-cx(218));
            p.equipment_label(end-p.width(t,size)*.5f,vs::game_y(y)/1.5f,size,c,t);
        };
        line(120,d.cost,d.cost_bolt,d.poor?red:white);line(213,d.got,d.got_bolt,white);
        if(!d.question.empty())lines(256,vs::game_y(167)/1.5f,140);
        return;
    }
    if(d.maxed)label(256,vs::shop_price_y,18,d.cost,150*native_scale);
    else{
        const float size=shrink(d.cost,18,56*native_scale);
        p.equipment_label(hx(230)-p.width(d.cost,size)*.5f,vs::shop_price_y,size,white,d.cost);
        const float size2=shrink(d.price,18,70*native_scale);
        p.equipment_label(hx(258)+p.width(d.price,size2)*.5f,vs::shop_price_y,size2,d.poor?red:white,d.price);
    }
    if(d.counting){
        label(256,vs::game_y(133)/1.5f,18,d.question,150*native_scale);
        label(256,vs::game_y(159)/1.5f,26,d.count,100*native_scale);
        const float size=shrink(d.total,18,68*native_scale);
        p.equipment_label(hx(255)-p.width(d.total,size)*.5f,vs::game_y(188)/1.5f,size,white,d.total);
    }else if(!d.question.empty())lines(256,vs::game_y(160)/1.5f,140);
}
// Slim's Cosmetics Station on vendor_shell::station; his icons and the game's
// model show through its openings.
void draw_station(const Paint& p,const Snapshot& s,const openrac_overlay* o){
    constexpr uint32_t white=0xE3F5FFFF;
    const float across=std::min(1.f,(4.f/3.f)/p.aspect);
    const auto nx=[&](float x){return 256.f+(x-384.f)*across*512.f/768.f;};
    const auto room=[&](float w){return w*across*512.f/768.f;};
    const auto& palette=weapon_palettes[s.weapon_theme];const auto& d=s.station;
    const uint32_t alpha=uint32_t(d.fade*255.f+.5f),light=palette.light<<8;
    const uint32_t inks[]={(palette.classic_fill<<8)|alpha,(palette.classic_edge<<8)|alpha,light|alpha,(palette.shadow<<8)|alpha};
    const float xy[]={nx(0),0,nx(768),0,nx(0),448,nx(768),448};
    constexpr float uv[]={0,0,1,0,0,1,1,1};
    for(unsigned i:equipment_layers)o->image_quad(o->context,s.help_images[i],xy,uv,inks[i]);
    // As his own page: everything in the frames comes once they have faded in.
    if(d.fade<1.f)return;
    // The largest size up to h at which the text has room.
    const auto fit=[&](const std::string& t,float h,float wide){
        for(int i=0;i<12;++i){const float w=p.width(t,h);if(w<=wide||wide<=0)break;h*=std::min(.98f,wide/w);}
        return h;};
    const auto from_left=[&](float l,float cy,float h,uint32_t c,const std::string& t){p.equipment_label(l+p.width(t,h)*.5f,cy,h,c,t);return l+p.width(t,h);};
    const auto from_right=[&](float r,float cy,float h,uint32_t c,const std::string& t){p.equipment_label(r-p.width(t,h)*.5f,cy,h,c,t);return r-p.width(t,h);};
    const float left=nx(vendor_shell::bar_l),right=nx(vendor_shell::bar_r),gap=room(12);
    // The tabs: a neighbour's button goes round past the ends, where none is named.
    const float tabs=vendor_shell::banner_y(vendor_shell::tabs_t,vendor_shell::tabs_b);
    const float title=fit(d.title,20,room(190)),half=p.width(d.title,title)*.5f;
    p.equipment_label(256,tabs,title,white,d.title);
    if(d.tabs){
        const uint32_t soft=light|190u,dim=light|90u;
        const auto l1=Paint::input_label(OPENRAC_PAD_L1,OPENRAC_UI_L1),r1=Paint::input_label(OPENRAC_PAD_R1,OPENRAC_UI_R1);
        const float l=from_left(left,tabs,fit(l1,13,room(70)),d.prev.empty()?dim:white,l1)+room(7);
        const float r=from_right(right,tabs,fit(r1,13,room(70)),d.next.empty()?dim:white,r1)-room(7);
        if(!d.prev.empty())from_left(l,tabs,fit(d.prev,15,256-half-gap-l),soft,d.prev);
        if(!d.next.empty())from_right(r,tabs,fit(d.next,15,r-256-half-gap),soft,d.next);
    }
    // The name between its buttons. They keep their size; the name gives way.
    const float bar=vendor_shell::banner_y(vendor_shell::bar_t,vendor_shell::bar_b);
    float name_l=left,name_r=right;
    for(size_t i=0;i<d.prompts.size()&&i<2;++i){
        const int kind=d.prompts[i].first;const std::string word=p.say(d.prompts[i].second);
        const auto key=kind==editor_prompt_equip?Paint::input_label(OPENRAC_PAD_CROSS,OPENRAC_UI_CROSS):kind==editor_prompt_circle?Paint::input_label(OPENRAC_PAD_CIRCLE,OPENRAC_UI_CIRCLE):Paint::input_label(OPENRAC_PAD_TRIANGLE,OPENRAC_UI_TRIANGLE);
        const float most=room(150),whole=p.width(key,13)+room(6)+p.width(word,16),k=whole>most?most/whole:1.f;
        if(i==0)name_l=from_left(from_left(left,bar,13*k,white,key)+room(6),bar,16*k,white,word)+gap;
        else name_r=from_right(from_right(right,bar,16*k,white,word)-room(6),bar,13*k,white,key)-gap;
    }
    const float name=fit(d.name,20,name_r-name_l),name_half=p.width(d.name,name)*.5f;
    p.equipment_label(std::max(name_l+name_half,std::min(256.f,name_r-name_half)),bar,name,white,d.name);
    // Texts of more lines, cut to their panel.
    const auto paragraph=[&](const std::string& text,float l,float t,float r,float b,float size,uint32_t ink,bool moving){
        const float pitch=size*1.18f;const auto lines=p.wrap_game_text(text,size,nx(r)-nx(l));
        float y=t/1.5f;
        // His timing is in lines of 416, the overlay's are of 448.
        if(moving)y+=cosmetics_station::scroll(d.age,float(lines.size())*pitch/hud_down(),(b-t)/1.5f/hud_down())*hud_down();
        constexpr std::array<uint32_t,8> plain{};int colour=0;
        for(const auto& line:lines){if(y<b/1.5f&&y+pitch*1.5f>t/1.5f)p.game_line(nx(l),y,size,plain,menu_colour(ink,p.theme),colour,line,t/1.5f,b/1.5f);y+=pitch;}
    };
    if(!d.about.empty())paragraph(d.about,30,176,214,373,16,white,true);
    if(!d.grid){if(!d.picked.empty())paragraph(d.picked,559,176,742,373,16,light|255u,false);return;}
    // The colours of the look: one cell each, 4 in a row.
    using namespace cosmetics_station;
    const auto mark=[&](int which,float l,float t,float r,float b,uint32_t ink){
        const float u=(float(which)+.008f)/vendor_shell::marks,v=(float(which)+.992f)/vendor_shell::marks;
        const float at[]={l,t,r,t,l,b,r,b},tex[]={u,.008f,v,.008f,u,.992f,v,.992f};
        o->image_quad(o->context,station_image,at,tex,ink);
    };
    const auto cell=[&](int i,float grow){const float x=579.f+36.f*float(i%columns)-grow,y=190.6f+45.2f*float(i/columns)-grow;
        return std::array<float,4>{nx(x),y/1.5f,nx(x+27.f+2*grow),(y+32.3f+2*grow)/1.5f};};
    const auto box=[&](const std::array<float,4>& q,uint32_t ink){o->rect(o->context,q[0],q[1],q[2]-q[0],q[3]-q[1],ink);};
    // His note about looks an older OpenRAC leaves out stands under the cells.
    const int shown=d.note.empty()?max_cells:std::max(d.cells,2*columns);
    for(int i=0;i<shown;++i){
        const auto q=cell(i,0);
        if(i==d.cell){
            // The cursor: thicker and white while the player is in the grid.
            const float w=d.in_grid?4.5f:2.5f;
            box(cell(i,w+1.5f),d.in_grid?white:light|255u);box(cell(i,1.5f),(palette.classic_fill<<8)|255u);
        }
        const int kind=i<d.cells?d.kind[size_t(i)]:int(empty);
        if(kind==colours){
            const auto& c=d.colour[size_t(i)];
            box(q,(c[0]<<8)|255u);mark(0,q[0],q[1],q[2],q[3],(c[1]<<8)|255u);
        }else{
            box(q,light|38u);
            if(kind==as_is)mark(1,q[0],q[1],q[2],q[3],light|255u);
        }
        if(i==d.worn){
            const auto t=cell(i,0);const float w=room(20),h=20/1.5f,x=t[0]-room(9),y=t[1]-9/1.5f;
            mark(2,x+room(1.5f),y+1,x+w+room(1.5f),y+h+1,0x000000C0u);mark(2,x,y,x+w,y+h,white);
        }
    }
    if(!d.note.empty()&&shown<=2*columns)paragraph(d.note,559,284,742,373,12,light|200u,false);
}
// Native+'s bar along the bottom of the root, Options, Help and Specials.
void plus_footer(const Paint& p,float l,float t,float r,const char* back){
    const float w=r-l;
    p.default_panel(l,t,w,40);
    p.gadget_prompt(l+w*.22f,t+20,w*.33f,0xE3F5FFFF,false,"Select");
    p.gadget_prompt(l+w*.78f,t+20,w*.33f,0xE3F5FFFF,true,back);
}
// The overlay as a page over PAL's art sees it: every height goes through
// pal_down. The SDK's own text keeps its size and moves with its middle.
thread_local const openrac_overlay* pal_overlay=nullptr;
openrac_overlay pal_page_overlay(const openrac_overlay* o){
    openrac_overlay out{};
    std::memcpy(&out,o,std::min<size_t>(o->size,sizeof out));
    out.size=uint32_t(std::min<size_t>(o->size,sizeof out));
    pal_overlay=o;
    out.rect=[](void* c,float x,float y,float w,float h,uint32_t rgba){pal_overlay->rect(c,x,pal_down(y),w,h*pal_scale,rgba);};
    out.text=[](void* c,float x,float y,float h,uint32_t rgba,const char* t){pal_overlay->text(c,x,pal_down(y+h*.5f)-h*.5f,h,rgba,t);};
    if(out.image_quad)out.image_quad=[](void* c,int image,const float xy[8],const float uv[8],uint32_t rgba){
        const float to[]={xy[0],pal_down(xy[1]),xy[2],pal_down(xy[3]),xy[4],pal_down(xy[5]),xy[6],pal_down(xy[7])};
        pal_overlay->image_quad(c,image,to,uv,rgba);
    };
    return out;
}
// The rows OpenRAC leaves to Native+ (Video, Keyboard and mouse), as on the
// other Options pages, and the "MODS" label on saves. Read as they are drawn:
// OpenRAC keeps the input and the values, and gives the places on this picture.
void draw_port_rows(const Paint& p,const Snapshot& s,float across){
    port_menus::Menu menu;
    if(!s.port_rows||!port_menus::read(api,self,s.port_rows,menu))return;
    // OpenRAC gives places on the picture; this page is drawn through pal_down.
    if(pal_disc)for(auto& row:menu.rows){row.y=(row.y-pal_offset)/pal_scale;row.h/=pal_scale;}
    constexpr uint32_t white=0xE3F5FFFF,pale=0xA8CEDFFF,grey=0x8A8A8AFF;
    // OpenRAC's own font has the letters that ours has not.
    const auto print=[&](float x,float cy,float h,float room,uint32_t ink,const std::string& text,bool right){
        bool plain=false;const std::string ours=words::from_utf8(text,&plain);
        const auto wide=[&]{return plain?p.width(ours,h):p.o->text_width(p.o->context,h,text.c_str());};
        if(const float w=wide();w>room&&w>0)h*=room/w;
        const float left=right?x-wide():x-wide()*.5f;
        if(plain)p.equipment_label(left+wide()*.5f,cy,h,ink,ours);
        else p.o->text(p.o->context,left,cy-h*.5f,h,menu_colour(ink,p.theme),text.c_str());
    };
    if(s.port_rows==port_menus::save_marks){
        const uint32_t ink=(weapon_palettes[s.weapon_theme].light<<8)|0xC0u;
        for(const auto& row:menu.rows){
            const float x=row.x+row.w,cy=row.y+row.h*.5f,middle=row.x+row.w*.5f;
            // Not over a window that Native+ has closed.
            const auto nx=[&](float v){return 256.f+(v-256.f)*across/.75f;};
            if(std::any_of(s.fills.begin(),s.fills.end(),[&](const BarDraw& b){return middle>=nx(b.x0)&&middle<=nx(b.x1)&&cy>=b.y0&&cy<=b.y1;}))continue;
            print(x,cy,row.h,row.w,ink,row.label,true);
        }
        return;
    }
    const float size=menu.rows.size()>4?14.f:16.f;
    for(const auto& row:menu.rows){
        const bool chosen=row.selected&&!row.disabled;
        const float x=row.x+row.w*.5f,cy=row.y+row.h*.5f;
        const uint32_t ink=row.disabled?grey:chosen?white:pale;
        print(x,cy,size,row.w-12.f*across,ink,row.value.empty()?row.label:row.label+": "+row.value,false);
    }
    // More rows above or below: the game's mark beside the first and last.
    if(menu.rows.empty()||arrow_image<=0)return;
    const auto& top=menu.rows.front();const auto& end=menu.rows.back();
    const float x=256.f+(436.f-256.f)*across,half=5.f*across;
    const uint32_t ink=0xF3F3F4FF;
    if(menu.first>0)p.quad(arrow_image,x-half,top.y+top.h*.5f-4,x+half,top.y+top.h*.5f+4,ink);
    if(menu.first+int(menu.rows.size())<menu.total)p.quad(arrow_image,x-half,end.y+end.h*.5f-4,x+half,end.y+end.h*.5f+4,ink,true);
}
// SDK 1.43 has a phase for the title screen's menus; 0 with an older one.
// ---- The HUD in play (0.3.3-dev.9) ----
// The ammo, health and bolts panels (rac2-decomp: UiHud, hud_draw, meter_draw).
// Their pictures, texts and icons are made invisible where the game sets them
// once: a sprite by its record's own scale, a label, icon or bar by its widget's.
// The game's own fading, counting and hiding go on, and are read each tick.
struct HudPart{float alpha=0;std::string text;int icon=-1;bool game_icon=false;uint32_t tint=0;}; // game_icon: the game draws it
struct HudPopup{float alpha=0;int value=0;};
struct HudDraw{
    bool shown=false,edges=true;int theme=0,typeface=0;float opacity=0;
    HudPart ammo,bolts;float ammo_xp=0,low=0;int multiplier=0;std::array<HudPopup,2> popups{};
    float meter=0;int health=0,most=0,old_most=0,flash=0;uint32_t ring=0;
    float xp=-1;std::array<uint32_t,2> xp_colours{};
};
std::mutex hud_mutex;
HudDraw hud_now;
struct HudArt{std::array<int,3> side{{-1,-1,-1}},popup{{-1,-1,-1}};std::array<std::array<int,3>,3> meter{{{{-1,-1,-1}},{{-1,-1,-1}},{{-1,-1,-1}}}};int ring=-1,ramp=-1;} hud_art;
bool hud_overlay=false;
struct HudCell{uint32_t at=0,original=0;};
struct HudState{
    bool armed=false;uint32_t gui=0;
    std::vector<HiddenSprite> sprites,popups;std::vector<HudCell> cells;
    uint32_t multiplier=0,popup=0,multiplier_word=0,popup_word=0,texts=0; // format strings
} hud_state;
std::string hud_status;
void hud_log(const std::string& msg){if(msg!=hud_status){hud_status=msg;log(OPENRAC_LOG_INFO,"Native+ HUD: "+msg);}}
// Where a part of the gui block is on this disc: PAL and v2.00 have longer labels.
struct HudPlaces{uint32_t hud,weapon_icon,bolt_panel,bolt_frame,bolt_text,bolt_label,bolt_icon,meter,low_ammo,drawn;};
constexpr HudPlaces hud_ntsc{0x376C8,0x37810,0x3784C,0x37898,0x378E4,0x37900,0x37948,0x37EB0,0x38B14,0x3F358},
    hud_pal{0x376C8,0x37820,0x3785C,0x378A8,0x378F4,0x37910,0x37968,0x37ED0,0x38B34,0x3FA90},
    hud_ntsc2{0x376C8,0x37820,0x3785C,0x378A8,0x378F4,0x37910,0x37968,0x37ED0,0x38B34,0x3F9E0};
const HudPlaces& hud_places(){return pal_disc?hud_pal:disc==&ntsc_layout?hud_ntsc:hud_ntsc2;}
constexpr uint32_t hud_drawn_mark=0x4E2B;
void create_hud_art(){
    if(!api->overlay_image_create)return;
    using namespace classic_weapons;
    const auto layers=[](const Mask& mask,std::array<int,3>& out){
        const auto cover=coverage(mask);
        out[0]=upload_rgba(rgba(cover,mask.w,mask.h,panel,bit(trim)|bit(shadow)),mask.w,mask.h);
        out[1]=upload_rgba(rgba(cover,mask.w,mask.h,shadow,bit(trim)),mask.w,mask.h);
        out[2]=upload_rgba(rgba(cover,mask.w,mask.h,trim),mask.w,mask.h);
    };
    layers(hud_shell::side(),hud_art.side);layers(hud_shell::popup(),hud_art.popup);
    for(int i=0;i<3;++i)layers(hud_shell::meter(i),hud_art.meter[size_t(i)]);
    const auto ring=hud_shell::ring();hud_art.ring=upload_rgba(rgba(coverage(ring),ring.w,ring.h,trim),ring.w,ring.h);
    hud_art.ramp=upload_rgba(hud_shell::ramp(),hud_shell::ramp_w,hud_shell::ramp_h);
}
void release_hud_art(){
    release_images(hud_art.side);release_images(hud_art.popup);
    for(auto& images:hud_art.meter)release_images(images);
    std::array<int,2> rest{{hud_art.ring,hud_art.ramp}};release_images(rest);hud_art.ring=hud_art.ramp=-1;
}
bool hud_art_ready(){
    const auto ok=[](const std::array<int,3>& a){return std::all_of(a.begin(),a.end(),[](int i){return i>0;});};
    return ok(hud_art.side)&&ok(hud_art.popup)&&std::all_of(hud_art.meter.begin(),hud_art.meter.end(),ok)&&hud_art.ring>0&&hud_art.ramp>0;
}
// Everything back as the game had it, where it still is as Native+ left it.
void leave_hud(){
    auto& h=hud_state;
    restore_hidden_sprites(h.sprites);restore_hidden_sprites(h.popups);
    for(const auto& c:h.cells)if(guest_range(c.at,4)&&!read_word(c.at))write_word(c.at,c.original);
    for(const auto& f:{std::pair{h.multiplier,h.multiplier_word},std::pair{h.popup,h.popup_word}})
        if(f.first&&guest_range(f.first,4)&&read_word(f.first)==(f.second&~0xFFu))write_word(f.first,f.second);
    if(h.armed&&guest_range(h.gui+hud_places().drawn,4)&&read_word(h.gui+hud_places().drawn)==hud_drawn_mark)write_word(h.gui+hud_places().drawn,0);
    h={};
    std::lock_guard<std::mutex> lock(hud_mutex);hud_now={};
}
// The executable's "x%d". Its place is known on v1.01 only; the strings round it
// moved together on the other discs, so it is looked for there, and must be alone.
uint32_t find_hud_multiplier(){
    constexpr uint32_t word=0x00642578u; // "x%d"
    const auto known=relocate(0x001AE4C0u);if(!known)return 0;
    const auto place=known+0x248u;uint32_t found=0;
    if(guest_range(place,4)&&read_word(place)==word)return place;
    for(uint32_t at=place-0x80;at<=place+0x80;at+=8)if(guest_range(at,4)&&read_word(at)==word){if(found)return 0;found=at;}
    return found;
}
// Makes one value of a widget 0 and keeps what it was. False: not as expected.
bool hold_hud_cell(uint32_t at,std::vector<HudCell>& held){
    if(!guest_range(at,4))return false;
    const auto value=read_word(at);
    const auto old=std::find_if(hud_state.cells.begin(),hud_state.cells.end(),[&](const HudCell& c){return c.at==at;});
    if(!value){
        if(old==hud_state.cells.end())return false;
        held.push_back(*old);return true;
    }
    const float f=guest_float(at);
    if(!std::isfinite(f)||f<=0.f||f>256.f)return false;
    held.push_back({at,value});return true;
}
float hud_alpha(uint32_t colour,float full){return std::clamp(float(colour>>24)/full,0.f,1.f);}
void sync_hud(){
    auto& h=hud_state;
    openrac_play_status st{};
    const bool on=hud_overlay&&custom_renderer&&!native_font_test&&themed_pages()&&api->relocate_data&&hud_wanted()&&hud_art_ready();
    if(!on||!status_now(st)||st.level<0||st.phase<OPENRAC_PLAY_PLAYING){
        if(on&&st.phase==OPENRAC_PLAY_LOADING){std::lock_guard<std::mutex> lock(hud_mutex);hud_now.shown=false;return;}
        if(h.armed||!h.cells.empty()||!h.sprites.empty())leave_hud();
        return;
    }
    const auto refuse=[](const std::string& why){leave_hud();hud_log("native: "+why);};
    const auto& at=hud_places();
    const auto gui_at=relocate(0x001A8CFCu),gui=guest_range(gui_at,4)?read_word(gui_at):0u;
    if(!guest_range(gui,at.drawn+4)){refuse("no gui");return;}
    if(h.gui&&h.gui!=gui)h={}; // another level's: nothing of the old one is left
    const auto ammo_frame=gui+at.hud+0x4C,ammo_bar=gui+at.hud+0x98,ammo_label=gui+at.hud+0x100,meter=gui+at.meter;
    const auto colour=[](uint32_t widget,uint32_t& out){const auto c=read_word(widget+0xC);if(!guest_range(c,4))return false;out=read_word(c);return true;};
    const auto scale=[](uint32_t widget,uint32_t i){return read_word(widget+4)+4*i;};
    // Read everything before anything is changed.
    HudDraw next;uint32_t ammo_c=0,bolt_c=0,weapon_c=0,bolt_icon_c=0,bar_c=0,meter_c=0;
    if(!colour(ammo_frame,ammo_c)||!colour(gui+at.bolt_frame,bolt_c)||!colour(gui+at.weapon_icon,weapon_c)||!colour(gui+at.bolt_icon,bolt_icon_c)||!colour(ammo_bar,bar_c)||!colour(meter+0xA8,meter_c)){refuse("widgets");return;}
    std::vector<HudCell> held;
    if(!hold_hud_cell(scale(ammo_label,0),held)||!hold_hud_cell(scale(gui+at.bolt_label,0),held)||!hold_hud_cell(scale(meter+0xF4,1),held)){refuse("label sizes");return;}
    // An icon Native+ has no picture for (a custom weapon's own) stays the game's.
    const bool pictures=!api->setting_bool||api->setting_bool(self,"weapons_hd_icons");
    const auto icon=[&](uint32_t widget,uint32_t value,HudPart& part){
        const auto pair=read_word(widget+0x34);part.game_icon=false;
        if(!guest_range(pair,8))return false;
        const float id=guest_float(pair),frame=guest_float(pair+4);
        if(pictures&&std::isfinite(id)&&std::isfinite(frame)&&id>0&&id<65536&&frame>=0&&frame<16){
            std::lock_guard<std::mutex> lock(runtime_icons_mutex);part.icon=page_icon_slot(unsigned(id),unsigned(frame));
        }
        part.tint=guest_to_overlay((value&0xFFFFFFu)|0x80000000u)|0xFFu;
        const auto visible=read_word(widget+0x10);
        const bool gone=guest_range(visible,4)&&guest_float(visible)==0.f;
        if(part.icon<0){
            // Back to the game's, if it was hidden.
            for(const auto& c:h.cells)if((c.at==scale(widget,0)||c.at==scale(widget,1))&&!read_word(c.at))write_word(c.at,c.original);
            part.game_icon=!gone;return true;
        }
        if(gone)part.icon=-1;
        return hold_hud_cell(scale(widget,0),held)&&hold_hud_cell(scale(widget,1),held);
    };
    if(!icon(gui+at.weapon_icon,weapon_c,next.ammo)||!icon(gui+at.bolt_icon,bolt_icon_c,next.bolts)){refuse("icons");return;}
    std::string why;
    if(!hide_help_sprites(gui,{1,2,3,4,5,17,18,19,20,21,22,24,25,26,27},why,h.sprites)){refuse(why);return;}
    for(const auto& c:held)write_word(c.at,0);
    h.cells=std::move(held);h.gui=gui;
    // The two texts the game prints itself.
    const auto blank=[](uint32_t place,uint32_t& mine,uint32_t& word){
        if(!mine&&place&&guest_range(place,4)&&(read_word(place)&0xFFu)){mine=place;word=read_word(place);}
        if(!mine)return false;
        write_word(mine,word&~0xFFu);return true;
    };
    // Each level has its own copy of them, often in another place. In the old
    // place the new level may have anything: 0.3.3-dev.9 to dev.11 went on writing
    // there, over the Weapons grid's g_item_grid_icon_x, and its icons were gone.
    if(const auto texts=relocate(0x001AE4C0u);h.texts!=texts){h.texts=texts;h.multiplier=h.multiplier_word=0;}
    if(h.popup&&h.popup!=relocate(0x001A8E00u))h.popup=h.popup_word=0;
    const bool own_multiplier=blank(h.multiplier?h.multiplier:find_hud_multiplier(),h.multiplier,h.multiplier_word);
    bool own_popups=false;
    if(disc==&ntsc_layout){
        const auto format=relocate(0x001A8E00u);std::string text;
        if(!h.popup&&weapon_text(format,8,text)&&text.find("%d")==std::string::npos)hud_log("popup text \""+text+"\"");
        else own_popups=hide_help_sprites(gui,{178,179},why,h.popups)&&blank(format,h.popup,h.popup_word);
    }
    // Whether the game drew its HUD this tick: hud_draw makes this word 0.
    const bool drawn=h.armed&&read_word(gui+at.drawn)==0;
    write_word(gui+at.drawn,hud_drawn_mark);h.armed=true;
    // The ship shop has its own plates in those places; the game shows no HUD there.
    const auto mode=relocate(0x001A8BB0u),vendor=relocate(vendor_state_at);
    const bool ship_shop=st.phase==OPENRAC_PLAY_MENU&&guest_range(mode,4)&&read_word(mode)==5&&guest_range(vendor+0x50,4)&&read_word(vendor+0x50)==2;
    next.shown=drawn&&!ship_shop;next.edges=!api->setting_bool||api->setting_bool(self,"hud_edges");
    read_weapon_style();
    next.theme=weapon_theme_index;next.typeface=overlay_typeface;next.opacity=float(weapon_panel_opacity)/100.f;
    const auto label=[](uint32_t widget){
        const auto visible=read_word(widget+0x10);std::string out;
        if(guest_range(visible,4)&&guest_float(visible)==0.f)return out;
        if(!weapon_text(read_word(widget+0x40),28,out))out.clear();
        return out;
    };
    next.ammo.alpha=hud_alpha(ammo_c,0x55);next.ammo.text=label(ammo_label);
    const auto frame_at=read_word(ammo_bar+0x38);
    if(guest_range(frame_at,4))next.ammo_xp=std::clamp(finite_or(guest_float(frame_at),0.f)/30.f,0.f,1.f);
    next.ammo_xp*=float(bar_c>>24)>0?1.f:0.f;
    if(read_word(gui+at.low_ammo+0x28))next.low=1.f-.75f*std::clamp(finite_or(guest_float(gui+at.low_ammo+0x18),0.f),0.f,1.f);
    next.bolts.alpha=hud_alpha(bolt_c,0x55);next.bolts.text=label(gui+at.bolt_label);
    if(const auto& t=next.bolts.text;!t.empty()&&t.size()<10&&std::all_of(t.begin(),t.end(),[](char c){return c>='0'&&c<='9';}))next.bolts.text=separated_number(std::stoi(t));
    if(own_multiplier){const auto m=relocate(0x001A7A32u);if(m&&guest_range(m&~3u,4)&&api->memory[m]>=2)next.multiplier=api->memory[m];}
    if(own_popups)for(uint32_t i=0;i<2;++i){
        const auto row=relocate(0x001B1928u)+16*i;if(!guest_range(row,16))break;
        const int timer=int(read_word(row+4)),age=int(read_word(row+8)),state=int(read_word(row+12)>>16);
        auto& p=next.popups[i];p.value=int(read_word(row));
        p.alpha=state==1?float(age)/14.f:state==2?1.f:state==3?(timer<7?1.f:1.f-float(timer-7)/7.f):0.f;
        p.alpha=std::clamp(p.alpha,0.f,1.f);
    }
    next.health=int(read_word(meter));next.most=int(read_word(meter+4));
    if(read_word(meter+0xC)&&next.most>0&&next.most<=80)next.meter=hud_alpha(meter_c,0x55);
    next.health=std::clamp(next.health,0,std::max(0,next.most));
    next.flash=int(read_word(meter+0x3F8));next.old_most=int(read_word(meter+0x3FC));
    const auto ring_at=read_word(meter+0x1C8);next.ring=guest_range(ring_at,4)?guest_to_overlay(read_word(ring_at)):0xF3F3F4FFu;
    const auto bar=meter+0xF4,bar_visible=read_word(bar+0x10),fill=read_word(bar+0xC);
    const int room=int(read_word(bar+0x3C));
    if(guest_range(bar_visible,4)&&guest_float(bar_visible)!=0.f&&guest_range(fill,8)&&room>0){
        next.xp=std::clamp(finite_or(guest_float(scale(bar,0)),0.f)/float(room),0.f,1.f);
        next.xp_colours={{guest_to_overlay(read_word(fill)),guest_to_overlay(read_word(fill+4))}};
    }
    hud_log(std::string("Native+; multiplier=")+(own_multiplier?"own":"game's")+" bolt changes="+(own_popups?"own":"game's")+" icons="+(next.ammo.game_icon?"game's":"own")+"/"+(next.bolts.game_icon?"game's":"own"));
    std::lock_guard<std::mutex> lock(hud_mutex);hud_now=std::move(next);
}
// Under the game's own 2D in play, over everything in the vendors: there the
// picture behind the HUD is drawn late, and would cover it.
void draw_hud(const openrac_overlay* o){
    const bool under=o->size>=offsetof(openrac_overlay,layer)+sizeof(o->layer)&&o->layer==OPENRAC_OVERLAY_LAYER_UNDER_HUD;
    const bool vendor=o->phase==OPENRAC_OVERLAY_MENU;
    if(under==vendor)return;
    HudDraw d;{std::lock_guard<std::mutex> lock(hud_mutex);if(!hud_now.shown)return;d=hud_now;}
    using namespace hud_shell;
    Paint p{o};if(!p.has_images())return;
    p.aspect=o->size>=offsetof(openrac_overlay,aspect)+sizeof(o->aspect)&&o->aspect>.1f?o->aspect:16.f/9.f;
    if(d.typeface>=1&&d.typeface<=2){p.atlas=d.typeface==1?&npfonts::oxanium:&npfonts::rajdhani;p.font_image=font_images[d.typeface-1];}
    const auto& c=weapon_palettes[d.theme];
    const float ux=(4.f/3.f)/p.aspect,uy=448.f/416.f;
    const auto ink=[](uint32_t rgb,float alpha){return (rgb<<8)|uint32_t(std::clamp(alpha,0.f,1.f)*255.f+.5f);};
    const auto faded=[](uint32_t rgba,float alpha){return (rgba&~255u)|uint32_t(float(rgba&255u)*std::clamp(alpha,0.f,1.f)+.5f);};
    // One picture's columns u0..u1 over l..r, mirrored if l is the right side.
    const auto slice=[&](int image,float l,float t,float r,float b,float u0,float u1,float v0,float v1,uint32_t colour){
        if(l>r){std::swap(l,r);std::swap(u0,u1);}
        if(image<=0||r-l<.01f||b-t<.01f)return;
        const float xy[]={l,t,r,t,l,b,r,b},uv[]={u0,v0,u1,v0,u0,v1,u1,v1};
        o->image_quad(o->context,image,xy,uv,colour);
    };
    // A three-part panel `w` units long from `x`, towards the right (way 1) or left (-1).
    const auto panel_art=[&](const std::array<int,3>& images,float x,float y,float way,float w,float art_w,float art_h,float sl,float sr,const std::array<uint32_t,3>& colours,bool cell_open){
        const float at[]={-pad,sl,w-(art_w-sr),w+pad},tex[]={-pad,sl,sr,art_w+pad};
        for(size_t i=0;i<3;++i)for(int part=0;part<3;++part){
            float l=at[part],u=tex[part];
            if(!i&&!part&&cell_open)l=u=divider; // the game's icon is below: leave it open
            const auto map=[&](float v){return (v+pad)/(art_w+2*pad);};
            slice(images[i],x+way*l*ux,(y-pad)*uy,x+way*at[part+1]*ux,(y+art_h+pad)*uy,map(u),map(tex[part+1]),0,1,colours[i]);
        }
    };
    const auto bar=[&](float l,float t,float r,float b,float part,uint32_t from,uint32_t to,float alpha){
        o->rect(o->context,l,t,r-l,b-t,ink(c.shadow,alpha));
        const float e=l+(r-l)*part;if(part<=0||e-l<.2f)return;
        slice(hud_art.ramp,l,t,e,b,1,1,0,1,faded(from,alpha));slice(hud_art.ramp,l,t,e,b,0,1,0,1,faded(to,alpha));
    };
    const auto glyphs=[&](float x,float cy,float h,uint32_t colour,const std::string& s){p.draw_string(x,cy-p.ink_midpoint("0",h),h,colour,s);};
    const auto icon=[&](const HudPart& part,float x){
        if(part.icon<0||part.alpha<=0)return;
        std::lock_guard<std::mutex> lock(runtime_icons_mutex);
        const int image=hd_weapon_images[size_t(part.icon)];if(image<=0)return;
        const float hw=icon_size/2*ux,hh=icon_size/2*uy,y=(top+icon_y)*uy;
        const float q[]={x-hw,y-hh,x+hw,y-hh,x-hw,y+hh,x+hw,y+hh},uv[]={0,0,1,0,0,1,1,1};
        draw_icon(o,image,q,uv,faded(part.tint,part.alpha),0);
    };
    const float fill=d.opacity*.88f;
    const auto inks=[&](float alpha,uint32_t back,uint32_t edge){return std::array<uint32_t,3>{{ink(back,fill*alpha),ink(c.shadow,alpha),ink(edge,alpha)}};};
    float ammo_h=17.5f,bolts_h=17.5f;
    // The panel grows with its text in steps, so that it does not tremble as the number rolls.
    // It ends before the health panel: a longer number gets smaller (`h`).
    const auto length=[&](const std::string& s,float& h,float most){
        constexpr float around=text_l+5.f+end_w-4.f;
        const float need=around+p.width(s,h)/ux;
        if(need>most){h*=(most-around)/(need-around);return most;}
        return std::min(most,need<=least_w?least_w:least_w+std::ceil((need-least_w)/6.f)*6.f);
    };
    const float left=d.edges?10.f*ux:256.f-246.f*ux,right=d.edges?512.f-10.f*ux:256.f+246.f*ux;
    if(d.ammo.alpha>0){
        const float a=d.ammo.alpha,w=length(d.ammo.text,ammo_h,(256.f-left)/ux-tier_half(tiers[2])-1.f);
        const uint32_t back=mix_rgb(c.classic_fill,0x8C1A1A,unsigned(d.low*200),256),edge=mix_rgb(c.classic_edge,0xFF6A5C,unsigned(d.low*220),256);
        panel_art(hud_art.side,left,top,1,w,side_w,side_h,stretch_l,stretch_r,inks(a,back,edge),vendor&&d.ammo.game_icon);
        icon(d.ammo,left+icon_x*ux);
        glyphs(left+text_l*ux,(top+14.f)*uy,ammo_h,ink(d.low>0?mix_rgb(0xF3F3F4,0xFF9C8C,unsigned(d.low*256),256):0xF3F3F4u,a),d.ammo.text);
        bar(left+(text_l)*ux,(top+25.2f)*uy,left+(w-tip-2.f)*ux,(top+28.8f)*uy,d.ammo_xp,0xFFB43CFFu,0xFF2A12FFu,a);
    }
    if(d.bolts.alpha>0){
        const float a=d.bolts.alpha,w=length(d.bolts.text,bolts_h,(right-256.f)/ux-tier_half(tiers[2])-1.f);
        panel_art(hud_art.side,right,top,-1,w,side_w,side_h,stretch_l,stretch_r,inks(a,c.classic_fill,c.classic_edge),vendor&&d.bolts.game_icon);
        icon(d.bolts,right-icon_x*ux);
        glyphs(right-text_l*ux-p.width(d.bolts.text,bolts_h),(top+bar_h/2)*uy,bolts_h,ink(0xF3F3F4,a),d.bolts.text);
        if(d.multiplier>=2){
            const std::string s="x"+std::to_string(d.multiplier);constexpr float h=20.f;
            const float x=right-icon_x*ux-p.width(s,h)/2,y=(top+side_h-4.f)*uy;
            constexpr float way[][2]={{-1,0},{1,0},{0,-1},{0,1},{-.7f,-.7f},{.7f,-.7f},{-.7f,.7f},{.7f,.7f}};
            for(const auto& v:way)glyphs(x+v[0]*1.5f*ux,y+v[1]*1.5f,h,ink(c.shadow,a),s);
            glyphs(x,y,h,ink(0xFFC34A,a),s);
        }
    }
    for(const auto& pop:d.popups)if(pop.alpha>0){
        constexpr float h=13.f;const bool less=pop.value<0;
        const std::string s=(less?"-":"+")+separated_number(std::abs(pop.value));
        const float w=std::max(popup_w,p.width(s,h)/ux+14.f),x=right-(divider+12.f)*ux,y=top+bar_h+3.f;
        // Its art is drawn with the point to the left.
        panel_art(hud_art.popup,x-w*ux,y,1,w,popup_w,popup_h,popup_l,popup_r,inks(pop.alpha,c.classic_fill,c.classic_edge),false);
        glyphs(x-5.f*ux-p.width(s,h),(y+popup_h/2)*uy,h,ink(less?0xFF6A5C:0xFFC34A,pop.alpha),s);
    }
    if(d.meter>0){
        const int size=tier_of(d.most);const Tier& t=tiers[size];
        const float a=d.meter,half=tier_half(t);
        const auto colours=inks(a,c.classic_fill,c.classic_edge);
        for(size_t i=0;i<3;++i)slice(hud_art.meter[size_t(size)][i],256.f-(half+pad)*ux,(top-pad)*uy,256.f+(half+pad)*ux,(top+t.height+pad)*uy,0,1,0,1,colours[i]);
        const float drop=d.xp<0?(t.height-float(t.rows)*ring_h)/2+ring_h/2-ring_y:0.f;
        const float rw=(ring_r+.4f)/ax*ux,rh=(ring_r+.4f)*uy;
        for(int i=0;i<d.most;++i){
            const int ring=i/4,quarter_of=i%4; // top left, bottom left, top right, bottom right
            const float x=256.f+(float(ring%t.columns)-float(t.columns-1)/2)*ring_w*ux,y=(top+ring_y+drop+float(ring/t.columns)*ring_h)*uy;
            const bool across=quarter_of>=2,below=quarter_of&1;
            uint32_t colour=i<d.health?faded(d.ring|0xFFu,a):ink(c.classic_edge,.32f*a);
            if(i<d.health&&d.flash>0&&i>=d.old_most)colour=ink((d.flash/5)%2?c.classic_edge:0xFFFFFFu,a);
            slice(hud_art.ring,across?x+rw:x-rw,below?y:y-rh,x,below?y+rh:y,0,1,below?1:0,below?0:1,colour);
        }
        if(d.xp>=0){const float y=top+t.height-xp_up;bar(256.f-(t.half-3.f)*ux,y*uy,256.f+(t.half-3.f)*ux,(y+xp_h)*uy,d.xp,d.xp_colours[0],d.xp_colours[1],a);}
    }
}
#ifdef OPENRAC_OVERLAY_TITLE
constexpr uint32_t title_phase=OPENRAC_OVERLAY_TITLE;
#else
constexpr uint32_t title_phase=0;
#endif
void draw(void*,const openrac_overlay* o) {
    if(!o || o->size<offsetof(openrac_overlay,phase)+sizeof(o->phase))return;
    if(hud_overlay&&o->rect&&o->text&&o->text_width&&(!title_phase||o->phase!=title_phase))draw_hud(o);
    if((o->phase!=OPENRAC_OVERLAY_MENU&&(!title_phase||o->phase!=title_phase)) || !o->rect || !o->text || !o->text_width)return;
    Snapshot s; {std::lock_guard<std::mutex> lock(snapshot_mutex);s=snapshot;}
    if(s.title_screen!=(o->phase!=OPENRAC_OVERLAY_MENU))return;
    if(!s.visible || s.native_font)return; // Fully native: no custom text or artwork, even in confirmation dialogs.
    const bool under=o->size>=offsetof(openrac_overlay,layer)+sizeof(o->layer) && o->layer==OPENRAC_OVERLAY_LAYER_UNDER_HUD;
    if(under)return; // No custom fill in the under-HUD pass; it tinted native rows in dev.11.
    openrac_overlay pal_page{};
    if(pal_height(s.view,s.native_layout,s.proto)){
        pal_page=pal_page_overlay(o);o=&pal_page;
    }
    Paint p{o}; p.disc_words=s.words.get(); p.transparent=s.transparent&&!s.asking; constexpr uint32_t white=0xE3F5FFFF, pale=0xA8CEDFFF, dim=0x83B1C8FF;
    // Native UI is centred on its 4:3 canvas. Overlay coordinates are 512x448
    // over the full picture. Infer the aspect correction from the SDK font metric
    // (6x8 glyph cell, width = height * 6/8 * 512/448 / aspect).
    const float glyph = o->text_width(o->context,16.f,"MMMMMMMM") / 8.f;
    const float aspect = o->size>=offsetof(openrac_overlay,aspect)+sizeof(o->aspect) && o->aspect>0.1f ? o->aspect : glyph > 0.f ? (16.f * 0.75f * 512.f / 448.f) / glyph : 16.f/9.f;
    p.aspect=aspect;overlay_aspect.store(aspect,std::memory_order_relaxed);
    if(s.typeface>=1&&s.typeface<=2){p.atlas=s.typeface==1?&npfonts::oxanium:&npfonts::rajdhani;p.font_image=font_images[s.typeface-1];}
    p.resolve_buttons();
    const float scale = std::clamp((16.f/9.f) / aspect, 0.85f, 1.3334f);
    const auto px = [scale](float x){ return 256.f + (x-256.f)*scale; };
    const auto pw = [scale](float w){return w*scale;};
    const auto page_line=[&](float x,float y,float maxw){
        if(s.page_line.empty())return;
        const float size=14.f,w=p.width(s.page_line,size);
        p.equipment_label(x,y,w>maxw?size*maxw/w:size,white,s.page_line);
    };
    if(s.view==View::weapons){
        // Native geometry, icons, bars and preview stay visible. The three
        // replacement labels are anchored to the captured native silhouette.
        const float native_scale=std::min(1.f,(4.f/3.f)/aspect)/.75f;
        const auto nx=[&](float x){return 256.f+(x-256.f)*native_scale;};
        const float shift=s.weapons_shift?weapon_shift_overlay:0.f;
        if(s.weapons_classic&&classic_ready()&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad){
            // Full reference canvas, cropped to the native 4:3 transform.
            // Draw only the occupied reference bounding box so coordinates
            // stay on-screen even on 4:3 and ultrawide displays.
            constexpr float l=224.f*512.f/1649.f,r=1394.f*512.f/1649.f,t=35.f*448.f/928.f,b=880.f*448.f/928.f;
            const float xy[]={nx(l),t,nx(r),t,nx(l),b,nx(r),b};
            const float uv[]={l/512.f,t/448.f,r/512.f,t/448.f,l/512.f,b/448.f,r/512.f,b/448.f};
            const auto layer=[&](int i,uint32_t color){o->image_quad(o->context,classic_images[i],xy,uv,color);};
            // Classic blue is palette 0 here; other themes retain the chosen hue.
            const uint32_t alpha=s.weapon_fill&255u;
            const auto& palette=weapon_palettes[s.weapon_theme];
            const uint32_t dark=palette.classic_fill;
            const uint32_t edge=palette.classic_edge;
            const uint32_t bright=(palette.light<<8)|255u;
            const uint32_t fill=(dark<<8)|(s.weapons_underlay?alpha*4/5:alpha);
            const auto region=[&](float x0,float y0,float x1,float y1){
                if(x1<=x0||y1<=y0)return;
                const float q[]={nx(x0),y0,nx(x1),y0,nx(x0),y1,nx(x1),y1};
                const float tex[]={x0/512.f,y0/448.f,x1/512.f,y0/448.f,x0/512.f,y1/448.f,x1/512.f,y1/448.f};
                o->image_quad(o->context,classic_images[0],q,tex,fill);
            };
            // Never cover a native Exit if the hook fails.
            constexpr float ex=1175.f*512.f/1649.f,ey=795.f*448.f/928.f,eb=855.f*448.f/928.f;
            const auto safe_region=[&](float x0,float y0,float x1,float y1){
                if(weapon_exit_replaced){region(x0,y0,x1,y1);return;}
                region(x0,y0,x1,std::min(y1,ey));
                region(x0,std::max(y0,ey),std::min(x1,ex),std::min(y1,eb));
                region(x0,std::max(y0,eb),x1,y1);
            };
            // The slots are cut out of the panel: one shade everywhere else.
            safe_region(l,t,r,b);
            layer(1,(edge<<8)|0xE8u);
            layer(2,bright);layer(3,(palette.shadow<<8)|255u);
            if(s.weapons_slots){
                // Keep the slot border solid enough to cover the cut-out seam.
                layer(4,(palette.slot<<8)|255u);
                // One cell of a page image, by its place in the grid.
                const auto cell_layer=[&](int image,int cell,uint32_t color){
                    const float x=(269.f+129.8f*(cell%4))*512.f/1649.f;
                    const float y=(124.f+104.9f*(cell/4))*448.f/928.f;
                    const float rr=x+116.f*512.f/1649.f,bb=y+94.f*448.f/928.f;
                    const float q[]={nx(x),y,nx(rr),y,nx(x),bb,nx(rr),bb};
                    const float tex[]={x/512.f,y/448.f,rr/512.f,y/448.f,x/512.f,bb/448.f,rr/512.f,bb/448.f};
                    o->image_quad(o->context,classic_images[image],q,tex,color);
                };
                // The weapon in the hand has the near white slot that the
                // equipped item has on Gadgets.
                if(s.weapon_equipped>=0)cell_layer(4,s.weapon_equipped,0xF3F3F4FFu);
                if(!s.weapons_underlay){
                    // Apply margin tint per cell; never draw it over the active
                    // cursor. The mask excludes native icon/XP content.
                    for(int cell=0;cell<24;++cell)if(cell!=s.cursor)cell_layer(5,cell,(dark<<8)|(alpha*3/5));
                }
            }
        }else if(s.weapons_shell){
            // Test a visibly different, rectangular shell at the original grid
            // coordinates. Never paint over native cell interiors or the preview.
            // Top-layer outlines deliberately leave the grid/preview centres clear.
            const uint32_t edge=s.weapon_edge, dark=s.weapon_fill;
            const auto frame=[&](float l,float t,float r,float b,bool fill,uint32_t edge){
                const float x=nx(l),w=nx(r)-x,th=1.4f*native_scale;
                if(fill)p.rect(x,t,w,b-t,dark);
                p.rect(x,t,w,1.5f,edge);p.rect(x,b-1.5f,w,1.5f,edge);
                p.rect(x,t+1.5f,th,b-t-3,edge);p.rect(x+w-th,t+1.5f,th,b-t-3,edge);
            };
            frame(79+shift,23,236+shift,48,true,edge); // title
            frame(76+shift,57,244+shift,365,false,edge); // 4x6 native grid
            if(s.weapons_slots)for(int r=0;r<6;++r)for(int c=0;c<4;++c){
                const float cx=101.5f+40.3f*c+shift,cy=79.8f+50.6f*r;
                frame(cx-18.f,cy-19.5f,cx+18.f,cy+24.f,false,r*4+c==s.weapon_equipped?0xF3F3F4FFu:edge);
            }
            frame(244,24,426,228,false,edge); // preview: clear centre
            // Restore the missing preview trough as artwork only; do not invent XP.
            frame(274,212.5f,402,220.5f,true,edge);
            frame(238,339,428,376,true,edge); // ammo
            frame(159,379,428,417,weapon_exit_replaced,edge); // item name / Exit
        }
        if(s.weapons_shell&&hd_weapon_icons&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad){
            std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
            const uint32_t seen=hd_weapon_seen.load(std::memory_order_relaxed);
            constexpr float uv[]={0,0,1,0,0,1,1,1};
            // 72 reference pixels: within the native icon envelope, above XP.
            for(int i=0;i<24;++i)if((seen&(1u<<i))&&hd_weapon_images[i]>0){
                const float cx=(327.f+129.8f*(i%4))*512.f/1649.f+shift;
                const float cy=(164.f+104.9f*(i/4))*448.f/928.f;
                const float hw=36.f*512.f/1649.f,hh=36.f*448.f/928.f;
                const float q[]={nx(cx-hw),cy-hh,nx(cx+hw),cy-hh,nx(cx-hw),cy+hh,nx(cx+hw),cy+hh};
                draw_icon(o,hd_weapon_images[i],q,uv,hd_weapon_tints[i],hd_weapon_outlines[i]);
            }
        }
        for(int i=0;i<2;++i)if(const auto& mod=s.weapon_mods[i];!mod.name.empty()){
            namespace row=classic_weapons::mod_row;
            constexpr float kx=512.f/1649.f,ky=448.f/928.f;
            const float top=row::rows[i]*ky,bottom=(row::rows[i]+row::height)*ky,cy=(top+bottom)*.5f;
            const auto& palette=weapon_palettes[s.weapon_theme];
            if(s.weapons_classic){
                const float l=nx((row::left-row::pad)*kx),r=nx((row::right+row::pad)*kx),t=top-row::pad*ky,b=bottom+row::pad*ky;
                const uint32_t colours[]={(palette.classic_fill<<8)|(s.weapon_fill&255u),(palette.classic_edge<<8)|0xE8u,(palette.light<<8)|255u,(palette.shadow<<8)|255u};
                for(int k=0;k<4;++k)p.quad(mod_row_images[mod.icon?0:1][k],l,t,r,b,colours[k]);
            }else{
                const float l=nx(row::left*kx),m=nx((row::left+row::well)*kx),r=nx(row::right*kx);
                if(mod.icon)p.rect(l,top,m-l,bottom-top,s.weapon_fill);
                p.rect(m,top,r-m,bottom-top,s.weapon_fill);
                p.rect(l,top,r-l,1.5f,s.weapon_edge);p.rect(l,bottom-1.5f,r-l,1.5f,s.weapon_edge);
                for(float x:{l,m,r-1.4f*native_scale})p.rect(x,top+1.5f,1.4f*native_scale,bottom-top-3,s.weapon_edge);
            }
            if(mod.icon&&p.has_images()){
                std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
                if(const int slot=page_icon_slot(mod_icon,mod.frame);slot>=0)
                    p.quad(hd_weapon_images[slot],nx((row::icon_x-36)*kx),cy-36*ky,nx((row::icon_x+36)*kx),cy+36*ky,white);
            }
            const float room=(row::text_r-row::text_l)*kx*native_scale,wide=p.width(mod.name,20);
            p.equipment_label(nx((row::text_l+row::text_r)*.5f*kx),cy,wide>room?20*room/wide:20,white,mod.name);
        }
        p.equipment_label(nx(157+shift-(s.page_line.empty()?0:page_line_room)),35.5f,20,white,s.title,(s.page_line.empty()?145.f:92.f)*native_scale);
        page_line(nx(157+shift+page_line_offset),35.5f,page_line_width*native_scale);
        if(!s.hint.empty())p.equipment_center(nx(334),358.f,20,white,s.hint,170*native_scale);
        if(!s.version.empty())p.weapon_name(nx(296),395.f,nx(184),nx(366),white,s.version);
        if(weapon_exit_replaced&&equipment_page_current(weapons.source))p.equipment_prompt(nx(394),398.5f,18,52*native_scale,white,OPENRAC_UI_TRIANGLE,"Exit");
        return;
    }
    if(s.view==View::cosmetics){
        if(!station_on_screen()||!p.has_images()||station_image<=0||!std::all_of(s.help_images.begin(),s.help_images.end(),[](int i){return i>0;}))return;
        draw_station(p,s,o);
        return;
    }
    if(shop_view(s.view)){
        if(!shop_shown()||!p.has_images()||!std::all_of(s.help_images.begin(),s.help_images.end(),[](int i){return i>0;}))return;
        draw_shop(p,s,o);
        return;
    }
    if(s.view==View::armour_vendor){
        if(!armour_vendor_shown()||!p.has_images()||!std::all_of(s.help_images.begin(),s.help_images.end(),[](int i){return i>0;}))return;
        const float native_scale=std::min(1.f,(4.f/3.f)/aspect)/.75f;
        const auto nx=[&](float x){return 256.f+(x-256.f)*native_scale;};
        const auto hx=[&](float x){return nx(64.f+.75f*x);};
        const auto& palette=weapon_palettes[s.weapon_theme];
        const auto& d=s.vendor;
        // Solid: the game still prints the price, the bolt and its line under it.
        const uint32_t colours[]={(palette.classic_fill<<8)|255u,(palette.classic_edge<<8)|255u,(palette.light<<8)|255u,(palette.shadow<<8)|255u};
        const float xy[]={nx(64),0,nx(448),0,nx(64),448,nx(448),448};
        constexpr float uv[]={0,0,1,0,0,1,1,1};
        if(!d.priced){
            // No bolt without a price: the panel goes on over its opening.
            constexpr auto b=vendor_shell::bolt;
            const float l=nx(64.f+b.l*.5f),r=nx(64.f+b.r*.5f);
            o->rect(o->context,l-1,b.t/1.5f-1,r-l+2,(b.b-b.t)/1.5f+2,colours[0]);
        }
        for(unsigned i:equipment_layers)o->image_quad(o->context,s.help_images[i],xy,uv,colours[i]);
        const float title_y=vendor_shell::banner_y(vendor_shell::title_t,vendor_shell::title_b);
        p.vendor_line(d.about,hx(-d.scroll),title_y,26.f,256.f,128.f*native_scale,(palette.light<<8)|255u);
        // A name longer than its banner gets smaller, in any language.
        const float name_room=200*native_scale,name_wide=p.width(d.name,20);
        p.equipment_label(256,vendor_shell::banner_y(vendor_shell::name_t,vendor_shell::name_b),name_wide>name_room?20*name_room/name_wide:20,white,d.name);
        if(d.priced){
            const float y=vendor_shell::cost_y,end=nx(290);
            const float label=p.fitted(d.cost,18,80*native_scale);
            p.equipment_label(hx(146)-p.width(d.cost,label)*.5f,y,label,white,d.cost);
            const float left=hx(178),size=p.fitted(d.price,18,end-left),wide=p.width(d.price,size);
            p.equipment_label(left+wide*.5f,y,size,d.poor?0xF03030FFu:white,d.price);
        }
        for(const auto& t:s.editor_texts)p.gadget_prompt(nx(t.x),t.y,t.maxw*native_scale,white,t.kind==editor_prompt_exit,t.text,t.kind==editor_prompt_circle);
        if(!d.question.empty()){
            const float size=18.f,pitch=size*1.2f;
            const auto lines=p.wrap_game_text(d.question,size,116*native_scale);
            constexpr float middle=64.f+(vendor_shell::model.l+vendor_shell::model.r)*.25f,y=(vendor_shell::model.t+vendor_shell::model.b)/3.f;
            for(size_t i=0;i<lines.size();++i)p.equipment_center(nx(middle),y+(float(i)-float(lines.size()-1)*.5f)*pitch,size,white,lines[i]);
        }
        return;
    }
    if(s.view==View::gadgets||s.view==View::items||s.view==View::quick_select||help_page_view(s.view)){
        const float native_scale=std::min(1.f,(4.f/3.f)/aspect)/.75f;
        const auto nx=[&](float x){return 256.f+(x-256.f)*native_scale;};
        const bool editor=s.view!=View::gadgets;
        const auto& editor_images=s.view==View::items?items_images:quick_select_images;
        const bool help=help_page_view(s.view);
        const int* images=help?s.help_images.data():editor?editor_images.data():gadget_images.data();
        const auto count=help?s.help_images.size():editor?editor_images.size():gadget_images.size();
        if(equipment_page_current(editor?s.equipment_source:gadgets.source)&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad&&
           std::all_of(images,images+count,[](int image){return image>0;})){
            const float left=nx(64),right=nx(448);
            const float xy[]={left,0,right,0,left,448,right,448};
            constexpr float uv[]={0,0,1,0,0,1,1,1};
            const auto& palette=weapon_palettes[s.weapon_theme];
            // Controller: its title plate is solid, because the game's picture
            // carries its own title under it. The shadow ink is the frames'
            // dark line, as on the first pause menu.
            uint32_t colors[]={(palette.classic_fill<<8)|(s.view==View::help_controller?255u:(s.weapon_fill&255u)),
                                     (palette.classic_edge<<8)|255u,(palette.light<<8)|255u,
                                     (palette.shadow<<8)|255u};
            // Save and Load: its surrounds join the game's recoloured fill.
            if(s.view==View::shell_save)colors[3]=(palette.classic_fill<<8)|255u;
            // Windows closed with the page's own fill, fully opaque: under the
            // rims, except where one window takes the place of two.
            const uint32_t window_fill=(s.view==View::shell_save?colors[3]:colors[0])|255u;
            const auto close_windows=[&](bool over_rims){for(const auto& b:s.fills)if(b.over_rims==over_rims)o->rect(o->context,nx(b.x0),b.y0,nx(b.x1)-nx(b.x0),b.y1-b.y0,window_fill);};
            for(unsigned i:equipment_layers){
                if(i==1)close_windows(false);
                if(i<count&&!(i==0&&s.view==View::shell_save))o->image_quad(o->context,images[i],xy,uv,colors[i]);
            }
            close_windows(true);
            // The game's arrows, pulsing as they do and bright while the
            // direction is held: the scroll box's, and Monsterpedia's prev/next.
            const auto arrow_pulse=[]{
                const float t=std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count();
                return uint32_t(150.f+60.f*std::sin(std::fmod(t,.84f)*7.48f));
            };
            if(arrow_image>0)for(int side=0;side<2;++side)if(s.page_arrows[side]){
                const float x=64.f+(side?help_shell::next_arrow_left:help_shell::prev_arrow_left)*.5f;
                const float l=nx(x),r=nx(x+help_shell::arrow_length*.5f),t=help_shell::arrow_top/1.5f,b=help_shell::arrow_bottom/1.5f;
                const float q[]={l,t,r,t,l,b,r,b};
                // The image points up: turned to the left, or to the right.
                constexpr float turned[2][8]={{0,0,0,1,1,0,1,1},{0,1,0,0,1,1,1,0}};
                o->image_quad(o->context,arrow_image,q,turned[side],s.page_arrows[side]==2?0xF3F3F4FFu:(colors[1]&~255u)|arrow_pulse());
            }
            if(s.scroll_held>=0&&arrow_image>0){
                const auto pulse=arrow_pulse();
                const float l=nx(64.f+(specials_shell::scroll_left+4.5f)*.5f),r=nx(64.f+(specials_shell::scroll_right-4.5f)*.5f);
                const float top=(specials_shell::scroll_top+5.f)/1.5f,bottom=(specials_shell::scroll_bottom-5.f)/1.5f,high=11.f;
                const auto ink=[&](int held){return s.scroll_held&held?0xF3F3F4FFu:(colors[1]&~255u)|pulse;};
                p.quad(arrow_image,l,top,r,top+high,ink(0x1000));
                p.quad(arrow_image,l,bottom-high,r,bottom,ink(0x4000),true);
            }
            // Save and Load: one slot frame, drawn once a slot; the chosen
            // slot's near white, as the equipped slot's elsewhere (edge and
            // light are one colour in the themes).
            if(s.view==View::shell_save){
                constexpr float cut=save_shell::slot_image_bottom;
                constexpr float slot_uv[]={0,0,1,0,0,cut,1,cut};
                // The line over the first slot goes on under its frame.
                constexpr auto join=save_window(483,92.5f,490,99.8f);
                o->rect(o->context,nx(join.x0),join.y0,nx(join.x1)-nx(join.x0),join.y1-join.y0,colors[1]);
                for(int slot=0;slot<4;++slot){
                    const float y=save_shell::slot_step_overlay*float(slot);
                    const float q[]={left,y,right,y,left,y+448.f*cut,right,y+448.f*cut};
                    o->image_quad(o->context,images[0],q,slot_uv,slot==s.save_slot?0xF3F3F4FFu:colors[1]);
                }
            }
            // Bars must differ from their borders, which only Classic's light does.
            const uint32_t bar_ink=palette.light==palette.classic_edge?palette.icon:palette.light;
            for(const auto& b:s.help_bars)o->rect(o->context,nx(b.x0),b.y0,nx(b.x1)-nx(b.x0),b.y1-b.y0,(bar_ink<<8)|255u);
            // Native+ slot borders where the game's slot frames were hidden.
            // Centres come from the game's own grid layout; the selected
            // cell keeps only the native cursor.
            if(native_ring_image>0)for(const auto& mark:s.slot_marks){
                constexpr float half_w=gadget_shell::ring_x*.5f,half_h=gadget_shell::ring_y/1.5f;
                const float l=nx(mark.x-half_w),r=nx(mark.x+half_w),t=mark.y-half_h,b=mark.y+half_h;
                if(l<0||r>512||t<0||b>448)continue;
                const float q[]={l,t,r,t,l,b,r,b};
                o->image_quad(o->context,native_ring_image,q,uv,mark.equipped?0xF3F3F4FFu:(palette.slot<<8)|255u);
            }
            // Upscaled icons where the native icon sprite was hidden (dev.90).
            if(!s.icon_draws.empty()){
                std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
                for(const auto& d:s.icon_draws){
                    if(d.slot<0||d.slot>=icon_slots||hd_weapon_images[d.slot]<=0||hd_weapon_ids[d.slot]!=d.icon||hd_icon_frames[d.slot]!=d.frame)continue;
                    const float q[]={nx(d.x-d.hw),d.y-d.hh,nx(d.x+d.hw),d.y-d.hh,nx(d.x-d.hw),d.y+d.hh,nx(d.x+d.hw),d.y+d.hh};
                    const float cropped[]={0,d.v0,1,d.v0,0,d.v1,1,d.v1};
                    draw_icon(o,hd_weapon_images[d.slot],q,cropped,d.tint,d.outline);
                }
            }
        }
        if(editor){
            for(const auto& t:s.editor_texts){
                // The prompts at the right edge have less room than the English needs.
                const float prompt_room=(s.words&&t.x>390.f?std::min(t.maxw,58.f):t.maxw)*native_scale;
                uint32_t ink=(t.ink&0xFF)==1?((weapon_palettes[s.weapon_theme].light<<8)|255u):(t.ink&0xFF)==2?0x8A8A8AFFu:white;
                if(t.ink>>8)ink=(ink&~0xFFu)|(uint32_t(t.ink>>8)&0xFFu);
                if(t.kind==editor_prompt_circle)p.gadget_prompt(nx(t.x),t.y,prompt_room,ink,false,t.text,true);
                else if(t.kind==editor_prompt_equip||t.kind==editor_prompt_exit)p.gadget_prompt(nx(t.x),t.y,prompt_room,ink,t.kind==editor_prompt_exit,(bar_view(s.view)||(specials_view(s.view)&&t.kind==editor_prompt_equip))?t.text:std::string());
                else{
                    const float size=p.fitted(t.text,t.size,t.maxw*native_scale),half=p.width(t.text,size)*.5f;
                    p.equipment_label(nx(t.x)+(t.kind==3?half:t.kind==4?-half:0.f),t.y,size,ink,t.text);
                }
            }
            page_line(nx(quick_title_x+page_line_offset),quick_title_y,page_line_width*native_scale);
            if(bar_view(s.view)&&equipment_page_current(s.equipment_source))draw_port_rows(p,s,.75f*native_scale);
            const auto draw_description=[&](const DescriptionDraw& d,DescriptionScroll& scroll_state){
            if(d.on&&!d.text.empty()&&equipment_page_current(s.equipment_source)){
                // Panel units are the game's 512 x 448 picture; across, the
                // 4:3 picture sits at 64 + 0.75x as the HUD does.
                // HUD units (512 x 416) as on the equipment grids: across
                // 64 + 0.75x, down y * 448/416. d.x, d.y is the text window's
                // top left (the native anchor); it ends 3 short on the right.
                const auto X=[&](float px){return nx(64.f+.75f*px);};
                const auto Y=[&](float py){return py*hud_down();};
                const float l=X(d.x),r=X(d.x+d.w-3.f),top=Y(d.y),bottom=Y(d.y+d.h);
                const float pitch=Y(d.line),size=pitch*1.1f;
                const auto lines=p.wrap_game_text(d.text,size,r-l);
                const float total=pitch*static_cast<float>(lines.size()),cycle=total+3.f*pitch;
                const auto now=std::chrono::steady_clock::now();
                if(scroll_state.id!=d.id||scroll_state.text!=d.text)scroll_state={d.id,d.text,now};
                float y0=d.centre_y?(top+bottom-total)*.5f:top;
                const bool scroll=total+Y(4.f)>=bottom-top;
                if(scroll){
                    // Native speed: 3/16 px a frame at 60 frames a second,
                    // after a short hold so the first line can be read.
                    const float secs=std::chrono::duration<float>(now-scroll_state.start).count();
                    y0=top-std::fmod(std::max(0.f,secs-1.5f)*60.f*3.f/16.f,cycle);
                }
                const uint32_t base=menu_colour(white,p.theme);
                for(int copy=0;copy<(scroll?2:1);++copy){
                    int colour=0;float y=y0+copy*cycle;
                    for(const auto& line:lines){
                        const float lx=d.centre_x?(l+r)*.5f-p.game_line_width(line,size)*.5f:l;
                        p.game_line(lx,y,size,d.colours,base,colour,line,top,bottom);
                        y+=pitch;
                    }
                }
            }
            };
            if(s.view==View::items||help)draw_description(s.description,description_scroll);
            if(s.view==View::help_items)draw_description(s.paragraph,paragraph_scroll);
            // Help Log / Moves list rows at the game's own positions, cut
            // to the list column: selected in the theme's light colour.
            if(s.help_list.on&&equipment_page_current(s.equipment_source)){
                const auto& list=s.help_list;
                const auto& palette=weapon_palettes[s.weapon_theme];
                const uint32_t normal=menu_colour(white,p.theme),chosen=(palette.light<<8)|255u;
                const std::array<uint32_t,8> plain{};
                for(const auto& r:list.rows){
                    if(r.y+list.size<list.top||r.y-list.size>list.bottom)continue;
                    const uint32_t ink=r.state==1?chosen:r.state==2?0x707070FFu:r.state==3?((palette.light<<8)|0x80u):normal;
                    int colour=0;
                    float size=list.size,w=p.game_line_width(r.text,size);
                    if(const float room=146*native_scale;s.words&&w>room){const float k=std::max(.6f,room/w);size*=k;w*=k;}
                    p.game_line(nx(list.x)-w*.5f,r.y-size*.5f,size,plain,ink,colour,r.text,list.top,list.bottom);
                }
            }
            return;
        }
        p.equipment_label(nx(136),35.5f,20,white,s.title,100*native_scale);
        for(const auto& row:s.rows){
            constexpr float ys[]={78.f,222.5f,321.f};
            if(row.arg>=0&&row.arg<3)p.equipment_center(nx(164),ys[row.arg],20,white,row.label,142*native_scale);
        }
        openrac_play_status equipment_status{};
        if(equipment_page_current(gadgets.source)&&status_now(equipment_status)&&gadget_identity(gadgets,equipment_status)){
            if(gadget_name_original&&blank_text&&read_word(gadgets.object+0x250)==blank_text){
                p.equipment_label(nx(330),259.5f,20,white,gadget_name_rendered,165*native_scale);
                // Native DrawItemGrid updates the pointer on every selection
                // draw. Keep the capture for repeated presentation frames;
                // restore the original on page exit, disable or unload.
            }
            constexpr float centers[]={279.f,377.f};
            for(unsigned i=0;i<2;++i){
                const auto& label=gadgets.prompts[i];
                if(label.field&&read_word(label.field)==0&&label_shown(label.field-0x40))
                    p.gadget_prompt(nx(centers[i]),288.f,80.f*native_scale,white,i==0);
            }
        }
        return;
    }
    p.theme=s.weapon_theme;
    if(s.view==View::title_menu){
        const int n=static_cast<int>(s.rows.size());
        const float top=title_top(n),step=title_step(n),h=title_height(n);
        for(int i=0;i<n;++i){
            const bool chosen=i==s.cursor;const float y=top+step*i;
            p.default_row(px(title_left),y,pw(title_width),h,chosen);
            p.equipment_label(256,y+h*.5f,std::min(20.f,h*.6f),s.rows[i].kind==OPENRAC_UI_TEXT?dim:chosen?white:pale,s.rows[i].label,pw(title_width-34));
        }
        return;
    }
    if(s.view==View::question&&s.long_question&&!s.editor_texts.empty()){
        const float l=px(question_left),r=px(question_right),room=r-l-pw(44),half=question_row*.5f;
        const float low=s.editor_texts.front().y-half-13,most=160.f-question_step*float(std::max<size_t>(s.editor_texts.size(),2)-2);
        float size=18.f;auto lines=p.wrap_game_text(s.note,size,room);
        while(lines.size()*size*1.2f>most&&size>10.f){size-=.5f;lines=p.wrap_game_text(s.note,size,room);}
        const float pitch=size*1.2f,top=low-pitch*float(lines.size()),t=top-17;
        if(!s.title.empty())p.default_banner(px(151.4f),t-49,px(360.6f),t-4,s.title);
        p.default_panel(l,t,r-l,question_bottom-t);
        for(size_t i=0;i<lines.size();++i)p.equipment_center(256,top+(float(i)+.5f)*pitch,size,white,lines[i]);
        for(const auto& a:s.editor_texts){
            p.default_row(px(question_left+18),a.y-half,pw(question_right-question_left-36),question_row,false);
            p.gadget_prompt(px(a.x),a.y,pw(a.maxw),white,a.kind==editor_prompt_exit,a.text,a.kind==editor_prompt_circle);
        }
        return;
    }
    if(s.view==View::question){
        const float l=px(118),r=px(394),t=172,b=278;
        if(!s.title.empty())p.default_banner(px(151.4f),t-49,px(360.6f),t-4,s.title);
        p.default_panel(l,t,r-l,b-t);
        float size=18.f;auto lines=p.wrap_game_text(s.note,size,r-l-pw(36));
        while(lines.size()*size*1.15f>62.f&&size>10.f){size-=1.f;lines=p.wrap_game_text(s.note,size,r-l-pw(36));}
        // Lines of about the same length.
        for(float w=r-l-pw(36);lines.size()>1&&w>60;){w-=6;auto even=p.wrap_game_text(s.note,size,w);if(even.size()!=lines.size())break;lines=std::move(even);}
        const float pitch=size*1.15f;
        for(size_t i=0;i<lines.size();++i)p.equipment_center(256,212+(float(i)-float(lines.size()-1)*.5f)*pitch,size,white,lines[i]);
        for(const auto& a:s.editor_texts)p.gadget_prompt(px(a.x),a.y,pw(a.maxw),white,a.kind==editor_prompt_exit,a.text,a.kind==editor_prompt_circle);
        return;
    }
    if(s.view==View::pause_root && s.rows.size()==7){
        if(s.proto){
            for(size_t i=0;i<s.rows.size();++i){
                const float y=proto_top+proto_step*i;
                const bool selected=int(i)==s.cursor;
                p.proto_row(px(proto_left),y,pw(proto_width),proto_height,selected,i+1<s.rows.size()?proto_step-proto_height:0);
                p.equipment_label(256,y+proto_height*.44f,16,selected?0x143849FF:s.rows[i].kind==OPENRAC_UI_TEXT?dim:white,s.rows[i].label,pw(proto_width-28));
            }
            return;
        }
        if(s.native_layout){
            for(size_t i=0;i<s.rows.size();++i){
                const float y=native_top+native_step*i;
                const bool selected=int(i)==s.cursor;
                const float x=px(native_left),w=pw(native_width);
                const int id=menu_art[p.theme].native[selected];
                if(id>0&&o->size>=offsetof(openrac_overlay,image_quad)+sizeof(o->image_quad)&&o->image_quad){
                    const float xy[]={x,y,x+w,y,x,y+native_height,x+w,y+native_height};
                    constexpr float uv[]={0,0,1,0,0,1,1,1};
                    o->image_quad(o->context,id,xy,uv,0xFFFFFFFFu);
                }else p.panel(x,y,w,native_height,selected);
                p.equipment_label(x+w/2,y+native_height*.5f,17,s.rows[i].kind==OPENRAC_UI_TEXT?dim:white,s.rows[i].label,w-pw(28));
            }
            return;
        }
        p.default_banner(px(151.4f),18,px(360.6f),63,p.say("Paused"));
        for(size_t i=0;i<s.rows.size();++i){
            const bool chosen=int(i)==s.cursor;const float y=root_top+root_step*i;
            p.default_row(px(root_left),y,pw(root_width),root_height,chosen);
            p.equipment_label(256,y+root_height*.5f,17,s.rows[i].kind==OPENRAC_UI_TEXT?dim:chosen?white:pale,s.rows[i].label,pw(root_width-28));
        }
        plus_footer(p,px(76),388,px(436),"Resume");
        return;
    }
    if(s.view==View::options && !s.rows.empty() && (s.native_layout||(s.plus&&s.icon_draws.size()==s.rows.size()))) {
        // Default theme: the native Options screen, redrawn in the colourway.
        // Native+ uses it for Help and Specials, over its own bottom bar.
        const auto& art=default_art[p.theme];
        const auto& palette=weapon_palettes[p.theme];
        p.default_banner(px(151.4f),18,px(360.6f),63,p.say(s.title.empty()?"Options":s.title));
        p.default_panel(px(80.5f),70,pw(184.5f),312);
        p.default_panel(px(269),70,pw(155),312);
        const int n=static_cast<int>(s.rows.size());
        const float step=(default_rows_bottom-default_rows_top)/n,h=step*.8f;
        for(int i=0;i<n;++i){
            const bool chosen=i==s.cursor;const float y=default_rows_top+step*i;
            if(!p.quad(art.row[chosen],px(default_row_left),y,px(default_row_split),y+h))
                p.chamfer(px(default_row_left),y,pw(default_row_split-default_row_left),h,3,chosen?0x245B76FF:0x0A3349FF);
            p.quad(art.box[chosen],px(default_box_left),y,px(default_row_right),y+h);
            const float ih=h*.9f,iw=ih*512.f/(448.f*aspect),cx=px((default_box_left+default_row_right)*.5f);
            if(s.icon_draws.size()==size_t(n)){
                // Help and Specials: the game's own icon, upscaled, in its native colour.
                const auto& d=s.icon_draws[size_t(i)];
                std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);
                if(d.slot>=0&&d.slot<icon_slots&&hd_weapon_images[d.slot]>0&&hd_weapon_ids[d.slot]==d.icon&&hd_icon_frames[d.slot]==d.frame)
                    p.quad(hd_weapon_images[d.slot],cx-iw*.5f,y+(h-ih)*.5f,cx+iw*.5f,y+(h+ih)*.5f,d.tint);
            }else{
                const int icon=default_icons[size_t(native_menu::icon_for(s.rows[i].value.empty()?s.rows[i].label:s.rows[i].value))];
                p.quad(icon,cx-iw*.5f,y+(h-ih)*.5f,cx+iw*.5f,y+(h+ih)*.5f,chosen?0xFFFFFFFFu:(palette.icon<<8)|0xFFu);
            }
            p.equipment_label(px((default_row_left+default_row_split)*.5f),y+h*.5f,std::min(15.f,h*.62f),chosen?white:pale,p.say(s.rows[i].label),pw(default_row_split-default_row_left-14));
        }
        const auto& chosen=s.rows[std::clamp(s.cursor,0,n-1)];
        const float rx=px(281),rw=pw(131);
        p.wrapped(rx,90,13,white,p.say(chosen.full_label),rw,17,330);
        if(s.plus)plus_footer(p,px(80.5f),388,px(424),"Back");
        else p.gadget_prompt(px(384),362,pw(60),white,true);
        return;
    }
    if(s.view==View::options && !s.rows.empty()) {
        // Native+: Default's frames, a heading over each window and rows that
        // scroll for its extra entry.
        const float lx=px(80.5f),lw=pw(184.5f),rx=px(269),rw=pw(155);
        const float row_x=px(default_row_left),row_w=pw(default_row_right-default_row_left);
        p.default_banner(px(151.4f),18,px(360.6f),63,p.say("Options"));
        p.default_panel(lx,70,lw,312);p.default_panel(rx,70,rw,312);
        p.text(lx+pw(20),89,10,pale,p.say("GAME SETTINGS"),pw(static_cast<int>(s.rows.size())>11?105.f:144.5f));
        constexpr int visible_rows=11;
        const float step=263.f/visible_rows;
        const int first=std::clamp(s.cursor-visible_rows+1,0,std::max(0,static_cast<int>(s.rows.size())-visible_rows));
        const int end=std::min(static_cast<int>(s.rows.size()),first+visible_rows);
        for(int i=first;i<end;++i){
            const bool chosen=i==s.cursor;const float y=108+step*(i-first);
            p.default_row(row_x,y,row_w,step-2,chosen);
            p.equipment_label(row_x+row_w*.5f,y+(step-2)*.5f,14,chosen?white:pale,p.say(s.rows[i].label),row_w-pw(24));
        }
        if(static_cast<int>(s.rows.size())>visible_rows)p.text(lx+lw-pw(20),89,9,pale,std::to_string(first+1)+"-"+std::to_string(end)+" / "+std::to_string(s.rows.size()),pw(85),true);
        const auto& chosen=s.rows[std::clamp(s.cursor,0,static_cast<int>(s.rows.size())-1)];
        const float tx=rx+pw(16),tw=rw-pw(32);
        p.text(tx,88,14,white,p.say(chosen.label),tw);
        p.rect(tx,108,tw,1.2f,0x5894B4FF);
        p.wrapped(tx,120,13,pale,p.say(chosen.full_label),tw,17,300);
        plus_footer(p,px(80.5f),388,px(424),"Back");
        return;
    }
    if(s.view==View::hub && s.transparent && !s.asking) {
        // One SDK page provides controller input. Native+ owns the two-column
        // presentation. No additional top-level registrations or guest writes.
        constexpr const char* desc[][3]={
            {"Browse loaded mods", "Inspect their settings", "and version information."},
            {"Choose your font style", "and configure the custom", "menu renderer."},
            {"Configure Native+", "sorting, defaults and", "other preferences."},
            {"Inspect the active SDK,", "loaded mod count and", "renderer availability."},
            {"Learn the menu controls", "and current limitations.", ""},
            {"Return to the original", "game Options menu.", ""}
        };
        const float lx=px(88), lw=pw(166), rx=px(262), rw=pw(162);
        // The frames of the Options page.
        p.default_banner(px(151.4f),36,px(360.6f),81,"Native+");
        p.default_panel(lx,88,lw,226);p.default_panel(rx,88,rw,226);
        p.text(lx+pw(16),99,10,pale,p.say("MENU"),lw-pw(32));
        for(size_t i=0;i<s.rows.size();++i) {
            const bool chosen=static_cast<int>(i)==s.cursor;const float y=121+29.f*i;
            p.default_row(lx+pw(8),y,lw-pw(16),25,chosen);
            p.equipment_label(lx+lw*.5f,y+12.5f,14,chosen?white:pale,s.rows[i].label,lw-pw(36));
        }
        const int k=std::clamp(s.cursor,0,5);
        p.text(rx+pw(16),104,14,white,s.rows[k].label,rw-pw(32));
        p.rect(rx+pw(16),126,rw-pw(32),1.2f,0x5894B4FF);
        if(!s.words)for(int i=0;i<3;++i)p.text(rx+pw(16),138+18.f*i,12,pale,desc[k][i],rw-pw(32));
        else{
            std::string whole;
            for(const char* part:desc[k])if(*part)whole+=(whole.empty()?"":" ")+std::string(part);
            p.wrapped(rx+pw(16),138,12,pale,p.say(whole),rw-pw(32),18,300);
        }
        p.default_panel(px(88),324,pw(336),42);
        p.gadget_prompt(px(160),345,pw(110),white,false,"Select");
        p.gadget_prompt(px(352),345,pw(110),white,true,"Back");
        return;
    }
    if(s.view==View::camera||s.view==View::sound||s.view==View::controls||s.view==View::toggles){
        // Default and Native+: the native submenu layout, redrawn in the colourway.
        float l=103.7f,r=407.f;
        if(s.view==View::sound){l=101.f;r=409.6f;}
        else if(s.view==View::controls){l=139.5f;r=371.f;}
        else if(s.view==View::toggles){if(!s.note.empty()){}else if(s.help_desk){l=167.7f;r=343.f;}else{l=153.6f;r=357.f;}}
        default_popup(p,px(l),96.8f,px(r),298.7f,px(255.4f),pw(1.f),s.title);
        const int n=static_cast<int>(s.rows.size());
        const float h=n>3?13.5f:15.f;
        for(int i=0;i<n;++i){
            const auto& row=s.rows[i];const bool chosen=i==s.cursor;const auto ink=chosen?white:pale;
            const float cy=default_submenu_row(s.view,n,i);
            if(s.view==View::sound&&i<2){
                p.equipment_right(px(252),cy,h,ink,p.say(i?"Music volume":"Sound effects volume")+":",pw(252-l-10));
                const float fraction=std::clamp(float(std::atof(row.value.c_str()))/100.f,0.f,1.f);
                p.rect(px(262.4f),cy-8.5f,pw(112.6f),17,0x3A4A55C0);
                p.rect(px(262.4f),cy-8.5f,pw(112.6f)*fraction,17,0x6FB0DAFF);
                continue;
            }
            std::string line=p.say(row.label)+": "+row.value;
            if(s.view==View::camera){
                static const char* const speeds[]={"Slow","Medium","Fast"};
                line=i==0?"Up/Down movement":i==1?"Left/Right movement":"Change camera rotation speed";
                line=p.say(line)+": "+p.say(i<2?(row.value=="Inverted"?"Reversed":"Normal"):speeds[std::clamp(row.value.empty()?1:row.value[0]-'1',0,2)]);
            }else if(s.view==View::sound)line=p.say("Toggle stereo/mono")+": "+words::upper(p.say(row.value));
            else line=p.say(row.label)+": "+words::lower(p.say(row.value));
            p.equipment_center(256,cy,h,ink,line,pw(r-l-20));
        }
        // Progressive Scan says how to move the picture and has one hint.
        if(!s.note.empty()){
            const auto lines=p.wrap_game_text(s.note,15,pw(220));
            for(size_t i=0;i<lines.size();++i)p.equipment_center(256,235+17.f*i,15,pale,lines[i]);
            p.gadget_prompt(256,355,pw(110),white,true);
            return;
        }
        p.gadget_prompt(256,341,pw(110),white,false,"Toggle");
        p.gadget_prompt(256,369,pw(110),white,true);
        return;
    }
    // The same pop-up as the Camera page, with pointed rows.
    constexpr float bodyX=88, bodyW=336;
    default_popup(p,px(bodyX),96.8f,px(bodyX+bodyW),300.5f,256,pw(1.f),s.view==View::list?p.say("Mods"):s.title);
    const float left=px(bodyX+10), right=px(bodyX+bodyW-10);
    const float inner=pw(bodyW-20);
    // One line over the rows, clear of the body's cut corners.
    p.text(left+pw(8),112,12,white,p.say(s.view==View::list?"Installed mods":s.view==View::detail?"Mod settings":""),inner*.4f);
    const bool alone=s.view!=View::list&&s.view!=View::detail;
    p.text(alone?left+pw(8):right-pw(8),113,11,pale,s.hint,alone?inner-pw(16):inner*.55f,!alone);
    p.rect(left,132,inner,1.2f,0x5894B4FF);
    if(s.asking){
        const std::string question=p.say("Reset mod browser and font preferences?");
        p.center(256,192,p.fitted(question,14,inner-pw(20)),white,question);
        p.center(256,218,11,pale,OPENRAC_UI_CROSS " "+p.say("Yes")+"   " OPENRAC_UI_TRIANGLE " "+p.say("No"));
    }else{
        const float step=std::min(24.f,146.f/std::max<size_t>(1,s.rows.size()));
        const float h=std::min(13.f,step-4.f);
        for(size_t i=0;i<s.rows.size();++i){
            const auto& r=s.rows[i];float y=140+step*i;
            bool selected=static_cast<int>(i)==s.cursor&&r.kind!=OPENRAC_UI_TEXT;
            p.default_row(left,y,inner,step-2,selected);
            std::string val=r.value;
            if(r.kind==OPENRAC_UI_CHOICE&&r.action!=Action::custom_colour&&r.action!=Action::mod_setting)val=p.say(r.action==Action::font?font_styles[r.choice!=0]:r.action==Action::typeface?typefaces[std::min(r.choice,2u)]:r.action==Action::weapon_theme?weapon_theme_names[std::min(r.choice,uint32_t(theme_count-1))]:r.action==Action::pause_style?pause_styles[std::min(r.choice,2u)]:switches[r.choice!=0]);
            std::string label=r.full_label.empty()?r.label:r.full_label;
            const float labelSpace=val.empty()?inner-14:inner*0.60f-10;
            const float valueSpace=inner*0.40f-10;
            const auto ink=selected?white:pale;
            const float inset=pw(12),text_y=y+(step-2-h)/2;
            p.text(left+inset,text_y,h,ink,label,labelSpace-(inset-6));
            if(r.action==Action::custom_colour){
                // Each bar shows the colour its channel would give; plain
                // rectangles, as Paint::rect would recolour them.
                const auto bar=slider_span;
                const float x0=px(bar.left),span=pw(bar.right-bar.left),top=y+(step-2)*.27f,high=(step-2)*.46f;
                const auto plain=[&](float x,float ry,float w,float rh,uint32_t rgb){o->rect(o->context,x,ry,w,rh,(rgb<<8)|255u);};
                constexpr int parts=32;
                plain(x0-1,top-1,span+2,high+2,0x101214);
                for(int k=0;k<parts;++k)plain(x0+span*k/parts,top,span/parts,high,with_channel(s.custom_rgb,r.arg,k*255/(parts-1)));
                const float mark=x0+span*custom_channel(s.custom_rgb,r.arg)/255.f;
                plain(mark-2,top-2,4,high+4,0x101214);plain(mark-1,top-1.5f,2,high+3,0xFFFFFF);
            }else if(r.action==Action::weapon_theme&&int(r.choice)==custom_theme){
                // The colour in use, beside its name.
                const float x=right-inset-p.width(val,h)-pw(20),top=y+(step-2)*.25f,high=(step-2)*.5f;
                o->rect(o->context,x-1,top-1,pw(14)+2,high+2,0x101214FF);
                o->rect(o->context,x,top,pw(14),high,(weapon_palettes[custom_theme].edge<<8)|255u);
            }
            if(!val.empty())p.text(right-inset,text_y,h,white,val,valueSpace-(inset-6),true);
        }
    }
    const bool on_setting=s.view==View::detail&&s.cursor>=0&&size_t(s.cursor)<s.rows.size()&&s.rows[size_t(s.cursor)].action==Action::mod_setting;
    const bool change=s.view==View::preferences||s.view==View::appearance||on_setting;
    p.gadget_prompt(256,343.5f,pw(110),white,false,s.asking?"Yes":change?"Change":"Select");
    p.gadget_prompt(256,371.5f,pw(110),white,true,s.asking?"No":"Back");
}


}
extern "C" {
OPENRAC_MOD_DEFINE(id,version)
OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* a, openrac_mod* m) {
    api=a; self=m;hud_state={};hud_now={};hud_status.clear();hud_overlay=false;first_draw={};armour_vendor={};armour_vendor_status.clear();shop={};shop_status.clear();original_version_colour=nullptr;station={};station_status.clear();station_service=nullptr;lent_price_at=0;page_looks={};reset_pointer_input();weapons={};weapons_sample.clear();weapons_probe_sample.clear();weapon_shell_status.clear();gadgets={};gadget_sample.clear();gadget_rejection.clear();
    if(safe(a->game)!="rac2" || (safe(a->version)!="ntsc"&&safe(a->version)!="ntsc2"&&safe(a->version)!="pal")) {a->fail(m,(std::string("Native+ ")+version+" is for RAC2 NTSC-U v1.01 and v2.00 and PAL").c_str()); return 1;}
    pal_disc=safe(a->version)=="pal";
    disc=pal_disc?&pal::layout:safe(a->version)=="ntsc2"?&ntsc2::layout:&ntsc_layout;
    if(a->api_minor<42) {a->fail(m,"Native+ requires SDK interface 1.42"); return 1;}
    page_visible=false; asking=false; hub_session=false; direct_session=false; separate_session=config_session=virtual_selected=config_pending=expanded_parent=pad_armed=up_to_virtual=false;config_age=parent_age=0;last_held=blocked_pad=0;options_list=options_source=mods_index=options_table=options_count=0;observed_pages.clear();observed_level=-1;options_level=-1;validated_options_table=0;validated_options_level=-1;root_active=false;root_source=root_object=0;root_sample.clear();root_rejection.clear();camera_active=false;camera_source=0;sound_active=false;sound_source=0;controls_active=false;controls_source=0;controls_sample.clear();toggles_active=false;toggles_source=0;tab_active=false;tab_index=-1;tab_source=tab_list=tab_count=0;tab_status.clear();submenu_cursor_addr=0;submenu_rows=0;options_active=false;options_panels.clear();options_status.clear(); view=View::list; native_hidden=false; native_font_active=false; font_probe={}; font_status.clear(); font_faulted=false;native_panel_active=false; owned_source=0; last_probe_source=0; last_probe_status.clear(); hidden_panels.clear();
    pause_shared=false;handoff={};port_rows_taken=port_rows_refused=0;pending_settings.clear();setting_refused.clear();
    page=a->ui_page(m,OPENRAC_UI_OWN_BACK,event,nullptr);
    if(page<0) {a->fail(m,"No native UI page available"); return 1;}
    const int title=a->ui_main_item(m,OPENRAC_UI_OPTIONS,"Mods",page);
    // The list comes with the row. Without it Native+ asks for a row of its own.
    pause_list_taken=port_menus::take_pause_list(a,m,page);
    const int pause=pause_list_taken?OPENRAC_HOOK_OK:a->ui_pause_item(m,"Mods",page);
    pause_registered=pause==OPENRAC_HOOK_OK;
    if(!pause_registered)log(OPENRAC_LOG_WARN,"Native+ has no row in the pause menu's Options: another mod loaded first and has it. The themes still work; Native+'s settings are in the title menu and the launcher");
    if(title!=OPENRAC_HOOK_OK && pause!=OPENRAC_HOOK_OK) {a->fail(m,"No native menu entry available"); return 1;}
    log(OPENRAC_LOG_INFO,std::string("Native+ ")+version+": title="+std::to_string(title)+" pause="+std::to_string(pause)+(pause_list_taken?" (the mods' list)":""));
    pad_registered=a->on_pad && a->on_pad(m,options_pad,nullptr)==OPENRAC_HOOK_OK;
    log(OPENRAC_LOG_INFO,"Native+ virtual Options: pad="+std::to_string(pad_registered));
    // An OpenRAC without the title screen's phase refuses it.
    title_page=title_sync=false;title_list={};question={};
    constexpr uint32_t hud_phases=OPENRAC_OVERLAY_PLAYING|OPENRAC_OVERLAY_SCENE|OPENRAC_OVERLAY_UNDER_HUD;
    title_overlay=title_phase&&a->on_overlay_phases(m,draw,nullptr,OPENRAC_OVERLAY_MENU|title_phase|hud_phases)==OPENRAC_HOOK_OK;
    hud_overlay=title_overlay||a->on_overlay_phases(m,draw,nullptr,OPENRAC_OVERLAY_MENU|hud_phases)==OPENRAC_HOOK_OK;
    overlay_registered=hud_overlay||a->on_overlay_phases(m,draw,nullptr,OPENRAC_OVERLAY_MENU)==OPENRAC_HOOK_OK;
    log(OPENRAC_LOG_INFO,std::string("Native+ title screen menus: ")+(title_overlay?"available":"not available"));
    frame_registered=a->on_frame && a->on_frame(m,[](void*){
        give_back_price();
        if(sync_words()){render();if(page_visible)publish();}
        sync_options();
        sync_armour_vendor();
        sync_shop();
        sync_hud();
        settle_page_line();
        preload_runtime_icons();
        if(hidden_panels.empty())return;
        openrac_play_status status{};
        const auto state=relocate(0x001F2840u);
        if(!page_visible||!status_now(status)||status.phase!=OPENRAC_PLAY_MENU||status.loads!=hidden_loads||
            !guest_range(state,0x1c)||read_word(state+0x14)!=owned_source||
            (read_word(state+0x18)&&read_word(state+0x18)!=owned_source)) {
            restore_panels();
            std::lock_guard<std::mutex> lock(snapshot_mutex);snapshot.visible=false;snapshot.transparent=false;snapshot.native_font=false;
        }
    },nullptr)==OPENRAC_HOOK_OK;
    log(OPENRAC_LOG_INFO,std::string("Native+ OpenRAC menus: rows ")+(port_menus::has_rows(a)?"available":"not available")+", mod settings "+(port_menus::has_settings(a)?"can be changed":"read-only"));
    log(OPENRAC_LOG_INFO,"Native+ probe registration: frame="+std::to_string(frame_registered)+" overlay="+std::to_string(overlay_registered));
    if(!overlay_registered) log(OPENRAC_LOG_WARN,"Custom renderer unavailable; using native page");
    if(overlay_registered) {
        read_pause_theme();create_equipment_art();start_window_art();
        native_ring_image=make_native_ring();arrow_image=make_arrow_image();station_image=make_station_image();
        chamfer_image=make_chamfer_image();
        create_hud_art();
        for(int i=0;i<custom_theme;++i)make_menu_art(i);
        create_default_art();
        {std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);clear_runtime_icons();}
        reset_hd_grid();hd_weapon_icons=false;
        log(OPENRAC_LOG_INFO,std::string("Native+ runtime weapon icons: gameplay preload; persistent mask cache; Glawks Adaptive v3 default; filled; PLKSR ")+(plksr_available()?"built in (worker thread)":"not built in; xBRZ Detail")+"; xBRZ/native fallback");
        log(OPENRAC_LOG_INFO,std::string("Native+ Classic weapon masks: ")+(classic_ready()?"ready":"unavailable; native fallback"));
        font_images[0]=create_font(npfonts::oxanium);font_images[1]=create_font(npfonts::rajdhani);
        log(OPENRAC_LOG_INFO,"Native+ font textures: Oxanium="+std::to_string(font_images[0])+" Rajdhani="+std::to_string(font_images[1])+" (negative = Pixel fallback)");
    }
    original_text_lookup=nullptr;blank_text=0;weapon_exit_replaced=false;gadget_name_original=0;gadget_name_rendered.clear();
    if(frame_registered&&overlay_registered&&a->hook&&a->guest_text){
        blank_text=a->guest_text(m," ");
        if(blank_text){void* previous=nullptr;
            const int result=a->hook(m,"Text_ById","i32(i32)",reinterpret_cast<void*>(&equipment_text_lookup),&previous);
            if(result==OPENRAC_HOOK_OK&&previous)original_text_lookup=reinterpret_cast<TextLookup>(previous);
            else blank_text=0;
            log(OPENRAC_LOG_INFO,"Native+ equipment text hook: "+std::to_string(result));
        }
    }
    if(!original_text_lookup)log(OPENRAC_LOG_WARN,"Native+ equipment text hook unavailable; dynamic name and Weapons Exit remain native");
    original_item_colors=nullptr;
    if(frame_registered&&overlay_registered&&a->hook){
        void* previous=nullptr;
        const int result=a->hook(m,"Item_Colors","void(i32,u32,u32,u32)",reinterpret_cast<void*>(&equipment_item_colors),&previous);
        if(result==OPENRAC_HOOK_OK&&previous)original_item_colors=reinterpret_cast<ItemColors>(previous);
        log(OPENRAC_LOG_INFO,"Native+ Weapons item colour hook: "+std::to_string(result));
    }
    // The vendors' lists ask it for each icon, after their dark blue box.
    if(original_text_lookup&&a->hook_entry&&a->hook_entry("Item_VersionColor","u32(i32)")){
        void* previous=nullptr;
        if(a->hook(m,"Item_VersionColor","u32(i32)",reinterpret_cast<void*>(&vendor_version_colour),&previous)==OPENRAC_HOOK_OK&&previous)
            original_version_colour=reinterpret_cast<VersionColour>(previous);
    }
    // Resolve only, do not call native drawing functions outside their render pass.
    if(a->function) for(const char* name:{"func_0027F538","func_0027F5B8","func_00336320","func_0033C738"})
        log(OPENRAC_LOG_INFO,std::string("Native+ symbol ")+name+(a->function(name)?" available":" unavailable"));
    if(a->on_mods_loaded) a->on_mods_loaded(m,[](void*){find_weapon_framework();find_station_service();find_endgame();refresh();render();},nullptr);
    if(a->on_settings){
        const int result=a->on_settings(m,[](void*){
            read_pause_theme();
            const int previous=weapon_theme_index,old_opacity=weapon_panel_opacity;
            read_weapon_style();
            log(OPENRAC_LOG_INFO,"Native+ external settings: Weapons theme "+std::to_string(previous)+" -> "+std::to_string(weapon_theme_index)+" opacity "+std::to_string(old_opacity)+" -> "+std::to_string(weapon_panel_opacity));
            // Layout switches remain load-time; only refresh the appearance controls.
            if(page_visible&&!asking){if(view==View::appearance)render();publish();}
        },nullptr);
        log(OPENRAC_LOG_INFO,"Native+ settings notification registration: "+std::to_string(result));
    }
    // Build initial content even before SHOW; loaded-mod enumeration refreshed on open.
    read_prefs(); refresh(); render(); return 0;
}
OPENRAC_MOD_EXPORT void openrac_mod_unload() {
    if(!api||!self)return;
    give_back_price();leave_hud();release_hud_art();release_first_draw();leave_station();leave_armour_vendor();leave_shop();restore_options();restore_panels();stop_window_art();
    if(api->overlay_image_destroy){for(int image:{font_images[0],font_images[1]})if(image>0)api->overlay_image_destroy(self,image);}
    {std::lock_guard<std::mutex> icon_lock(runtime_icons_mutex);clear_runtime_icons();plksr_net.reset();}
    reset_hd_grid();hd_weapon_icons=false;
    release_equipment_art();
    if(native_ring_image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,native_ring_image);
    if(arrow_image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,arrow_image);
    if(chamfer_image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,chamfer_image);
    if(station_image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,station_image);
    station_image=native_ring_image=arrow_image=chamfer_image=-1;
    for(auto& art:default_art)release_default_art(art);
    for(auto& image:default_icons){if(image>0&&api->overlay_image_destroy)api->overlay_image_destroy(self,image);image=0;}
    for(auto& art:menu_art)release_menu_art(art);
    custom_menu_art=custom_default_art=no_art;
    native_hidden=false;font_images[0]=font_images[1]=-1;
}
}
