// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#include <cassert>
#include <iostream>
#include <map>
#include <cstring>
#include <sys/mman.h>
#include "../src/mod.cpp"
#include "runtime_icon_fixture.hpp"
#ifdef NATIVEPLUS_WITH_PLKSR
// The tiny test network instead of the real weights.
#include "plksr_fixture.hpp"
bool nativeplus_plksr_weights(const unsigned char** data,std::size_t* size){*data=plksr_fixture::weights;*size=sizeof plksr_fixture::weights;return true;}
#endif
static std::string icon_test_root,icon_cache_root;
static std::vector<std::string> logs;
static int mod_total=20, title_result=0,pause_result=0, back_count=0, confirms=0;
static bool sort_pref=false,default_pref=true, renderer_pref=true, transparency_pref=false;
static openrac_input input_state{};
static bool hd_pref=false; static bool custom_shell_pref=false; static bool extra_pref=false;static void(*pad_cb)(void*,int,uint8_t*,int)=nullptr;
static uint16_t press(uint16_t held){uint16_t raw=~held;uint8_t bytes[2]={uint8_t(raw),uint8_t(raw>>8)};pad_cb(nullptr,0,bytes,2);return uint16_t(~(uint16_t(bytes[0])|(uint16_t(bytes[1])<<8)));}
static uint16_t stick(uint8_t y,uint16_t held=0){uint16_t raw=~held;uint8_t bytes[6]={uint8_t(raw),uint8_t(raw>>8),128,128,128,y};pad_cb(nullptr,0,bytes,6);assert(bytes[5]==128);return uint16_t(~(uint16_t(bytes[0])|(uint16_t(bytes[1])<<8)));}
static bool hub_pref=false,hover_pref=true;static int hover_sounds=0; static bool font_pref=false; static int level_now=1; static uint32_t loads_now=0;
static std::string theme_pref="default";
static bool hud_pref=false,hud_edges_pref=true;
static int64_t custom_pref[3]={80,215,160};static int custom_saves=0;
static std::map<int,size_t> live_images;static size_t live_bytes=0,peak_bytes=0,peak_images=0;
static void(*settings_cb)(void*); static int64_t weapon_theme_pref=0, weapon_opacity_pref=91; static int64_t typeface_pref=0,upscaler_pref=0; static int next_image=1, image_calls=0, hide_on=0, hide_off=0; static void(*frame_cb)(void*); // Sparse 4 GB reservation mirrors OpenRAC's guest address offsets; only touched pages consume RAM.
static uint8_t* ram=static_cast<uint8_t*>(mmap(nullptr,0x100000000ULL,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0)); static constexpr uint32_t state_addr=0x001F2840, game_addr=0x001A8BB0, source_addr=0x002856e0, widget_a=0x00290000, widget_b=0x00291000; static void put(uint32_t a,uint32_t v){std::memcpy(ram+a,&v,4);} static uint32_t get(uint32_t a){uint32_t v;std::memcpy(&v,ram+a,4);return v;} static bool saw_alpha=false;
static int default_banner_draws=0, default_icon_draws=0, wash_rects=0;
static bool tint_pref=true; static uint32_t blend_now=0; static int ring_draws=0, equipped_rings=0;
static int current_cursor=0,phase=OPENRAC_PLAY_MENU,drawn_rects=0;
static std::vector<std::string> drawn_text;
static bool check_prompt_bounds=false; static bool capture_ink=false; static float ink_top=448,ink_bottom=0; static float first_ink_top=448; static float prompt_left=0,prompt_right=512;
static int button_scheme=OPENRAC_BUTTONS_KEYS; static bool remapped=false; static bool long_binding=false;
static float aspect=16.f/9.f;
static bool checking_extent=false, checking_native_body=false;
static bool checking_slot_margins=false; static int margin_calls=0;
static openrac_overlay_fn overlay_callback;
static TextLookup lookup_cb=nullptr;
static ItemColors item_colors_cb=nullptr;
static VersionColour version_colour_cb=nullptr;
static uint32_t fake_icon_color=0x80F0F0B0u, fake_xp1=0x55F0C070u, fake_xp2=0x55F0C070u;
static int(*framework_swaps)()=nullptr; // Custom Weapon Framework's hook, inside ours: gives the cell drawn another item
static void fake_item_colors(int32_t,uint32_t a,uint32_t b,uint32_t c){if(framework_swaps)framework_swaps();put(a,fake_xp1);put(b,fake_xp2);put(c,fake_icon_color);}
// Item_Colors as the game calls it: a mod loaded after Native+ (NG++, Platinum
// Weapons) runs its hook round Native+'s and changes the icon's RGB alone.
static uint32_t later_mod_rgb=0;static int stack_depth=0,colours_asked=0;
static void all_item_colors(int32_t item,uint32_t a,uint32_t b,uint32_t c){++colours_asked;item_colors_cb(item,a,b,c);if(later_mod_rgb)put(c,(get(c)&0xff000000u)|later_mod_rgb);}
static uint32_t drawn_shadow=0;
static std::array<uint32_t,4> drawn_gadget_colors{};
static constexpr uint32_t fake_blank=0xE0100040, fake_exit=0x00515200, fake_equip=0x00515100, fake_swing=0x00515000, fake_boot=0x00516100;
static int32_t(*extra_lookup)(int32_t)=nullptr;static bool extra_lookup2=false;
static int32_t fake_lookup(int32_t text_id){if(extra_lookup){if(extra_lookup2&&text_id==0x31FE){std::memcpy(ram+0x00630800,"Specials Menu",14);return 0x00630800;}if(const auto r=extra_lookup(text_id))return r;}if(text_id>=0x3100&&text_id<0x3118)return 0x00610000+(text_id-0x3100)*128;switch(text_id){case 0x2d4f:return fake_exit;case 0x2d5b:return fake_equip;case 0x3010:return fake_swing;case 0x3011:return fake_boot;case 0x3012:return 0x00516200;case 0x3200:return 0x00611000;default:return 0;}}

// Every mod's hook, as api->function gives it: a mod loaded after Native+ renames one text.
static int32_t later_mod_text=0;
static int32_t all_texts(int32_t id){const auto text=lookup_cb(id);if(!text&&id==0x7F10){std::strcpy(reinterpret_cast<char*>(ram+0xE02E40B0u),"Shock Blaster");return int32_t(0xE02E40B0u);}return later_mod_text&&id==later_mod_text?0xE0110F80:text;}
static std::string title_now;
static std::vector<std::string> labels, footer_now;
static openrac_ui_fn callback;
static void fire(uint32_t k,int i=-1,int v=0,uint32_t tag=0){openrac_ui_event e{};e.kind=k;e.item=i;e.value=v;e.tag=tag;callback(nullptr,0,&e);}
static int find_row(const std::string& name){auto i=std::find(labels.begin(),labels.end(),name);assert(i!=labels.end());return int(i-labels.begin());}
static std::vector<uint32_t> skin_tints;
// Custom Weapon Framework's service, as 0.63.0 offers it.
static orw_menu_page framework_now{};static int framework_claim=0,framework_claims=0;static uint32_t framework_size=sizeof(orw_service_v1);
static uint32_t framework_hand=0;
static int fake_service_find(openrac_mod*,const char* name,uint32_t version,openrac_service* out){
 static orw_service_v1 table{};
 if(strcmp(name,ORW_SERVICE_NAME)||version!=1)return -1;
 table.size=framework_size;
 table.menu_page=[](orw_menu_page* page){const auto size=page->size;*page=framework_now;page->size=size;return int32_t(ORW_OK);};
 table.info=[](uint32_t weapon,orw_weapon_info* info){info->in_hand=weapon==framework_hand;return int32_t(ORW_OK);};
 table.claim_page_label=[](int32_t on){framework_claim=on;++framework_claims;return int32_t(ORW_OK);};
 out->table=&table;out->version=1;return OPENRAC_OK;}
// OpenRAC's menu rows and mod settings, as its pull request 1533 offers them.
static uint32_t rows_owner=0;static int take_calls=0,take_result=0,port_first=0,port_total=0;
struct FakeRow{std::string label,value;uint32_t flags;int kind=1;};
static std::vector<FakeRow> port_rows_now;static bool port_menu_shown=true;
struct FakeSetting{std::string key,name,value;uint32_t type,flags;double min,max,step;std::string fallback;std::vector<std::string> choices;};
static std::vector<FakeSetting> fake_settings;static std::vector<std::string> settings_set;static bool settings_refuse=false;
static void add_port_menus(openrac_api& a){
 a.size=sizeof a;
 a.menu_rows_take=[](openrac_mod*,uint32_t menus){++take_calls;if(menus&&take_result)return take_result;rows_owner=menus;return 0;};
 a.menu_view=[](openrac_mod*,int menu,openrac_menu_view* v){assert(v->size==sizeof *v);if(!port_menu_shown||uint32_t(menu)!=rows_owner)return -1;v->rows=int(port_rows_now.size());v->first=port_first;v->total=port_total;v->title=v->question="";return 0;};
 a.menu_row=[](openrac_mod*,int menu,int i,openrac_menu_row* r){assert(r->size==sizeof *r&&uint32_t(menu)==rows_owner);if(i<0||size_t(i)>=port_rows_now.size())return -1;
  const auto& f=port_rows_now[size_t(i)];const float across=std::min(1.f,(4.f/3.f)/aspect);
  r->kind=f.kind;r->flags=f.flags;r->item=i;r->label=f.label.c_str();r->value=f.value.c_str();r->x=256.f-170.f*across;r->width=340.f*across;r->y=116.3f+24.f*i;r->height=17.2f;return 0;};
 a.mod_setting=[](int,int n,openrac_mod_setting* s){if(n<0||size_t(n)>=fake_settings.size())return -1;const auto& f=fake_settings[size_t(n)];s->key=f.key.c_str();s->name=f.name.c_str();s->value=s->shown=f.value.c_str();s->is_default=f.value==f.fallback;return 0;};
 a.mod_setting_info=[](openrac_mod*,int,int n,openrac_mod_setting_info* i){assert(i->size==sizeof *i);const auto& f=fake_settings.at(size_t(n));i->type=f.type;i->flags=f.flags;i->choices=uint32_t(f.choices.size());i->minimum=f.min;i->maximum=f.max;i->step=f.step;i->fallback=f.fallback.c_str();i->description=i->section="";return 0;};
 a.mod_setting_choice=[](openrac_mod*,int,int n,int c,const char** v,const char** name){const auto& f=fake_settings.at(size_t(n));if(size_t(c)>=f.choices.size())return -1;*v=*name=f.choices[size_t(c)].c_str();return 0;};
 a.mod_setting_set=[](openrac_mod*,int mod,const char* key,const char* value){if(settings_refuse)return -6;settings_set.push_back(std::to_string(mod)+":"+key+"="+value);for(auto& f:fake_settings)if(f.key==key&&(f.flags&OPENRAC_SETTING_LIVE))f.value=value;return 0;};
}
static void remove_port_menus(openrac_api& a){a.size=0;}
static bool refuse_title=false; // an OpenRAC without the title screen's phase
// A page opening as the game does it: the page before left (nothing current),
// the new one current but not entered, then entered and drawn, each before an
// on_frame. Its widgets must be hidden for that first draw, Native+'s picture
// ready in the on_frame after it, and memory as it was on an open page.
static int pages_opened=0;
static void opens_hidden(View view){
 constexpr size_t size=0x02000000;const auto page=get(state_addr+0x14),mode=get(game_addr);
 assert(snapshot.visible&&snapshot.view==view);
 std::vector<uint8_t> open(ram,ram+size);
 put(state_addr+0x18,page);put(state_addr+0x14,0);put(state_addr+4,0);frame_cb(nullptr);assert(!snapshot.visible&&!first_draw.source);
 put(state_addr+0x18,0);put(state_addr+0x14,page);frame_cb(nullptr);
 unsigned shown=0,widgets=0;
 const auto count=[&]{shown=widgets=0;for(unsigned i=0;i<14;++i){const auto w=get(page+0xEC+4*i);if(!w||!get(w+4))continue;++widgets;if(!(get(w+0x10)&4u)&&!level_function(get(w),level_now,"func_002D8338"))++shown;}};
 count();assert(widgets&&!shown&&first_draw.source==page);
 put(state_addr+4,1);frame_cb(nullptr);assert(snapshot.visible&&snapshot.view==view&&!first_draw.source);
 frame_cb(nullptr);put(state_addr+4,[&]{uint32_t v;std::memcpy(&v,&open[state_addr+4],4);return v;}());
 for(size_t i=0;i<size;i+=4)if(std::memcmp(ram+i,&open[i],4)){std::fprintf(stderr,"view %d left %08zx: %08x, was %08x\n",int(view),i,get(uint32_t(i)),*reinterpret_cast<uint32_t*>(&open[i]));assert(false);}
 // Behind a message it is hidden too, and stays Native+'s when it comes back.
 put(game_addr,4);frame_cb(nullptr);count();assert(!shown);put(game_addr,mode);frame_cb(nullptr);assert(snapshot.view==view);
 // A page that stayed native is left alone the next time.
 page_looks.themed[page]=false;put(state_addr+4,0);frame_cb(nullptr);assert(!first_draw.source);put(state_addr+4,1);frame_cb(nullptr);assert(page_looks.themed[page]);
 frame_cb(nullptr);std::memcpy(ram+state_addr,&open[state_addr],0x1c);frame_cb(nullptr);
 ++pages_opened;
}
int main(){
 // The Proto link starts under its row and ends where the next row starts.
 {const auto plain=[](uint32_t c){return c;};
  assert(proto_menu::artwork(false,plain).size()==size_t(proto_menu::width)*proto_menu::row*4);
  const auto link=proto_menu::link(plain);assert(link.size()==size_t(proto_menu::link_width)*proto_menu::link_height*4);
  assert(link[4*(size_t(proto_menu::link_height-1)*proto_menu::link_width+90)+3]==255);
  // Nothing is left hanging in the notch of a row without a link.
  const auto row=proto_menu::artwork(false,plain);assert(row[4*(size_t(125)*proto_menu::width+150)+3]==0);
  // The popups' notch above the prompt box is filled.
  assert(specials_shell::popup(specials_shell::cheats_left).at(384,490)!=classic_weapons::clear);
  assert(help_shell::help_controller().at(384,486)!=classic_weapons::clear);}
 // Panels use one opacity, so the fill has no step inside the frame.
 {openrac_overlay so{};so.size=sizeof so;so.image_quad=[](void*,int,const float*,const float*,uint32_t c){skin_tints.push_back(c);};
  Paint sp{&so};sp.transparent=true;assert(sp.skin(1,10,10,100,100)&&skin_tints.size()==9);
  assert(std::all_of(skin_tints.begin(),skin_tints.end(),[](uint32_t c){return c==0xFFFFFFE8u;}));}
 assert(ram!=MAP_FAILED);
 runtime_fixture::Fixture fixture;icon_test_root=fixture.root.string();icon_cache_root=(fixture.root/"moddata").string();
 openrac_api a{}; openrac_mod m; a.api_minor=42;a.game="rac2";a.version="ntsc";
 a.on_pad=[](openrac_mod*,void(*fn)(void*,int,uint8_t*,int),void*){pad_cb=fn;return 0;};a.memory=ram;a.relocate_data=[](uint32_t addr){return addr;};a.function_at=[](uint32_t addr)->void*{if(addr==level_function_address(level_now,"func_002E5E58"))return reinterpret_cast<void*>(+[](int32_t sound,int32_t,uint32_t)->int32_t{assert(sound==3);return ++hover_sounds;});return (addr>=0x00300000&&addr<0x00400000)||addr==0x002CC6B0u||addr==0x002CD878u?reinterpret_cast<void*>(uintptr_t(addr)):nullptr;};a.function=[](const char* name)->void*{if(!strcmp(name,"func_0033C590"))return reinterpret_cast<void*>(uintptr_t(0x33c590));if(!strcmp(name,"func_0033C738"))return reinterpret_cast<void*>(uintptr_t(0x33c738));return nullptr;};a.on_frame=[](openrac_mod*,void(*fn)(void*),void*){frame_cb=fn;return 0;};
 put(game_addr,3);put(state_addr+4,1);put(state_addr+0x14,source_addr);put(source_addr+0xec,widget_a);put(source_addr+0xf0,widget_b);put(widget_a,0x33c590);put(widget_a+4,0x33c738);put(widget_a+0x10,1);put(widget_b,0x33c590);put(widget_b+4,0x33c738);put(widget_b+0x10,2);
 a.log=[](openrac_mod*,int,const char* msg){logs.emplace_back(msg);};a.fail=[](openrac_mod*,const char*){};
 a.button_label=[](openrac_mod*,uint32_t b,char* out,uint32_t size){assert(b==OPENRAC_PAD_CROSS||b==OPENRAC_PAD_TRIANGLE||b==OPENRAC_PAD_CIRCLE||b==OPENRAC_PAD_L1||b==OPENRAC_PAD_R1);if(b==OPENRAC_PAD_L1||b==OPENRAC_PAD_R1){const bool l=b==OPENRAC_PAD_L1;std::snprintf(out,size,"%s",button_scheme==OPENRAC_BUTTONS_KEYS?(l?"V":"Ctrl"):button_scheme==OPENRAC_BUTTONS_LETTERS?(l?"LB":"RB"):l?OPENRAC_UI_L1:OPENRAC_UI_R1);return button_scheme;}if(b==OPENRAC_PAD_CIRCLE){std::snprintf(out,size,"%s",button_scheme==OPENRAC_BUTTONS_KEYS?"E":button_scheme==OPENRAC_BUTTONS_LETTERS?"B":OPENRAC_UI_CIRCLE);return button_scheme;}const char* label=button_scheme==OPENRAC_BUTTONS_KEYS?(b==OPENRAC_PAD_CROSS?(remapped?"F":"ENTER"):(long_binding?"EXTRA LONG CUSTOM BINDING":"BACK SPACE")):button_scheme==OPENRAC_BUTTONS_LETTERS?(b==OPENRAC_PAD_CROSS?"A":"Y"):(b==OPENRAC_PAD_CROSS?OPENRAC_UI_CROSS:OPENRAC_UI_TRIANGLE);std::snprintf(out,size,"%s",label);return button_scheme;};
 a.setting_int=[](openrac_mod*,const char*k)->int64_t{for(int i=0;i<3;++i)if(!strcmp(k,custom_keys[i]))return custom_pref[i];return !strcmp(k,"weapons_icon_upscaler")?upscaler_pref:!strcmp(k,"weapon_theme_v2")?weapon_theme_pref:!strcmp(k,"weapon_panel_opacity")?weapon_opacity_pref:typeface_pref;};a.setting_set_int=[](openrac_mod*,const char*k,int64_t v){for(int i=0;i<3;++i)if(!strcmp(k,custom_keys[i])){custom_pref[i]=v;++custom_saves;return 0;}if(!strcmp(k,"weapon_theme_v2"))weapon_theme_pref=v;else typeface_pref=v;return 0;};
 a.setting_string=[](openrac_mod*,const char* k){assert(!strcmp(k,"pause_theme"));return theme_pref.c_str();};
 a.setting_set_string=[](openrac_mod*,const char* k,const char* v){assert(!strcmp(k,"pause_theme"));theme_pref=v;return 0;};
 a.on_settings=[](openrac_mod*,void(*fn)(void*),void*){settings_cb=fn;return 0;};
 a.setting_bool=[](openrac_mod*,const char*k){return int(!strcmp(k,"overhaul_hud")?hud_pref:!strcmp(k,"hud_edges")?hud_edges_pref:!strcmp(k,"hover_sound")?hover_pref:!strcmp(k,"equipment_native_tint")?tint_pref:!strcmp(k,"weapons_icon_outline")?true:!strcmp(k,"weapons_hd_icons")?hd_pref:!strcmp(k,"weapons_tinted_underlay_v2")?true:!strcmp(k,"custom_weapon_classic")?false:!strcmp(k,"custom_weapon_slots")?true:!strcmp(k,"custom_weapon_shift")?false:!strcmp(k,"weapons_custom_layout_v2")?custom_shell_pref:!strcmp(k,"extra_options")?extra_pref:!strcmp(k,"enhanced_hub")?hub_pref:!strcmp(k,"alphabetical")?sort_pref:!strcmp(k,"mark_defaults")?default_pref:!strcmp(k,"custom_renderer")?renderer_pref:!strcmp(k,"native_font_experiment")?font_pref:transparency_pref);};
 a.setting_set_bool=[](openrac_mod*,const char*k,int v){(!strcmp(k,"hover_sound")?hover_pref:!strcmp(k,"alphabetical")?sort_pref:!strcmp(k,"mark_defaults")?default_pref:!strcmp(k,"custom_renderer")?renderer_pref:!strcmp(k,"native_font_experiment")?font_pref:transparency_pref)=v;return 0;};
 a.mod_count=[](){return mod_total;};
 a.mod_entry=[](int i,openrac_mod_entry*e){static std::string name;name="Mod "+std::to_string(i);e->id=i==0?"rac2-native-plus":name.c_str();e->name=name.c_str();e->version="1.2.3";e->settings=19;return 0;};
 a.mod_setting=[](int,int n,openrac_mod_setting*s){static std::string name;name="Setting "+std::to_string(n);s->name=name.c_str();s->shown="On";s->is_default=1;return 0;};
 a.ui_page=[](openrac_mod*,uint32_t,openrac_ui_fn f,void*){callback=f;return 0;};
 a.ui_main_item=[](openrac_mod*,const char*,const char*,int){return title_result;};a.ui_pause_item=[](openrac_mod*,const char*,int){return pause_result;};
 a.ui_set=[](openrac_mod*,int,const openrac_ui_content*c){assert(c->item_count<=12);assert(strlen(c->title)<=47);title_now=c->title;footer_now.clear();for(unsigned i=0;i<c->footer_count;++i)footer_now.emplace_back(c->footer[i]);labels.clear();for(unsigned i=0;i<c->item_count;++i){assert(strlen(c->items[i].label)<=47);labels.emplace_back(c->items[i].label);}return 0;};
 a.ui_cursor=[](openrac_mod*,int,int i){if(i>=0)current_cursor=i;return current_cursor;};a.ui_open=[](openrac_mod*,int p){assert(p==-1);++back_count;return 0;};a.ui_confirm=[](openrac_mod*,int,const char*,uint32_t){++confirms;return 0;};
 a.overlay_image_create=[](openrac_mod*,const openrac_overlay_image* i){assert(i->rgba);if(i->width==256&&i->height==256){assert(i->rgba[3]==0);assert(i->rgba[(128*256+128)*4+3]==0);}if(i->width==128&&i->height==128){assert(i->rgba[3]==0);assert(i->rgba[(64*128+64)*4+3]==255);}const size_t bytes=size_t(i->width)*i->height*4;live_images[next_image]=bytes;live_bytes+=bytes;peak_bytes=std::max(peak_bytes,live_bytes);peak_images=std::max(peak_images,live_images.size());return next_image++;};
 a.overlay_image_destroy=[](openrac_mod*,int id){const auto it=live_images.find(id);if(it!=live_images.end()){live_bytes-=it->second;live_images.erase(it);}return 0;};
 a.hud_hide=[](openrac_mod*,int v){if(v)++hide_on;else ++hide_off;return 0;};
 a.data_dir=[](openrac_mod*){return icon_cache_root.c_str();};
 a.game_data_dir=[](openrac_mod*,const char* game,char* out,uint32_t size){assert(!strcmp(game,"rac2"));if(icon_test_root.size()+1>size)return 0;std::memcpy(out,icon_test_root.c_str(),icon_test_root.size()+1);return int(icon_test_root.size());};
 a.play_status=[](openrac_play_status*s){s->phase=phase;s->level=level_now;s->loads=loads_now;return 0;};
 a.guest_text=[](openrac_mod*,const char* str){assert(std::string(str)==" ");std::strcpy(reinterpret_cast<char*>(ram+fake_blank),str);return fake_blank;};
 a.on_overlay_phases=[](openrac_mod*,openrac_overlay_fn f,void*,uint32_t phases){if(refuse_title&&phases!=OPENRAC_OVERLAY_MENU)return -1;assert(phases==(refuse_title?OPENRAC_OVERLAY_MENU:31u));overlay_callback=f;return 0;};
 a.hook=[](openrac_mod*,const char* name,const char* sig,void* replacement,void** original){if(std::string(name)=="Item_Colors"){assert(std::string(sig)=="void(i32,u32,u32,u32)");item_colors_cb=reinterpret_cast<ItemColors>(replacement);*original=reinterpret_cast<void*>(&fake_item_colors);return OPENRAC_HOOK_OK;}if(std::string(name)=="Item_VersionColor"){assert(std::string(sig)=="u32(i32)");version_colour_cb=reinterpret_cast<VersionColour>(replacement);*original=reinterpret_cast<void*>(+[](int32_t kind)->uint32_t{return 0xF0F0B0u+uint32_t(kind);});return OPENRAC_HOOK_OK;}assert(std::string(name)=="Text_ById"&&std::string(sig)=="i32(i32)");lookup_cb=reinterpret_cast<TextLookup>(replacement);*original=reinterpret_cast<void*>(&fake_lookup);return OPENRAC_HOOK_OK;};
 a.hook_entry=[](const char* name,const char*)->void*{return !strcmp(name,"Item_VersionColor")?reinterpret_cast<void*>(1):nullptr;};
 openrac_overlay o{};o.size=sizeof o;o.phase=OPENRAC_OVERLAY_MENU;
 o.rect=[](void*,float x,float y,float w,float h,uint32_t){if(blend_now!=0)++wash_rects;assert(x>=0&&y>=0&&x+w<=512&&y+h<=448);if(checking_native_body){assert(!(x<390&&x+w>122&&y<280&&y+h>108));}if(checking_extent) { assert(!(y<43||y+h>403)); } ++drawn_rects;};
 o.set_blend=[](void*,uint32_t b){if(b>OPENRAC_OVERLAY_BLEND_SUBTRACT)return 0;blend_now=b;return 1;};
 o.image_quad=[](void*,int id,const float* xy,const float* uv,uint32_t c){assert(id>0);for(const auto& a:default_art)if(id==a.banner)++default_banner_draws;if(std::find(default_icons.begin(),default_icons.end(),id)!=default_icons.end())++default_icon_draws;if(id==native_ring_image){++ring_draws;if(c==0xF3F3F4FFu)++equipped_rings;}if(!(blend_now==OPENRAC_OVERLAY_BLEND_ALPHA))assert(!"overlay art drawn while a wash blend is active");for(size_t i=0;i<gadget_images.size();++i)if(id==gadget_images[i])drawn_gadget_colors[i]=c;if(id==classic_images[3])drawn_shadow=c;if(checking_slot_margins&&id==classic_images[5]){++margin_calls;const int col=int(std::lround((uv[0]*1649.f-269.f)/129.8f)),row=int(std::lround((uv[1]*928.f-124.f)/104.9f));assert(col>=0&&col<4&&row>=0&&row<6&&row*4+col!=snapshot.cursor);}if(capture_ink){if(first_ink_top==448)first_ink_top=xy[1];ink_top=std::min(ink_top,xy[1]);ink_bottom=std::max(ink_bottom,xy[5]);}if(check_prompt_bounds){assert(xy[0]>=prompt_left-.01f&&xy[2]<=prompt_right+.01f);}for(int j=0;j<8;j+=2){assert(xy[j]>=0&&xy[j]<=512&&xy[j+1]>=0&&xy[j+1]<=448);assert(uv[j]>=0&&uv[j]<=1&&uv[j+1]>=0&&uv[j+1]<=1);} if(checking_native_body){assert(!(xy[0]<390&&xy[2]>122&&xy[1]<280&&xy[5]>108));}if(checking_extent){}if((c&255)<255)saw_alpha=true;++image_calls;};
 o.text=[](void*,float x,float y,float h,uint32_t,const char*t){if(capture_ink){if(first_ink_top==448)first_ink_top=y;ink_top=std::min(ink_top,y);ink_bottom=std::max(ink_bottom,y+h);}if(check_prompt_bounds){assert(x>=prompt_left-.01f&&x+h*.75f*512.f/448.f/aspect*strlen(t)<=prompt_right+.01f);}drawn_text.emplace_back(t);};
 o.text_width=[](void*,float h,const char*t){return h*.75f*512.f/448.f/aspect*strlen(t);};
 assert(openrac_mod_load(&a,&m)==0);fire(OPENRAC_UI_SHOW);assert(title_now=="Mods");assert(last_probe_status.find("setting=0")!=std::string::npos);assert(labels[0]=="Mod 1");overlay_callback(nullptr,&o);assert(drawn_rects>0&&image_calls>0); checking_extent=true; for(float a:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=a;o.aspect=a;overlay_callback(nullptr,&o);} aspect=16.f/9.f;o.aspect=aspect; checking_extent=false; assert(std::find(drawn_text.begin(),drawn_text.end(),"Mods")!=drawn_text.end());
 fire(OPENRAC_UI_CHOOSE,find_row("Next page"));assert(labels[0]=="Mod 9");
 fire(OPENRAC_UI_CHOOSE,0);assert(title_now=="Mod 9");assert(labels[1]=="* Setting 0: On");drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"* Setting 0")!=drawn_text.end());assert(std::find(drawn_text.begin(),drawn_text.end(),"On")!=drawn_text.end());
 fire(OPENRAC_UI_CHOOSE,find_row("Next page"));assert(labels[1]=="* Setting 8: On");
 fire(OPENRAC_UI_CHOOSE,find_row("Next page"));assert(labels[1]=="* Setting 16: On");
 fire(OPENRAC_UI_BACK);assert(title_now=="Mods");assert(labels[0]=="Mod 9");
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));assert(title_now=="Native+ Options");fire(OPENRAC_UI_CHANGE,0,1);assert(sort_pref);fire(OPENRAC_UI_CHANGE,1,0);assert(!default_pref);fire(OPENRAC_UI_CHANGE,3,1);assert(transparency_pref&&native_hidden);assert(last_probe_status.find("active: source=")==0);assert(get(widget_a+0x10)==5&&get(widget_b+0x10)==6);assert(labels[0]=="Alphabetical list");assert(find_row("Menu hover sound")==4&&find_row("Appearance")==5&&find_row("Reset browser preferences")==6&&labels.size()==8);overlay_callback(nullptr,&o);assert(saw_alpha);fire(OPENRAC_UI_CHANGE,3,0);assert(!transparency_pref&&!native_hidden);assert(get(widget_a+0x10)==1&&get(widget_b+0x10)==2);assert(labels[0]=="Alphabetical list");fire(OPENRAC_UI_CHANGE,2,0);assert(!renderer_pref);drawn_rects=0;overlay_callback(nullptr,&o);assert(drawn_rects==0);
 fire(OPENRAC_UI_CHOOSE,find_row("Reset browser preferences"));assert(confirms==1);fire(OPENRAC_UI_ANSWER,-1,0,1);assert(sort_pref);fire(OPENRAC_UI_ANSWER,-1,1,1);assert(!sort_pref&&default_pref&&renderer_pref&&transparency_pref&&!font_pref&&typeface_pref==1);typeface_pref=0;read_prefs();render();
 fire(OPENRAC_UI_BACK);fire(OPENRAC_UI_BACK);assert(back_count==1);drawn_rects=0;overlay_callback(nullptr,&o);assert(drawn_rects==0);fire(OPENRAC_UI_SHOW);fire(OPENRAC_UI_HIDE);overlay_callback(nullptr,&o);assert(drawn_rects==0);
 mod_total=1;fire(OPENRAC_UI_SHOW);assert(labels[0]=="No other mods loaded");
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));fire(OPENRAC_UI_CHANGE,3,1);assert(native_hidden);put(widget_a+0x10,0x15);fire(OPENRAC_UI_HIDE);assert(!native_hidden&&get(widget_a+0x10)==0x11&&get(widget_b+0x10)==2);put(widget_a+0x10,1);transparency_pref=false;
 // A wrong native game state must be logged and must never be modified.
 put(game_addr,4);transparency_pref=true;fire(OPENRAC_UI_SHOW);assert(!native_hidden&&last_probe_status.find("game_state=4")!=std::string::npos);assert(get(widget_a+0x10)==1);fire(OPENRAC_UI_HIDE);put(game_addr,3);
 // A page with one validated Camera widget must work; restore its flag on exit.
 put(source_addr+0xf0,0);transparency_pref=true;fire(OPENRAC_UI_SHOW);assert(native_hidden&&get(widget_a+0x10)==5&&get(widget_b+0x10)==2);fire(OPENRAC_UI_HIDE);assert(get(widget_a+0x10)==1);
 // Repeated pointers refer to one object; do not restore twice.
 put(source_addr+0xf0,widget_a);fire(OPENRAC_UI_SHOW);assert(native_hidden&&hidden_panels.size()==1&&get(widget_a+0x10)==5);fire(OPENRAC_UI_HIDE);assert(get(widget_a+0x10)==1);
 // An unfamiliar callback refuses the whole page, without partial writes.
 put(source_addr+0xf0,widget_b);put(widget_b,0x00300000);fire(OPENRAC_UI_SHOW);assert(!native_hidden&&get(widget_a+0x10)==1&&get(widget_b+0x10)==2);fire(OPENRAC_UI_HIDE);put(widget_b,0x33c590);
 // Restore as soon as destination changes, before the shared Camera widgets are used by another page.
 fire(OPENRAC_UI_SHOW);assert(native_hidden);put(state_addr+0x18,source_addr+0x200);frame_cb(nullptr);assert(!native_hidden&&get(widget_a+0x10)==1);put(state_addr+0x18,0);fire(OPENRAC_UI_HIDE);transparency_pref=false;
 assert(hide_on==0&&hide_off==0);
 // Reproduce the live log: OpenRAC stores the cloned page in port static memory.
 constexpr uint32_t static_page=0xE02E3FF0u;
 assert(page_range(static_page,0x130)&&!guest_range(static_page,0x130));
 assert(!page_range(0xE01FFFFCu,4)&&text_range(0xE01FFFFCu,4)&&text_range(0xE0100000u,4)&&!text_range(0xE00FFFFCu,4)&&!page_range(0xE05FFFFCu,8)&&!page_range(0xE0600000u,4));
 put(static_page+0xec,widget_a);put(static_page+0xf0,widget_b);
 put(state_addr+0x14,static_page);transparency_pref=true;
 fire(OPENRAC_UI_SHOW);assert(native_hidden&&get(widget_a+0x10)==5&&get(widget_b+0x10)==6);
 fire(OPENRAC_UI_HIDE);assert(!native_hidden&&get(widget_a+0x10)==1&&get(widget_b+0x10)==2);
 // Refuse writes into port statics even though their page descriptors are readable.
 put(static_page+0x10,123);write_word(static_page+0x10,456);assert(get(static_page+0x10)==123);
 put(static_page+0xf0,static_page+0x200);fire(OPENRAC_UI_SHOW);assert(!native_hidden&&get(widget_a+0x10)==1);fire(OPENRAC_UI_HIDE);
 // Replay dev.8's actual single relocated Camera widget, without named identity.
 constexpr uint32_t observed_widget=0x001AB400u;
 put(static_page+0xec,observed_widget);put(static_page+0xf0,0);
 put(observed_widget,0x00342520);put(observed_widget+4,0x00342660);put(observed_widget+0x10,1);
 fire(OPENRAC_UI_SHOW);assert(native_hidden&&get(observed_widget+0x10)==5);
 fire(OPENRAC_UI_HIDE);assert(get(observed_widget+0x10)==1);
 // Exact level-1 camera layout, mocked prompt bar. Unverified layouts stay in dev.9 mode.
 constexpr uint32_t gui=0x00400000u, bar=gui+0x3D068u, owner=0x00500000u, anchor=0x00501000u;
 put(0x001A8CFCu,gui);put(bar-8,owner);put(bar+8,owner);put(bar,anchor);
 put(bar+0x274,float_bits(.65f));put(bar+0x278,float_bits(0.f));put(bar+0x27c,float_bits(-143.f));
 put(bar+0x280,float_bits(0.f));put(bar+0x284,float_bits(140.f));put(bar+0x288,float_bits(0.f));put(bar+0x28c,float_bits(114.f));
 put(bar+0x290,1);put(bar+0x294,1);
 constexpr std::array<uint16_t,5> actual_slots{{139,0,140,0,141}};
 for(unsigned i=0;i<5;++i)write_half(bar+0x188+2*i,actual_slots[i]);
 font_pref=true;fire(OPENRAC_UI_SHOW);assert(native_font_active&&!native_hidden&&get(observed_widget+0x10)==1);
 assert(native_panel_active&&snapshot.native_body_fill);
 for(unsigned i=0;i<5;++i)assert(read_half(bar+0x188+2*i)==(i==0?139:i==2?140:0));assert(get(bar+0x290)==1);assert(footer_now.size()==2&&footer_now[0]==OPENRAC_UI_CROSS " Select"&&footer_now[1]==OPENRAC_UI_TRIANGLE " Back");
 // No drawing underneath or custom panel artwork on top in native art mode.
 drawn_text.clear();image_calls=0;drawn_rects=0;o.layer=OPENRAC_OVERLAY_LAYER_UNDER_HUD;overlay_callback(nullptr,&o);assert(image_calls==0&&drawn_rects==0&&drawn_text.empty());
 o.layer=OPENRAC_OVERLAY_LAYER_TOP;checking_native_body=true;overlay_callback(nullptr,&o);assert(image_calls==0&&drawn_rects==0);assert(std::find(drawn_text.begin(),drawn_text.end(),"Mod 1")==drawn_text.end());assert(drawn_text.empty());
 auto quad=o.image_quad;o.image_quad=nullptr;drawn_rects=0;overlay_callback(nullptr,&o);assert(drawn_rects==0);o.image_quad=quad;checking_native_body=false;
 // Native preferences and confirmation must not mix in any overlay labels.
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));assert(native_font_active&&title_now=="Native+ Options"&&footer_now[0]==OPENRAC_UI_CROSS " Change");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());
 fire(OPENRAC_UI_CHOOSE,find_row("Reset browser preferences"));assert(asking&&native_font_active);overlay_callback(nullptr,&o);assert(drawn_text.empty());
 fire(OPENRAC_UI_ANSWER,-1,0,1);assert(!asking&&native_font_active);
 fire(OPENRAC_UI_BACK);assert(title_now=="Mods"&&native_font_active);
 mod_total=2;fire(OPENRAC_UI_HIDE);fire(OPENRAC_UI_SHOW);fire(OPENRAC_UI_CHOOSE,0);
 assert(native_font_active&&title_now=="Mod 1"&&labels[0]=="Version: 1.2.3");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());
 fire(OPENRAC_UI_BACK);fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));
 fire(OPENRAC_UI_CHOOSE,find_row("Appearance"));fire(OPENRAC_UI_CHANGE,find_row("Font style"),0);assert(!native_font_active&&native_hidden&&get(bar+0x290)==1);
 drawn_text.clear();overlay_callback(nullptr,&o);assert(!drawn_text.empty()&&footer_now.size()==1&&footer_now[0]==" ");
 fire(OPENRAC_UI_CHANGE,find_row("Font style"),1);assert(native_font_active&&!native_hidden);
 drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());
 fire(OPENRAC_UI_BACK);assert(view==View::preferences&&current_cursor==find_row("Appearance"));mod_total=1;
 // Restore after exiting with the native body sprite still enabled.
 fire(OPENRAC_UI_HIDE);assert(!native_font_active&&!native_panel_active&&get(bar+0x290)==1&&get(observed_widget+0x10)==1);
 for(unsigned i=0;i<5;++i)assert(read_half(bar+0x188+2*i)==actual_slots[i]);
 // Unknown sprite layout: fall back entirely to Overlay rather than mixing styles.
 write_half(bar+0x188+4,142);fire(OPENRAC_UI_SHOW);assert(!native_font_active&&native_hidden&&!native_panel_active&&!snapshot.native_body_fill);fire(OPENRAC_UI_HIDE);assert(read_half(bar+0x188+4)==142);write_half(bar+0x188+4,140);
 // Respect unrelated mutations to suppressed slots when restoring.
 fire(OPENRAC_UI_SHOW);assert(native_panel_active);write_half(bar+0x188,151);fire(OPENRAC_UI_HIDE);assert(read_half(bar+0x188)==151&&read_half(bar+0x188+4)==140);write_half(bar+0x188,139);
 // Verify fallback when constructor signature differs, no prompt writes.
 put(bar+0x274,float_bits(.5f));fire(OPENRAC_UI_SHOW);assert(!native_font_active&&native_hidden&&get(bar+0x290)==1);fire(OPENRAC_UI_HIDE);
 put(bar+0x274,float_bits(.65f));level_now=2;fire(OPENRAC_UI_SHOW);assert(!native_font_active&&!native_hidden&&get(bar+0x290)==1);fire(OPENRAC_UI_HIDE);level_now=1;
 // Exit transition restores both the prompt bar and the widget flags.
 fire(OPENRAC_UI_SHOW);assert(native_font_active);put(state_addr+0x18,source_addr);frame_cb(nullptr);assert(!native_font_active&&get(bar+0x290)==1&&get(observed_widget+0x10)==1);put(state_addr+0x18,0);fire(OPENRAC_UI_HIDE);
 font_pref=false;
 // Reject the same update paired with an unexpected callable draw function.
 put(observed_widget+4,0x00342664);fire(OPENRAC_UI_SHOW);assert(!native_hidden&&get(observed_widget+0x10)==1);fire(OPENRAC_UI_HIDE);
 put(observed_widget+4,0x00342660);
 // The observed-pair fallback must not accept an extra widget or retail page.
 put(static_page+0xf0,widget_b);fire(OPENRAC_UI_SHOW);assert(!native_hidden&&get(observed_widget+0x10)==1&&get(widget_b+0x10)==2);fire(OPENRAC_UI_HIDE);
 put(static_page+0xf0,0);put(state_addr+0x14,source_addr);put(source_addr+0xec,observed_widget);put(source_addr+0xf0,0);
 fire(OPENRAC_UI_SHOW);assert(!native_hidden&&get(observed_widget+0x10)==1);fire(OPENRAC_UI_HIDE);
 put(source_addr+0xec,widget_a);put(source_addr+0xf0,widget_b);
 put(state_addr+0x14,source_addr);transparency_pref=false;
 // The rectangle fallback stays usable when image rendering is unavailable.
 fire(OPENRAC_UI_SHOW);auto saved_quad=o.image_quad;o.image_quad=nullptr;drawn_rects=0;overlay_callback(nullptr,&o);assert(drawn_rects>0);fire(OPENRAC_UI_HIDE);o.image_quad=saved_quad;
 openrac_mod_unload();
 title_result=-1;assert(openrac_mod_load(&a,&m)==0);pause_result=-1;assert(openrac_mod_load(&a,&m)!=0);
 // Enhanced hub shares one registration in each menu, and does not require a second slot.
 openrac_mod_unload(); title_result=pause_result=0;hub_pref=true;font_pref=false;renderer_pref=true;transparency_pref=true;
 mod_total=20;phase=OPENRAC_PLAY_MENU;level_now=1;
 put(state_addr+0x14,source_addr);put(state_addr+0x18,0);put(source_addr+0xec,widget_a);put(source_addr+0xf0,0);put(widget_a,0x33c590);put(widget_a+4,0x33c738);put(widget_a+0x10,1);
 assert(openrac_mod_load(&a,&m)==0);fire(OPENRAC_UI_SHOW);assert(view==View::hub&&labels.size()==6&&native_hidden);
 assert(labels[0]=="Installed mods"&&labels[5]=="Back to Options");
 drawn_text.clear();for(float ar:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=ar;o.aspect=ar;overlay_callback(nullptr,&o);}aspect=16.f/9.f;o.aspect=aspect;
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Native+")!=drawn_text.end());
 fire(OPENRAC_UI_CHOOSE,0);assert(view==View::list);fire(OPENRAC_UI_CHOOSE,find_row("Next page"));assert(labels[0]=="Mod 9");
 fire(OPENRAC_UI_CHOOSE,0);assert(view==View::detail);fire(OPENRAC_UI_BACK);assert(view==View::list);fire(OPENRAC_UI_BACK);assert(view==View::hub&&current_cursor==0);
 // Other mods' settings can be changed where OpenRAC allows it.
 {
  const auto plain=a.mod_setting;add_port_menus(a);
  fake_settings={{"on","Switch","false",0,16u,0,0,0,"false",{}},{"count","Count","37",1,3u|16u,0,600,0,"10",{}},{"speed","Speed","1.5",2,7u,.5,3,.1,"1",{}},
   {"mode","Mode","b",3,0,0,0,0,"a",{"a","b","c"}},{"name","Name","hi",4,16u,0,0,0,"hi",{}},{"kept","Kept","5",1,8u,0,0,0,"5",{}},{"other","Other","5",1,32u,0,0,0,"5",{}}};
  fire(OPENRAC_UI_CHOOSE,0);assert(view==View::list);fire(OPENRAC_UI_CHOOSE,0);assert(view==View::detail);
  const auto at=[](const char* name){for(size_t i=0;i<rows.size();++i)if(rows[i].full_label==name||rows[i].full_label==std::string("* ")+name)return int(i);assert(false);return -1;};
  assert(current_cursor==at("Switch")&&rows[at("Switch")].kind==OPENRAC_UI_CHOICE&&rows[at("Switch")].value=="Off"&&labels[size_t(at("Switch"))]=="* Switch");
  for(const char* fixed:{"Name","Kept","Other"})assert(rows[at(fixed)].kind==OPENRAC_UI_TEXT);
  // A mod that listens has it at once.
  fire(OPENRAC_UI_CHANGE,at("Switch"),1);assert(settings_set.back()=="1:on=true"&&rows[at("Switch")].value=="On"&&pending_settings.empty());
  // 600 in about a hundred steps is ten a press, on the range's own grid.
  assert(port_menus::number_step(read_setting(entries[0],1))==10);
  fire(OPENRAC_UI_CHANGE,at("Count"),2);assert(settings_set.back()=="1:count=40"&&rows[at("Count")].value=="40");
  fire(OPENRAC_UI_CHANGE,at("Count"),0);fire(OPENRAC_UI_CHANGE,at("Count"),0);assert(settings_set.back()=="1:count=20");
  // Any other keeps the old value until the next start; the page shows the new.
  fire(OPENRAC_UI_CHANGE,at("Speed"),2);assert(settings_set.back()=="1:speed=1.6"&&fake_settings[2].value=="1.5"&&rows[at("Speed")].value=="1.6");
  fire(OPENRAC_UI_CHANGE,at("Speed"),2);assert(settings_set.back()=="1:speed=1.7");
  fire(OPENRAC_UI_CHANGE,at("Mode"),0);assert(settings_set.back()=="1:mode=a"&&rows[at("Mode")].value=="a"&&labels[size_t(at("Mode"))]=="* Mode");
  assert(labels[0].find("need a restart")!=std::string::npos&&screen_hint.find("restart")!=std::string::npos);
  drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"1.7")!=drawn_text.end()&&std::find(drawn_text.begin(),drawn_text.end(),"Change")!=drawn_text.end());
  // The ends of the range hold, and a refusal leaves the value and says so.
  fake_settings[1].value="600";render();{const auto n=settings_set.size();fire(OPENRAC_UI_CHANGE,at("Count"),1);assert(settings_set.size()==n);}
  assert(rows[at("Count")].options[2].first=="600"&&rows[at("Count")].options[0].first=="590");
  settings_refuse=true;fire(OPENRAC_UI_CHANGE,at("Mode"),2);assert(rows[at("Mode")].value=="a"&&screen_hint.rfind("Mode was not changed",0)==0);settings_refuse=false;
  // Pending values survive leaving the page.
  fire(OPENRAC_UI_BACK);assert(view==View::list);fire(OPENRAC_UI_CHOOSE,0);assert(rows[at("Speed")].value=="1.7"&&setting_refused.empty());
  // An older OpenRAC: read-only as before.
  remove_port_menus(a);render();assert(rows[at("Switch")].kind==OPENRAC_UI_TEXT&&screen_hint.rfind("Settings read-only",0)==0);
  a.mod_setting=plain;pending_settings.clear();fire(OPENRAC_UI_BACK);fire(OPENRAC_UI_BACK);assert(view==View::hub);
 }
 fire(OPENRAC_UI_CHOOSE,1);assert(view==View::appearance);
 const int style_row=find_row("Pause menu theme");
 assert(rows[style_row].choice==0);
 fire(OPENRAC_UI_CHANGE,style_row,1);assert(theme_pref=="beta"&&pause_theme==PauseTheme::proto&&rows[style_row].choice==1);
 fire(OPENRAC_UI_CHANGE,style_row,-1);assert(theme_pref=="beta");
 fire(OPENRAC_UI_CHANGE,style_row,2);assert(theme_pref=="native_plus"&&rows[style_row].choice==2);
 fire(OPENRAC_UI_CHANGE,style_row,0);assert(theme_pref=="default"&&pause_theme==PauseTheme::original);
 const int theme_row=find_row("Menu colourway");assert(rows[theme_row].choice==0);
 fire(OPENRAC_UI_CHANGE,theme_row,3);assert(weapon_theme_pref==3&&weapon_theme_index==3&&rows[theme_row].choice==3);
 fire(OPENRAC_UI_CHANGE,theme_row,9);assert(weapon_theme_pref==3);
 weapon_theme_pref=2;assert(settings_cb);settings_cb(nullptr);assert(weapon_theme_index==2&&rows[theme_row].choice==2);
 // Custom adds a row for each channel, right under the colourway.
 fire(OPENRAC_UI_CHANGE,theme_row,custom_theme);
 {
     const int red=find_row("Red");
     assert(red==theme_row+1&&find_row("Blue")==theme_row+3&&rows.size()<=12);
     assert(rows[red].value=="80"&&rows[red].choice==16&&menu_art[custom_theme].frame>0);
     const int frame=menu_art[custom_theme].frame;
     fire(OPENRAC_UI_CHANGE,red,40);assert(custom_pref[0]==200&&custom_rgb==0xC8D7A0&&menu_art[custom_theme].frame!=frame);
     assert(!live_images.count(frame)&&live_images.count(menu_art[custom_theme].frame));
     fire(OPENRAC_UI_CHANGE,red,99);assert(custom_pref[0]==200);
     // An exact launcher value is kept and shown.
     custom_pref[1]=37;settings_cb(nullptr);assert(rows[red+1].value=="37"&&rows[red+1].choice==7);
     // Held right: the page takes the first step, then it repeats and saves once.
     fire(OPENRAC_UI_CHANGE,red+1,10);current_cursor=red+1;overlay_callback(nullptr,&o);
     const auto kept=input_state;const auto kept_input=a.input;a.input=[]()->const openrac_input*{return &input_state;};input_state.size=sizeof input_state;input_state.focused=1;input_state.captured=0;input_state.overlay=0;input_state.mouse_pressed=0;input_state.mouse_held=0;input_state.mouse_dx=input_state.mouse_dy=0;
     int saves=custom_saves;
     for(int i=0;i<200;++i){++input_state.tick;press(OPENRAC_PAD_RIGHT);if(i==40)assert(custom_channel(custom_rgb,1)>50&&custom_channel(custom_rgb,1)<255);}
     assert(custom_channel(custom_rgb,1)==255&&custom_saves==saves&&custom_pref[1]==50);
     ++input_state.tick;press(0);assert(custom_pref[1]==255&&custom_saves==saves+1);
     // Mouse: press on the bar, drag past its end, release. No confirm leaks.
     const float step=std::min(24.f,151.f/rows.size()),scale=std::clamp((16.f/9.f)/aspect,.85f,1.3334f);
     const auto at=[&](float base){input_state.pointer_x=.5f+(base-256.f)*scale/(512.f*std::min(1.f,(4.f/3.f)/aspect));};
     input_state.pointer_inside=1;input_state.pointer_y=(144+step*(red+2)+4)/448.f;at((slider_span.left+slider_span.right)/2);
     ++input_state.tick;input_state.mouse_pressed=input_state.mouse_held=OPENRAC_MOUSE_LEFT;saves=custom_saves;
     assert(!(press(OPENRAC_PAD_CROSS)&OPENRAC_PAD_CROSS)&&custom_channel(custom_rgb,2)==128&&current_cursor==red+2);
     ++input_state.tick;input_state.mouse_pressed=0;at(slider_span.right+30);press(0);assert(custom_channel(custom_rgb,2)==255&&custom_saves==saves);
     ++input_state.tick;input_state.mouse_held=0;assert(!(press(OPENRAC_PAD_CROSS)&OPENRAC_PAD_CROSS)&&custom_pref[2]==255&&custom_saves==saves+1);
     input_state.tick+=4;assert(press(OPENRAC_PAD_CROSS)&OPENRAC_PAD_CROSS);
     const uint32_t last_tick=input_state.tick;input_state=kept;input_state.tick=last_tick+1;a.input=kept_input;reset_pointer_input();
     for(float ar:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=ar;o.aspect=ar;drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"200")!=drawn_text.end());}aspect=16.f/9.f;o.aspect=aspect;
     current_cursor=theme_row;
 }
 // Any colour gives readable panels: dark fill, clear border, pale icons.
 for(unsigned r=0;r<256;r+=15)for(unsigned g=0;g<256;g+=15)for(unsigned b=0;b<256;b+=15){
     const uint32_t rgb=r<<16|g<<8|b;const auto p=custom_palette(rgb);
     assert(rgb_luma(p.edge)>=123&&rgb_luma(p.fill)<=42&&rgb_luma(p.shadow)<rgb_luma(p.fill)&&rgb_luma(p.icon)>=rgb_luma(p.edge));
     if(rgb_luma(rgb)>=125)assert(p.edge==rgb);
 }
 custom_pref[0]=80;custom_pref[1]=215;custom_pref[2]=160;settings_cb(nullptr);
 fire(OPENRAC_UI_CHANGE,theme_row,0);assert(weapon_theme_pref==0&&weapon_theme_index==0&&std::find(labels.begin(),labels.end(),"Red")==labels.end());
 fire(OPENRAC_UI_BACK);assert(view==View::hub&&current_cursor==1);
 fire(OPENRAC_UI_CHOOSE,2);assert(view==View::preferences);fire(OPENRAC_UI_BACK);assert(view==View::hub&&current_cursor==2);
 fire(OPENRAC_UI_CHOOSE,3);assert(view==View::diagnostics&&labels.size()==8);fire(OPENRAC_UI_CHOOSE,find_row("Back to Native+"));assert(view==View::hub&&current_cursor==3);
 fire(OPENRAC_UI_CHOOSE,4);assert(view==View::help);fire(OPENRAC_UI_BACK);assert(view==View::hub&&current_cursor==4);
 int old_back=back_count;fire(OPENRAC_UI_CHOOSE,5);assert(back_count==old_back+1&&!page_visible&&get(widget_a+0x10)==1);fire(OPENRAC_UI_HIDE);
 // Native and title entries keep the previous opening view.
 font_pref=true;fire(OPENRAC_UI_SHOW);assert(view==View::list&&!hub_session);fire(OPENRAC_UI_HIDE);font_pref=false;
 phase=OPENRAC_PLAY_FRONT_END;fire(OPENRAC_UI_SHOW);assert(view==View::list&&!hub_session);fire(OPENRAC_UI_HIDE);phase=OPENRAC_PLAY_MENU;put(state_addr+0x14,source_addr);
 hub_pref=false;fire(OPENRAC_UI_SHOW);assert(view==View::list&&!hub_session);fire(OPENRAC_UI_HIDE);
 // Test no extra registrations: one available slot is enough in each menu.
 openrac_mod_unload();static int title_calls=0,pause_calls=0,page_calls=0;
 a.ui_page=[](openrac_mod*,uint32_t,openrac_ui_fn f,void*){++page_calls;callback=f;return 0;};
 a.ui_main_item=[](openrac_mod*,const char*,const char*,int){++title_calls;return 0;};
 a.ui_pause_item=[](openrac_mod*,const char*,int){++pause_calls;return 0;};
 assert(openrac_mod_load(&a,&m)==0);assert(page_calls==1&&title_calls==1&&pause_calls==1);openrac_mod_unload();
 // Real Options overlay: model the observed level-1 parent, not a mod page.
 theme_pref="native_plus";hub_pref=true;font_pref=false;renderer_pref=true;transparency_pref=true;
 phase=OPENRAC_PLAY_MENU;level_now=1;mod_total=2;
 a.mod_entry=[](int i,openrac_mod_entry* e){e->id=i==0?"rac2-native-plus":"keyboard-mouse";e->name=i==0?"Native+":"Keyboard and mouse";e->version="1";e->settings=0;return 0;};
 assert(openrac_mod_load(&a,&m)==0);
 constexpr uint32_t opt_list=gui+0x3BE08u, opt_table=0xE02E5000u;
 put(state_addr+0x14,source_addr);put(state_addr+0x18,0);put(state_addr+4,1);put(0x001A8CFCu,gui);
 put(source_addr+0xec,widget_a);put(source_addr+0xf0,widget_b);
 put(widget_a,0x00344B10u);put(widget_a+4,0x00344B20u);put(widget_a+0x10,1);
 put(widget_b,0x00344AC8u);put(widget_b+4,0x00344AD8u);put(widget_b+0x10,2);
 put(opt_list+0x2fc,1);put(opt_list+0x1cc,11);put(opt_list+0x1bc,8);put(opt_list+0x2f4,opt_table);put(opt_list+0x220,1);
 const uint32_t initial_ids[]={0x2d93,0x2d94,0x2d95,0x2d61,0x2d97,0x2d98,0x7f02,0x7e82,0x7e83,0x2d99,0x2d9b};
 for(unsigned i=0;i<11;++i){put(opt_table+20*i+4,initial_ids[i]);put(opt_table+20*i+8,i==1?4:i==2?5:i==10?12:3);}
 put(opt_table+20*5+4,0x2d98);put(opt_table+20*5+8,3);put(opt_table+20*6+4,0x7f02);put(opt_table+20*6+8,3);put(opt_table+20*7+4,0x7e82);put(opt_table+20*8+4,0x7e83);
 frame_cb(nullptr);assert(options_active&&snapshot.view==View::options&&snapshot.rows.size()==11&&snapshot.cursor==8&&snapshot.rows[8].label=="Mods");opens_hidden(View::options);
 assert(get(widget_a+0x10)==5&&get(widget_b+0x10)==6);
 drawn_text.clear();for(float ar:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=ar;o.aspect=ar;overlay_callback(nullptr,&o);}aspect=16.f/9.f;o.aspect=aspect;
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Quit Game")!=drawn_text.end());
 put(opt_list+0x1bc,4);frame_cb(nullptr);assert(snapshot.cursor==4&&snapshot.rows[4].label=="Sound");
 // Native actions and cursor are never written. Any transition restores the original flags.
 put(state_addr+0x18,static_page);frame_cb(nullptr);assert(!options_active&&!snapshot.visible&&get(widget_a+0x10)==1&&get(widget_b+0x10)==2&&get(opt_list+0x1bc)==4);
 put(state_addr+0x18,0);put(opt_list+0x1cc,12);frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1);
 put(opt_list+0x1cc,11);put(widget_b,0x00300000);frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1);put(widget_b,0x00344AC8u);
 put(opt_table+20*8+4,0x1234);frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1);put(opt_table+20*8+4,0x7e83);
 frame_cb(nullptr);assert(options_active);level_now=2;frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1);level_now=1;
 // Another mod has the pause menu's row (Dead Aim, loaded first): the themes
 // stay on, its row keeps its own name and the Native+ row is not offered.
 {
     openrac_mod_unload();const auto old_pause=a.ui_pause_item;const bool old_extra=extra_pref;const auto old_theme=weapon_theme_pref;
     a.ui_pause_item=[](openrac_mod*,const char*,int){return -1;};extra_pref=true;
     for(const char* theme:{"native_plus","default"}){
         theme_pref=theme;weapon_theme_pref=2;assert(openrac_mod_load(&a,&m)==0&&!pause_registered);
         static uint32_t other_name=0;other_name=0;
         original_text_lookup=[](int32_t id){return id==0x7e83?int32_t(other_name):0;};
         put(opt_list+0x1bc,8);frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1); // no name: the game's list stays
         other_name=0xE02E9000u;std::strcpy(reinterpret_cast<char*>(ram+other_name),"Dead Aim");
         frame_cb(nullptr);assert(options_active&&get(widget_a+0x10)==5&&snapshot.view==View::options&&snapshot.rows.size()==11&&snapshot.cursor==8);
         assert(snapshot.rows[7].label=="Keyb. and Mouse"&&snapshot.rows[8].label=="Dead Aim"&&snapshot.rows[9].label=="Subtitles");
         put(state_addr+0x18,static_page);frame_cb(nullptr);assert(!options_active&&get(widget_a+0x10)==1);put(state_addr+0x18,0);
         openrac_mod_unload();
     }
     theme_pref="native_plus";a.ui_pause_item=old_pause;extra_pref=old_extra;weapon_theme_pref=old_theme;std::memset(ram+0xE02E9000u,0,16);assert(openrac_mod_load(&a,&m)==0&&pause_registered);
 }
 // Interface 1.43: with another mod's menu beside Native+'s, the row opens
 // OpenRAC's list, so it is no longer Native+'s own and offers no Native+ row.
 {
     const bool old_extra=extra_pref;const auto old_info=a.ui_pause_item_info;const auto old_size=a.size;a.size=sizeof a;const auto old_lookup=original_text_lookup;
     static int items=1;extra_pref=true;theme_pref="native_plus";
     a.ui_pause_item_info=[](openrac_mod*,int i,openrac_ui_pause_item_info* out){if(i<0||i>=items)return -1;out->mod=i;out->label=i?"Dead Aim":"Mods";return 0;};
     openrac_mod_unload();assert(openrac_mod_load(&a,&m)==0&&pause_registered);
     put(opt_list+0x1bc,8);frame_cb(nullptr);assert(options_active&&!pause_shared&&snapshot.rows.size()==12&&snapshot.rows[9].label=="Native+");
     items=2;frame_cb(nullptr);assert(options_active&&pause_shared&&snapshot.rows.size()==11&&snapshot.cursor==8&&snapshot.rows[8].label=="Mods"&&snapshot.rows[9].label=="Subtitles");
     items=1;frame_cb(nullptr);assert(!pause_shared&&snapshot.rows.size()==12);
     put(state_addr+0x18,static_page);frame_cb(nullptr);assert(!options_active);put(state_addr+0x18,0);
     openrac_mod_unload();a.ui_pause_item_info=old_info;a.size=old_size;extra_pref=old_extra;original_text_lookup=old_lookup;
     assert(openrac_mod_load(&a,&m)==0&&pause_registered&&!pause_shared);
 }
 // Native+ takes the mods' list: a mod with a menu of its own opens it from
 // the browser, has the page to itself, and closing it returns to the same row.
 {
     const auto old_info=a.ui_pause_item_info;const auto old_size=a.size;a.size=sizeof a;const auto old_lookup=original_text_lookup;const auto old_entry=a.mod_entry;const auto old_pause=a.ui_pause_item;const int old_total=mod_total;const bool old_extra=extra_pref;
     static int take_answer=0,own_items=0,opened=-1,open_answer=0;extra_pref=true;mod_total=12;
     a.mod_entry=[](int i,openrac_mod_entry* e){static std::string name;name=i==0?"rac2-native-plus":i==1?"keyboard-mouse":i==10?"Dead Aim":"Mod "+std::to_string(i);e->id=name.c_str();e->name=name.c_str();e->version="1";e->settings=3;return 0;};
     a.ui_pause_item=[](openrac_mod*,const char*,int){++own_items;return 0;};
     a.ui_pause_list_take=[](openrac_mod*,int p){assert(p==0);return take_answer;};
     a.ui_pause_item_info=[](openrac_mod*,int i,openrac_ui_pause_item_info* out){if(i<0||i>1)return -1;out->mod=i?10:4;out->label=i?"Dead Aim":"Four";return 0;};
     a.ui_pause_item_open=[](openrac_mod*,int i){if(open_answer)return open_answer;opened=i;return 0;};
     for(const char* theme:{"native_plus","default"}){
         theme_pref=theme;own_items=0;opened=-1;
         openrac_mod_unload();assert(openrac_mod_load(&a,&m)==0&&pause_registered&&pause_list_taken&&own_items==0);
         frame_cb(nullptr);assert(!pause_shared&&own_pause_row());put(state_addr+0x14,static_page);put(static_page+0xec,observed_widget);
         fire(OPENRAC_UI_SHOW);if(view==View::hub)fire(OPENRAC_UI_CHOOSE,0);
         const bool was_hub=hub_session;
         fire(OPENRAC_UI_CHOOSE,find_row("Next page"));const int row=find_row("Dead Aim");assert(list_page==1&&row>0);
         fire(OPENRAC_UI_CHOOSE,row);assert(opened==1&&view==View::list&&handoff.active);
         fire(OPENRAC_UI_HIDE);frame_cb(nullptr);assert(!page_visible&&!snapshot.visible&&handoff.active);
         current_cursor=0;fire(OPENRAC_UI_SHOW);
         assert(page_visible&&snapshot.visible&&view==View::list&&list_page==1&&current_cursor==row&&hub_session==was_hub&&!handoff.active);
         // A mod without a menu, or one OpenRAC refuses, still shows its settings.
         fire(OPENRAC_UI_CHOOSE,find_row("Mod 11"));assert(view==View::detail);fire(OPENRAC_UI_BACK);assert(view==View::list);
         fire(OPENRAC_UI_CHOOSE,find_row("Previous page"));
         open_answer=-1;fire(OPENRAC_UI_CHOOSE,find_row("Mod 4"));assert(view==View::detail&&!handoff.active);open_answer=0;fire(OPENRAC_UI_BACK);
         // Leaving the pause menu from the other mod's page starts over.
         fire(OPENRAC_UI_CHOOSE,find_row("Mod 4"));assert(opened==0&&handoff.active);fire(OPENRAC_UI_HIDE);
         phase=OPENRAC_PLAY_FRONT_END;frame_cb(nullptr);assert(!handoff.active);
         fire(OPENRAC_UI_SHOW);assert(entries[2].menu==-1&&entries[3].menu==-1);fire(OPENRAC_UI_HIDE);phase=OPENRAC_PLAY_MENU;put(state_addr+0x14,source_addr);
     }
     // Another mod has the list: Native+ asks for its own row, as before.
     take_answer=-7;own_items=0;openrac_mod_unload();assert(openrac_mod_load(&a,&m)==0&&pause_registered&&!pause_list_taken&&own_items==1);
     openrac_mod_unload();a.ui_pause_list_take=nullptr;a.ui_pause_item_open=nullptr;a.ui_pause_item_info=old_info;a.size=old_size;a.mod_entry=old_entry;a.ui_pause_item=old_pause;mod_total=old_total;extra_pref=old_extra;theme_pref="native_plus";original_text_lookup=old_lookup;
     assert(openrac_mod_load(&a,&m)==0&&pause_registered&&!pause_list_taken);
 }
 // Enter Mods directly, while preserving access to the previous hub.
 frame_cb(nullptr);assert(options_active);put(state_addr+0x14,static_page);put(static_page+0xec,observed_widget);
 fire(OPENRAC_UI_SHOW);assert(!options_active&&view==View::list&&direct_session&&get(widget_a+0x10)==1);
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ hub"));assert(view==View::hub);fire(OPENRAC_UI_BACK);assert(view==View::list);
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));assert(view==View::preferences);fire(OPENRAC_UI_BACK);assert(view==View::list);
 // Equipment prompts: enforce the actual footer width on every emitted
 // quad / text call, with keyboard, Xbox, PS, remapped and long bindings.
 for(int face:{0,1,2})for(float ar:{4.f/3.f,16.f/9.f,21.f/9.f}){
     aspect=ar;o.aspect=ar;Paint p{&o};p.aspect=ar;
     if(face){p.atlas=face==1?&npfonts::oxanium:&npfonts::rajdhani;p.font_image=font_images[face-1];}
     const float ns=std::min(1.f,(4.f/3.f)/ar)/.75f;
     for(const auto& label:{"Weapons","Gadgets","Hand Items","Back Packs","Foot Items","Ammo: 200/200","Lava Gun","Thruster-Pack","Gravity Boots","Hypnomatic"}){
         ink_top=448;ink_bottom=0;capture_ink=true;
         p.equipment_center(256,200,20,0xffffffff,label);
         capture_ink=false;
         assert(ink_bottom>ink_top&&std::abs((ink_top+ink_bottom)*.5f-200)<.02f);
     }
     // Main letter baseline must not shift as descenders enter the name.
     float cap_top=0;
     for(const auto& label:{"H","Hy","Hg","Hp","Hand Items"}){
         first_ink_top=448;ink_top=448;ink_bottom=0;capture_ink=true;
         p.equipment_label(256,200,20,0xffffffff,label);
         capture_ink=false;
         if(label[1]==0)cap_top=first_ink_top;
         assert(std::abs(first_ink_top-cap_top)<.02f);
         assert(ink_top>=188.f&&ink_bottom<=212.f);
     }
     for(int scheme:{OPENRAC_BUTTONS_KEYS,OPENRAC_BUTTONS_LETTERS,OPENRAC_BUTTONS_PLAYSTATION}){
         button_scheme=scheme;p.resolve_buttons();
         for(int binding_case:{0,1,2}){remapped=binding_case==1;long_binding=binding_case==2;
             for(bool exit:{true,false}){
                 const float center=256.f+((exit?279.f:377.f)-256.f)*ns;
                 prompt_left=center-40.f*ns;prompt_right=center+40.f*ns;
                 drawn_text.clear();const int before=image_calls;check_prompt_bounds=true;
                 p.gadget_prompt(center,288.f,80.f*ns,0xffffffff,exit);
                 check_prompt_bounds=false;
                 if(p.custom_font())assert(image_calls>before);
                 else assert(drawn_text.size()==2&&drawn_text.back()==(exit?"Exit":"Equip"));
             }
             for(int slot:{0,1,2}){
                 const float center=256.f+((slot==0?394.f:slot==1?274.f:377.f)-256.f)*ns;
                 const float maxw=(slot==0?52.f:slot==1?54.f:68.f)*ns;
                 prompt_left=center-maxw/2;prompt_right=center+maxw/2;
                 drawn_text.clear();int images_before=image_calls;check_prompt_bounds=true;
                 const float cy=slot==0?398.5f:288.f;
                 ink_top=448;ink_bottom=0;capture_ink=true;
                 p.equipment_prompt(center,cy,18,maxw,0xffffffff,slot==2?OPENRAC_UI_CROSS:OPENRAC_UI_TRIANGLE,slot==2?"Equip":"Exit");
                 capture_ink=false;
                 assert(ink_bottom>ink_top&&std::abs((ink_top+ink_bottom)*.5f-cy)<.02f);
                 check_prompt_bounds=false;
                 if(p.custom_font()){
                     assert(image_calls>images_before);
                     if(scheme==OPENRAC_BUTTONS_PLAYSTATION)assert(drawn_text.size()==1);
                     else assert(drawn_text.empty()); // no SDK pixel font for text bindings
                 }else{assert(drawn_text.size()==1);if(scheme==OPENRAC_BUTTONS_KEYS&&slot!=2&&binding_case==0)assert(drawn_text[0]=="[Bksp] Exit");}
             }
         }
     }
 }
 aspect=16.f/9.f;o.aspect=aspect;button_scheme=OPENRAC_BUTTONS_KEYS;remapped=long_binding=false;
 // Exercise both atlas paths with a generated local fixture, or fallback if absent.
 fire(OPENRAC_UI_CHOOSE,find_row("Native+ Options"));
 fire(OPENRAC_UI_CHOOSE,find_row("Appearance"));const int face_row=find_row("Overlay typeface");
 for(int face:{1,2,0}){
     fire(OPENRAC_UI_CHANGE,face_row,face);fire(OPENRAC_UI_FRAME);assert(typeface_pref==face&&snapshot.typeface==face);
     drawn_text.clear();int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls>before);
     if(face&&font_images[face-1]>0){assert(std::find(drawn_text.begin(),drawn_text.end(),"Native+ Options")==drawn_text.end());
         Paint p{&o};p.atlas=face==1?&npfonts::oxanium:&npfonts::rajdhani;p.font_image=font_images[face-1];
         assert(p.custom_font()&&p.width("WWWW",12)>p.width("iiii",12));
         assert(drawn_text.empty()); // all preferences text and keyboard footer labels use atlas
         p.resolve_buttons(); assert(p.expand_buttons(OPENRAC_UI_CROSS " Select")=="[Enter] Select");
         assert(p.expand_buttons(OPENRAC_UI_TRIANGLE " Back")=="[Bksp] Back");
         assert(p.width(OPENRAC_UI_TRIANGLE " Back",12)==p.width("[Bksp] Back",12));
         remapped=true;p.resolve_buttons();assert(p.expand_buttons(OPENRAC_UI_CROSS)=="[F]");remapped=false;
         button_scheme=OPENRAC_BUTTONS_LETTERS;p.resolve_buttons();assert(p.expand_buttons(OPENRAC_UI_CROSS " Select")=="[A] Select");
         drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());
         button_scheme=OPENRAC_BUTTONS_PLAYSTATION;p.resolve_buttons();assert(p.expand_buttons(OPENRAC_UI_TRIANGLE)==OPENRAC_UI_TRIANGLE);
         drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.size()==2&&drawn_text[0]==OPENRAC_UI_CROSS&&drawn_text[1]==OPENRAC_UI_TRIANGLE);
         button_scheme=OPENRAC_BUTTONS_KEYS;
         const auto saved=snapshot;
         for(auto v:{View::options,View::list,View::detail,View::hub}){
             snapshot.view=v; if(v==View::hub){snapshot.transparent=true;snapshot.rows.resize(6);snapshot.cursor=0;}
             drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());snapshot=saved;
         }
         snapshot.asking=true;drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_text.empty());snapshot=saved;
         auto quad=o.image_quad;o.image_quad=nullptr;assert(!p.custom_font());o.image_quad=quad;
     }
 }
 fire(OPENRAC_UI_HIDE);openrac_mod_unload();
 // A virtual Options row uses the original Mods carrier, without a second registration.
 extra_pref=true;assert(openrac_mod_load(&a,&m)==0);assert(pad_registered);
 put(state_addr+0x14,source_addr);put(state_addr+0x18,0);put(opt_list+0x1bc,8);frame_cb(nullptr);
 assert(options_active&&snapshot.rows.size()==12&&snapshot.cursor==8&&snapshot.rows[9].label=="Native+");
 assert(press(0)==0);assert(press(OPENRAC_PAD_DOWN)==0);frame_cb(nullptr);
 assert(virtual_selected&&snapshot.cursor==9&&get(opt_list+0x1bc)==8);
 assert(press(OPENRAC_PAD_DOWN)==0);assert(press(0)==0);assert(press(OPENRAC_PAD_UP)==0);frame_cb(nullptr);assert(snapshot.cursor==8);
 press(0);assert(press(OPENRAC_PAD_DOWN)==0);frame_cb(nullptr);press(0);
 assert(press(OPENRAC_PAD_DOWN)==OPENRAC_PAD_DOWN);put(opt_list+0x1bc,9);frame_cb(nullptr);assert(snapshot.cursor==10);
 press(0);assert(press(OPENRAC_PAD_UP)==OPENRAC_PAD_UP);put(opt_list+0x1bc,8);frame_cb(nullptr);assert(snapshot.cursor==9);assert(press(OPENRAC_PAD_UP)==0);press(0);
 // Native+ selection passes only the genuine Select through to the Mods carrier.
 assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS&&config_pending);put(state_addr+0x18,static_page);frame_cb(nullptr);assert(!options_active&&config_pending);
 put(state_addr+0x18,0);put(state_addr+0x14,static_page);fire(OPENRAC_UI_SHOW);assert(config_session&&view==View::preferences&&separate_session);
 assert(find_row("Back to Options")>=0&&find_row("Native+ hub")>=0);
 int bc=back_count;fire(OPENRAC_UI_BACK);assert(back_count==bc+1&&!page_visible);fire(OPENRAC_UI_HIDE);
 // Normal Mods opens only the installed mod browser when the extra row is active.
 put(state_addr+0x14,source_addr);put(opt_list+0x1bc,8);frame_cb(nullptr);press(0);press(OPENRAC_PAD_CROSS);assert(!config_pending);
 put(state_addr+0x14,static_page);fire(OPENRAC_UI_SHOW);assert(view==View::list&&separate_session&&!config_session);
 assert(std::find(labels.begin(),labels.end(),"Native+ Options")==labels.end());fire(OPENRAC_UI_HIDE);
 // Scroll viewport at the final native row, preserving the native action index.
 put(state_addr+0x14,source_addr);put(opt_list+0x1bc,10);frame_cb(nullptr);assert(snapshot.cursor==11&&snapshot.rows.size()==12);
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"Quit Game")!=drawn_text.end());assert(std::find(drawn_text.begin(),drawn_text.end(),"HelpDesk")==drawn_text.end());
 // Real input reports, including analogue translation and mouse hitboxes.
 a.input=[]()->const openrac_input*{return &input_state;};input_state.size=sizeof input_state;input_state.focused=1;
 put(opt_list+0x1bc,8);put(opt_list+0x278,8);frame_cb(nullptr);
 ++input_state.tick;press(0);++input_state.tick;assert(stick(230)==0);frame_cb(nullptr);assert(virtual_selected&&snapshot.cursor==9);
 ++input_state.tick;assert(stick(230)==0);frame_cb(nullptr);assert(snapshot.cursor==9);
 input_state.tick+=19;assert(stick(230)==OPENRAC_PAD_DOWN);put(opt_list+0x1bc,9);put(opt_list+0x278,9);frame_cb(nullptr);assert(snapshot.cursor==10);
 ++input_state.tick;assert(stick(128)==0);++input_state.tick;assert(stick(20)==OPENRAC_PAD_UP);put(opt_list+0x1bc,8);put(opt_list+0x278,8);frame_cb(nullptr);assert(snapshot.cursor==9);
 ++input_state.tick;stick(128);++input_state.tick;assert(stick(20)==0);frame_cb(nullptr);assert(snapshot.cursor==8);
 ++input_state.tick;stick(128);
 input_state.pointer_inside=1;input_state.pointer_x=.25f;input_state.pointer_y=(108.f+9.5f*(263.f/11.f))/448.f;input_state.mouse_dy=1;
 ++input_state.tick;assert(press(0)==0);frame_cb(nullptr);assert(snapshot.cursor==9&&virtual_selected);
 input_state.mouse_dy=0;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(0)==OPENRAC_PAD_CROSS&&config_pending);
 put(state_addr+0x18,static_page);frame_cb(nullptr);put(state_addr+0x18,0);put(state_addr+0x14,static_page);fire(OPENRAC_UI_SHOW);assert(view==View::preferences);
 input_state.mouse_pressed=0;input_state.pointer_y=(144.f+2.5f*std::min(24.f,151.f/rows.size()))/448.f;input_state.pointer_x=.5f;input_state.mouse_dy=1;++input_state.tick;press(0);assert(api->ui_cursor(self,page,-1)==2);
 input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;input_state.mouse_dy=0;++input_state.tick;assert(press(0)==OPENRAC_PAD_CROSS);fire(OPENRAC_UI_HIDE);
 input_state.mouse_pressed=0;input_state.pointer_inside=0;put(state_addr+0x14,source_addr);put(opt_list+0x1bc,8);put(opt_list+0x278,8);frame_cb(nullptr);++input_state.tick;press(0);
 // Mismatched native cursor copies: no write and no click confirmation.
 input_state.pointer_inside=1;input_state.pointer_x=.25f;input_state.pointer_y=(108.f+3.5f*(263.f/11.f))/448.f;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;put(opt_list+0x278,7);++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);assert(get(opt_list+0x1bc)==8&&get(opt_list+0x278)==7);
 // Mouse wheel advances overlay selection without selecting anything.
 input_state.mouse_pressed=0;input_state.wheel_y=-1;put(opt_list+0x278,8);++input_state.tick;assert(press(0)==0);frame_cb(nullptr);assert(snapshot.cursor==9);
 input_state.wheel_y=0;input_state.pointer_inside=0;level_now=2;click_guard={};frame_cb(nullptr);assert(!options_active&&press(OPENRAC_PAD_DOWN)==OPENRAC_PAD_DOWN);
 // Model a second planet: new page and widget identities, same validated list layout.
 constexpr uint32_t other_page=0x002A0000u,other_a=0x002A1000u,other_b=0x002A2000u,cam_page=0x002A3000u,cam_widget=0x002A4000u;
 a.relocate_data=[](uint32_t addr){return addr==0x00259328u?other_page:addr;};
 put(state_addr+0x14,other_page);put(other_page+0xec,other_a);put(other_page+0xf0,other_b);
 put(other_a,0x00355100);put(other_a+4,0x00355200);put(other_a+0x10,1);put(other_b,0x00355300);put(other_b+4,0x00355400);put(other_b+0x10,2);
 put(opt_list+0x1bc,8);put(opt_list+0x278,8);frame_cb(nullptr);assert(options_active&&options_level==2&&options_source==other_page&&snapshot.rows.size()==12);
 ++input_state.tick;press(0);++input_state.tick;assert(press(OPENRAC_PAD_DOWN)==0);frame_cb(nullptr);assert(virtual_selected&&snapshot.cursor==9);
 ++input_state.tick;press(0);++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS&&config_pending);
 put(state_addr+0x18,static_page);frame_cb(nullptr);assert(get(other_a+0x10)==1&&get(other_b+0x10)==2);
 put(state_addr+0x18,0);put(state_addr+0x14,static_page);fire(OPENRAC_UI_SHOW);assert(config_session&&view==View::preferences);fire(OPENRAC_UI_HIDE);
 // Camera: only exact argument of the validated table, with known callback pair.
 put(opt_table+20*5+12,cam_page);put(cam_page+0xec,cam_widget);put(cam_widget,0x0033c590);put(cam_widget+4,0x0033c738);put(cam_widget+0x10,1);
 put(gui+0x3D060u+0x2A8u,1);put(0x001A7BA4u,1);put(0x001A7BA8u,0);put(0x001A7BACu,2);
 put(state_addr+0x14,cam_page);frame_cb(nullptr);assert(camera_active&&!options_active&&snapshot.view==View::camera&&snapshot.cursor==1&&get(cam_widget+0x10)==5);opens_hidden(View::camera);
 assert(snapshot.rows[0].value=="Inverted"&&snapshot.rows[1].value=="Normal"&&snapshot.rows[2].value=="3 / 3");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::any_of(drawn_text.begin(),drawn_text.end(),[](const std::string& t){return t.rfind("Change camera rotation speed: ",0)==0;}));
 put(0x001A7BACu,1);frame_cb(nullptr);assert(snapshot.rows[2].value=="2 / 3");
 put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!camera_active&&get(cam_widget+0x10)==1&&!snapshot.visible);
 put(state_addr+0x18,0);put(state_addr+0x14,cam_page);put(cam_widget,0x00300000);frame_cb(nullptr);assert(!camera_active&&get(cam_widget+0x10)==1);put(cam_widget,0x0033c590);
 // Same table on another page cannot accidentally activate suppression.
 put(state_addr+0x14,other_page+0x800);frame_cb(nullptr);assert(!options_active&&!camera_active);
 // Real-world failure scenario: the executable symbol maps to an unrelated
 // address, but every live SDK clone has the same true Options parent.
 a.relocate_data=[](uint32_t addr){return addr;};
 constexpr uint32_t video_clone=0xE02E6000u,kbm_clone=0xE02E7000u;
 for(uint32_t child:{cam_page,video_clone,kbm_clone,static_page}){
    put(child+0xe0,other_page);put(child+0xec,cam_widget);put(child+0xf0,0);
 }
 put(opt_table+20*5+12,cam_page);
 put(opt_table+20*6+12,video_clone);
 put(opt_table+20*7+8,3);put(opt_table+20*7+12,kbm_clone);
 put(opt_table+20*8+8,3);put(opt_table+20*8+12,static_page);
 put(cam_widget,0x00355100);put(cam_widget+4,0x00355200);put(cam_widget+0x10,1);
 // Use a distinct camera widget callback pair (no symbol equality).
 put(cam_widget,0x00356100);put(cam_widget+4,0x00356200);
 put(state_addr+0x14,other_page);put(opt_list+0x1bc,8);put(opt_list+0x278,8);
 assert(native_options_page(2)!=other_page&&options_links(opt_table,11).parent==other_page);
 frame_cb(nullptr);assert(options_active&&snapshot.rows.size()==12&&options_status.find("table parent")!=std::string::npos);
 // Current OpenRAC inserts registered rows immediately after Controller.
 std::array<uint8_t,220> legacy_rows;
 std::memcpy(legacy_rows.data(),ram+opt_table,legacy_rows.size());
 constexpr unsigned current_order[]={0,1,2,3,7,8,4,5,6,9,10};
 for(unsigned i=0;i<11;++i)std::memcpy(ram+opt_table+20*i,legacy_rows.data()+20*current_order[i],20);
 frame_cb(nullptr);
 assert(options_active&&options_links(opt_table,11).parent==other_page&&mods_index==5);
 assert(snapshot.rows[4].label=="Keyb. and Mouse"&&snapshot.rows[5].label=="Mods"&&snapshot.rows[7].label=="Sound");
 put(state_addr+0x14,cam_page);frame_cb(nullptr);assert(camera_active&&get(cam_widget+0x10)==5);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active&&get(cam_widget+0x10)==1);
 put(opt_table+20*8+4,0x2d98);frame_cb(nullptr);assert(!options_active&&!snapshot.visible);
 std::memcpy(ram+opt_table,legacy_rows.data(),legacy_rows.size());
 frame_cb(nullptr);assert(options_active);
 theme_pref="beta";settings_cb(nullptr);frame_cb(nullptr);assert(!options_active&&!snapshot.visible); // Proto with Classic: the game's own page, as Default
 // Proto's other pages are Default's: the same rows, text and pictures.
 for(uint32_t at:{uint32_t(other_page),uint32_t(cam_page)}){
     std::vector<std::string> text[2];int images[2]{};size_t count[2]{};
     for(int proto=0;proto<2;++proto){
         theme_pref=proto?"beta":"default";weapon_theme_pref=2;put(state_addr+0x14,at);settings_cb(nullptr);frame_cb(nullptr);
         assert((at==cam_page?camera_active:options_active)&&snapshot.native_layout);
         drawn_text.clear();image_calls=0;overlay_callback(nullptr,&o);text[proto]=drawn_text;images[proto]=image_calls;count[proto]=snapshot.rows.size();
     }
     assert(!text[0].empty()&&text[0]==text[1]&&images[0]==images[1]&&count[0]==count[1]);
 }
 put(state_addr+0x14,other_page);
 // Changing colourway on Default restores Classic and keeps the native Options row order.
 theme_pref="default";weapon_theme_pref=2;settings_cb(nullptr);frame_cb(nullptr);
 assert(options_active&&snapshot.native_layout&&snapshot.weapon_theme==2&&snapshot.rows.size()==options_count);
 drawn_text.clear();default_banner_draws=default_icon_draws=0;overlay_callback(nullptr,&o);
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Options")!=drawn_text.end());
 // Default redraws the native layout: banner, one icon per known row.
 assert(default_banner_draws==1&&default_icon_draws>=int(snapshot.rows.size())-2);
 {   // Mouse rows follow the redrawn chevron rows.
     const int n=int(snapshot.rows.size());const float step=(default_rows_bottom-default_rows_top)/n;
     for(int i=0;i<n;++i){openrac_input in{};in.focused=1;in.pointer_inside=1;
         in.pointer_x=.5f+(158.f-256.f)/(512.f*.75f);in.pointer_y=(default_rows_top+step*i+step*.4f)/448.f;
         assert(pointer_row(in,View::options,true,n,0)==i);}
 }
 put(state_addr+0x14,cam_page);frame_cb(nullptr);assert(camera_active&&snapshot.weapon_theme==2);
 drawn_text.clear();default_banner_draws=0;overlay_callback(nullptr,&o);
 assert(default_banner_draws==1&&std::find(drawn_text.begin(),drawn_text.end(),"Camera")!=drawn_text.end());
 assert(std::any_of(drawn_text.begin(),drawn_text.end(),[](const std::string& t){return t.rfind("Up/Down movement: ",0)==0;}));
 for(int i=0;i<3;++i){openrac_input in{};in.focused=1;in.pointer_inside=1;in.pointer_x=.5f;in.pointer_y=default_submenu_row(View::camera,3,i)/448.f;
     assert(pointer_row(in,View::camera,true,3,0)==i);}
 // Video stays fully native: no overlay tint.
 put(state_addr+0x14,video_clone);frame_cb(nullptr);
 assert(!camera_active&&!options_active&&!snapshot.visible&&snapshot.view!=View::native_page);
 wash_rects=0;drawn_text.clear();image_calls=0;blend_now=0;overlay_callback(nullptr,&o);
 assert(wash_rects==0&&blend_now==0&&drawn_text.empty()&&image_calls==0);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 weapon_theme_pref=0;
 // A live theme change restores the Options widgets and the current child.
 theme_pref="default";settings_cb(nullptr);frame_cb(nullptr);
 assert(!options_active&&!snapshot.visible&&get(other_a+0x10)==1&&get(other_b+0x10)==2);
 theme_pref="native_plus";settings_cb(nullptr);frame_cb(nullptr);assert(options_active);
 put(state_addr+0x14,cam_page);frame_cb(nullptr);assert(camera_active);
 theme_pref="default";settings_cb(nullptr);frame_cb(nullptr);assert(!camera_active&&!snapshot.visible&&get(cam_widget+0x10)==1);
 theme_pref="native_plus";settings_cb(nullptr);frame_cb(nullptr);assert(camera_active);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 // Refuse if a child has an unrelated parent; no hidden widget flags survive.
 put(video_clone+0xe0,other_page+0x800);frame_cb(nullptr);assert(!options_active&&get(other_a+0x10)==1&&get(other_b+0x10)==2);
 put(video_clone+0xe0,other_page);frame_cb(nullptr);assert(options_active);
 // Verify true Camera on the new level (no name mapping) and restoration.
 put(state_addr+0x14,cam_page);frame_cb(nullptr);assert(camera_active&&get(cam_widget+0x10)==5);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active&&get(cam_widget+0x10)==1);
 // Mods suppression can validate its own descriptor even when no prior Options
 // probe was accepted; ensure the opaque fallback isn't required.
 validated_options_table=0;validated_options_level=-1;
 put(state_addr+0x14,static_page);fire(OPENRAC_UI_SHOW);assert(native_hidden&&snapshot.transparent&&get(cam_widget+0x10)==5);
 fire(OPENRAC_UI_HIDE);assert(get(cam_widget+0x10)==1);
 // Audio adapter: live original page, distinct widget, resident audio state.
 constexpr uint32_t sound_page=0x002A5000u,sound_widget=0x002A6000u,control_page=0x002A8000u;
 put(sound_page+0xe0,other_page);put(sound_page+0xec,sound_widget);
 put(sound_widget,0x00357100);put(sound_widget+4,0x00357200);put(sound_widget+0x10,1);
 put(opt_table+20*4+4,0x2d97);put(opt_table+20*4+8,3);put(opt_table+20*4+12,sound_page);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 put(gui+0x3D5C0u+0x2A8u,0);put(0x001A7B98,0);put(0x001A7B9C,512);put(0x001A7BA0,1024);
 put(state_addr+0x14,sound_page);frame_cb(nullptr);assert(sound_active&&!camera_active&&!options_active&&get(sound_widget+0x10)==5&&snapshot.view==View::sound);
 assert(snapshot.rows[0].value=="100%"&&snapshot.rows[1].value=="50%"&&snapshot.rows[2].value=="Stereo");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::any_of(drawn_text.begin(),drawn_text.end(),[](const std::string& t){return t.rfind("Sound effects volume:",0)==0;}));
 put(0x001A7BA0,0);put(0x001A7B9C,256);put(0x001A7B98,1);put(gui+0x3D5C0u+0x2A8u,2);frame_cb(nullptr);
 assert(snapshot.cursor==2&&snapshot.rows[0].value=="0%"&&snapshot.rows[1].value=="25%"&&snapshot.rows[2].value=="Mono");
 // The adapter cannot write volumes or capture the native input.
 assert(press(0x0080u)==0x0080u&&get(0x001A7B9C)==256);
 put(0x001A7B9C,1025);frame_cb(nullptr);assert(!sound_active&&get(sound_widget+0x10)==1&&!snapshot.visible);
 put(0x001A7B9C,512);frame_cb(nullptr);assert(sound_active);
 put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!sound_active&&get(sound_widget+0x10)==1);
 put(state_addr+0x18,0);put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 // Video remains native and produces a focused diagnostic.
 put(state_addr+0x14,video_clone);frame_cb(nullptr);assert(!sound_active&&!camera_active&&!options_active&&get(cam_widget+0x10)==1);
 assert(std::any_of(logs.begin(),logs.end(),[](const std::string& l){return l.find("Native+ submenu survey: Video")!=std::string::npos;}));
 // Controls uses two resident bytes and the actual two-row native cursor.
 constexpr uint32_t control_widget=0x002A9000u;
 put(control_page+0xe0,other_page);put(control_page+0xec,control_widget);
 put(control_widget,0x00358100);put(control_widget+4,0x00358200);put(control_widget+0x10,1);
 put(opt_table+20*3+4,0x2d61);put(opt_table+20*3+8,3);put(opt_table+20*3+12,control_page);
 // Keep the other two-toggle object and flags static, as seen in dev.28.
 put(gui+0x3D310u+0x2A8u,0);put(0x001A7B94u,0x00000101u);
 put(gui+0x3CDB0u+0x2A8u,0);put(0x001A7BB2u,0x00000001u);
 put(state_addr+0x14,control_page);frame_cb(nullptr);
 assert(controls_active&&!sound_active&&!camera_active&&!options_active&&get(control_widget+0x10)==5);
 assert(snapshot.view==View::controls&&snapshot.cursor==0&&snapshot.rows.size()==2);
 assert(snapshot.rows[0].label=="Vibration"&&snapshot.rows[0].value=="On"&&snapshot.rows[1].value=="Off");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::any_of(drawn_text.begin(),drawn_text.end(),[](const std::string& t){return t.rfind("Quick Select Pause: ",0)==0;}));
 put(gui+0x3CDB0u+0x2A8u,1);put(0x001A7BB2u,0x00000100u);frame_cb(nullptr);
 assert(snapshot.cursor==1&&snapshot.rows[0].value=="Off"&&snapshot.rows[1].value=="On");
 assert(get(gui+0x3D310u+0x2A8u)==0&&get(0x001A7B94u)==0x00000101u);
 assert(press(0x4000u)==0x4000u&&get(0x001A7BB2u)==0x00000100u);press(0);
 // Regression: a level can relocate the two byte symbols independently.
 constexpr uint32_t relocated_pause=0x001A8123u, relocated_vibration=0x001A8416u;
 a.relocate_data=[](uint32_t addr){return addr==0x001A7BB3u?relocated_pause:addr==0x001A7BB2u?relocated_vibration:addr;};
 put(0x001A7BB2u,0x00000101u);ram[relocated_pause]=0;ram[relocated_vibration]=1;
 frame_cb(nullptr);assert(controls_active&&snapshot.rows[0].value=="On"&&snapshot.rows[1].value=="Off");
 ram[relocated_vibration]=0;frame_cb(nullptr);assert(snapshot.rows[0].value=="Off"&&snapshot.rows[1].value=="Off");
 ram[relocated_pause]=1;frame_cb(nullptr);assert(snapshot.rows[1].value=="On"&&get(0x001A7BB2u)==0x00000101u);
 assert(std::any_of(logs.begin(),logs.end(),[](const std::string& l){return l.find("Native+ Controls state:")!=std::string::npos&&l.find("vibration@"+std::to_string(relocated_vibration)+"=0")!=std::string::npos;}));
 a.relocate_data=[](uint32_t addr){return addr;};
 // Invalid flags, cursor, page identity and transitions fall back without hiding.
 put(0x001A7BB2u,0x00000102u);frame_cb(nullptr);assert(!controls_active&&get(control_widget+0x10)==1&&!snapshot.visible);
 put(0x001A7BB2u,0x00000101u);frame_cb(nullptr);assert(controls_active);
 put(gui+0x3CDB0u+0x2A8u,2);frame_cb(nullptr);assert(!controls_active&&get(control_widget+0x10)==1);
 put(gui+0x3CDB0u+0x2A8u,1);frame_cb(nullptr);assert(controls_active);
 put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!controls_active&&get(control_widget+0x10)==1);
 put(state_addr+0x18,0);put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 put(state_addr+0x14,control_page);put(control_page+0xe0,other_page+0x800);frame_cb(nullptr);assert(!controls_active&&get(control_widget+0x10)==1);
 put(control_page+0xe0,other_page);
 // Real native submenu mouse handling: hover/click changes only the cursor,
 // then the native confirm input acts on the row. A page transition cancels it.
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 put(state_addr+0x14,control_page);put(gui+0x3CDB0u+0x2a8,0);frame_cb(nullptr);assert(controls_active);
 input_state.pointer_inside=1;input_state.pointer_x=.5f;input_state.pointer_y=213.f/448.f;input_state.mouse_dy=1;
 ++input_state.tick;assert(press(0)==0);assert(get(gui+0x3CDB0u+0x2a8)==1);frame_cb(nullptr);assert(snapshot.cursor==1);
 input_state.mouse_dy=0;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;
 assert(press(0)==OPENRAC_PAD_CROSS);assert(get(0x001A7BB2u)==0x00000101u);
 put(state_addr+0x18,other_page);assert(press(0)==0);frame_cb(nullptr);assert(!controls_active);
 input_state.mouse_pressed=0;put(state_addr+0x18,0);put(state_addr+0x14,other_page);frame_cb(nullptr);
 put(state_addr+0x14,sound_page);put(gui+0x3D5C0u+0x2a8,0);frame_cb(nullptr);assert(sound_active);
 input_state.pointer_y=213.f/448.f;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(0)==0&&get(gui+0x3D5C0u+0x2a8)==1);
 input_state.pointer_y=250.f/448.f;++input_state.tick;assert(press(0)==OPENRAC_PAD_CROSS&&get(gui+0x3D5C0u+0x2a8)==2);
 input_state.mouse_pressed=0;input_state.pointer_inside=0;
 // Replay the level-19 callback addresses, including HelpDesk in slot 3.
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 constexpr uint32_t subtitle_page=0x002AA000u,subtitle_widget=0x002AB000u,help_page=0x002AC000u,help_widget=0x002AD000u;
 put(cam_widget,0x0034A178);put(cam_widget+4,0x0034A2B8);
 put(subtitle_page+0xe0,other_page);put(subtitle_page+0xec,subtitle_widget);
 put(subtitle_widget,0x0034A3A0);put(subtitle_widget+4,0x0034A428);put(subtitle_widget+0x10,1);
 put(help_page+0xe0,other_page);put(help_page+0xec+3*4,help_widget);
 put(help_widget,0x0034A2E8);put(help_widget+4,0x0034A370);put(help_widget+0x10,1);
 put(opt_table+20*9+4,0x2d99);put(opt_table+20*9+8,3);put(opt_table+20*9+12,subtitle_page);put(opt_table+4,0x2d93);put(opt_table+8,3);put(opt_table+12,help_page);
 // No executable symbol match exists for these live widget callbacks.
 put(gui+0x3D900u+0x2a8,0);ram[0x001A7B96u]=1;
 put(state_addr+0x14,subtitle_page);frame_cb(nullptr);assert(toggles_active&&snapshot.title=="Subtitles"&&snapshot.rows.size()==1&&snapshot.rows[0].label=="Subtitles"&&snapshot.rows[0].value=="On"&&get(subtitle_widget+0x10)==5);
 ram[0x001A7B96u]=0;frame_cb(nullptr);assert(snapshot.rows[0].value=="Off");
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::any_of(drawn_text.begin(),drawn_text.end(),[](const std::string& t){return t.rfind("Subtitles: ",0)==0;}));
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active&&get(subtitle_widget+0x10)==1);
 put(gui+0x3D310u+0x2a8,1);ram[0x001A7B95u]=0;ram[0x001A7B94u]=1;
 put(state_addr+0x14,help_page);frame_cb(nullptr);assert(toggles_active&&snapshot.title=="HelpDesk"&&snapshot.cursor==1&&snapshot.rows[0].value=="Off"&&snapshot.rows[1].value=="On"&&snapshot.rows[0].label=="Text"&&snapshot.rows[1].label=="Voice");
 ram[0x001A7B95u]=1;ram[0x001A7B94u]=0;frame_cb(nullptr);assert(snapshot.rows[0].value=="On"&&snapshot.rows[1].value=="Off");
 put(help_widget+4,0x0034A500);frame_cb(nullptr);assert(!toggles_active&&!snapshot.visible); // unmatched callback, do not hide unknown page
 put(help_widget+0x10,1);put(help_widget+4,0x0034A370);frame_cb(nullptr);assert(toggles_active);
 ram[0x001A7B95u]=2;frame_cb(nullptr);assert(!toggles_active&&get(help_widget+0x10)==1);
 ram[0x001A7B95u]=1;put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 // Rebased callback layout on another level; correct parent and row required.
 level_now=3;frame_cb(nullptr);frame_cb(nullptr);assert(options_active);
 put(cam_widget,0x0035A178);put(cam_widget+4,0x0035A2B8);
 put(help_widget,0x0035A2E8);put(help_widget+4,0x0035A370);
 put(state_addr+0x14,help_page);frame_cb(nullptr);assert(toggles_active&&get(help_widget+0x10)==5);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active&&get(help_widget+0x10)==1);
 put(opt_table+4,0x2d99);put(state_addr+0x14,help_page);frame_cb(nullptr);assert(!toggles_active&&get(help_widget+0x10)==1);
 put(opt_table+4,0x2d93);put(state_addr+0x14,other_page);frame_cb(nullptr);assert(options_active);
 // A bogus Sound parent must be refused even with otherwise plausible values.
 put(state_addr+0x14,sound_page);put(sound_page+0xe0,other_page+0x800);frame_cb(nullptr);assert(!sound_active&&get(sound_widget+0x10)==1);
 // An arbitrary page using the same global table is not the parent.
 put(state_addr+0x14,other_page+0x800);frame_cb(nullptr);assert(!options_active&&!camera_active);
 // Root pause menu replay of the level-19 and level-1 logs.
 pause_theme=PauseTheme::native_plus;level_now=19;
 constexpr uint32_t root19=0x284f88u, root1=0x282f78u, rw=0x002B0000u, root_list=gui+0x39140u;
 put(root19+0xec,rw);put(rw,0x344578);put(rw+4,0x3446b0);put(rw+0x10,1);
 put(root_list+0x43c,5);put(root_list+0x440,1);put(root_list+0x444,7);put(root_list+0x448,1);put(root_list+0x44c,1);
 for(unsigned j=0;j<7;++j)put(root_list+0x418+j*4,1);
 put(state_addr+0x14,root19);frame_cb(nullptr);assert(root_active&&snapshot.view==View::pause_root&&snapshot.cursor==5&&snapshot.rows.size()==7&&snapshot.rows[5].label=="Options"&&get(rw+0x10)==5);opens_hidden(View::pause_root);
 drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"Paused")!=drawn_text.end()&&std::find(drawn_text.begin(),drawn_text.end(),"Quick Select")!=drawn_text.end());
 assert(press(OPENRAC_PAD_DOWN)==OPENRAC_PAD_DOWN&&press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS); // untouched native inputs
 theme_pref="beta";settings_cb(nullptr);frame_cb(nullptr);assert(snapshot.proto&&snapshot.cursor==5);
 drawn_text.clear();overlay_callback(nullptr,&o);
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Paused")==drawn_text.end());
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Special")!=drawn_text.end());
 input_state.pointer_inside=1;input_state.pointer_x=.5f;
 for(int i=0;i<7;++i){
     input_state.pointer_y=(proto_top+proto_step*i+proto_height/2)/448.f;
     assert(pointer_row(input_state,View::pause_root,true,7,0)==i);
     input_state.pointer_y=(proto_top+proto_step*i+proto_height+2)/448.f;
     assert(pointer_row(input_state,View::pause_root,true,7,0)==-1);
 }
 theme_pref="native_plus";settings_cb(nullptr);frame_cb(nullptr);
 // Layout and colourway are independent, including a live return to stock.
 for(const auto* layout:{"default","beta","native_plus"}){
     theme_pref=layout;
     for(int colour=1;colour<theme_count;++colour){
         weapon_theme_pref=colour;settings_cb(nullptr);frame_cb(nullptr);
         assert(root_active&&snapshot.weapon_theme==colour);
         assert(snapshot.native_layout==(theme_pref!="native_plus")&&snapshot.proto==(theme_pref=="beta"));
         drawn_text.clear();overlay_callback(nullptr,&o);
         assert(std::find(drawn_text.begin(),drawn_text.end(),"Weapons")!=drawn_text.end());
         assert(menu_colour(0x092D43FF,colour)==((weapon_palettes[colour].fill<<8)|255u));
     }
 }
 theme_pref="default";weapon_theme_pref=0;settings_cb(nullptr);frame_cb(nullptr);
 assert(!root_active&&!snapshot.visible&&get(rw+0x10)==1);
 theme_pref="native_plus";settings_cb(nullptr);frame_cb(nullptr);
 // Root-specific mouse hitboxes: hover, confirm, gap rejection and wheel skip.
 input_state.pointer_inside=1;input_state.pointer_x=.5f;input_state.pointer_y=(root_top+root_step*2+root_height/2)/448.f;input_state.mouse_dy=1;
 hover_sounds=0;++input_state.tick;assert(press(0)==0&&get(root_list+0x43c)==2);frame_cb(nullptr);assert(snapshot.cursor==2);
 // One sound a row, none on the same row again or when switched off.
 assert(hover_sounds==1);++input_state.tick;press(0);assert(hover_sounds==1);
 hover_sound=false;put(root_list+0x43c,3);++input_state.tick;press(0);assert(get(root_list+0x43c)==2&&hover_sounds==1);hover_sound=true;
 input_state.mouse_dy=0;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;input_state.pointer_y=(root_top+root_step*5+root_height/2)/448.f;
 ++input_state.tick;assert(press(0)==OPENRAC_PAD_CROSS&&get(root_list+0x43c)==5);
 // The rest of the click: Cross while the button is down, with and without
 // motion, then OpenRAC's queued steps and Cross. The game sees none of it.
 {
     input_state.mouse_pressed=0;input_state.mouse_held=OPENRAC_MOUSE_LEFT;input_state.pointer_y=(root_top+root_step*5+root_height/2)/448.f;
     for(int i=0;i<9;++i){input_state.mouse_dy=i%2?1.f:0.f;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);}
     input_state.mouse_held=0;input_state.mouse_dy=0;
     for(int i=0;i<4;++i){++input_state.tick;assert(press(i==3?OPENRAC_PAD_CROSS:OPENRAC_PAD_DOWN)==0);for(int k=0;k<4;++k){++input_state.tick;assert(press(0)==0);}}
     // Then buttons work again; other buttons always did.
     assert(click_guard.active);++input_state.tick;assert(press(OPENRAC_PAD_TRIANGLE)==OPENRAC_PAD_TRIANGLE);
     for(int i=0;i<click_quiet_ticks;++i){++input_state.tick;press(0);}
     assert(!click_guard.active);++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);
     // A second click is a second confirm, and one tick is one click even if
     // the page changes within it.
     input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);
     reset_pointer_input();assert(press(OPENRAC_PAD_CROSS)==0);
     ++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);
 }
 input_state.pointer_y=(root_top+root_height+3)/448.f;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0&&get(root_list+0x43c)==5);
 put(root_list+0x418+4*4,0);input_state.pointer_y=(root_top+root_step*4+root_height/2)/448.f;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0&&get(root_list+0x43c)==5);
 input_state.mouse_pressed=0;input_state.wheel_y=1;++input_state.tick;assert(press(0)==0&&get(root_list+0x43c)==3);frame_cb(nullptr);assert(snapshot.cursor==3);
 input_state.wheel_y=0;input_state.pointer_inside=0;put(root_list+0x418+4*4,1);
 put(root_list+0x43c,3);put(root_list+0x418,0);frame_cb(nullptr);assert(snapshot.cursor==3&&snapshot.rows[0].kind==OPENRAC_UI_TEXT);
 put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!root_active&&!snapshot.visible&&get(rw+0x10)==1);
 put(state_addr+0x18,0);put(root_list+0x444,5);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 put(root_list+0x444,7);put(rw+4,0x3446b4);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 put(rw+4,0x3446b0);frame_cb(nullptr);assert(root_active);
 put(root_list+0x43c,8);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 put(root_list+0x43c,3);frame_cb(nullptr);assert(root_active);
 put(state_addr+0x14,other_page);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1&&options_active);
 level_now=1;put(root1+0xec,rw);put(rw,0x33c920);put(rw+4,0x33ca58);put(state_addr+0x14,root1);frame_cb(nullptr);assert(root_active&&snapshot.cursor==3);
 theme_pref="default";settings_cb(nullptr);frame_cb(nullptr);assert(!root_active&&!snapshot.visible&&get(rw+0x10)==1);
 theme_pref="native_plus";settings_cb(nullptr);frame_cb(nullptr);assert(root_active&&snapshot.visible&&get(rw+0x10)==5);
 theme_pref="default";settings_cb(nullptr);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 pause_theme=PauseTheme::native_plus;level_now=3;put(state_addr+0x14,root19);put(other_page+0xe0,root19);put(rw,0x354578);put(rw+4,0x3546b0);put(cam_widget,0x35a178);put(cam_widget+4,0x35a2b8);
 frame_cb(nullptr);assert(root_active&&snapshot.cursor==3); // relocated callbacks with verified parent link
 put(other_page+0xe0,0);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 // Replay exact level 18 and 20 signatures from the dev.33 user log, with no live Options table.
 put(opt_list+0x1cc,0);put(opt_list+0x2f4,0);
 struct Replay{int level;uint32_t page,update,draw;};
 for(auto rec: {Replay{18,0x28b5a8,0x362850,0x362988},Replay{20,0x28d088,0x35c5c8,0x35c700}}){
    level_now=rec.level;put(rec.page+0xec,rw);put(rw,rec.update);put(rw+4,rec.draw);put(state_addr+0x14,rec.page);
    frame_cb(nullptr);assert(root_active&&snapshot.cursor==3&&get(rw+0x10)==5);
    put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);put(state_addr+0x18,0);
 }
 // A newly relocated root can be discovered before Options initializes its table.
 constexpr uint32_t unknown_root=0x28e000;level_now=7;
 a.relocate_data=[](uint32_t addr){return addr==0x00259328u?0x28e000u:addr;};
 put(unknown_root+0xec,rw);put(rw,0x355000);put(rw+4,0x355138);put(state_addr+0x14,unknown_root);
 frame_cb(nullptr);assert(root_active&&snapshot.cursor==3&&get(rw+0x10)==5);
 put(state_addr+0x18,other_page);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);put(state_addr+0x18,0);
 // Refuse mismatching callback spacing, unrelated pages and extra widgets.
 put(rw+4,0x355140);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);
 put(rw+4,0x355138);put(unknown_root+0xf0,rw);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);put(unknown_root+0xf0,0);
 put(state_addr+0x14,unknown_root+0x200);put(unknown_root+0x200+0xec,rw);frame_cb(nullptr);assert(!root_active&&get(rw+0x10)==1);

 // Weapons hybrid: reproduce the level-16 root/Weapons pair from dev.34.
 overhaul_weapons=true;level_now=16;constexpr uint32_t wr=2634936,wp=2637520,ww=1747768,wv=2637824,wo=gui+0x39590;
 put(wr+0xec,rw);put(rw,3400744);put(rw+4,3401056);put(rw+0x10,1);
 put(wp+0xe0,wr);put(wp+0xf4,ww);put(wp+0x114,wv);put(ww,3401104);put(ww+4,3401472);put(ww+0x10,1);put(wv,3454568);put(wv+4,3456232);put(wv+0x10,13);
 put(wo+0x4f8,1);put(wo+0x4fc,0);put(wo+0x500,0);
 constexpr uint32_t title_string=0x00510000;
 std::memcpy(ram+title_string,"Weapons",8);std::memcpy(ram+wo+0x4a0,"Ammo: 185/200",14);std::memcpy(ram+wo+0x4b8,"Lancer",7);
 constexpr uint32_t wl[]={0x210,0x258,0x2a0},strings[]={title_string,wo+0x4a0,wo+0x4b8};
 for(unsigned i=0;i<3;++i){auto pos=0x00511000u+i*16;put(wo+wl[i],pos);put(pos,float_bits(200.f));put(pos+4,float_bits(50.f));put(wo+wl[i]+0x40,strings[i]);put(wo+wl[i]+0x44,1);}
 pause_theme=PauseTheme::original; native_font_test=true; // Native pause presentation with enhanced equipment.
 put(state_addr+0x14,wp);frame_cb(nullptr);assert(weapons.source==wp&&snapshot.view==View::weapons&&snapshot.title=="Weapons"&&snapshot.hint=="Ammo: 185/200"&&snapshot.version=="Lancer");opens_hidden(View::weapons);
 assert(get(ww+0x10)==1&&get(wv+0x10)==13);for(auto off:wl)assert(get(wo+off+0x40)==0); // no visibility float: the text pointers
 // With one, as in the game, the pointers stay for Endgame and the float comes back on leaving.
 {for(unsigned i=0;i<3;++i){const auto gate=0x00511100u+i*16;put(wo+wl[i]+0x10,gate);put(gate,float_bits(1.f));}
  const auto hidden=[&]{for(unsigned i=0;i<3;++i)if(get(0x00511100u+i*16)||get(wo+wl[i]+0x40)!=strings[i])return false;return true;};
  const auto shown=[&]{for(unsigned i=0;i<3;++i)if(get(0x00511100u+i*16)!=float_bits(1.f)||get(wo+wl[i]+0x40)!=strings[i])return false;return true;};
  for(unsigned i=0;i<3;++i)put(wo+wl[i]+0x40,strings[i]);
  for(int visit=0;visit<3;++visit){frame_cb(nullptr);frame_cb(nullptr);assert(hidden()&&snapshot.version=="Lancer"&&snapshot.hint=="Ammo: 185/200");
   put(state_addr+0x18,wr);frame_cb(nullptr);assert(!weapons.source&&shown());put(state_addr+0x18,0);}
  put(wo+wl[2]+0x24,1);frame_cb(nullptr);assert(get(0x00511120u)==float_bits(1.f)&&!get(wo+wl[2]+0x40)); // shared float: as before
  put(state_addr+0x18,wr);frame_cb(nullptr);assert(shown());put(state_addr+0x18,0);put(wo+wl[2]+0x24,0);frame_cb(nullptr);assert(hidden());}
 // Weapons: use the same D-pad route for both left-stick axes. Preserve
 // unrelated buttons, right stick, duplicate polls and native D-pad input.
 auto weapon_report=[&](uint8_t x,uint8_t y,uint16_t held=0,bool neutralized=true){
    uint16_t raw=~held;uint8_t bytes[6]={uint8_t(raw),uint8_t(raw>>8),33,211,x,y};
    pad_cb(nullptr,0,bytes,6);assert(bytes[2]==33&&bytes[3]==211);
    assert(bytes[4]==(neutralized?128:x)&&bytes[5]==(neutralized?128:y));
    return uint16_t(~(uint16_t(bytes[0])|(uint16_t(bytes[1])<<8)));
 };
 input_state.mouse_dx=input_state.mouse_dy=0;input_state.mouse_pressed=0;input_state.mouse_held=0;
 auto weapon_stick_test=[&](){
    ++input_state.tick;assert(weapon_report(128,128)==0);
    ++input_state.tick;assert(weapon_report(20,145)==OPENRAC_PAD_LEFT);assert(weapon_report(20,145)==OPENRAC_PAD_LEFT);
    ++input_state.tick;assert(weapon_report(20,145)==0);
    input_state.tick+=19;assert(weapon_report(20,145)==OPENRAC_PAD_LEFT);
    ++input_state.tick;assert(weapon_report(20,145)==0);
    input_state.tick+=6;assert(weapon_report(20,145)==OPENRAC_PAD_LEFT);
    ++input_state.tick;assert(weapon_report(230,128)==OPENRAC_PAD_RIGHT);
    ++input_state.tick;assert(weapon_report(128,128)==0);
    ++input_state.tick;assert(weapon_report(150,150)==0);
    ++input_state.tick;assert(weapon_report(128,20)==OPENRAC_PAD_UP);
    ++input_state.tick;assert(weapon_report(128,230)==OPENRAC_PAD_DOWN);
    ++input_state.tick;assert(weapon_report(230,128,OPENRAC_PAD_LEFT)==OPENRAC_PAD_LEFT);
    ++input_state.tick;assert(weapon_report(128,128,OPENRAC_PAD_TRIANGLE)==OPENRAC_PAD_TRIANGLE);
    ++input_state.tick;assert(weapon_report(230,128,OPENRAC_PAD_CROSS)==(OPENRAC_PAD_RIGHT|OPENRAC_PAD_CROSS));
    ++input_state.tick;assert(weapon_report(128,128)==0);
 };
 weapon_stick_test(); // no custom shell
 input_state.captured=1;++input_state.tick;assert(weapon_report(20,128,0,false)==0);input_state.captured=0;

 std::strcpy(reinterpret_cast<char*>(ram+fake_exit),"\x12 Exit");
 assert(lookup_cb&&lookup_cb(0x2d4f)==int32_t(fake_blank)&&weapon_exit_replaced);
 assert(lookup_cb(0x3010)==int32_t(fake_swing));
 frame_cb(nullptr); // text capture must survive a tick between native and overlay drawing
 drawn_rects=0;drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_rects==0);assert(std::find(drawn_text.begin(),drawn_text.end(),"Lancer")!=drawn_text.end());
 assert(std::find(drawn_text.begin(),drawn_text.end(),"[Bksp] Exit")!=drawn_text.end()&&weapon_exit_replaced);
 // The name stays centred while it fits, then moves, then shrinks; never under Exit or the slanted edge.
 {const Paint p{&o};const auto at=[&](const char* text){drawn_text.clear();capture_ink=false;p.weapon_name(296,395.f,184,366,0xffffffff,text);assert(drawn_text.back()==text);return p.width(text,20.f);};
  check_prompt_bounds=true;prompt_left=184;prompt_right=366;
  for(const char* text:{"Lancer","Plasma Coil","Platinum Hyper Heavy Lancer","Platinum Experimental Heavy Bouncer","Platinum Experimental Ultra Mega Rocket Launcher"})at(text);
  check_prompt_bounds=false;}
 assert(std::string(reinterpret_cast<char*>(ram+fake_exit))=="\x12 Exit");
 // Opt-in shell: four independent native sprite resources, original cell/cursor/preview untouched.
 constexpr uint32_t sprite_data=0x00518000;
 for(unsigned i=0;i<4;++i){auto sprite=wo+weapon_shell_offsets[i],data=sprite_data+i*0x100;put(sprite,data);put(sprite+4,data+0x10);put(sprite+0xc,data+0x20);put(sprite+0x10,data+0x30);put(sprite+0x40,data+0x40);put(data,float_bits(250));put(data+4,float_bits(207));put(data+0x10,float_bits(1));put(data+0x14,float_bits(1));put(data+0x30,float_bits(1));}
 constexpr uint32_t cursor_resource=0x00519000,cell_resource=0x00519100;
 put(wo+0xe4+0x40,cursor_resource);put(wo+0x98+0x40,cell_resource);
 custom_weapons_shell=true;frame_cb(nullptr);assert(snapshot.weapons_shell);
 for(auto off:weapon_shell_offsets)assert(get(wo+off+0x40)==0);
 assert(get(wo+0xe4+0x40)==cursor_resource&&get(wo+0x98+0x40)==cell_resource&&get(wv+0x10)==13&&get(ww+0x10)==1);
 frame_cb(nullptr);assert(snapshot.weapons_shell);drawn_rects=0;
 for(float test_aspect:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=test_aspect;o.aspect=test_aspect;overlay_callback(nullptr,&o);}aspect=16.f/9.f;o.aspect=aspect;assert(drawn_rects>0);
 // Enable both slot resources after the deliberately incomplete layout above.
 put(sprite_data+0x20,0x60442D00);
 constexpr uint32_t cell_data=0x00519200,grid_origin=0x00519600;
 for(unsigned i=0;i<2;++i){auto sprite=wo+weapon_slot_offsets[i],data=cell_data+i*0x100;put(sprite,data);put(sprite+4,data+0x10);put(sprite+0xc,data+0x20);put(sprite+0x10,data+0x30);put(sprite+0x40,data+0x40);put(data,float_bits(250));put(data+4,float_bits(207));put(data+0x10,float_bits(1));put(data+0x14,float_bits(1));put(data+0x30,float_bits(1));}
 put(wo+0x498,grid_origin);put(grid_origin,float_bits(250));put(grid_origin+4,float_bits(207));
 custom_weapon_slots=true;frame_cb(nullptr);assert(snapshot.weapons_slots&&!snapshot.weapons_shift);weapon_stick_test();
 for(auto off:weapon_slot_offsets)assert(get(wo+off+0x40)==0);
 assert(get(wo+0xe4+0x40)==cursor_resource&&get(wv+0x10)==13);
 custom_weapon_shift=true;frame_cb(nullptr);assert(snapshot.weapons_shift&&guest_float(grid_origin)==238.f);weapon_stick_test();
 input_state.pointer_inside=1;input_state.pointer_x=.097f+2*.105f-12.f/512.f;input_state.pointer_y=.18f+3*.113f;input_state.mouse_dy=1;++input_state.tick;press(0);assert(get(wo+0x4fc)==2&&get(wo+0x500)==3);assert(weapon_report(20,128)==0);input_state.mouse_dy=0;
 for(float test_aspect:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=test_aspect;o.aspect=test_aspect;overlay_callback(nullptr,&o);}aspect=16.f/9.f;o.aspect=aspect;
 weapon_theme_pref=2;weapon_opacity_pref=50;frame_cb(nullptr);assert(snapshot.weapon_edge==0xBA98F2FF&&snapshot.weapon_fill==0x30204780);
 weapon_theme_pref=0;weapon_opacity_pref=91;
 // dev.115: slanted edges carry partial coverage, and two inks sharing a
 // pixel leave no gap for the game to show through.
 {using namespace classic_weapons;Mask m(16,16);polygon_on(m,16,16,{{0,0},{16,0},{16,16},{0,16}},panel);polygon_on(m,16,16,{{0,0},{16,0},{0,16}},trim);
  const auto c=coverage(m);const auto top=rgba(c,16,16,trim),under=rgba(c,16,16,panel,bit(trim));int partial=0;
  for(int y=0;y<16;++y)for(int x=0;x<16;++x){const int i=4*(y*16+x)+3;partial+=top[i]>0&&top[i]<255;
   if(x+y>=15)assert(under[i]==255);if(x+y<13)assert(under[i]==0&&top[i]==255);if(x+y==14)assert(under[i]==255);}
  assert(partial==16);
  const auto one=resolve(m,{0u,0x000000FFu,0xFFFFFFFFu,0u,0u});assert(one[4*(15*16)+3]==255&&one[4*(15*16)]>64&&one[4*(15*16)]<192);
  assert(chamfer_image>0);}
 // Classic reconstruction uses transparent cut-outs, no baked game art.
 assert(classic_ready());
 {using namespace classic_weapons;auto base=shell(),cells=slots(),margins=slot_margins();auto at=[](const Mask& m,int x,int y){return m.at(x*width/1649,y*height/928);};
  assert(at(base,330,170)==clear&&at(base,1080,220)==clear&&at(base,330,208)==clear);
  assert(at(base,500,70)==panel&&at(base,1100,740)==panel&&at(base,1060,815)==panel);
  // dev.116: one shade of fill; the dark ink never touches it.
  for(int y=0;y+1<base.h*samples;++y)for(int x=0;x+1<base.w*samples;++x){const size_t i=size_t(y)*base.w*samples+x;
   for(size_t j:{i+1,i+size_t(base.w)*samples})assert(!((base.ink[i]==panel&&base.ink[j]==shadow)||(base.ink[i]==shadow&&base.ink[j]==panel)));}
  assert(at(base,240,110)==panel&&at(base,240,130)==trim&&at(base,260,110)==panel);
  assert(at(cells,330,170)==clear&&at(cells,330,125)==trim&&at(cells,330,150)==clear);
  for(int r=0;r<6;++r)for(int c=0;c<4;++c){
   int x=int(269.f+129.8f*c),y=int(124.f+104.9f*r);
   assert(at(base,x+58,y+85)==clear&&at(cells,x+58,y+85)==clear);
   assert(at(cells,x+58,y+93)==trim);
   assert(at(margins,x+58,y+40)==clear&&at(margins,x+58,y+85)==clear);
   assert(at(margins,x+10,y+40)==shadow&&at(margins,x+106,y+40)==shadow);
   for(int yy=9;yy<77;++yy)for(int xx=19;xx<98;++xx)assert(at(margins,x+xx,y+yy)==clear);
   assert(at(base,x+58,y-2)==panel);
  }
  // One outline: nothing but fill between the grid's corner, the ammo
  // plate and the name plate, and the same gap between those two.
  for(int x=640;x<1360;++x)assert(at(base,x,781)==panel);
  for(int y=745;y<785;++y)assert(at(base,780-(785-y)/4,y)==panel);
  assert(at(base,260,130)==panel&&at(base,230,140)==clear&&at(base,768,65)==panel);
  assert(at(base,1345,62)!=clear&&at(base,1080,220)==clear);
 }
 custom_weapon_classic=true;frame_cb(nullptr);assert(snapshot.weapons_shell&&snapshot.weapons_classic&&snapshot.weapons_slots&&!snapshot.weapons_shift&&guest_float(grid_origin)==250.f);
 assert(snapshot.weapons_underlay&&get(wo+0x40)==sprite_data+0x40);
 assert(get(sprite_data+0x20)==0x74442D00);
 assert(get(wo+0x98+0x40)==0&&get(wo+0x3b4+0x40)==cell_data+0x140&&get(wo+0xe4+0x40)==cursor_resource);
 classic_native_underlay=false;frame_cb(nullptr);assert(!snapshot.weapons_underlay&&get(wo+0x40)==0&&get(sprite_data+0x20)==0x60442D00);
 assert(snapshot.cursor==int(get(wo+0x4fc)+4*get(wo+0x500)));
 {int before=image_calls;checking_slot_margins=true;margin_calls=0;overlay_callback(nullptr,&o);checking_slot_margins=false;assert(image_calls>=before+28&&margin_calls==23);}
 classic_native_underlay=true;frame_cb(nullptr);assert(snapshot.weapons_underlay&&get(wo+0x40)==sprite_data+0x40);
 weapon_theme_pref=2;weapon_opacity_pref=50;frame_cb(nullptr);assert(snapshot.weapons_underlay&&get(wo+0x40)==sprite_data+0x40&&get(sprite_data+0x20)==0x40472030);
 // SDK item-colour outputs are guest stack locals. Preserve original non-blue progression.
 assert(item_colors_cb&&weapons.themed);
 constexpr uint32_t col_a=0xE00FF000,col_b=col_a+4,col_c=col_a+8;
 item_colors_cb(1,col_a,col_b,col_c);
 assert(get(col_a)==theme_guest_blue(fake_xp1,0xBA98F2u)&&get(col_a)!=fake_xp1);
 assert(get(col_c)==fake_icon_color); // icons keep the colour the game or another mod gave them
 fake_xp1=0x6049C1FF;fake_xp2=0x60001EFF;fake_icon_color=0x8080C0FF;
 item_colors_cb(1,col_a,col_b,col_c);assert(get(col_a)==fake_xp1&&get(col_b)==fake_xp2&&get(col_c)==fake_icon_color);
 fake_xp1=fake_xp2=0x55F0C070;fake_icon_color=0x80F0F0B0;
 put(state_addr+0x18,wr);item_colors_cb(1,col_a,col_b,col_c);assert(get(col_a)==fake_xp1&&get(col_c)==fake_icon_color);put(state_addr+0x18,0);
 item_colors_cb(1,0x00516020,col_b,col_c);assert(get(col_b)==fake_xp2&&get(col_c)==fake_icon_color);
 drawn_shadow=0;overlay_callback(nullptr,&o);assert(drawn_shadow==0x21152FFFu);
 weapon_opacity_pref=91;
 weapon_theme_pref=0;frame_cb(nullptr);item_colors_cb(1,col_a,col_b,col_c);assert(get(col_a)==fake_xp1&&get(col_c)==fake_icon_color);drawn_shadow=0;overlay_callback(nullptr,&o);assert(drawn_shadow==0x082D42FFu);assert(snapshot.weapons_underlay&&get(wo+0x40)==sprite_data+0x40);
 // HD assets and mapping: preserve the XP outputs and native icon fallback.
 assert(hd_weapons::slot("Heavy Lancer")==0&&hd_weapons::slot("Mega Heavy Lancer")==0&&hd_weapons::slot("RYNO II")==22&&hd_weapons::slot("Zodiac")==21&&hd_weapons::slot("Other Mod Weapon")==-1);
 assert(hd_weapons::slot("Ultra Megaturret ")==5&&hd_weapons::slot("Megaturret")==5&&hd_weapons::slot("Ultra Mega Rocket")==11&&hd_weapons::slot("Mega Rocket")==11&&hd_weapons::slot("Mega Decoy")==20);
 for(const char* name:{"Synthenoid","Synthenoids","Kilonoid","Kilonoids","Mega Synthenoid","Mega Kilonoid","Ultra Kilonoid"})assert(hd_weapons::slot(name)==8);
 for(int i=0;i<24;++i)assert(hd_weapon_images[i]<=0); // no bundled textures
 hd_pref=true;frame_cb(nullptr);assert(!hd_weapon_icons); // enabled during an open visit: native until next visit
 constexpr uint32_t icon_position=0x00516400;
 constexpr const char* hd_names[]={"Lancer","Gravity Bomb","Chopper","Seeker Gun","Pulse Rifle","Miniturret Glove","Blitz Gun","Shield Charger","Synthenoid","Lava Gun","Bouncer","Minirocket Tube","Plasma Coil","Hoverbomb Gun","Spiderbot Glove","Sheepinator","Tesla Claw","Bomb Glove","Walloper","Visibomb Gun","Decoy Glove","Zodiac","RYNO II","Clank Zapper"};
 for(int i=0;i<24;++i){
     const int item=preload_items[i],record=i+1;ram[0x00139568+item]=record;
     put(0x00239BA0+record*0xE0+8,0x3100+i);
     put(0x00239BA0+record*0xE0+0x3c,0xabcd0000u|runtime_fixture::hud_id(i+1));
     std::strcpy(reinterpret_cast<char*>(ram+0x00610000+i*128),hd_names[i]);
 }
 auto pos_icon=[&](int slot){put(wo+0x378,icon_position);put(icon_position,float_bits(49.7f+53.5f*(slot%4)));put(icon_position+4,float_bits(58.f+47.f*(slot/4)));};
 const int first_item=preload_items[0];
 pos_icon(0);const int before_preload=next_image;
 item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&next_image==before_preload&&hd_weapon_seen.load()==0);
 // First safe gameplay frame generates only four; no uploads while paused early.
 phase=OPENRAC_PLAY_PLAYING;frame_cb(nullptr);assert(next_image==before_preload+4&&!runtime_preload_complete);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(!hd_weapon_icons);pos_icon(0);
 item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&next_image==before_preload+4);
 frame_cb(nullptr);assert(!hd_weapon_icons&&next_image==before_preload+4);
 phase=OPENRAC_PLAY_PLAYING;
 for(int i=0;i<5;++i)frame_cb(nullptr);
 assert(runtime_preload_complete&&next_image==before_preload+24);
 frame_cb(nullptr);assert(next_image==before_preload+24);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(hd_weapon_icons);
 const int warm_uploads=next_image;
 pos_icon(0);item_colors_cb(first_item,col_a,col_b,col_c);assert((get(col_c)&0xff000000u)==0&&get(col_a)==fake_xp1&&get(col_b)==fake_xp2&&hd_weapon_seen.load()==1);
 {int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls>=before+6);}
 hd_weapon_seen.store(0);const int saved_hd=hd_weapon_images[0];hd_weapon_images[0]=-1;item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&hd_weapon_seen.load()==0);hd_weapon_images[0]=saved_hd;
 put(icon_position,float_bits(200.f));item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&hd_weapon_seen.load()==0);
 reset_hd_grid();
 for(int i=0;i<24;++i){pos_icon(i);item_colors_cb(preload_items[i],col_a,col_b,col_c);assert((get(col_c)&0xff000000u)==0&&get(col_a)==fake_xp1&&get(col_b)==fake_xp2);}
 assert(hd_weapon_seen.load()==0xFFFFFFu&&next_image==warm_uploads);
 // Upscaled icons are drawn in the game's colour under every theme, and in
 // another mod's, whichever of the two was loaded first.
 {const int theme_before=weapon_theme_pref;const uint32_t icon_before=fake_icon_color;
  const auto show=[&]{for(int i=0;i<24;++i){pos_icon(i);all_item_colors(preload_items[i],col_a,col_b,col_c);assert(!(get(col_c)>>24));}};
  const auto all=[&](uint32_t colour){return std::all_of(hd_weapon_tints.begin(),hd_weapon_tints.begin()+24,[&](uint32_t t){return t==guest_to_overlay(colour);});};
  for(int theme=0;theme<theme_count;++theme){weapon_theme_pref=theme;
   for(uint32_t colour:{0x80F0F0B0u,0x8080C0FFu,0x80FFD4C0u}){fake_icon_color=colour;frame_cb(nullptr);show();assert(all(colour));}} // blue, gold, a platinum mod loaded before Native+
  fake_icon_color=0x80F0F0B0u;later_mod_rgb=0x00FFD4C0u;
  a.stack_push=[](uint32_t size,uint32_t* saved)->uint32_t{assert(size>=12);++stack_depth;*saved=0xE00FE000u;return 0xE00FD000u;};
  a.stack_pop=[](uint32_t saved){assert(saved==0xE00FE000u);--stack_depth;};
  const auto function_before=a.function;const auto* api_before=api;
  a.function=[](const char* name)->void*{return !std::strcmp(name,"Item_Colors")?reinterpret_cast<void*>(&all_item_colors):!std::strcmp(name,"Text_ById")?reinterpret_cast<void*>(&all_texts):nullptr;};
  static openrac_api with_entry;with_entry=a;api=&with_entry; // asked once per interface
  show();frame_cb(nullptr);assert(all(0x80FFD4C0u)&&!stack_depth);
  show();assert(all(0x80FFD4C0u)); // not the game's colour in between
  later_mod_rgb=0x000000FFu;frame_cb(nullptr);assert(all(0x800000FFu)); // a tier's cycling colour
  // Slim's Endgame: a border in the tier's colour, known by the weapon's name.
  // It would draw one itself while the page's icon widget holds an icon.
  {const uint32_t pair=0x00516500;put(wo+0x3AC,pair);put(pair,float_bits(60025.f));static bool drew;drew=false;
   framework_swaps=[]()->int{drew|=get(0x00516500)!=0;return 0;};
   const auto kept=std::string(reinterpret_cast<char*>(ram+0x00610000));
   // As in a level: Native+'s own original has the game's name, and only the entry has Endgame's.
   const auto at_before=a.function_at;static decltype(a.function_at) others;others=at_before;with_entry.function_at=[](uint32_t addr)->void*{assert(addr!=0x00288FB8u);return others(addr);};
   const auto name=[&](const char* text){std::strcpy(reinterpret_cast<char*>(ram+0xE0110F80),text);later_mod_text=0x3100;frame_cb(nullptr);assert(reinterpret_cast<char*>(ram+0x00610000)==kept);return hd_weapon_outlines[0];};
   const auto quads=[&]{const int before=image_calls;overlay_callback(nullptr,&o);return image_calls-before;};
   assert(!name("Platinum Hyper Heavy Lancer")&&!drew);const int plain=quads(); // without Endgame a name is only a name
   endgame_loaded=true;
   assert(name("Platinum Hyper Heavy Lancer")==0xFF9600FFu&&name("Gold Seraph Heavy Lancer")==0xC9768BFFu&&name("Quantum Zodiac")==0x6E038FFFu&&name("Platinum Experimental Heavy Lancer")==0x094122FFu);
   assert(quads()==plain+12&&!hd_weapon_outlines[1]&&get(pair)==float_bits(60025.f));
   show();assert(!drew); // nor in the game's own drawing, under Native+'s icon
   assert(!name("Carbonox II Heavy Lancer")&&!name("Platinum Ultra Heavy Lancer")&&quads()==plain&&!drew);
   assert(name("Platinum Hyper Heavy Lancer"));endgame_loaded=false;assert(!name(kept.c_str()));later_mod_text=0;with_entry.function_at=at_before;framework_swaps=nullptr;put(wo+0x3AC,0);frame_cb(nullptr);}
  later_mod_rgb=0;fake_icon_color=0x8080C0FFu;frame_cb(nullptr);assert(all(0x8080C0FFu)&&hd_weapon_seen.load()==0xFFFFFFu);
  const int asked=colours_asked;frame_cb(nullptr);assert(colours_asked==asked+24);
  a.function=function_before;a.stack_push=nullptr;a.stack_pop=nullptr;api=api_before;
  weapon_theme_pref=theme_before;fake_icon_color=icon_before;frame_cb(nullptr);
  for(int i=0;i<24;++i){pos_icon(i);item_colors_cb(preload_items[i],col_a,col_b,col_c);}}
 for(int i=0;i<24;++i)assert(hd_weapon_images[i]>0&&hd_weapon_items[i]==preload_items[i]&&hd_weapon_ids[i]==runtime_fixture::hud_id(i+1));
 // A different item sharing a name must stay native and must not evict the cache.
 ram[0x00139568+63]=63;put(0x00239BA0+63*0xE0+8,0x3100);put(0x00239BA0+63*0xE0+0x3c,60025);
 pos_icon(0);item_colors_cb(63,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&!(hd_weapon_seen.load()&1u)&&hd_weapon_images[0]==saved_hd);
 item_colors_cb(first_item,col_a,col_b,col_c);assert((get(col_c)&0xff000000u)==0&&(hd_weapon_seen.load()&1u));
 assert(next_image==warm_uploads);
 // A changed record is native until the next safe gameplay preload, not uploaded by the hook.
 std::strcpy(reinterpret_cast<char*>(ram+0x00610000+8*128),"Kilonoid");
 pos_icon(8);const int old_upgrade_image=hd_weapon_images[8];
 put(0x00239BA0+9*0xE0+0x3c,runtime_fixture::upgrade_icon);
 item_colors_cb(preload_items[8],col_a,col_b,col_c);
 assert(hd_weapon_images[8]==old_upgrade_image&&get(col_c)==fake_icon_color&&next_image==warm_uploads);
 phase=OPENRAC_PLAY_PLAYING;frame_cb(nullptr);assert(runtime_preload_complete&&next_image==warm_uploads+1);
 assert(hd_weapon_ids[8]==runtime_fixture::upgrade_icon&&hd_weapon_images[8]!=old_upgrade_image);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(hd_weapon_icons);
 for(int i=0;i<24;++i){pos_icon(i);item_colors_cb(preload_items[i],col_a,col_b,col_c);assert((get(col_c)&0xff000000u)==0&&get(col_a)==fake_xp1&&get(col_b)==fake_xp2);}
 {int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls>=before+24);}
 // The weapon in the hand has the white slot, by its item or by its record.
 {const uint32_t cells=0x00259F58;std::vector<uint8_t> stock(ram+cells,ram+cells+240);const uint32_t held=get(state_addr+0x40);
  for(int i=0;i<24;++i){ram[cells+10*i+6]=uint8_t(preload_items[i]);ram[cells+10*i+7]=0;}
  const auto drawn=[&]{frame_cb(nullptr);const int before=image_calls;overlay_callback(nullptr,&o);return image_calls-before;};
  put(state_addr+0x40,0);const int plain=drawn();assert(snapshot.weapon_equipped==-1);
  for(int i:{0,9,23}){put(state_addr+0x40,preload_items[i]);assert(drawn()==plain+1&&snapshot.weapon_equipped==i);}
  int other=1;while(std::find(std::begin(preload_items),std::end(preload_items),other)!=std::end(preload_items))++other;
  const uint8_t record=ram[0x00139568+other];ram[0x00139568+other]=0;
  put(state_addr+0x40,other);assert(drawn()==plain&&snapshot.weapon_equipped==-1); // a gadget
  ram[0x00139568+other]=ram[0x00139568+preload_items[5]];assert(drawn()==plain+1&&snapshot.weapon_equipped==5);
  ram[0x00139568+other]=record;
  ram[cells+6]=ram[cells+16]=33;put(state_addr+0x40,33);assert(drawn()<=plain&&snapshot.weapon_equipped==-1); // two custom weapons
  put(state_addr+0x40,held);std::copy(stock.begin(),stock.end(),ram+cells);frame_cb(nullptr);
  for(int i=0;i<24;++i){pos_icon(i);item_colors_cb(preload_items[i],col_a,col_b,col_c);}}
 // Custom Weapon Framework's second page: page 1's icons must not stay over it.
 {const uint32_t cells=0x00259F58;std::vector<uint8_t> stock(ram+cells,ram+cells+240);
  const auto draw_page1=[&]{for(int i=0;i<24;++i){pos_icon(i);item_colors_cb(preload_items[i],col_a,col_b,col_c);}};
  // Any framework version: item 33 in a cell. No line of ours without the service.
  assert(!weapon_framework&&hd_weapon_seen.load()==0xFFFFFFu);
  ram[cells+10*0+6]=33;ram[cells+10*0+7]=0;frame_cb(nullptr);
  assert(hd_weapon_seen.load()==0&&hd_weapon_icons&&snapshot.view==View::weapons&&snapshot.page_line.empty());
  pos_icon(0);item_colors_cb(33,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&hd_weapon_seen.load()==0); // the game's own icon stays
  const int quiet=image_calls;overlay_callback(nullptr,&o);const int page2_images=image_calls-quiet;
  std::copy(stock.begin(),stock.end(),ram+cells);frame_cb(nullptr);draw_page1();
  assert(hd_weapon_seen.load()==0xFFFFFFu);{const int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls-before==page2_images+24);}
  // An older service has no pages: it keeps its line.
  a.service_find=fake_service_find;framework_size=offsetof(orw_service_v1,level_info);find_weapon_framework();assert(!weapon_framework);
  framework_size=sizeof(orw_service_v1);find_weapon_framework();assert(weapon_framework);
  framework_now.screen=ORW_SCREEN_WEAPONS;framework_now.page=framework_now.page_count=1;
  std::strcpy(framework_now.prev_label,"LT");std::strcpy(framework_now.next_label,"RT");
  frame_cb(nullptr);assert(snapshot.page_line.empty()&&framework_claims==0); // no custom weapons
  framework_now.page_count=2;frame_cb(nullptr);
  assert(snapshot.page_line=="1/2 > RT"&&framework_claim==1&&hd_weapon_seen.load()==0xFFFFFFu);
  framework_now.page=2;frame_cb(nullptr);
  assert(snapshot.page_line=="LT < 2/2"&&framework_claims==1&&hd_weapon_seen.load()==0);
  // The custom weapon in the hand is marked: three share item 33, and the framework
  // gives each cell another item while the game draws it, unless it should be lit.
  {static int drawn=0,active=-1,stock=0;const uint32_t held=get(state_addr+0x40);const std::vector<uint8_t> all(ram+cells,ram+cells+240);
   std::fill(ram+cells,ram+cells+240,uint8_t(0));for(int i:{0,1,2}){ram[cells+10*i+6]=33;framework_now.weapon[i]=uint32_t(i+7);}
   framework_swaps=[]{for(int i:{0,1,2})ram[0x00259F58+10*i+6]=33;
    if(stock){if(drawn==active)ram[0x00259F58+10*drawn+6]=uint8_t(stock);}else if(drawn!=active)ram[0x00259F58+10*drawn+6]=9;return 0;};
   const auto page=[&](int lit,int hand){active=lit;stock=hand;frame_cb(nullptr);for(drawn=0;drawn<3;++drawn)item_colors_cb(33,col_a,col_b,col_c);
    for(int i:{0,1,2})ram[cells+10*i+6]=33;frame_cb(nullptr);return snapshot.weapon_equipped;};
   put(state_addr+0x40,33);framework_hand=8;
   for(int i:{1,0,2})assert(page(i,0)==i);           // in the hand, then two picks
   frame_cb(nullptr);assert(snapshot.weapon_equipped==2); // a frame without drawing keeps it
   assert(page(-1,0)==-1);                            // it is on another page
   put(state_addr+0x40,5);assert(page(2,5)==2&&page(-1,5)==-1); // a stock weapon in the hand: a pick, none
   // Native+ loaded first: its hook runs inside the framework's, before the item of the cell drawn
   // is given, and its frame callback before the framework puts the last one back.
   framework_swaps=nullptr;
   const auto inside=[&](int lit,int hand){for(int turn=0;turn<2;++turn){
    for(int c=0;c<3;++c){item_colors_cb(33,col_a,col_b,col_c);for(int i:{0,1,2})ram[cells+10*i+6]=33;
     if(hand){if(c==lit)ram[cells+10*c+6]=uint8_t(hand);}else if(c!=lit)ram[cells+10*c+6]=9;}
    frame_cb(nullptr);for(int i:{0,1,2})ram[cells+10*i+6]=33;}return snapshot.weapon_equipped;};
   put(state_addr+0x40,33);framework_hand=9; // the last cell's weapon is in the hand
   for(int i:{2,0,1,2,-1})assert(inside(i,0)==i);
   put(state_addr+0x40,5);for(int i:{2,0,-1})assert(inside(i,5)==i);
   framework_hand=8;
   // An older framework lights every cell: the service tells the one in the hand.
   put(state_addr+0x40,33);framework_swaps=nullptr;custom_glow={};custom_glow_seen=false;frame_cb(nullptr);assert(snapshot.weapon_equipped==1);
   for(int i=0;i<3;++i)item_colors_cb(33,col_a,col_b,col_c);frame_cb(nullptr);assert(snapshot.weapon_equipped==1);
   framework_hand=0;put(state_addr+0x40,held);std::fill(std::begin(framework_now.weapon),std::end(framework_now.weapon),0u);
   std::copy(all.begin(),all.end(),ram+cells);}
  framework_now.page=1;frame_cb(nullptr);draw_page1();assert(hd_weapon_seen.load()==0xFFFFFFu);
  // The line goes back when Native+ no longer draws the page.
  custom_weapons_shell=false;frame_cb(nullptr);assert(framework_claim==0&&snapshot.page_line.empty());
  custom_weapons_shell=true;frame_cb(nullptr);assert(framework_claim==1);
  weapon_framework=nullptr;page_line_claimed=page_line_drawn=false;framework_claims=0;a.service_find=nullptr;
  frame_cb(nullptr);draw_page1();}
 put(icon_position,float_bits(200.f));item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color);
 // A fresh load of the same level cannot use the old GPU cache.
 phase=OPENRAC_PLAY_PLAYING;frame_cb(nullptr); // close old page before the mock replaces the level
 ++loads_now;const int before_reload=next_image;frame_cb(nullptr);
 assert(!runtime_preload_complete&&runtime_loads==loads_now&&next_image==before_reload+4);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(!hd_weapon_icons);pos_icon(0);
 item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color&&next_image==before_reload+4);
 phase=OPENRAC_PLAY_PLAYING;for(int i=0;i<5;++i)frame_cb(nullptr);
 assert(runtime_preload_complete&&next_image==before_reload+24);
 assert(std::count_if(logs.begin(),logs.end(),[](const auto& line){return line.find("disk hit uploaded")!=std::string::npos;})>=24);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(hd_weapon_icons);
#ifndef NATIVEPLUS_WITH_XBRZ
 // Offline regression: algorithm switches occur only during gameplay.
 const int before_switch=next_image;upscaler_pref=1;frame_cb(nullptr);
 assert(runtime_upscaler==nativeplus::icons::Upscaler::bicubic&&next_image==before_switch);
 phase=OPENRAC_PLAY_PLAYING;for(int i=0;i<6;++i)frame_cb(nullptr);
 assert(runtime_upscaler==nativeplus::icons::Upscaler::xbrz&&runtime_preload_complete&&next_image==before_switch);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);pos_icon(0);item_colors_cb(first_item,col_a,col_b,col_c);assert(get(col_c)==fake_icon_color);
 upscaler_pref=0;phase=OPENRAC_PLAY_PLAYING;for(int i=0;i<6;++i)frame_cb(nullptr);
 assert(runtime_upscaler==nativeplus::icons::Upscaler::bicubic&&next_image==before_switch+24);
 phase=OPENRAC_PLAY_MENU;frame_cb(nullptr);assert(hd_weapon_icons);
#endif
 hd_pref=false;frame_cb(nullptr);assert(!hd_weapon_icons&&hd_weapon_seen.load()==0);put(wo+0x378,0);
 // Do not overwrite a colour cell that a different mod changed.
 put(sprite_data+0x20,0x60442211);frame_cb(nullptr);assert(!snapshot.weapons_underlay&&get(sprite_data+0x20)==0x60442211&&get(wo+0x40)==0);
 frame_cb(nullptr);assert(!snapshot.weapons_underlay&&get(sprite_data+0x20)==0x60442211);
 put(sprite_data+0x20,0x60442D00);frame_cb(nullptr);assert(snapshot.weapons_underlay&&get(sprite_data+0x20)==0x74442D00);
 // Refuse an aliased colour pointer, preserving the original value.
 classic_native_underlay=false;frame_cb(nullptr);put(wo+0x4c+0xc,sprite_data+0x20);classic_native_underlay=true;frame_cb(nullptr);assert(!snapshot.weapons_underlay&&get(sprite_data+0x20)==0x60442D00);
 put(wo+0x4c+0xc,sprite_data+0x120);frame_cb(nullptr);assert(snapshot.weapons_underlay);
 frame_cb(nullptr);assert(snapshot.weapons_classic&&snapshot.weapons_slots);weapon_stick_test();
 for(float test_aspect:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=test_aspect;o.aspect=test_aspect;int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls>=before+5);}aspect=16.f/9.f;o.aspect=aspect;
 custom_weapon_slots=false;frame_cb(nullptr);assert(snapshot.weapons_classic&&!snapshot.weapons_slots&&get(wo+0x98+0x40)==cell_data+0x40&&get(wo+0x3b4+0x40)==cell_data+0x140);
 custom_weapon_slots=true;frame_cb(nullptr);assert(snapshot.weapons_slots);
 // Simulated image upload failure must not leave hidden shell/slot sprites.
 const int saved_classic=classic_images[0];classic_images[0]=-1;frame_cb(nullptr);assert(!snapshot.weapons_shell&&!snapshot.weapons_classic&&get(wo+0x40)==sprite_data+0x40&&get(wo+0x98+0x40)==cell_data+0x40);
 classic_images[0]=saved_classic;frame_cb(nullptr);assert(snapshot.weapons_classic&&snapshot.weapons_slots);
 custom_weapon_classic=false;frame_cb(nullptr);assert(snapshot.weapons_shift&&guest_float(grid_origin)==238.f&&get(wo+0x3b4+0x40)==0);
 // Disable restores original origin and both resource pointers.
 custom_weapon_shift=false;custom_weapon_slots=false;frame_cb(nullptr);assert(!snapshot.weapons_slots&&!snapshot.weapons_shift&&guest_float(grid_origin)==250.f);
 for(unsigned i=0;i<2;++i)assert(get(wo+weapon_slot_offsets[i]+0x40)==cell_data+i*0x100+0x40);
 custom_weapon_slots=true;custom_weapon_shift=true;frame_cb(nullptr);assert(snapshot.weapons_shift);
 // An external replacement is not overwritten; native slot fallback restores origin.
 put(wo+0x98+0x40,0x00519900);frame_cb(nullptr);assert(!snapshot.weapons_slots&&!snapshot.weapons_shift&&get(wo+0x98+0x40)==0x00519900&&guest_float(grid_origin)==250.f);
 frame_cb(nullptr);assert(!snapshot.weapons_slots&&get(wo+0x98+0x40)==0x00519900);
 custom_weapon_slots=false;frame_cb(nullptr);put(wo+0x98+0x40,cell_data+0x40);custom_weapon_slots=true;frame_cb(nullptr);assert(snapshot.weapons_shift);
 // Disabling restores the shell without dropping the hybrid text.
 custom_weapons_shell=false;frame_cb(nullptr);assert(!snapshot.weapons_shell&&weapons.source==wp&&guest_float(grid_origin)==250.f&&get(sprite_data+0x20)==0x60442D00);
 for(unsigned i=0;i<2;++i)assert(get(wo+weapon_slot_offsets[i]+0x40)==cell_data+i*0x100+0x40);
 for(unsigned i=0;i<4;++i)assert(get(wo+weapon_shell_offsets[i]+0x40)==sprite_data+i*0x100+0x40);
 // Refuse incomplete layouts without suppressing any other sprite.
 custom_weapons_shell=true;put(wo+0x130+0x40,0);frame_cb(nullptr);assert(!snapshot.weapons_shell&&get(wo+0x40)==sprite_data+0x40);
 put(wo+0x130+0x40,sprite_data+0x240);frame_cb(nullptr);assert(snapshot.weapons_shell);
 // A competing resource change is not overwritten or reacquired this visit.
 put(wo+0x40,0x00519900);frame_cb(nullptr);assert(!snapshot.weapons_shell&&get(wo+0x40)==0x00519900&&get(wo+0x4c+0x40)==sprite_data+0x140);
 frame_cb(nullptr);assert(!snapshot.weapons_shell&&get(wo+0x40)==0x00519900);
 custom_weapons_shell=false;frame_cb(nullptr);put(wo+0x40,sprite_data+0x40);custom_weapons_shell=true;frame_cb(nullptr);assert(snapshot.weapons_shell);
 // Bought mods (0.3.3-dev.7): the game's two sprites are hidden, its names
 // blanked, and each row it draws is drawn by Native+; no mods, no rows.
 {const auto old_extra=extra_lookup;
  constexpr uint32_t mod_data=0x0051A000,mod_colour=0x0051A400,icon_data=0x0051A500;
  for(unsigned i=0;i<2;++i){auto sprite=wo+weapon_mod_offsets[i],data=mod_data+i*0x100;put(sprite,data);put(sprite+4,data+0x10);put(sprite+0xc,data+0x20);put(sprite+0x10,data+0x30);put(sprite+0x40,data+0x40);put(data,float_bits(250));put(data+4,float_bits(207));put(data+0x10,float_bits(1));put(data+0x14,float_bits(1));}
  put(wo+0x378+0xc,mod_colour);
  std::strcpy(reinterpret_cast<char*>(ram+icon_data),"Shock Mod");std::strcpy(reinterpret_cast<char*>(ram+icon_data+32),"Acid Mod");std::strcpy(reinterpret_cast<char*>(ram+icon_data+64),"Lock On Mod");
  extra_lookup=[](int32_t id)->int32_t{return id==0x31CF?0x0051A500:id==0x31CE?0x0051A520:id==0x31D0?0x0051A540:0;};
  const auto resources=[&](bool hidden){for(unsigned i=0;i<2;++i)assert(get(wo+weapon_mod_offsets[i]+0x40)==(hidden?0:mod_data+i*0x100+0x40));};
  assert(lookup_cb(0x31CF)==0x0051A500); // not themed yet: the game's own row
  frame_cb(nullptr);resources(true);assert(weapons.mods_themed&&snapshot.weapon_mods[0].name.empty()&&snapshot.weapon_mods[1].name.empty());
  // The game's draw: the cells' colours first, then the rows.
  const auto draw=[&](std::initializer_list<int32_t> mods){item_colors_cb(first_item,col_a,col_b,col_c);for(auto id:mods)assert(lookup_cb(id)==int32_t(fake_blank));frame_cb(nullptr);};
  const auto texts=[&](const char* text){drawn_text.clear();overlay_callback(nullptr,&o);return std::count(drawn_text.begin(),drawn_text.end(),text);};
  put(mod_colour,0);draw({0x31CF,0x31D0});
  assert(snapshot.weapon_mods[0].name=="Shock Mod"&&snapshot.weapon_mods[1].name=="Lock On Mod"&&!snapshot.weapon_mods[0].icon&&get(mod_colour)==0x80F0F0F0u);
  assert(texts("Shock Mod")==1&&texts("Lock On Mod")==1);
  frame_cb(nullptr);assert(snapshot.weapon_mods[0].name=="Shock Mod"); // a tick without a draw keeps them
  draw({0x31CE});assert(snapshot.weapon_mods[0].name=="Acid Mod"&&snapshot.weapon_mods[0].frame==1&&snapshot.weapon_mods[1].name.empty());
  draw({});assert(snapshot.weapon_mods[0].name.empty()&&snapshot.weapon_mods[1].name.empty()&&texts("Shock Mod")==0&&texts("Acid Mod")==0);
  // With its icons ready Native+ draws the icon too and the game's is see-through.
  {const bool was=hd_weapon_icons;hd_weapon_icons=true;const auto image=hd_weapon_images[30];const auto id=hd_weapon_ids[30];const auto step=hd_icon_frames[30];
   hd_weapon_images[30]=777;hd_weapon_ids[30]=mod_icon;hd_icon_frames[30]=2;
   item_colors_cb(first_item,col_a,col_b,col_c);assert(lookup_cb(0x31D0)==int32_t(fake_blank));
   assert((get(mod_colour)>>24)==0&&mod_rows_drawing[1].icon&&mod_rows_drawing[0].name.empty());
   hd_weapon_images[30]=image;hd_weapon_ids[30]=id;hd_icon_frames[30]=step;hd_weapon_icons=was;}
  // Both looks of the page, all shapes of screen.
  for(bool classic:{false,true}){custom_weapon_classic=classic;draw({0x31CF,0x31D0});assert(snapshot.weapons_shell&&snapshot.weapons_classic==classic);resources(true);
   for(float shape:{16.f/9.f,4.f/3.f,21.f/9.f}){aspect=shape;o.aspect=shape;assert(texts("Shock Mod")==1);}aspect=16.f/9.f;o.aspect=aspect;}
  // Without its pictures the whole rows are the game's again.
  const int saved=mod_row_images[0][1];mod_row_images[0][1]=-1;frame_cb(nullptr);resources(false);assert(!weapons.mods_themed&&snapshot.weapons_shell&&lookup_cb(0x31CF)==0x0051A500);
  mod_row_images[0][1]=saved;frame_cb(nullptr);resources(true);custom_weapon_classic=false;frame_cb(nullptr);
  // Leaving the page gives the sprites and the names back.
  put(state_addr+0x18,wr);frame_cb(nullptr);assert(!weapons.source&&lookup_cb(0x31CF)==0x0051A500);resources(false);
  put(state_addr+0x18,0);frame_cb(nullptr);assert(weapons.source==wp&&snapshot.weapon_mods[0].name.empty());
  extra_lookup=old_extra;}
 // Leave the page with the custom shell active, then check restoration.
 put(state_addr+0x18,wr);frame_cb(nullptr);assert(!weapons.source&&!snapshot.visible);
 for(unsigned i=0;i<4;++i)assert(get(wo+weapon_shell_offsets[i]+0x40)==sprite_data+i*0x100+0x40);
 assert(guest_float(grid_origin)==250.f);for(unsigned i=0;i<2;++i)assert(get(wo+weapon_slot_offsets[i]+0x40)==cell_data+i*0x100+0x40);
 custom_weapon_shift=false;custom_weapons_shell=false;put(state_addr+0x18,0);frame_cb(nullptr);assert(weapons.source==wp&&!snapshot.weapons_shell);
 std::memcpy(ram+wo+0x4b8,"Blitz Gun",10);frame_cb(nullptr);assert(snapshot.version=="Blitz Gun");
 input_state.pointer_inside=1;input_state.pointer_x=.097f+2*.105f;input_state.pointer_y=.18f+3*.113f;input_state.mouse_dy=1;++input_state.tick;press(0);assert(get(wo+0x4fc)==2&&get(wo+0x500)==3);
 input_state.mouse_dy=0;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);
 input_state.pointer_x=.99f;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0&&get(wo+0x4fc)==2);input_state.mouse_pressed=0;
 put(state_addr+0x18,wr);assert(lookup_cb(0x2d4f)==int32_t(fake_exit));frame_cb(nullptr);assert(!weapons.source&&!snapshot.visible);for(unsigned i=0;i<3;++i)assert(get(wo+wl[i]+0x40)==strings[i]&&get(0x00511100u+i*16)==float_bits(1.f));
 put(state_addr+0x18,0);put(state_addr+0x14,wp);put(wo+0x500,6);frame_cb(nullptr);assert(!weapons.source&&get(wo+0x250)==title_string);
 put(wo+0x500,2);put(wp+0xe0,0);frame_cb(nullptr);assert(!weapons.source);put(wp+0xe0,wr);
 frame_cb(nullptr);assert(weapons.source==wp);std::memcpy(ram+wo+0x4b8,"",1);frame_cb(nullptr);assert(snapshot.version.empty());
 overhaul_weapons=false;frame_cb(nullptr);assert(!weapons.source);for(unsigned i=0;i<3;++i)assert(get(wo+wl[i]+0x40)==strings[i]);

 // Gadgets hybrid: recorded level 16 root -> Gadgets structure. Preserve
 // preview widget, native visibility and original equip logic.
 overhaul_gadgets=true;constexpr uint32_t gp=2637016,gw=1747496,gv=2637320,go=gui+0x39a98;
 put(gp+0xe0,wr);put(gp+0xf8,gw);put(gp+0xfc,gv);put(gw,3401760);put(gw+4,3402080);put(gw+0x10,1);put(gv,3454568);put(gv+4,3456232);put(gv+0x10,13);
 put(go+0x488,1);put(go+0x48c,0);put(go+0x490,0);put(go+0x498,0);
 constexpr uint32_t gl[]={0x1c8,0x328,0x370,0x3b8};const char* const gt[]={"Gadgets","Hand Items","Back Packs","Foot Items"};
 for(unsigned i=0;i<4;++i){const auto pos=0x00513000u+i*16,txt=0x00514000u+i*64;std::strcpy(reinterpret_cast<char*>(ram+txt),gt[i]);put(go+gl[i],pos);put(pos,float_bits(150.f));put(pos+4,float_bits(50.f));put(go+gl[i]+0x40,txt);put(go+gl[i]+0x44,1);}
 put(go+0x250,fake_swing);std::strcpy(reinterpret_cast<char*>(ram+fake_swing),"Swingshot");std::strcpy(reinterpret_cast<char*>(ram+fake_boot),"Gravity Boots");
 std::strcpy(reinterpret_cast<char*>(ram+fake_equip),"\x10 Equip");
 for(unsigned i=0;i<2;++i){uint32_t label=go+(i==0?0x2e0:0x298),pos=0x00516300u+i*16,gate=0x00516400u+i*16;put(label,pos);put(pos,float_bits(220.f));put(pos+4,float_bits(256.f));put(label+0x10,gate);put(gate,float_bits(1.f));put(label+0x44,1);put(label+0x40,i==0?fake_exit:fake_equip);}
 constexpr uint32_t item_map=0x00139568,weapon_records=0x00239BA0;
 ram[item_map+17]=3;ram[item_map+18]=4;put(weapon_records+3*0xE0+8,0x3010);put(weapon_records+4*0xE0+8,0x3011);put(go+0x494,17);
 // Native grid layout (RAC2 NTSC descriptors) and window sprites, as the game sets them.
 constexpr uint32_t chrome=0x00570000;
 put(go+0x400,chrome);put(chrome,float_bits(250.f));put(chrome+4,float_bits(207.f));
 put(0x1AE440,3);put(0x1AE444,2);put(0x1AE458,float_bits(54.f));put(0x1AE45C,float_bits(46.f));put(0x1AE460,float_bits(-158.f));put(0x1AE464,float_bits(-95.f));
 put(0x1AE0B0,3);put(0x1AE0B4,0xffffffffu);
 put(0x1AE4A0,2);put(0x1AE4A4,1);put(0x1AE4B8,float_bits(54.f));put(0x1AE4BC,float_bits(46.f));put(0x1AE4C0,float_bits(-105.f));put(0x1AE4C4,float_bits(40.f));
 put(0x1AE470,3);put(0x1AE474,1);put(0x1AE488,float_bits(54.f));put(0x1AE48C,float_bits(46.f));put(0x1AE490,float_bits(-158.f));put(0x1AE494,float_bits(130.f));
 ram[0x259CE0+10+6]=17;put(state_addr+0x40,17);
 put(go+0x130,chrome+0x10);put(chrome+0x10,float_bits(100.f));put(chrome+0x14,float_bits(100.f));put(go+0x130+0x40,chrome+0x100);
 constexpr uint32_t fill_offsets[]={0,0x4c,0x98,0xe4},fill_values[]={0x60442D00u,0x60241700u,0x55F0C070u,0x55F0C070u};
 for(unsigned i=0;i<4;++i){put(go+fill_offsets[i]+0xc,chrome+0x200+4*i);put(chrome+0x200+4*i,fill_values[i]);}
 for(unsigned i=0;i<4;++i){put(go+fill_offsets[i],chrome+0x240+8*i);put(chrome+0x240+8*i,float_bits(256.f));put(chrome+0x244+8*i,float_bits(208.f));put(go+fill_offsets[i]+0x40,chrome+0x280+4*i);}
 put(state_addr+0x14,gp);frame_cb(nullptr);assert(gadgets.source==gp&&snapshot.view==View::gadgets&&snapshot.title=="Gadgets"&&snapshot.rows.size()==3);opens_hidden(View::gadgets);
 {
     // The game's light rims are hidden, its fills are not; leaving puts the
     // rims back, and without Native+'s own frame they stay.
     const auto fill_image=[&](unsigned i){return get(go+fill_offsets[i]+0x40);};
     const auto kept=[&]{return fill_image(0)==chrome+0x280&&fill_image(1)==chrome+0x284;};
     assert(kept()&&!fill_image(2)&&!fill_image(3));
     restore_native_chrome();assert(kept()&&fill_image(2)==chrome+0x288&&fill_image(3)==chrome+0x28c);
     frame_cb(nullptr);assert(kept()&&!fill_image(2)&&!fill_image(3));
     const int image=gadget_images[1];gadget_images[1]=-1;frame_cb(nullptr);assert(fill_image(2)==chrome+0x288&&fill_image(3)==chrome+0x28c);
     gadget_images[1]=image;frame_cb(nullptr);assert(!fill_image(2)&&!fill_image(3));
     // The game sets the picture again: that one is hidden, and put back.
     put(go+0x98+0x40,chrome+0x290);frame_cb(nullptr);assert(!fill_image(2));
     restore_native_chrome();assert(fill_image(2)==chrome+0x290);put(go+0x98+0x40,chrome+0x288);frame_cb(nullptr);
 }
 {
     // The native slot frame is hidden and replaced by Native+ borders at the
     // game's cell centres: 5 hand (one hidden index), 2 back, 3 foot, minus
     // the selected cell, which keeps only the native cursor.
     const auto saved=weapon_theme_pref;weapon_theme_pref=2;frame_cb(nullptr);
     assert(get(go+0x130+0x40)==0&&snapshot.slot_marks.size()==9);
     const auto& first=snapshot.slot_marks.front();
     assert(std::abs(first.x-(64.f+146.f*.75f))<.01f&&std::abs(first.y-112.f*448.f/416.f)<.01f&&first.equipped);
     assert(std::count_if(snapshot.slot_marks.begin(),snapshot.slot_marks.end(),[](const SlotMark& m){return m.equipped;})==1);
     for(unsigned i=0;i<4;++i){const auto v=get(chrome+0x200+4*i);const auto w=native_chrome_colour(fill_values[i],2);assert(v!=fill_values[i]&&(i?v==w:v==((w&0xFFFFFFu)|0x74000000u)));}
     assert(get(chrome+0x200)==(0x74000000u|rgb_to_guest(weapon_palettes[2].underlay)));
     ring_draws=equipped_rings=0;overlay_callback(nullptr,&o);assert(ring_draws==9&&equipped_rings==1);
     // Classic keeps the game's colours but still uses the Native+ borders.
     // Its page fill turns as solid as the panel, 91%.
     const auto plain=[&]{assert(get(chrome+0x200)==0x74442D00u);for(unsigned i=1;i<4;++i)assert(get(chrome+0x200+4*i)==fill_values[i]);};
     weapon_theme_pref=0;frame_cb(nullptr);plain();assert(get(go+0x130+0x40)==0);
     // The launcher switch turns the recolour off.
     weapon_theme_pref=3;tint_pref=false;frame_cb(nullptr);plain();
     tint_pref=true;frame_cb(nullptr);assert(get(chrome+0x200)==((native_chrome_colour(fill_values[0],3)&0xFFFFFFu)|0x74000000u));
     // A colour the game sets itself becomes the new original.
     put(chrome+0x208,0x55F0C080u);frame_cb(nullptr);assert(get(chrome+0x208)==native_chrome_colour(0x55F0C080u,3));put(chrome+0x208,fill_values[2]);frame_cb(nullptr);
     // An implausible layout keeps the native frame.
     put(0x1AE440,40);frame_cb(nullptr);assert(get(go+0x130+0x40)==chrome+0x100&&snapshot.slot_marks.empty());put(0x1AE440,3);frame_cb(nullptr);assert(get(go+0x130+0x40)==0);
     weapon_theme_pref=saved;frame_cb(nullptr);
     // dev.90 page icons: the owned item in the hand grid (item 17, record 3,
     // HUD icon 0xEA20) stays native until its upscaled icon exists, then the
     // shared icon sprite is hidden through its scale and Native+ draws it.
     put(0x1AE448,float_bits(54.f));put(0x1AE44C,float_bits(45.f));put(0x1AE450,float_bits(-158.f));put(0x1AE454,float_bits(-98.f));
     put(0x1AE4A8,float_bits(54.f));put(0x1AE4AC,float_bits(45.f));put(0x1AE4B0,float_bits(-104.f));put(0x1AE4B4,float_bits(58.f));
     put(0x1AE478,float_bits(54.f));put(0x1AE47C,float_bits(45.f));put(0x1AE480,float_bits(-158.f));put(0x1AE484,float_bits(148.f));
     const uint32_t scale=chrome+0x300;put(go+0x258+4,scale);put(scale,float_bits(1.f));put(scale+4,float_bits(1.f));
     ram[0x001A7AF8+17]=1;ram[weapon_records+3*0xE0+0x3c]=0x20;ram[weapon_records+3*0xE0+0x3d]=0xEA;
     hd_pref=true;std::vector<PageIcon> keys;collect_page_icons(keys);assert(keys.size()==4&&keys[0].icon==mod_icon&&keys[2].frame==2&&keys[3].icon==0xEA20&&keys[3].item==17);
     frame_cb(nullptr);assert(get(scale)==float_bits(1.f)&&snapshot.icon_draws.empty());
     hd_weapon_images[30]=777;hd_weapon_ids[30]=0xEA20;hd_icon_frames[30]=0;
     frame_cb(nullptr);assert(get(scale)==0&&get(scale+4)==0&&snapshot.icon_draws.size()==1);
     const auto& d=snapshot.icon_draws.front();
     assert(d.slot==30&&std::abs(d.x-(64.f+(54.f-158.f+250.f+16.f)*.75f))<.01f&&std::abs(d.y-(-98.f+207.f+16.f)*448.f/416.f)<.01f&&std::abs(d.hw-12.f)<.01f&&d.tint==guest_to_overlay(0x60F0F0B0u));
     // A second owned item without an icon puts every icon back to native.
     ram[0x001A7AF8+18]=1;ram[0x259CE0+20+6]=18;ram[weapon_records+4*0xE0+0x3c]=0x21;ram[weapon_records+4*0xE0+0x3d]=0xEA;
     frame_cb(nullptr);assert(get(scale)==float_bits(1.f)&&snapshot.icon_draws.empty());
     ram[0x001A7AF8+18]=0;frame_cb(nullptr);assert(get(scale)==0);
     // The icon is centred across on its slot frame when the two nearly agree.
     put(0x1AE450,float_bits(-173.f));frame_cb(nullptr);assert(std::abs(snapshot.icon_draws.front().x-(64.f+(54.f-158.f+250.f)*.75f))<.01f);
     put(0x1AE450,float_bits(-158.f));
     // One item in two cells (Custom Weapon Framework's page 2): all native.
     {const auto old=ram[0x259CE0+20+6];ram[0x259CE0+20+6]=17;frame_cb(nullptr);assert(get(scale)==float_bits(1.f)&&snapshot.icon_draws.empty());ram[0x259CE0+20+6]=old;frame_cb(nullptr);assert(get(scale)==0);}
     restore_native_chrome();assert(get(scale)==float_bits(1.f)&&get(scale+4)==float_bits(1.f));
     hd_pref=false;frame_cb(nullptr);assert(get(scale)==float_bits(1.f)&&snapshot.icon_draws.empty()); // setting off: native
     hd_weapon_images[30]=-1;hd_weapon_ids[30]=0;ram[0x001A7AF8+17]=0;frame_cb(nullptr);assert(get(scale)==float_bits(1.f));
 }
 for(auto off:gl)assert(get(go+off+0x40)==0);assert(get(go+0x250)==fake_swing&&get(go+0x2d8)==0&&get(go+0x320)==0&&get(gw+0x10)==1&&get(gv+0x10)==13);
 const auto old_theme=weapon_theme_pref,old_opacity=weapon_opacity_pref;
 for(int theme=0;theme<theme_count;++theme){
     weapon_theme_pref=theme;weapon_opacity_pref=40;frame_cb(nullptr);
     drawn_gadget_colors={};blend_now=0;overlay_callback(nullptr,&o);
     const auto& palette=weapon_palettes[theme];
     assert(blend_now==OPENRAC_OVERLAY_BLEND_ALPHA);
     assert(drawn_gadget_colors[0]==((palette.classic_fill<<8)|102u));
     assert(drawn_gadget_colors[1]==((palette.classic_edge<<8)|255u));
     assert(drawn_gadget_colors[3]==((palette.shadow<<8)|255u));
     assert(drawn_gadget_colors[2]==((palette.light<<8)|255u));
 }
 weapon_theme_pref=old_theme;weapon_opacity_pref=old_opacity;frame_cb(nullptr);
 // Only the selected record's text may be substituted. Model DrawItemGrid's
 // assignment and then render the actual name captured in the same draw.
 assert(lookup_cb(0x3011)==int32_t(fake_boot)&&lookup_cb(0x2d4f)==int32_t(fake_exit));
 put(go+0x250,uint32_t(lookup_cb(0x3010)));assert(get(go+0x250)==fake_blank);
 frame_cb(nullptr);
 drawn_rects=0;drawn_text.clear();overlay_callback(nullptr,&o);assert(drawn_rects==0);for(auto t:gt)assert(std::find(drawn_text.begin(),drawn_text.end(),t)!=drawn_text.end());
 for(auto t:{"Swingshot","[Bksp]","Exit","[Enter]","Equip"})assert(std::find(drawn_text.begin(),drawn_text.end(),t)!=drawn_text.end());assert(get(go+0x250)==fake_blank);
 // Switch item and hide the Equip label through the native gate.
 put(go+0x494,18);put(go+0x250,uint32_t(lookup_cb(0x3011)));put(0x00516410,0);drawn_text.clear();overlay_callback(nullptr,&o);
 assert(std::find(drawn_text.begin(),drawn_text.end(),"Gravity Boots")!=drawn_text.end()&&std::find(drawn_text.begin(),drawn_text.end(),"Equip")==drawn_text.end());assert(get(go+0x250)==fake_blank);
 put(0x00516410,float_bits(1.f));
 // An unknown/alternate localization is not suppressed or overdrawn.
 put(go+0x494,99);assert(lookup_cb(0x3010)==int32_t(fake_swing));
 input_state.pointer_inside=1;input_state.mouse_dy=1;input_state.mouse_pressed=0;
 for(const auto& cell:gadget_cells){input_state.pointer_x=cell.x;input_state.pointer_y=cell.y;++input_state.tick;press(0);assert(get(go+0x48c)==unsigned(cell.col)&&get(go+0x490)==unsigned(cell.row)&&get(go+0x498)==unsigned(cell.mode));}
 // The native mouse mapper owns confirm, including delayed grid-release
 // pulses. Native+ must never emit its own Cross on the down edge.
 input_state.mouse_dy=0;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;input_state.mouse_held=OPENRAC_MOUSE_LEFT;input_state.pointer_x=.286f;input_state.pointer_y=.593f;++input_state.tick;assert(press(0)==0&&get(go+0x498)==3&&get(go+0x48c)==0);
 assert(press(0)==0); // repeated poll of the same input snapshot
 input_state.mouse_pressed=0;++input_state.tick;assert(press(0)==0);
 input_state.mouse_held=0;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);
 ++input_state.tick;assert(press(0)==0);
 // Foot items are toggles: model native edge detection across a complete
 // mouse press, hold, release and delayed native confirmation.
 input_state.pointer_x=.391f;input_state.pointer_y=.810f;
 bool equipped=false;int edges=0;uint16_t prev=0;
 auto equip_report=[&](uint16_t raw){uint16_t current=press(raw);if((current&OPENRAC_PAD_CROSS)&&!(prev&OPENRAC_PAD_CROSS)){equipped=!equipped;++edges;}prev=current;};
 input_state.mouse_held=input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;equip_report(0);equip_report(0);assert(get(go+0x498)==1&&get(go+0x48c)==2);
 input_state.mouse_pressed=0;++input_state.tick;equip_report(0);
 input_state.mouse_held=0;++input_state.tick;equip_report(0);
 ++input_state.tick;equip_report(OPENRAC_PAD_CROSS);equip_report(OPENRAC_PAD_CROSS);
 ++input_state.tick;equip_report(0);assert(equipped&&edges==1);
 // A deliberate second click may toggle off once; no sticky suppression.
 input_state.mouse_held=input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;equip_report(0);
 input_state.mouse_held=input_state.mouse_pressed=0;++input_state.tick;equip_report(OPENRAC_PAD_CROSS);
 ++input_state.tick;equip_report(0);assert(!equipped&&edges==2);
 // Native keyboard/controller Cross and directions are untouched.
 assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);assert(press(OPENRAC_PAD_DOWN)==OPENRAC_PAD_DOWN);
 // Blank cells and outside clicks never synthesize an equip.
 input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;input_state.pointer_x=.180f;input_state.pointer_y=.380f;++input_state.tick;assert(press(0)==0&&get(go+0x498)==1);
 input_state.pointer_x=.99f;++input_state.tick;assert(press(0)==0);input_state.mouse_pressed=0;
 put(go+0x494,17);put(go+0x250,uint32_t(lookup_cb(0x3010)));assert(get(go+0x250)==fake_blank);
 // dev.105: the left stick moves like the D-pad on Gadgets, as on Weapons.
 input_state.pointer_inside=0;input_state.mouse_dx=input_state.mouse_dy=0;input_state.mouse_held=0;weapon_stick_test();
 put(state_addr+0x18,wr);assert(lookup_cb(0x3010)==int32_t(fake_swing));frame_cb(nullptr);assert(!gadgets.source&&!snapshot.visible);for(unsigned i=0;i<4;++i)assert(get(go+gl[i]+0x40)==0x00514000u+i*64);
 assert(get(go+0x250)==fake_swing&&get(go+0x2d8)==fake_equip&&get(go+0x320)==fake_exit);
 assert(get(go+0x130+0x40)==chrome+0x100);for(unsigned i=0;i<4;++i)assert(get(chrome+0x200+4*i)==fill_values[i]);
 put(state_addr+0x18,0);put(state_addr+0x14,gp);put(go+0x498,2);frame_cb(nullptr);assert(!gadgets.source);
 put(go+0x498,0);put(go+0x490,1);put(go+0x48c,0);frame_cb(nullptr);assert(!gadgets.source);put(go+0x490,0);
 // Replay another observed planet, with the same object and different callbacks.
 level_now=19;constexpr uint32_t gr19=2641800,gp19=2643880,gv19=2644184;
 put(gr19+0xec,rw);put(rw,3425656);put(rw+4,3425968);put(rw+0x10,1);put(gp19+0xe0,gr19);put(gp19+0xf8,gw);put(gp19+0xfc,gv19);put(gw,3426672);put(gw+4,3426992);put(gv19,3479480);put(gv19+4,3481144);put(gv19+0x10,13);
 put(state_addr+0x14,gp19);frame_cb(nullptr);assert(gadgets.source==gp19);
 // Invalid label must cause an all-or-nothing fallback, with previous headings restored.
 put(go+gl[1]+0x40,0x00515500);std::strcpy(reinterpret_cast<char*>(ram+0x00515500),"Unexpected");frame_cb(nullptr);assert(!gadgets.source&&!snapshot.visible);assert(get(go+gl[0]+0x40)==0x00514000&&get(go+gl[1]+0x40)==0x00515500&&get(go+gl[2]+0x40)==0x00514080);
 put(go+gl[1]+0x40,0x00514040);frame_cb(nullptr);assert(gadgets.source==gp19);overhaul_gadgets=false;frame_cb(nullptr);assert(!gadgets.source);for(unsigned i=0;i<4;++i)assert(get(go+gl[i]+0x40)==0x00514000u+i*64);
 // Items uses the linked grid callback and three live counter buffers.
 // Opening, drawing and leaving the page must preserve the entire object.
 constexpr uint32_t ip=0x00540000,iw=0x00541000,io=gui+0x39f38;
 const auto root_update=read_word(read_word(wr+0xec));
 put(ip+0xe0,wr);put(ip+0xec+5*4,iw);put(iw,root_update+0x638);put(iw+4,root_update+0x7d8);
 put(io+0x438,1);put(io+0x368,io+0x400);put(io+0x3b0,io+0x410);put(io+0x3f8,io+0x420);
 put(state_addr+0x14,ip);overhaul_items=true;
 std::vector<uint8_t> original_items(ram+io,ram+io+0x450);
 for(int theme=0;theme<theme_count;++theme){
     weapon_theme_pref=theme;frame_cb(nullptr);
     assert(snapshot.view==View::items&&snapshot.weapon_theme==theme&&snapshot.equipment_source==ip);
     const int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls==before+4);
 }
 assert(std::equal(original_items.begin(),original_items.end(),ram+io));
 {
     // Items: title in the Native+ font, counters hidden through their own
     // visibility values and drawn by Native+ with the game's numbers.
     constexpr uint32_t it=0x00578000;
     put(io+0x1c8,it);put(it,float_bits(100.f));put(it+4,float_bits(30.f));put(io+0x1c8+0x10,it+0x10);put(it+0x10,float_bits(1.f));
     std::strcpy(reinterpret_cast<char*>(ram+it+0x100),"Items");put(io+0x1c8+0x40,it+0x100);put(io+0x1c8+0x44,1);
     for(unsigned i=0;i<3;++i){const auto label=io+items_counter_labels[i];put(label+0x10,it+0x200+4*i);put(it+0x200+4*i,float_bits(1.f));}
     std::strcpy(reinterpret_cast<char*>(ram+io+0x400),"12");std::strcpy(reinterpret_cast<char*>(ram+io+0x410),"3");std::strcpy(reinterpret_cast<char*>(ram+io+0x420),"9");
     put(io+0x448,0);frame_cb(nullptr);
     assert(get(io+0x1c8+0x40)==0);for(unsigned i=0;i<3;++i)assert(get(it+0x200+4*i)==float_bits(0.f));
     auto has=[&](const char* t){return std::any_of(snapshot.editor_texts.begin(),snapshot.editor_texts.end(),[&](const EditorDraw& d){return d.text==t;});};
     assert(has("Items")&&has("12")&&has("3")&&has("9"));
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source);
     assert(get(io+0x1c8+0x40)==it+0x100);for(unsigned i=0;i<3;++i)assert(get(it+0x200+4*i)==float_bits(1.f));
     put(state_addr+0x18,0);put(io+0x1c8+0x40,0);put(io+0x1c8,0);for(unsigned i=0;i<3;++i)put(io+items_counter_labels[i]+0x10,0);
     std::memset(ram+io+0x400,0,0x30);
 }
 {
     // Items description: the game's text panel on the Items page is hidden
     // and its text (colour codes kept) goes to the Native+ overlay.
     constexpr uint32_t dw=0x00579000;
     put(ip+0xec+6*4,dw);put(ip+0xec+7*4,dw);put(dw,0x002CD878u);put(dw+4,0x002CC6B0u);put(dw+0x10,0);
     put(dw+0x18,uint32_t(-68));put(dw+0x1c,156);put(dw+0x20,200);put(dw+0x24,150);put(dw+0x30,4|1);put(dw+0x34,0x3200);
     put(0x001AA450u+6*4,1);put(0x001AB984u,14);put(0x001A89B0u+4,0x8020A0F0u);
     const char desc[]="Lets you \x09Hover\x08 over gaps.\x01Second line of the text that runs on and on past the box.";
     std::memcpy(ram+0x00611000,desc,sizeof desc);
     frame_cb(nullptr);
     assert(get(dw+0x10)==4u);
     assert(snapshot.description.on&&snapshot.description.text==desc&&snapshot.description.id==0x3200&&snapshot.description.centre_x&&!snapshot.description.centre_y);
     assert(snapshot.description.x==32.f&&snapshot.description.y==231.f&&snapshot.description.h==150.f&&snapshot.description.line==14.f);
     assert(snapshot.description.colours[1]==0xF0A020FFu);
     drawn_text.clear();overlay_callback(nullptr,&o);
     assert(std::find(drawn_text.begin(),drawn_text.end(),"H")!=drawn_text.end());
     {
         Paint p{&o};p.aspect=aspect;
         const auto lines=p.wrap_game_text(desc,14,60);
         assert(lines.size()>=3&&std::any_of(lines.begin(),lines.end(),[](const std::string& l){return l.find('\x09')!=std::string::npos;}));
         for(const auto& line:lines)assert(p.game_line_width(line,14)<=60.f||line.find(' ')==std::string::npos);
     }
     // The game hiding the panel itself is left alone; leaving restores ours.
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source&&get(dw+0x10)==0u);
     put(state_addr+0x18,0);put(dw+0x10,4);frame_cb(nullptr);assert(!snapshot.description.on);
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(get(dw+0x10)==4u);
     put(state_addr+0x18,0);put(dw+0x10,0);
     put(ip+0xec+6*4,0);put(ip+0xec+7*4,0);std::memset(ram+dw,0,0x48);put(0x001AA450u+6*4,0);
 }
 put(state_addr+0x18,wr);const int before_exit=image_calls;overlay_callback(nullptr,&o);
 assert(image_calls==before_exit);frame_cb(nullptr);assert(!editor_source&&!snapshot.visible);
 put(state_addr+0x18,0);put(io+0x368,0);frame_cb(nullptr);assert(!editor_source);
 put(io+0x368,io+0x400);put(iw+4,root_update+0x7dc);frame_cb(nullptr);assert(!editor_source);
 put(iw+4,root_update+0x7d8);frame_cb(nullptr);assert(editor_source==ip);
 overhaul_items=false;frame_cb(nullptr);assert(!editor_source&&!snapshot.visible);
 const auto items_art=items_shell::artwork();
 for(auto pt:std::initializer_list<classic_weapons::Point>{{64,125},{525,205},{185,460},{620,500},{420,451},{440,588},{307,129},{226,213}}){
     assert(items_art.at(int(pt.x),int(pt.y))==classic_weapons::clear);
 }
 {
     // Weapons/Gadgets Help (dev.98): the Help tab row page, drawn by the
     // game's item menu at gui+0x3C108. Coloured Default only; the window is
     // Native+, the title, Exit and paragraph are Native+ text, the icon
     // column and help video stay native. Leaving restores every field.
     const std::string saved_theme=theme_pref;const auto saved_weapon_theme=weapon_theme_pref;
     theme_pref="default";weapon_theme_pref=2;settings_cb(nullptr);assert(coloured_default());
     constexpr uint32_t hp=0x00544000,hw=0x00545000,hl=0x00545100,hv=0x00545200,ho=gui+0x3C108u,ht=0x0057A000;
     const auto at=[&](const char* n){return level_function_address(level_now,n);};
     assert(at("func_002D3400")&&at("func_L00_0034C8E8"));
     put(hp+0xec,hw);put(hw,at("func_002D3400"));put(hw+4,at("func_L00_0034C8E8"));put(hw+0x10,1);
     put(hp+0xec+4,hl);put(hl,at("func_002D35B8"));put(hl+4,at("func_002CC6B0"));put(hl+0x10,1);
     put(hl+0x18,16);put(hl+0x1c,uint32_t(-70));put(hl+0x20,142);put(hl+0x24,270);put(hl+0x30,4);put(hl+0x34,0x3200);
     put(hp+0xec+8*4,hv);put(hv,at("func_002DA328"));put(hv+4,at("func_002DA9A8"));put(hv+0x10,9);
     put(ho+0x290,1);put(ho+0x294,0);
     std::strcpy(reinterpret_cast<char*>(ram+ho+0x120),"Weapons Help");
     put(ho+0x1b0,ht);put(ht,float_bits(150.f));put(ht+4,float_bits(30.f));put(ho+0x1b0+0x10,ht+0x10);put(ht+0x10,float_bits(1.f));put(ho+0x1b0+0x40,ho+0x120);put(ho+0x1b0+0x44,1);
     std::strcpy(reinterpret_cast<char*>(ram+ht+0x100),"Exit");
     put(ho+0x240,ht+0x20);put(ht+0x20,float_bits(380.f));put(ht+0x24,float_bits(390.f));put(ho+0x240+0x10,ht+0x14);put(ht+0x14,float_bits(1.f));put(ho+0x240+0x40,ht+0x100);put(ho+0x240+0x44,1);
     const char para[]="This plasma launcher fires \x09searing\x08 balls of plasma.";
     std::memcpy(ram+ht+0x200,para,sizeof para);
     put(ho+0x1f8,ht+0x30);put(ht+0x30,float_bits(90.f));put(ht+0x34,float_bits(70.f));put(ho+0x1f8+0x10,ht+0x18);put(ht+0x18,float_bits(1.f));put(ho+0x1f8+0x40,ht+0x200);
     put(0x001AA450u+1*4,1);
     std::vector<uint8_t> original(ram+ho,ram+ho+help_items_size);
     put(state_addr+0x14,hp);frame_cb(nullptr);
     assert(editor_source==hp&&snapshot.view==View::help_items&&snapshot.visible);opens_hidden(View::help_items);
     assert(get(ho+0x1b0+0x40)==0&&get(ho+0x240+0x40)==0&&get(ht+0x18)==float_bits(0.f));
     assert(get(hl+0x10)==(1u|4u));
     assert(snapshot.paragraph.on&&snapshot.paragraph.text==para&&snapshot.description.on&&snapshot.description.id==0x3200);
     auto has=[&](const char* t){return std::any_of(snapshot.editor_texts.begin(),snapshot.editor_texts.end(),[&](const EditorDraw& d){return d.text==t;});};
     assert(has("Weapons Help"));
     assert(std::count_if(snapshot.editor_texts.begin(),snapshot.editor_texts.end(),[](const EditorDraw& d){return d.kind==editor_prompt_exit;})==1);
     // Window sprites keep their resources; native icons and video untouched.
     assert(get(hw+0x10)==1&&get(hv+0x10)==9);
     drawn_text.clear();const int before=image_calls;overlay_callback(nullptr,&o);
     assert(image_calls>=before+4);
     assert(std::find(drawn_text.begin(),drawn_text.end(),"Weapons Help")!=drawn_text.end()||std::find(drawn_text.begin(),drawn_text.end(),"W")!=drawn_text.end());
     // Icon column: upscaled icons replace the game's when every visible
     // one is ready; the game's iconSize is zeroed and put back on leaving.
     {
         const bool saved_hd=hd_pref;hd_pref=true;
         const uint32_t hlist=ho+0x298;
         put(hlist,ht+0x40);put(ht+0x40,float_bits(30.f));put(ht+0x44,float_bits(65.f));
         put(hlist+4,float_bits(32.f));put(hlist+0xc,float_bits(40.f));put(hlist+0x10,2);put(hlist+0x14,0);put(hlist+0x20,0);put(hlist+0x24,1);
         put(hlist+0x28,90);put(hlist+0x2c,91);
         ram[0x00139568u+90]=100;ram[0x00139568u+91]=101;
         const uint32_t r0=0x00239BA0u+100*0xE0u,r1=0x00239BA0u+101*0xE0u;
         ram[r0+0x3c]=0x70;ram[r0+0x3d]=0xEA;ram[r1+0x3c]=0x71;ram[r1+0x3d]=0xEA;
         put(0x001AE1D8u,0x80F0F0B0u);put(0x001B23B0u+8,63);put(0x001B23B0u+12,340);
         hd_weapon_images[60]=950;hd_weapon_ids[60]=0xEA70;hd_icon_frames[60]=0;
         frame_cb(nullptr);assert(get(hlist+4)==float_bits(32.f)); // one icon not ready: native
         hd_weapon_images[61]=951;hd_weapon_ids[61]=0xEA71;hd_icon_frames[61]=0;
         frame_cb(nullptr);assert(get(hlist+4)==float_bits(0.f));
         assert(snapshot.icon_draws.size()==2&&snapshot.icon_draws[0].icon==0xEA70&&snapshot.icon_draws[1].v1==1.f);
         put(hlist+0x24,9);put(hlist+0x10,2); // a row past the clip is skipped, a cut row cropped
         put(ht+0x44,float_bits(230.f));put(hlist+0xc,float_bits(100.f));frame_cb(nullptr);
         assert(snapshot.icon_draws.size()==2&&snapshot.icon_draws[1].v1<1.f&&snapshot.icon_draws[1].v1>0.f);
         put(ht+0x44,float_bits(65.f));put(hlist+0xc,float_bits(40.f));put(hlist+0x24,1);
         put(state_addr+0x18,wr);frame_cb(nullptr);assert(get(hlist+4)==float_bits(32.f));put(state_addr+0x18,0);
         hd_weapon_images[60]=hd_weapon_images[61]=-1;hd_weapon_ids[60]=hd_weapon_ids[61]=0;
         hd_pref=saved_hd;std::memset(ram+hlist,0,0x98);frame_cb(nullptr);assert(editor_source==hp);
     }
     // Leaving the page puts every native field back.
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source);
     assert(get(ho+0x1b0+0x40)==ho+0x120&&get(ho+0x240+0x40)==ht+0x100&&get(ht+0x18)==float_bits(1.f)&&get(hl+0x10)==1u);
     assert(std::equal(original.begin(),original.end(),ram+ho));
     // An unexpected Exit label: the whole page stays native.
     put(state_addr+0x18,0);std::strcpy(reinterpret_cast<char*>(ram+ht+0x100),"Something else");
     frame_cb(nullptr);assert(!editor_source&&snapshot.view!=View::help_items);
     assert(get(ho+0x1b0+0x40)==ho+0x120&&get(ht+0x18)==float_bits(1.f)&&get(hl+0x10)==1u);
     // An unknown widget on the page: native.
     std::strcpy(reinterpret_cast<char*>(ram+ht+0x100),"Exit");help_refused_source=0;
     put(hp+0xec+9*4,widget_a);frame_cb(nullptr);assert(!editor_source);
     put(hp+0xec+9*4,0);frame_cb(nullptr);assert(editor_source==hp);
     // Default + Classic (no colour) leaves it native.
     weapon_theme_pref=0;settings_cb(nullptr);frame_cb(nullptr);assert(!editor_source&&get(ho+0x1b0+0x40)==ho+0x120);
     put(state_addr+0x14,ip);std::memset(ram+hp,0,0x130);put(0x001AA450u+1*4,0);
     theme_pref=saved_theme;weapon_theme_pref=saved_weapon_theme;settings_cb(nullptr);frame_cb(nullptr);
 }
 {
     // Help Log and Moves (dev.100): text list pages. The list keeps
     // drawing (rows blanked by the text hook) and Native+ draws its rows,
     // title, Exit and help text in the traced window. Coloured Default only.
     const std::string saved_theme=theme_pref;const auto saved_weapon_theme=weapon_theme_pref;
     theme_pref="default";weapon_theme_pref=3;settings_cb(nullptr);assert(coloured_default());
     const auto at=[&](const char* n){return level_function_address(level_now,n);};
     constexpr uint32_t lp=0x00546000,lw=0x00547000,ll=0x00547100,li=0x00547200,rows=0x00547400,fo=gui+0x3C440u,ft=0x0057B000;
     const char* names[]={"Missions Screen","Prime Controls","Use Map"};
     for(unsigned i=0;i<3;++i)std::strcpy(reinterpret_cast<char*>(ram+0x00610000+(0x10+i)*128),names[i]);
     std::strcpy(reinterpret_cast<char*>(ram+0x00610000+0x13*128),"You can view your missions.");
     for(unsigned i=0;i<3;++i)put(rows+12*i,(1u<<16)|(0x3110u+i));
     put(lp+0xec,lw);put(lw,at("func_L00_0034C038"));put(lw+4,at("func_L00_0034C060"));put(lw+0x10,1);
     put(lp+0xec+4,ll);put(ll,at("func_002D8338"));put(ll+4,at("func_002CC6B0"));put(ll+0x10,1);
     put(ll+0x18,uint32_t(-60));put(ll+0x1c,150);put(ll+0x20,200);put(ll+0x24,160);put(ll+0x30,0x1000);put(ll+0x34,0x3113);
     put(lp+0xec+12,li);put(li,at("func_002D5EC0"));put(li+4,at("func_002D89D8"));put(li+0x10,1);
     put(li+0x18,0);put(li+0x1c,62);put(li+0x20,276);put(li+0x24,310);put(li+0x30,0x410);put(li+0x34,rows);put(li+0x40,1);put(li+0x44,0);
     put(0x001AA450u+1*4,1);
     // Frame: prompt bar title (+0x1A0) and Exit (+0x1E8) screen elements.
     put(fo+0x298,1);
     std::strcpy(reinterpret_cast<char*>(ram+ft+0x100),"Help Log");std::strcpy(reinterpret_cast<char*>(ram+ft+0x140),"Exit");
     put(fo+0x1a0,ft);put(ft,float_bits(127.f));put(ft+4,float_bits(25.f));put(fo+0x1a0+0x10,ft+0x10);put(ft+0x10,float_bits(1.f));put(fo+0x1a0+0x40,ft+0x100);put(fo+0x1a0+0x44,1);
     put(fo+0x1e8,ft+0x20);put(ft+0x20,float_bits(357.f));put(ft+0x24,float_bits(318.f));put(fo+0x1e8+0x10,ft+0x14);put(ft+0x14,float_bits(1.f));put(fo+0x1e8+0x40,ft+0x140);put(fo+0x1e8+0x44,1);
     std::strcpy(reinterpret_cast<char*>(ram+0x00610000+0x14*128),"Use the map.");
     put(0x00254EC8u,(0x3114u<<16)|0x3110u);put(0x00254EC8u+4,(0x3113u<<16)|0x3111u);
     // Its window's sprites, as Save and Load's: two dark fills, a light rim.
     constexpr uint32_t bar=fo+8,cells=0x00549800;const uint32_t inks[]={0x60442D00u,0x60241700u,0x55F0C070u};
     put(bar,cells+0x10);put(bar+0x188,(0xC9u<<16)|0xC8u);put(bar+0x18C,0xCAu);
     for(uint32_t i=0;i<3;++i){put(bar+0x0C+0x4C*i+0x0C,cells+4*i);put(cells+4*i,inks[i]);}
     std::vector<uint8_t> frame_before(ram+fo,ram+fo+0x2B0);
     put(state_addr+0x14,lp);frame_cb(nullptr);
     assert(editor_source==lp&&snapshot.view==View::help_log&&snapshot.visible);opens_hidden(View::help_log);
     assert(get(fo+0x1a0+0x40)==0&&get(fo+0x1e8+0x40)==0&&get(ll+0x10)==(1u|4u)&&get(li+0x10)==1u);
     assert(get(bar+0x188)==((0xC9u<<16)|0xC8u)&&(get(bar+0x18C)&0xFFFFu)==0&&get(cells+8)==inks[2]&&get(cells)!=inks[0]);
     assert(snapshot.description.on&&snapshot.description.text=="You can view your missions.");
     assert(snapshot.help_list.on&&snapshot.help_list.rows.size()==3&&snapshot.help_list.rows[0].text=="Missions Screen");
     assert(snapshot.help_list.rows[1].state==1&&snapshot.help_list.rows[0].state==0);
     assert(snapshot.help_list.rows[1].y>snapshot.help_list.rows[0].y);
     // glawks's dev.100 rect: the rows land where his capture shows them.
     assert(std::abs(snapshot.help_list.rows[0].y-help_shell::overlay_y(127.9f))<2.f&&std::abs(snapshot.help_list.x-help_shell::overlay_x(206.f))<2.f);
     // The game's rows are blanked; the help text and other texts are not.
     assert(lookup_cb(0x3110)==int32_t(fake_blank)&&lookup_cb(0x3112)==int32_t(fake_blank));
     assert(lookup_cb(0x3113)!=int32_t(fake_blank)&&lookup_cb(0x2d4f)==int32_t(fake_exit));
     {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Help Log";}));
      assert(std::count_if(t.begin(),t.end(),[](const EditorDraw& d){return d.kind==editor_prompt_exit;})==1);}
     drawn_text.clear();const int before=image_calls;overlay_callback(nullptr,&o);assert(image_calls>=before+4);
     // Help Log's text follows the selection (flag 0x1000): row text id
     // -> g_text_pair_table second half, though the hidden label never draws.
     put(li+0x40,0);frame_cb(nullptr);assert(snapshot.description.text=="Use the map."&&get(ll+0x34)==0x3114u);
     put(li+0x40,2);frame_cb(nullptr);assert(get(ll+0x34)==0xFFFFu&&snapshot.description.text.empty());
     put(li+0x40,1);frame_cb(nullptr);assert(snapshot.description.text=="You can view your missions.");
     // Scrolling moves the rows with the game.
     const float y0=snapshot.help_list.rows[0].y;put(li+0x44,22);frame_cb(nullptr);
     assert(std::abs(snapshot.help_list.rows[0].y-(y0-22.f*448.f/416.f))<.01f);
     // Leaving restores everything and stops blanking.
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source);
     assert(std::equal(frame_before.begin(),frame_before.end(),ram+fo)&&get(ll+0x10)==1u);
     for(uint32_t i=0;i<3;++i)assert(get(cells+4*i)==inks[i]);
     assert(lookup_cb(0x3110)!=int32_t(fake_blank));
     // A list with check boxes stays native.
     put(state_addr+0x18,0);put(li+0x30,0x610);frame_cb(nullptr);
     assert(!editor_source&&get(fo+0x1a0+0x40)==ft+0x100&&get(ll+0x10)==1u&&lookup_cb(0x3110)!=int32_t(fake_blank));
     put(li+0x30,0x410);help_refused_source=0;frame_cb(nullptr);assert(editor_source==lp);
     // Moves: popup box (no update), label, list and video.
     constexpr uint32_t mp=0x00548000,mw=0x00549000,ml=0x00549100,mi=0x00549200,mv=0x00549300;
     put(mp+0xec+4,mw);put(mw,0);put(mw+4,at("func_002D4E48"));put(mw+0x10,1);
     put(mp+0xec+8,ml);put(ml,at("func_002D4FF0"));put(ml+4,at("func_002CC6B0"));put(ml+0x10,1);
     put(ml+0x18,163);put(ml+0x1c,163);put(ml+0x20,210);put(ml+0x24,128);put(ml+0x30,20);put(ml+0x34,0x3113);
     put(mp+0xec+12,mi);for(uint32_t f=0;f<0x48;f+=4)put(mi+f,get(li+f));put(mi+0x40,0);put(mi+0x44,0);put(mi+0x18,uint32_t(-35));put(mi+0x1c,65);put(mi+0x20,270);
     put(mp+0xec+16,mv);put(mv,at("func_002DA328"));put(mv+4,at("func_002DA9A8"));put(mv+0x10,9);
     put(0x001AA450u+2*4,1);
     std::strcpy(reinterpret_cast<char*>(ram+0x00630900),"Moves");
     extra_lookup=[](int32_t id)->int32_t{return id==0x2D62?0x00630900:0;};
     put(state_addr+0x14,mp);frame_cb(nullptr);
     assert(editor_source==mp&&snapshot.view==View::help_moves);opens_hidden(View::help_moves);
     assert(get(fo+0x1a0+0x40)==ft+0x100); // the Help Log frame is not touched
     assert(lookup_cb(0x2D62)==int32_t(fake_blank)&&lookup_cb(0x2d4f)==int32_t(fake_blank)&&lookup_cb(0x3111)==int32_t(fake_blank));
     {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Moves";}));}
     assert(snapshot.help_list.rows[0].state==1&&get(ml+0x10)==(1u|4u)&&get(mv+0x10)==9u);
     assert(std::abs(snapshot.help_list.rows[0].y-help_shell::overlay_y(131.6f))<2.f&&std::abs(snapshot.help_list.x-help_shell::overlay_x(206.f))<3.f);
     overlay_callback(nullptr,&o);
     {   // The popup box loses its light rim (0x98) and keeps its two fills.
         constexpr uint32_t box=gui+0x8710u,record=0x0054E800;
         std::vector<uint8_t> before(ram+box,ram+box+0x40);
         put(box+0x18,3);for(uint32_t i=0;i<3;++i){put(box+0x1C+8*i,0x96+i);put(box+0x20+8*i,record+0x40*i);put(record+0x40*i+12,float_bits(1.f));}
         put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);frame_cb(nullptr);
         assert(editor_source==mp&&get(record+12)==float_bits(1.f)&&get(record+0x40+12)==float_bits(1.f)&&get(record+0x80+12)==0);
         put(state_addr+0x18,wr);frame_cb(nullptr);assert(get(record+0x80+12)==float_bits(1.f));
         std::copy(before.begin(),before.end(),ram+box);
     }
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source&&get(ml+0x10)==1u);
     assert(lookup_cb(0x2d4f)==int32_t(fake_exit)&&lookup_cb(0x3111)!=int32_t(fake_blank));
     // Controller: popup and picture stay drawn; title and Exit blanked.
     constexpr uint32_t cp=0x0054A000,cw=0x0054B000,cv=0x0054B100;
     put(cp+0xec,cw);put(cw,at("func_002D5048"));put(cw+4,at("func_002D50F0"));put(cw+0x10,1);
     put(cp+0xec+4,cv);put(cv,at("func_002DAD18"));put(cv+4,at("func_002DAE90"));put(cv+0x10,9);
     std::strcpy(reinterpret_cast<char*>(ram+0x00630A00),"Controller");
     std::strcpy(reinterpret_cast<char*>(ram+0x00630A40),"Ship");std::strcpy(reinterpret_cast<char*>(ram+0x00630A80),"Help");std::strcpy(reinterpret_cast<char*>(ram+0x00630AC0),"Rotate");
     extra_lookup=[](int32_t id)->int32_t{return id==0x2D62?0x00630900:id==0x2D61?0x00630A00:id==0x3213?0x00630A40:id==0x2D55?0x00630A80:id==0x3212?0x00630AC0:0;};
     // Resident sprite table (gui+0x8710): rim sprites hidden by scale 0.
     constexpr uint32_t rt=gui+0x8710u,rs=0x0054E000;
     std::vector<uint8_t> table_before(ram+rt,ram+rt+0x40);
     put(rt+0x18,4);
     const uint32_t ids[]={0x8B,0x8C,0xD2,0xD3};
     for(uint32_t i=0;i<4;++i){put(rt+0x1C+8*i,ids[i]);put(rt+0x1C+8*i+4,rs+0x40*i);put(rs+0x40*i+12,float_bits(1.f));}
     put(state_addr+0x18,0);put(state_addr+0x14,cp);frame_cb(nullptr);
     assert(get(rs+0x40+12)==float_bits(0.f)&&get(rs+12)==float_bits(1.f)&&get(rs+0x80+12)==float_bits(1.f));
     assert(editor_source==cp&&snapshot.view==View::help_controller&&!snapshot.help_list.on);opens_hidden(View::help_controller);
     assert(lookup_cb(0x2D61)==int32_t(fake_blank)&&lookup_cb(0x2d4f)==int32_t(fake_blank)&&lookup_cb(0x2D62)!=int32_t(fake_blank));
     {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Controller";}));}
     assert(get(cw+0x10)==1u&&get(cv+0x10)==9u);
     overlay_callback(nullptr,&o);
     // Ship Help: page widget plus its help text label.
     constexpr uint32_t sp=0x0054C000,sw=0x0054D000,sl=0x0054D100;
     put(sp+0xec,sw);put(sw,at("func_002D36A0"));put(sw+4,at("func_002D3FA0"));put(sw+0x10,1);
     put(sp+0xec+4,sl);put(sl,at("func_002CC490"));put(sl+4,at("func_002CC6B0"));put(sl+0x10,1);
     put(sl+0x18,uint32_t(-140));put(sl+0x1c,201);put(sl+0x20,400);put(sl+0x24,70);put(sl+0x30,4);put(sl+0x34,0x3113);
     put(0x001AA450u+1*4,1);
     put(state_addr+0x14,sp);frame_cb(nullptr);
     assert(get(rs+0x40+12)==float_bits(1.f)&&get(rs+0x80+12)==float_bits(0.f)&&get(rs+0xC0+12)==float_bits(0.f));
     assert(editor_source==sp&&snapshot.view==View::help_ship&&snapshot.description.on&&get(sl+0x10)==(1u|4u));opens_hidden(View::help_ship);
     assert(lookup_cb(0x3213)==int32_t(fake_blank)&&lookup_cb(0x3212)==int32_t(fake_blank)&&lookup_cb(0x2D55)==int32_t(fake_blank)&&lookup_cb(0x2D61)!=int32_t(fake_blank));
     {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Ship Help";}));
      assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Rotate";}));}
     overlay_callback(nullptr,&o);
     // Its text label in an unknown mode: the page stays native.
     put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(get(sl+0x10)==1u);
     put(sl+0x30,0x80);frame_cb(nullptr);assert(!editor_source&&get(sl+0x10)==1u&&lookup_cb(0x3213)!=int32_t(fake_blank));
     put(sl+0x30,4);help_refused_source=0;
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source&&lookup_cb(0x2d4f)==int32_t(fake_exit));put(state_addr+0x18,0);
     for(uint32_t i=0;i<4;++i)assert(get(rs+0x40*i+12)==float_bits(1.f));
     // A sprite missing from the table: the game frame stays, page still Native+.
     put(rt+0x18,3);put(state_addr+0x14,sp);frame_cb(nullptr);
     assert(editor_source==sp&&get(rs+0x80+12)==float_bits(1.f)&&get(rs+0xC0+12)==float_bits(1.f));
     put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
     // Monsterpedia (dev.107): stats page, its help text and the picture.
     {
         constexpr uint32_t pp=0x00556000,pw=0x00557000,pl=0x00557100,pv=0x00557200;
         put(pp+0xec,pw);put(pw,at("func_002CDB30"));put(pw+4,at("func_002CDD88"));put(pw+0x10,1);
         put(pp+0xec+4,pl);put(pl,at("func_002CC490"));put(pl+4,at("func_002CC6B0"));put(pl+0x10,1);
         put(pl+0x18,uint32_t(-173));put(pl+0x1c,265);put(pl+0x20,437);put(pl+0x24,70);put(pl+0x30,20);put(pl+0x34,0x3113);
         put(pp+0xec+8,pv);put(pv,at("func_002DA328"));put(pv+4,at("func_002DA9A8"));put(pv+0x10,9);
         put(rt+0x18,8);
         for(uint32_t i=4;i<8;++i){put(rt+0x1C+8*i,i<6?0xB0u+(i-4):0xAEu+(i-6));put(rt+0x1C+8*i+4,rs+0x40*i);put(rs+0x40*i+12,float_bits(i==7?3.8e-4f:1.f));}
         std::vector<uint8_t> formats_before(ram+0x001AB9C0,ram+0x001AB9E8);
         std::strcpy(reinterpret_cast<char*>(ram+0x001AB9C0),"%s");std::strcpy(reinterpret_cast<char*>(ram+0x001AB9C8),"???");
         std::strcpy(reinterpret_cast<char*>(ram+0x001AB9D8),"%d %s");
         put(0x001AB9B0,3);put(0x001AB9B8,10);
         const uint32_t entry=0x00264630u+24u*3u;put(entry+8,0x3300);put(entry+12,0x3301u|(0x3302u<<16));
         put(0x00188510u+12u,7);put(entry+16,20u|(200u<<16));put(entry+20,0u|(50u<<16));
         static const std::pair<int32_t,const char*> words[]={{0x31C6,"Monsterpedia"},{0x31F3,"Health"},{0x31F4,"Armor"},{0x31F2,"Toughness"},{0x31F5,"Damage"},
             {0x31F6,"Size:"},{0x31F7,"Home Planet:"},{0x2F61,"enemies killed"},{0x2F40,"prev"},{0x2F41,"next"},{0x2F42,"exit \x10"},
             {0x3300,"MSR II"},{0x3301,"Medium"},{0x3302,"Yeedil"}};
         for(uint32_t i=0;i<14;++i)std::strcpy(reinterpret_cast<char*>(ram+0x00631000+0x40*i),words[i].second);
         extra_lookup=[](int32_t id)->int32_t{for(uint32_t i=0;i<14;++i)if(words[i].first==id)return int32_t(0x00631000+0x40*i);return 0;};
         put(state_addr+0x14,pp);frame_cb(nullptr);
         assert(editor_source==pp&&snapshot.view==View::help_monsterpedia&&snapshot.description.on&&get(pl+0x10)==(1u|4u)&&get(pv+0x10)==9u);opens_hidden(View::help_monsterpedia);
         assert(get(rs+0x100+12)==float_bits(0.f)&&get(rs+0x140+12)==float_bits(0.f)&&get(rs+0x40+12)==float_bits(1.f));
         assert(ram[0x001AB9C0]==0&&ram[0x001AB9C8]==0&&ram[0x001AB9D8]==0&&ram[0x001AB9C1]=='s');
         for(const int32_t id:{0x31C6,0x31F3,0x2F61,0x2F42,0x3300,0x3301,0x3302})assert(lookup_cb(id)==int32_t(fake_blank));
         const auto has=[&](const char* text){const auto& t=snapshot.editor_texts;return std::any_of(t.begin(),t.end(),[&](const EditorDraw& d){return d.text==text;});};
         assert(has("Monsterpedia")&&has("Health")&&has("Size:")&&has("MSR II")&&has("Medium")&&has("Yeedil")&&has("7 enemies killed")&&has("prev")&&has("next")&&has("Exit"));
         // Native+ bars (dev.112): 20 -> 48 HUD, 200 capped at 244, 0 none.
         assert(snapshot.help_bars.size()==3&&std::abs(snapshot.help_bars[0].x1-snapshot.help_bars[0].x0-.75f*48.f)<.01f&&std::abs(snapshot.help_bars[1].x1-snapshot.help_bars[1].x0-.75f*244.f)<.01f);
         for(const auto& b:snapshot.help_bars)assert(b.y1-b.y0>5.f&&b.y1-b.y0<7.f);
         assert(get(rs+0x100+12)==float_bits(0.f)&&get(rs+0x140+12)==float_bits(0.f)&&get(rs+0x180+12)==float_bits(0.f)&&get(rs+0x1C0+12)==float_bits(0.f));
         // The arrows are Native+'s, and no opening is left in the name bar.
         {const auto held=get(0x00138180u+0x1C0u);
          put(0x00138180u+0x1C0u,0);frame_cb(nullptr);assert(snapshot.page_arrows==(std::array<int,2>{1,1}));
          put(0x00138180u+0x1C0u,0x8000u);frame_cb(nullptr);assert(snapshot.page_arrows==(std::array<int,2>{2,1}));
          put(0x00138180u+0x1C0u,0x2000u);frame_cb(nullptr);assert(snapshot.page_arrows==(std::array<int,2>{1,2}));
          put(0x00138180u+0x1C0u,held);}
         // A second frame reads the formats from the saved copy.
         frame_cb(nullptr);assert(has("7 enemies killed")&&has("Size:"));
         overlay_callback(nullptr,&o);
         // An unmet monster: labels only; the last one has no "next".
         put(0x00188510u+12u,0);frame_cb(nullptr);assert(has("Health")&&!has("MSR II")&&!has("prev")&&has("Exit")&&snapshot.page_arrows==(std::array<int,2>{0,0}));
         put(0x00188510u+12u,7u<<16);put(0x001AB9B8,3);frame_cb(nullptr);assert(has("0 enemies killed")&&has("prev")&&!has("next")&&snapshot.page_arrows==(std::array<int,2>{1,0}));
         // Leaving puts the formats and rims back.
         put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source&&get(pl+0x10)==1u);
         assert(!std::strcmp(reinterpret_cast<char*>(ram+0x001AB9C0),"%s")&&!std::strcmp(reinterpret_cast<char*>(ram+0x001AB9D8),"%d %s"));
         assert(get(rs+0x100+12)==float_bits(1.f)&&get(rs+0x140+12)==float_bits(1.f)&&get(rs+0x1C0+12)==float_bits(3.8e-4f)&&lookup_cb(0x3300)!=int32_t(fake_blank));
         // An unknown format keeps the page native.
         put(state_addr+0x18,0);std::strcpy(reinterpret_cast<char*>(ram+0x001AB9D8),"%x %s");frame_cb(nullptr);
         assert(!editor_source&&ram[0x001AB9C0]=='%'&&get(rs+0x100+12)==float_bits(1.f));
         std::memcpy(ram+0x001AB9C0,formats_before.data(),formats_before.size());help_refused_source=0;
         put(0x001AB9B0,0);put(0x001AB9B8,0);put(entry+8,0);put(entry+12,0);put(0x00188510u+12u,0);
         std::memset(ram+pp,0,0x130);extra_lookup=nullptr;
     }
     // Specials sub-pages (dev.113): Cheats, Random Stuff, First Person Mode.
     {
         constexpr uint32_t xp=0x00558000,xw=0x00559000,xv=0x00559100;
         put(rt+0x18,9);put(rt+0x1C+8*8,0x8D);put(rt+0x1C+8*8+4,rs+0x40*8);put(rs+0x40*8+12,float_bits(4e-4f));
         put(rs+12,float_bits(4e-4f));put(rs+0x40+12,float_bits(4e-4f));
         std::vector<uint8_t> small_before(ram+0x001AB9C0,ram+0x001ABA60),tables_before(ram+0x001ABCD0,ram+0x001ABD40),flags_before(ram+0x001A7A40,ram+0x001A7A80);
         std::strcpy(reinterpret_cast<char*>(ram+0x001AB9C0),"%s:");std::strcpy(reinterpret_cast<char*>(ram+0x001AB9F8),"%s");
         std::strcpy(reinterpret_cast<char*>(ram+0x001AB9D8),"%d %s");
         static const std::pair<int32_t,const char*> words[]={{0x2E12,"Cheats"},{0x2D4E,"\x10 Toggle"},{0x2DC6,"on"},{0x2DC7,"off"},{0x2DC0,"????"},
             {0x2E10,"Skill Points"},{0x2E28,"Beat the game"},{0x3400,"Big Head"},{0x3401,"Mirror"},{0x320C,"Random Stuff"},{0x2D75,"\x10 Select"},
             {0x3402,"Sheep Blasters"},{0x3403,"Paintings"},{0x323F,"First Person Mode"}};
         for(uint32_t i=0;i<14;++i)std::strcpy(reinterpret_cast<char*>(ram+0x00632000+0x40*i),words[i].second);
         extra_lookup=[](int32_t id)->int32_t{for(uint32_t i=0;i<14;++i)if(words[i].first==id)return int32_t(0x00632000+0x40*i);return 0;};
         const auto has=[&](const char* text,int ink=-1){const auto& t=snapshot.editor_texts;return std::any_of(t.begin(),t.end(),[&](const EditorDraw& d){return d.text==text&&(ink<0||d.ink==ink);});};
         // Cheats: row 0 open (limit 2), row 1 absent (100), row 2 locked (25), row 3 needs the game beaten (90).
         put(0x001ABCD0,0x3400u|(0u<<16)|(2u<<24));put(0x001ABCD4,0x3401u|(1u<<16)|(100u<<24));
         put(0x001ABCD8,0x3401u|(2u<<16)|(25u<<24));put(0x001ABCDC,0x3401u|(3u<<16)|(90u<<24));
         for(uint32_t i=4;i<12;++i)put(0x001ABCD0+4*i,100u<<24);
         ram[0x001A7A60+5]=1;ram[0x001A7A60+6]=1;ram[0x001A7A40]=1;put(0x001AB9EC,0);
         put(xp+0xec,xw);put(xw,at("func_002CF5B0"));put(xw+4,at("func_002CF7F0"));put(xw+0x10,1);
         put(state_addr+0x18,0);put(state_addr+0x14,xp);frame_cb(nullptr);
         assert(editor_source==xp&&snapshot.view==View::special_cheats);opens_hidden(View::special_cheats);
         assert(get(rs+12)==float_bits(0.f)&&get(rs+0x40+12)==float_bits(0.f)&&get(rs+0x200+12)==float_bits(0.f));
         assert(has("Cheats")&&has("Big Head",1)&&has("on",1)&&has("????",2)&&has("25 Skill Points",2)&&has("Beat the game",2)&&!has("Mirror"));
         {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.kind==editor_prompt_equip&&d.text=="Toggle";}));
          // Rows keep the game's spacing: the absent row takes no line.
          float y0=0,y2=0;for(const auto& d:t){if(d.text=="Big Head")y0=d.y;if(d.text=="????"&&!y2)y2=d.y;}assert(std::abs(y2-y0-19.f*448.f/416.f)<.01f);}
         assert(ram[0x001AB9D8]==0&&ram[0x001AB9F8]==0&&ram[0x001AB9C0]=='%');
         for(const int32_t id:{0x2E12,0x2D4E,0x2D4F,0x3400,0x2DC0,0x2DC6})assert(lookup_cb(id)==int32_t(fake_blank));
         frame_cb(nullptr);assert(has("25 Skill Points",2));
         // Odd bytes or an unreadable text no longer refuse the page (dev.127).
         {const auto at_id=[&](int32_t id){return reinterpret_cast<char*>(ram+uint32_t(extra_lookup(id)));};
          std::strcpy(at_id(0x2E10),"\x0ASkill\xA0Points");std::strcpy(at_id(0x2E28),"\x01");frame_cb(nullptr);
          assert(editor_source==xp&&has("25 Skill Points",2)&&has("That's impossible!",2));
          std::strcpy(at_id(0x2E10),"Skill Points");std::strcpy(at_id(0x2E28),"Beat the game");frame_cb(nullptr);}
         overlay_callback(nullptr,&o);
         put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
         assert(!editor_source&&get(rs+12)==float_bits(4e-4f)&&get(rs+0x200+12)==float_bits(4e-4f)&&ram[0x001AB9D8]=='%'&&lookup_cb(0x3400)!=int32_t(fake_blank));
         // An extra widget keeps Cheats native.
         put(xp+0xec+4,xv);put(xv,at("func_002DA328"));put(xv+4,at("func_002DA9A8"));put(xv+0x10,9);frame_cb(nullptr);
         assert(!editor_source&&get(rs+12)==float_bits(4e-4f));
         // Random Stuff, with a picture widget.
         put(xw,at("func_002D16C8"));put(xw+4,at("func_002D1970"));
         put(0x001ABD28,0x3402);put(0x001ABD2C,0x3403);put(0x001ABA40,1);put(0x001ABA44,0);put(0x001ABA48,1);put(0x001ABA4C,0);put(0x001ABA50,0);put(0x001ABA3C,2);
         put(0x001ABD30,0x3403);
         help_refused_source=0;frame_cb(nullptr);
         assert(editor_source==xp&&snapshot.view==View::special_random&&get(xv+0x10)==9u);
         assert(has("Random Stuff")&&has("Sheep Blasters",0)&&has("Paintings",1)&&has("????",0));
         {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.kind==editor_prompt_equip&&d.text=="Select";}));}
         assert(ram[0x001AB9F8]=='%'); // Random Stuff prints no formats
         overlay_callback(nullptr,&o);
         put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);std::memset(ram+xv,0,0x20);put(xp+0xec+4,0);
         // First Person Mode.
         put(xw,at("func_002D2838"));put(xw+4,at("func_002D2918"));put(0x001A7908,1);
         help_refused_source=0;frame_cb(nullptr);
         assert(editor_source==xp&&snapshot.view==View::special_first_person);
         assert(has("First Person Mode")&&has("First Person Mode:")&&has("on")&&ram[0x001AB9C0]==0&&ram[0x001AB9F8]==0);
         put(0x001A7908,0);frame_cb(nullptr);assert(has("off")&&!has("on"));
         overlay_callback(nullptr,&o);
         put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
         assert(!std::strcmp(reinterpret_cast<char*>(ram+0x001AB9C0),"%s:")&&!std::strcmp(reinterpret_cast<char*>(ram+0x001AB9F8),"%s")&&lookup_cb(0x323F)!=int32_t(fake_blank));
         // Skill Points: page, help text label and preview; rims 0xD9/0xDA
         // hidden, the dark fills 0xD7/0xD8 kept.
         {
             put(rt+0x18,14);put(rt+0x1C+8*13,0xDD);put(rt+0x1C+8*13+4,rs+0x40*13);put(rs+0x40*13+12,float_bits(4e-4f));
             for(uint32_t i=9;i<13;++i){put(rt+0x1C+8*i,0xD7u+(i-9));put(rt+0x1C+8*i+4,rs+0x40*i);put(rs+0x40*i+12,float_bits(4e-4f));}
             std::vector<uint8_t> skill_before(ram+0x0026CF18,ram+0x0026CF18+6*30),movies_before(ram+0x001ABD00,ram+0x001ABD30);
             constexpr uint32_t xl=0x00559200;
             put(xw,at("func_002CFBE8"));put(xw+4,at("func_002CFDA8"));
             put(xp+0xec+4,xl);put(xl,at("func_002CC490"));put(xl+4,at("func_002CC6B0"));put(xl+0x10,1);
             put(xl+0x18,uint32_t(-100));put(xl+0x1c,250);put(xl+0x20,300);put(xl+0x24,60);put(xl+0x30,4);put(xl+0x34,0x3113);
             put(xp+0xec+8,xv);put(xv,at("func_002DA328"));put(xv+4,at("func_002DA9A8"));put(xv+0x10,9);
             static const std::pair<int32_t,const char*> more[]={{0x3500,"Nice Ride"},{0x3501,"Speed demon"},{0x3502,"Joba"},{0x2F2F,"%d of %d Skill Points"},
                 {0x31FF,"Movies"},{0x3503,"Sketchbook"},{0x3202,"Short Cuts"}};
             for(uint32_t i=0;i<7;++i)std::strcpy(reinterpret_cast<char*>(ram+0x00633000+0x40*i),more[i].second);
             extra_lookup=[](int32_t id)->int32_t{for(uint32_t i=0;i<14;++i)if(words[i].first==id)return int32_t(0x00632000+0x40*i);
                                                  for(uint32_t i=0;i<7;++i)if(more[i].first==id)return int32_t(0x00633000+0x40*i);return 0;};
             for(uint32_t i=0;i<30;++i){const uint32_t e=0x0026CF18+6*i;ram[e]=i==1?0x00:0x01;ram[e+1]=0x35;ram[e+4]=0xFF;ram[e+5]=0xFF;}
             ram[0x0026CF18+6*1]=0x00;ram[0x0026CF18+6*1+4]=0x02;ram[0x0026CF18+6*1+5]=0x35; // entry 1: Nice Ride, level Joba
             put(0x001AB9FC,1);std::memset(ram+0x001A7A60,0,32);ram[0x001A7A60+1]=1;ram[0x001A7A60+2]=1;
             help_refused_source=0;frame_cb(nullptr);
             assert(editor_source==xp&&snapshot.view==View::special_skill_points&&snapshot.description.on&&get(xl+0x10)==(1u|4u)&&get(xv+0x10)==9u);
             assert(get(rs+0x40*9+12)==float_bits(4e-4f)&&get(rs+0x40*10+12)==float_bits(4e-4f)&&get(rs+0x40*11+12)==float_bits(0.f)&&get(rs+0x40*12+12)==float_bits(0.f));
             assert(has("Skill Points")&&has("Joba")&&has("2 of 30 Skill Points"));
             {const auto& t=snapshot.editor_texts;
              // Centre row: entry 1 (earned, light colour, full alpha); the outer rows fade.
              assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Nice Ride"&&d.ink==((0xFF<<8)|1);}));
              assert(std::count_if(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Speed demon";})==4);
              assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.text=="Speed demon"&&d.ink==(0x20<<8);}));}
             for(const int32_t id:{0x3500,0x3501,0x3502,0x2F2F,0x2E10})assert(lookup_cb(id)==int32_t(fake_blank));
             // Not earned: no help text and no picture, still themed.
             {auto* const title=reinterpret_cast<char*>(ram+uint32_t(extra_lookup(0x2E10)));
              put(xl+0x34,0);put(xv+0x10,13);std::strcpy(title,"\x08Skill Points\x08");frame_cb(nullptr);
              assert(editor_source==xp&&snapshot.description.text.empty()&&has("Skill Points")&&has("2 of 30 Skill Points"));
              std::strcpy(title,"Skill Points");put(xl+0x34,0x3113);put(xv+0x10,9);frame_cb(nullptr);}
             overlay_callback(nullptr,&o);
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
             assert(!editor_source&&get(rs+0x40*11+12)==float_bits(4e-4f)&&get(xl+0x10)==1u);
             // Without its label Skill Points stays native.
             put(xp+0xec+4,0);help_refused_source=0;frame_cb(nullptr);assert(!editor_source);
             // Movies: page and preview, 5 rows.
             put(xw,at("func_002D01D0"));put(xw+4,at("func_002D0568"));
             for(uint32_t i=0;i<5;++i){put(0x001ABA08+4*i,i==1);put(0x001ABD00+4*i,0x3503);}
             put(0x001ABA04,1);
             help_refused_source=0;frame_cb(nullptr);
             assert(editor_source==xp&&snapshot.view==View::special_movies&&get(rs+0x40*11+12)==float_bits(0.f)&&get(rs+0x40*12+12)==float_bits(4e-4f)&&get(rs+0x40*13+12)==float_bits(0.f));
             assert(has("Movies")&&has("Sketchbook",0xFF<<8)&&has("????",0xA0<<8));
             {const auto& t=snapshot.editor_texts;assert(std::any_of(t.begin(),t.end(),[](const EditorDraw& d){return d.kind==editor_prompt_equip&&d.text=="Select";}));}
             overlay_callback(nullptr,&o);
             // Short Cuts: nothing collected.
             put(xw,at("func_002D0FA0"));put(xw+4,at("func_002D1228"));put(0x001ABA28,0);
             help_refused_source=0;frame_cb(nullptr);
             assert(editor_source==xp&&snapshot.view==View::special_short_cuts&&has("Short Cuts")&&has("????",0xFF<<8));
             // The scroll box is closed and has arrows; the picture window
             // is closed only while the game shows no picture (dev.128).
             assert(snapshot.fills.size()==2&&snapshot.scroll_held==0);
             put(xv+0x44,2);put(0x00138180+0x1C0,0x1000);frame_cb(nullptr);
             assert(snapshot.fills.size()==1&&snapshot.scroll_held==0x1000);
             overlay_callback(nullptr,&o);
             put(0x00138180+0x1C0,0);put(xv+0x58,0xFFFFFFFFu);frame_cb(nullptr);assert(snapshot.fills.size()==2&&snapshot.scroll_held==0);
             put(xv+0x58,0);put(xv+0x44,0);put(xp+0xec+8,0);frame_cb(nullptr);assert(snapshot.fills.size()==2);put(xp+0xec+8,xv);
             // A bad cursor keeps the page native.
             put(0x001ABA28,9);put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);help_refused_source=0;frame_cb(nullptr);
             assert(!editor_source&&lookup_cb(0x3202)!=int32_t(fake_blank));
             put(0x001ABA28,0);put(0x001ABA04,0);put(0x001AB9FC,0);for(uint32_t i=0;i<5;++i)put(0x001ABA08+4*i,0);
             std::memcpy(ram+0x0026CF18,skill_before.data(),skill_before.size());std::memcpy(ram+0x001ABD00,movies_before.data(),movies_before.size());
             std::memset(ram+xl,0,0x40);std::memset(ram+xv,0,0x60);
         }
         std::memcpy(ram+0x001AB9C0,small_before.data(),small_before.size());std::memcpy(ram+0x001ABCD0,tables_before.data(),tables_before.size());
         std::memcpy(ram+0x001A7A40,flags_before.data(),flags_before.size());put(0x001A7908,0);
         std::memset(ram+xp,0,0x130);help_refused_source=0;extra_lookup=nullptr;
     }
     // Keyboard and mouse, Video, Save and Load (dev.118): the game's prompt
     // bar keeps its dark sprites and loses its light ones; title and hints
     // are Native+'s, the rows and slots stay the game's.
     {
         constexpr uint32_t cells=0x0055B000,strings=0x0055C000,save_page=0x0055A000,save_list=0x0055A200;
         const uint32_t kb=gui+0x3D060u+8u,pop=gui+0x3CAA8u+8u;
         std::vector<uint8_t> gui_before(ram+gui+0x3CAA8u,ram+gui+0x3D310u);
         static const char* words[]={"Keyboard and mouse","\x10 Toggle","\x12 Exit","Save Game","\x10 Select file","\x12 Exit"};
         for(uint32_t i=0;i<6;++i)std::strcpy(reinterpret_cast<char*>(ram+strings+0x40*i),words[i]);
         const auto bar=[&](uint32_t b,uint32_t cell,uint32_t text){
             put(b,cell+0x80);put(cell+0x80,float_bits(255.f));put(cell+0x84,float_bits(195.f));
             put(b+0x188,0x0091u|(0x0092u<<16));put(b+0x18C,0x0093u);put(b+0x190,0);
             for(uint32_t i=0;i<3;++i)put(b+0x0C+0x4C*i+0x0C,cell+0x10*i);
             put(cell,0x60442D00u);put(cell+0x10,0x70C08850u);put(cell+0x20,0x50302010u);
             put(b+0x290,1);put(b+0x294,1);put(b+0x298,0xCDCDCDCDu);put(b+0x29C,0xCDCDCDCDu); // never set by the game (dev.126 log)
             put(b+0x1D8,text);put(b+0x268,text+0x40);put(b+0x220,text+0x80);
         };
         const auto native=[&](uint32_t b,uint32_t cell,uint32_t text){
             return get(b+0x188)==(0x0091u|(0x0092u<<16))&&get(b+0x18C)==0x0093u&&get(cell)==0x60442D00u&&get(cell+0x10)==0x70C08850u&&get(cell+0x20)==0x50302010u&&
                    get(b+0x1D8)==text&&get(b+0x268)==text+0x40&&get(b+0x220)==text+0x80;};
         const auto hint=[&](int kind,const char* text){const auto& d=snapshot.editor_texts;return std::any_of(d.begin(),d.end(),[&](const EditorDraw& e){return e.kind==kind&&e.text==text;});};
         bar(kb,cells,strings);bar(pop,cells+0x100,strings+0xC0);
         // The rows' pages: reached through the validated Options list.
         const uint32_t tab_before=get(opt_list+0x2fc);
         const bool font_before=font_pref;font_pref=false;read_prefs();shell_refused_source=0;
         put(opt_list+0x2fc,1);put(opt_list+0x1cc,11);put(opt_list+0x2f4,opt_table);
         validated_options_table=opt_table;openrac_play_status now{};assert(status_now(now));validated_options_loads=now.loads;validated_options_level=now.level;
         assert(current_options_links().parent);
         for(const uint32_t page:{kbm_clone,video_clone}){
             put(state_addr+0x18,0);put(state_addr+0x14,page);frame_cb(nullptr);
             assert(editor_source==page&&snapshot.view==View::shell_submenu&&snapshot.title=="Keyboard and mouse");
             // Sprite 1 is the light rim; 0 and 2 stay, in the theme's fill.
             assert(get(kb+0x188)==0x0091u&&get(kb+0x18C)==0x0093u);
             const auto fill=rgb_to_guest(weapon_palettes[weapon_theme_index].underlay);
             assert(get(cells)==(0x60000000u|fill)&&get(cells+0x20)==(0x50000000u|fill)&&get(cells+0x10)==0x70C08850u);
             assert(hint(editor_centre,"Keyboard and mouse")&&hint(editor_prompt_equip,"Toggle")&&hint(editor_prompt_exit,"Exit"));
             assert(get(kb+0x1D8)==fake_blank&&get(kb+0x268)==fake_blank&&get(kb+0x220)==fake_blank);
             assert(!(get(read_word(page+0xec)+0x10)&4u)); // the port's rows still draw
             frame_cb(nullptr);assert(hint(editor_prompt_equip,"Toggle")&&get(kb+0x188)==0x0091u);
             image_calls=0;overlay_callback(nullptr,&o);assert(image_calls>=4);
             // The port puts a footer in the hint box and empties the hints.
             ram[strings+0x40]=0;frame_cb(nullptr);
             assert(!hint(editor_prompt_equip,"Toggle")&&get(kb+0x268)==strings+0x40&&hint(editor_prompt_exit,"Exit"));
             ram[strings+0x40]=0x10;
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
             assert(!editor_source&&native(kb,cells,strings));
         }
         // With OpenRAC's menu rows, Native+ draws them too, only here.
         {
             assert(take_calls==0);add_port_menus(a);
             port_rows_now={{"Display mode","Borderless",4u|1u},{"V-Sync","On",4u},{"Frame limit","",4u|2u}};port_total=3;
             put(state_addr+0x14,video_clone);frame_cb(nullptr);
             assert(snapshot.view==View::shell_submenu&&snapshot.port_rows==port_menus::pages&&rows_owner==OPENRAC_MENU_PAGES&&take_calls==1);
             frame_cb(nullptr);assert(take_calls==1);
             const auto drew=[&](const std::string& t){return std::find(drawn_text.begin(),drawn_text.end(),t)!=drawn_text.end();};
             drawn_text.clear();overlay_callback(nullptr,&o);
             assert(drew("Display mode: Borderless")&&drew("V-Sync: On")&&drew("Frame limit"));
             // Values are read as they are drawn.
             port_rows_now[1].value="Off";drawn_text.clear();overlay_callback(nullptr,&o);assert(drew("V-Sync: Off")&&!drew("V-Sync: On"));
             // Proto, a long page and text outside the atlas.
             port_rows_now.assign(7,{"Row","1",4u});port_rows_now[3]={"Langue","Fran\xC3\xA7" "ais",4u|1u};port_first=2;port_total=20;
             const auto theme=pause_theme;
             for(const auto t:{PauseTheme::proto,theme}){pause_theme=t;snapshot.proto=t==PauseTheme::proto;drawn_text.clear();image_calls=0;overlay_callback(nullptr,&o);
                 assert(drew("Langue: Fran\xC3\xA7" "ais"));}
             const int with_marks=image_calls;port_first=0;port_total=7;image_calls=0;overlay_callback(nullptr,&o);assert(image_calls==with_marks-2);
             // Nothing is drawn once OpenRAC no longer shows the menu.
             port_menu_shown=false;drawn_text.clear();overlay_callback(nullptr,&o);assert(!drew("Row: 1"));port_menu_shown=true;
             // Leaving gives them back; Native+'s own page never takes them.
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(!editor_source&&rows_owner==0&&take_calls==2);
             put(state_addr+0x14,static_page);frame_cb(nullptr);assert(rows_owner==0);
             // Another mod has them: the page keeps its theme, asked once a visit.
             take_result=-7;const int asked=take_calls;put(state_addr+0x14,kbm_clone);frame_cb(nullptr);frame_cb(nullptr);
             assert(snapshot.view==View::shell_submenu&&!snapshot.port_rows&&take_calls==asked+1&&rows_owner==0);
             drawn_text.clear();overlay_callback(nullptr,&o);assert(!drew("Row: 1"));
             take_result=0;put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);frame_cb(nullptr);assert(rows_owner==OPENRAC_MENU_PAGES);
             // WASD is the left stick; OpenRAC's mod pages only take the D-pad.
             {
                 const auto push=[&](uint8_t x,uint8_t y,uint16_t held=0){++input_state.tick;const uint16_t raw=~held;uint8_t b[6]={uint8_t(raw),uint8_t(raw>>8),128,128,x,y};pad_cb(nullptr,0,b,6);
                     assert(b[4]==128&&b[5]==128);return uint16_t(~(uint16_t(b[0])|(uint16_t(b[1])<<8)));};
                 assert(push(128,255)==0&&push(128,255)==0); // held as the page opened: not a press
                 push(128,128);
                 assert(push(128,255)==OPENRAC_PAD_DOWN&&push(128,255)==0&&push(128,128)==0&&push(128,0)==OPENRAC_PAD_UP);
                 push(128,128);assert(push(255,128)==OPENRAC_PAD_RIGHT);push(128,128);assert(push(0,128)==OPENRAC_PAD_LEFT);push(128,128);
                 assert(push(128,0,OPENRAC_PAD_DOWN)==OPENRAC_PAD_DOWN);push(128,128);
                 int presses=0;for(int i=0;i<35;++i)presses+=push(128,255)==OPENRAC_PAD_DOWN;assert(presses==4);push(128,128);
                 // A key being bound (W) does not move the cursor, nor right after.
                 const auto rows_before=port_rows_now;port_rows_now[0].label="Move forward: press a key (Esc: keep)";
                 assert(push(128,0)==0);port_rows_now=rows_before;assert(push(128,0)==0);push(128,128);assert(push(128,0)==OPENRAC_PAD_UP);push(128,128);
                 // Another mod's page too; the game's Camera page has its own stick.
                 const auto page_before=get(state_addr+0x14);put(state_addr+0x14,static_page);assert(push(128,255)==OPENRAC_PAD_DOWN);push(128,128);
                 put(state_addr+0x14,get(opt_table+20*5+12));++input_state.tick;uint8_t b[6]={0xff,0xff,128,128,128,255};pad_cb(nullptr,0,b,6);assert(b[0]==0xff&&b[5]==255);
                 put(state_addr+0x14,page_before);
             }
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(rows_owner==0&&native(kb,cells,strings));
             remove_port_menus(a);
         }
         // Native+'s own page is never taken.
         put(state_addr+0x14,static_page);frame_cb(nullptr);assert(snapshot.view!=View::shell_submenu&&native(kb,cells,strings));
         // Without a dark sprite nothing would back the rows: all sprites stay.
         put(cells,0x70C08850u);put(cells+0x20,0x70C08850u);put(state_addr+0x14,kbm_clone);frame_cb(nullptr);
         assert(snapshot.view==View::shell_submenu&&get(kb+0x188)==(0x0091u|(0x0092u<<16)));
         put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);put(cells,0x60442D00u);put(cells+0x20,0x50302010u);
         assert(native(kb,cells,strings));
         // A bar that makes no sense keeps the page native.
         put(kb+0x290,7);frame_cb(nullptr);assert(!editor_source&&snapshot.view!=View::shell_submenu);put(kb+0x290,1);
         assert(native(kb,cells,strings));
         // Save (both updates) and Load: the slot list names the page.
         put(rt+0x18,10);put(rt+0x1C+8*9,0xD6);put(rt+0x1C+8*9+4,rs+0x40*9);put(rs+0x40*9+12,float_bits(4e-4f));
         put(save_page+0xEC,0x0055A300);put(0x0055A300,0x00333300);put(0x0055A304,0x00333340);put(0x0055A310,1);
         put(save_page+0xF0,save_list);put(save_list+4,at("func_002DDA10"));put(save_list+0x10,1);put(save_list+0x40,2);
         for(const char* update:{"func_002DCB58","func_002DD400","func_002DCFE8"}){
             put(save_list,at(update));put(state_addr+0x14,save_page);frame_cb(nullptr);
             assert(editor_source==save_page&&snapshot.view==View::shell_save&&snapshot.save_slot==2&&snapshot.title=="Save Game");
             assert(hint(editor_prompt_equip,"Select file")&&hint(editor_prompt_exit,"Exit")&&get(pop+0x188)==0x0091u&&get(rs+0x40*9+12)==0);
             assert(get(save_list+0x10)==1&&get(0x0055A310)==1);
             image_calls=0;overlay_callback(nullptr,&o);assert(image_calls>=7); // three layers, four slot frames
             // The "MODS" label, but not over a closed window.
             add_port_menus(a);port_rows_now={{"MODS","",4u}};port_total=1;frame_cb(nullptr);
             assert(snapshot.port_rows==port_menus::save_marks&&rows_owner==OPENRAC_MENU_SAVE_MARKS);
             drawn_text.clear();overlay_callback(nullptr,&o);assert(std::count(drawn_text.begin(),drawn_text.end(),"MODS")==1);
             {const auto fills=snapshot.fills;snapshot.fills.push_back({0,512,0,448,true});drawn_text.clear();overlay_callback(nullptr,&o);
              assert(!std::count(drawn_text.begin(),drawn_text.end(),"MODS"));snapshot.fills=fills;}
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(rows_owner==0);remove_port_menus(a);frame_cb(nullptr);assert(!snapshot.port_rows);
             put(pop+0x294,0);frame_cb(nullptr);assert(!hint(editor_prompt_exit,"Exit")&&hint(editor_centre,"Save Game"));put(pop+0x294,1);
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
             assert(!editor_source&&native(pop,cells+0x100,strings+0xC0)&&get(rs+0x40*9+12)==float_bits(4e-4f));
         }
         // dev.128: picture, place name, message and the overwrite question.
         {
             constexpr uint32_t pic=0x0055A400,place=0x0055A500,ask=0x0055A600,card=0x001393E0,names=0x00258D70,txt=0x00634000,kind_at=0x001F2924;
             std::vector<uint8_t> card_before(ram+card,ram+card+0x168),names_before(ram+names,ram+names+8*28),pause_before(ram+state_addr+0x130,ram+state_addr+0x168);
             static const std::pair<int32_t,const char*> said[]={{4412,"\x11 Yes"},{4408,"\x12 No"},{0x2F14,"EMPTY"},{0xB44,"Planet"},{0x3600,"Oozla"},{0x3601,"Megacorp Outlet"},
                 {0x2E00,"Loading Data."},{0x2E01,"Saving Data.\x01\x01Please do not remove the Memory Card."},
                 {0x2DF9,"A save game already exists.\x01\x01""Do you wish to overwrite this?\x01\x01"},{0x2DFC,"\x13 what"}};
             for(uint32_t i=0;i<10;++i)std::strcpy(reinterpret_cast<char*>(ram+txt+0x100*i),said[i].second);
             extra_lookup=[](int32_t id)->int32_t{for(uint32_t i=0;i<10;++i)if(said[i].first==id)return int32_t(txt+0x100*i);return 0;};
             put(save_list,at("func_002DCB58"));
             put(save_page+0xF4,pic);put(pic,at("func_002DA328"));put(pic+4,at("func_002DA9A8"));put(pic+0x10,1);put(pic+0x34,0x100);put(pic+0x44,2);
             put(save_page+0xF8,place);put(place,0);put(place+4,at("func_002DC900"));put(place+0x10,1);
             put(card+8,2);put(card+0x15C,2);put(card+0x164,0xFFFFFFFFu);put(state_addr+0x164,11);
             put(card+0x30+28*2,2+28);put(names+8*2,0x3600);put(names+8*2+4,0x3601);put(card+0x30+28*1,0xFFFFFFFFu);
             put(state_addr+0x14,save_page);frame_cb(nullptr);
             // Listed: title, hint and name windows closed; the picture shows.
             assert(snapshot.view==View::shell_save&&snapshot.fills.size()==3&&!snapshot.description.on);
             assert(hint(editor_centre,"Oozla")&&hint(editor_centre,"Megacorp Outlet"));
             put(names,0x3600);put(names+4,0xFFFFFFFFu);put(card+0x30+28*2,0);frame_cb(nullptr);assert(hint(editor_centre,"Planet Oozla")&&!hint(editor_centre,"Megacorp Outlet"));
             put(save_list+0x40,1);frame_cb(nullptr);assert(hint(editor_centre,"EMPTY"));
             // No name can be read: its window stays open for the game's.
             put(card+0x30+28*1,3);put(names+8*3,0x3700);frame_cb(nullptr);assert(snapshot.fills.size()==2);
             // The slots' own texts (dev.130): same values, same places, the
             // game's blanked. Icons are drawn by the game either way.
             {
                 constexpr uint32_t fmt[]={0x001ABC28,0x001ABAF0,0x001ABB20,0x001ABC38,0x001ABC48};
                 static const char* const as[]={"%02d:%02d","%d","%d,%03d","%d,%03d,%03d","%02x/%02x/%02x"};
                 std::vector<uint8_t> small(ram+0x001ABAF0,ram+0x001ABC60);const uint32_t screen=get(0x001A7420);
                 for(int i=0;i<5;++i)std::strcpy(reinterpret_cast<char*>(ram+fmt[i]),as[i]);
                 const int at_[]={21,5,20,20,75,10,2};for(uint32_t i=0;i<7;++i)put(0x001ABBF0+4*i,uint32_t(at_[i]));
                 put(save_list+0x18,20);put(save_list+0x1C,40);put(save_list+0x20,100);put(0x001A7420,9);
                 const auto row=[&](uint32_t i,uint32_t bolts,uint32_t count,uint32_t ticks){const uint32_t a=card+0x30+28*i;put(a,0);put(a+4,bolts);put(a+8,count);put(a+12,ticks);put(a+20,0x26122400u);};
                 row(0,9994513,1,4*3600);row(2,12005,0,216000*120);row(3,7,120,216000+3600*5);
                 put(card+0x30+28,0xFFFFFFFFu);
                 frame_cb(nullptr);
                 for(const char* t:{"00:04","9,994,513","12/24/26","12,005","99:59","7","01:05","99","1"})assert(hint(3,t));
                 {const auto& d=snapshot.editor_texts;assert(std::count_if(d.begin(),d.end(),[](const EditorDraw& e){return e.text=="EMPTY";})==2);
                  const auto t=std::find_if(d.begin(),d.end(),[](const EditorDraw& e){return e.text=="00:04";});assert(std::abs(t->x-(64.f+.75f*36.f))<.01f&&std::abs(t->y-(42.f*448.f/416.f+9.7f))<.01f);}
                 for(const auto f:fmt)assert(ram[f]==0);
                 assert(lookup_cb(0x2F14)==int32_t(fake_blank));
                 // Past the game's cap: millions, cut to a tenth, as OpenRAC writes them.
                 for(const auto& [bolts,text]:{std::pair<uint32_t,const char*>{9999999,"9,999,999"},{10000000,"10.0M"},{87499999,"87.4M"},{98300000,"98.3M"},{2147483647,"2147.4M"}}){
                     row(0,bolts,1,4*3600);frame_cb(nullptr);assert(hint(3,text));}
                 row(0,9994513,1,4*3600);
                 frame_cb(nullptr);assert(hint(3,"9,994,513"));overlay_callback(nullptr,&o);
                 // The mouse on the slots.
                 {
                     const auto kept=input_state;const auto kept_input=a.input;const auto cursor_before=get(0x001A7C08);
                     a.input=[]()->const openrac_input*{return &input_state;};input_state={};input_state.size=sizeof input_state;input_state.focused=1;input_state.tick=kept.tick+500;input_state.pointer_inside=1;click_guard={};
                     const auto at_slot=[&](int i){input_state.pointer_x=.18f;input_state.pointer_y=(210.f+247.7f*float(i))/1152.f;};
                     hover_sounds=0;at_slot(2);input_state.mouse_dy=1;++input_state.tick;
                     assert(press(0)==0&&get(0x001A7C08)==2&&get(save_list+0x40)==2&&hover_sounds==1);
                     at_slot(0);input_state.mouse_dy=0;input_state.mouse_pressed=input_state.mouse_held=OPENRAC_MOUSE_LEFT;++input_state.tick;
                     assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS&&get(0x001A7C08)==0&&get(save_list+0x40)==0);
                     input_state.mouse_pressed=0;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);
                     // Beside the slots: nothing is saved.
                     input_state.pointer_x=.6f;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);
                     input_state.mouse_pressed=0;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0&&get(0x001A7C08)==0);
                     // Not while the card is busy.
                     click_guard={};put(card+0x15C,4);at_slot(3);input_state.mouse_dy=1;++input_state.tick;press(0);assert(get(0x001A7C08)==0);put(card+0x15C,2);
                     input_state=kept;a.input=kept_input;put(0x001A7C08,cursor_before);put(save_list+0x40,1);click_guard={};
                 }
                 // Loading: nothing is listed, by the game or by Native+.
                 put(card+0x15C,4);frame_cb(nullptr);assert(!hint(3,"00:04"));put(card+0x15C,2);
                 // Leaving puts the formats back; an unknown one keeps all native.
                 put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
                 for(int i=0;i<5;++i)assert(!std::strcmp(reinterpret_cast<char*>(ram+fmt[i]),as[i]));
                 assert(lookup_cb(0x2F14)!=int32_t(fake_blank));
                 std::strcpy(reinterpret_cast<char*>(ram+fmt[4]),"%s");frame_cb(nullptr);
                 assert(snapshot.view==View::shell_save&&!hint(3,"00:04")&&ram[fmt[0]]=='%'&&lookup_cb(0x2F14)!=int32_t(fake_blank));
                 std::memcpy(ram+0x001ABAF0,small.data(),small.size());put(0x001A7420,screen);
                 for(uint32_t i=0;i<4;++i)std::memset(ram+card+0x30+28*i+4,0,24);
             }
             // Busy: the message replaces picture and name.
             put(pic+0x44,1);put(card+0x15C,4);put(state_addr+0x138,1);put(state_addr+0x13C,0x2E01);frame_cb(nullptr);
             assert(snapshot.fills.size()==4&&snapshot.description.on&&snapshot.description.text.rfind("Saving Data.",0)==0&&!hint(editor_centre,"EMPTY"));
             drawn_text.clear();overlay_callback(nullptr,&o);
             put(state_addr+0x138,0);frame_cb(nullptr);assert(snapshot.description.text=="Loading Data.");
             // The card is not ready: an empty window, no text.
             put(card+8,1);frame_cb(nullptr);assert(snapshot.fills.size()==4&&!snapshot.description.on);put(card+8,2);
             // A title the font cannot draw stays the game's, in its opening.
             ram[strings+0xC0]=0x15;frame_cb(nullptr);assert(snapshot.fills.size()==3&&get(pop+0x1D8)==strings+0xC0);ram[strings+0xC0]='S';
             // The question: no update on the slot list, all bar texts off.
             put(save_list,0);frame_cb(nullptr);assert(!editor_source);
             put(save_page+0xF4,ask);put(save_page+0xF8,0);put(ask,at("func_002DBB78"));put(ask+4,at("func_002DBC10"));put(ask+0x10,1);
             put(save_page+0xFC,place);put(place,0);put(place+4,at("func_002C9B88"));
             put(pop+0x290,0);put(kind_at,1);
             frame_cb(nullptr);
             assert(editor_source==save_page&&snapshot.view==View::shell_save&&snapshot.save_slot==1&&snapshot.title=="Save Game");opens_hidden(View::shell_save);
             assert(snapshot.fills.size()==4&&snapshot.description.on&&snapshot.description.text=="A save game already exists.\x01\x01""Do you wish to overwrite this?");
             assert(hint(editor_prompt_circle,"Yes")&&hint(editor_prompt_exit,"No")&&!hint(editor_prompt_equip,"Select file")&&hint(editor_centre,"Save Game"));
             {   // Yes and No under the mouse, where Native+ draws them.
                 const auto kept=input_state;const auto kept_input=a.input;
                 a.input=[]()->const openrac_input*{return &input_state;};input_state={};input_state.size=sizeof input_state;input_state.focused=1;input_state.tick=kept.tick+900;input_state.pointer_inside=1;
                 for(const auto& t:snapshot.editor_texts)if(t.kind==editor_prompt_circle||(t.kind==editor_prompt_exit&&t.text=="No")){
                     const uint16_t button=t.kind==editor_prompt_circle?OPENRAC_PAD_CIRCLE:OPENRAC_PAD_TRIANGLE;
                     input_state.pointer_x=(t.x-64.f)/384.f;input_state.pointer_y=t.y/448.f;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==button);
                     input_state.mouse_pressed=0;++input_state.tick;assert(press(button)==0);
                 }
                 input_state.pointer_y=.4f;input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);
                 input_state=kept;a.input=kept_input;click_guard={};
             }
             drawn_text.clear();overlay_callback(nullptr,&o);
             // An answer that cannot be read leaves the whole question native.
             ram[txt+0x100]=0x13;frame_cb(nullptr);assert(snapshot.fills.size()==2&&!snapshot.description.on&&!hint(editor_prompt_circle,"Yes"));ram[txt+0x100]=0x12;
             frame_cb(nullptr);assert(hint(editor_prompt_exit,"No"));
             // Another button: the game's own text stays readable.
             put(kind_at,3);frame_cb(nullptr);assert(snapshot.fills.size()==2&&!snapshot.description.on);
             put(kind_at,9);frame_cb(nullptr);assert(snapshot.fills.size()==2);
             put(pop+0x290,1);put(kind_at,0);put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
             assert(!editor_source&&native(pop,cells+0x100,strings+0xC0));
             std::memcpy(ram+card,card_before.data(),card_before.size());std::memcpy(ram+names,names_before.data(),names_before.size());
             std::memcpy(ram+state_addr+0x130,pause_before.data(),pause_before.size());
             put(save_page+0xF4,0);put(save_page+0xFC,0);extra_lookup=nullptr;
         }
         put(save_list,0x00333380);frame_cb(nullptr);assert(!editor_source&&native(pop,cells+0x100,strings+0xC0));
         // The windows' openings: rows, slots, picture, name, memory card.
         {   const auto a=save_shell::submenu(),b=save_shell::save();
             for(int x=100;x<670;x+=10)for(int y=165;y<430;y+=10)assert(a.at(x,y)==classic_weapons::clear);
             for(int x=262;x<710;x+=8)for(int y=184;y<340;y+=6)assert(b.at(x,y)==classic_weapons::clear);
             for(int i=0;i<4;++i)for(int x=45;x<232;x+=8)assert(b.at(x,int((130+247.7f*i)*7/12))==classic_weapons::clear);
             assert(b.at(610,540)==classic_weapons::clear&&b.at(545,540)!=classic_weapons::clear&&b.at(675,540)!=classic_weapons::clear&&b.at(240,120)==classic_weapons::panel&&a.at(384,152-6)==classic_weapons::trim);}
         std::memcpy(ram+gui+0x3CAA8u,gui_before.data(),gui_before.size());
         font_pref=font_before;read_prefs();
         put(opt_list+0x2fc,tab_before);std::memset(ram+save_page,0,0x400);
     }
     // The title screen's menus and the quit question (0.3.1-dev.5).
     {
         constexpr uint32_t tp=0x00700000,tw=0x00700200,rows_at=0x00700400,str=0x00701000,modal=0x001BAC80;
         static const std::pair<int32_t,const char*> said[]={{0x31E4,"16:9"},{0x31E5,"Progressive Scan"},{0x2D9A,"Vibration"},{0x2D99,"Subtitles"},{0x2D9C,"\x10 Select file"},{0x2D4F,"\x12 Exit"},
             {0x5001,"New Game"},{0x5002,"Load"},{0x5003,"Options"},{0x32A8,"Use directional buttons to adjust screen position"},
             {0x2DCD,"Are you sure you want\x01to quit your current game?"},{0x113B,"\x11 Yes"},{0x1138,"\x12 No"},{0x5011,"Just words"}};
         // OpenRAC answers for its own rows above the hook: only the lookup's address knows them.
         const auto function_before=a.function_at;static decltype(a.function_at) others;others=function_before;
         std::strcpy(reinterpret_cast<char*>(ram+0x00704000),"Mods");std::strcpy(reinterpret_cast<char*>(ram+0x00704080),"Planets");std::strcpy(reinterpret_cast<char*>(ram+0x00704100),"Video");
         a.function_at=[](uint32_t addr)->void*{if(addr!=0x00288FB8u)return others(addr);
             return reinterpret_cast<void*>(+[](int32_t id)->int32_t{return id==0x7E80?0x00704000:id==0x7F01?0x00704080:id==0x31E4?0x00704100:lookup_cb(id);});};
         for(uint32_t i=0;i<std::size(said);++i)std::strcpy(reinterpret_cast<char*>(ram+str+0x80*i),said[i].second);
         extra_lookup=[](int32_t id)->int32_t{for(uint32_t i=0;i<std::size(said);++i)if(said[i].first==id)return int32_t(str+0x80*i);return 0;};
         std::vector<uint8_t> gui_before(ram+gui+0x3CAA8u,ram+gui+0x3E858u);
         const auto kept=input_state;const auto kept_input=a.input;const int kept_level=level_now;const uint32_t flags_before=get(0x001A7BB0),wide_before=get(0x001A7B94),prog_before=get(0x001A7BB8);
         const bool font_before=font_pref;font_pref=false;read_prefs();
         a.input=[]()->const openrac_input*{return &input_state;};input_state={};input_state.size=sizeof input_state;input_state.focused=1;input_state.tick=kept.tick+5000;input_state.pointer_inside=1;click_guard={};
         const auto drew=[&](const std::string& t){drawn_text.clear();overlay_callback(nullptr,&o);return std::find(drawn_text.begin(),drawn_text.end(),t)!=drawn_text.end();};
         const auto point=[&](float x,float y){input_state.pointer_x=(x-64.f)/384.f;input_state.pointer_y=y/448.f;};
         const auto still=[&]{input_state.mouse_pressed=0;input_state.mouse_dx=input_state.mouse_dy=0;input_state.wheel_y=0;++input_state.tick;};
         phase=OPENRAC_PLAY_FRONT_END;level_now=-1;put(game_addr,3);put(state_addr+0x18,0);put(state_addr+0x14,tp);
         put(tp+0xEC,tw);put(tw,0x002D55E0);put(tw+4,0x002D5718);put(tw+0x10,1);
         const auto table=[&](std::initializer_list<uint32_t> ids){uint32_t at_=rows_at;for(const auto id:ids){put(at_,float_bits(1.f));put(at_+4,id);at_+=20;}put(at_+4,0);};
         const uint32_t menu=gui+0x3E430u,list=menu+0x10u;
         const auto main_menu=[&](uint32_t n){put(list+0xB0,n);put(list+0x50,0);for(uint32_t i=0;i<16;++i)put(list+0x5C+4*i,1);put(menu+0xD8,rows_at);};
         table({0x5001,0x5002,0x5003,0x7E80});main_menu(4);
         o.phase=OPENRAC_OVERLAY_TITLE;frame_cb(nullptr);
         assert(title_overlay&&snapshot.view==View::title_menu&&snapshot.title_screen&&snapshot.rows.size()==4&&snapshot.rows[0].label=="New Game"&&snapshot.rows[3].label=="Mods"&&(get(tw+0x10)&4u));opens_hidden(View::title_menu);
         default_banner_draws=0;image_calls=0;overlay_callback(nullptr,&o);assert(image_calls>4&&default_banner_draws==0);
         // Each phase only shows its own menus.
         o.phase=OPENRAC_OVERLAY_MENU;image_calls=0;overlay_callback(nullptr,&o);assert(image_calls==0);o.phase=OPENRAC_OVERLAY_TITLE;
         // Mouse: hover, click, wheel past a disabled row, and one sound each.
         hover_sounds=0;point(256,title_top(4)+title_step(4)*2+10);input_state.mouse_dy=1;++input_state.tick;assert(press(0)==0&&get(list+0x50)==2&&hover_sounds==1);still();
         input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);still();assert(press(OPENRAC_PAD_CROSS)==0);
         point(40,20);input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0&&get(list+0x50)==2);still();press(0);
         // Enter and a click come with Start, which closes the menu: left out,
         // also while the next page comes in, until it is let go.
         {
             constexpr uint16_t both=OPENRAC_PAD_CROSS|OPENRAC_PAD_START;
             point(40,20);input_state.tick+=20;click_guard={};
             assert(press(both)==OPENRAC_PAD_CROSS);++input_state.tick;assert(press(both)==OPENRAC_PAD_CROSS);
             put(state_addr+0x18,wr);frame_cb(nullptr);assert(!title_shown);++input_state.tick;assert(press(both)==OPENRAC_PAD_CROSS);
             ++input_state.tick;press(0);++input_state.tick;assert(press(both)==OPENRAC_PAD_CROSS);press(0);put(state_addr+0x18,0);frame_cb(nullptr);
             // A click on a row: one Cross and never Start.
             point(256,title_top(4)+title_step(4)*2+10);input_state.mouse_pressed=input_state.mouse_held=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(both)==OPENRAC_PAD_CROSS);
             input_state.mouse_pressed=0;for(int i=0;i<4;++i){++input_state.tick;assert(press(both)==0);}input_state.mouse_held=0;still();press(0);click_guard={};
             // A controller's Start still closes it, and "Press START" still starts.
             ++input_state.tick;assert(press(OPENRAC_PAD_START)==OPENRAC_PAD_START);press(0);
             const auto active=get(state_addr+4);put(state_addr+4,0);frame_cb(nullptr);assert(!title_shown);++input_state.tick;assert(press(both)==both);press(0);put(state_addr+4,active);frame_cb(nullptr);assert(title_shown);
         }
         put(list+0x5C+4,0);frame_cb(nullptr);assert(snapshot.rows[1].kind==OPENRAC_UI_TEXT);
         input_state.wheel_y=1;++input_state.tick;press(0);assert(get(list+0x50)==0);still();press(0);put(list+0x5C+4,1);
         // The stick (WASD) presses down once.
         input_state.tick+=60;assert(stick(255)&OPENRAC_PAD_DOWN);++input_state.tick;stick(128);
         // Many mods' entries stay inside the picture.
         table({0x5001,0x5002,0x5003,0x7E80,0x7E80,0x7E80,0x7E80,0x7E80,0x7E80});main_menu(9);frame_cb(nullptr);
         assert(snapshot.rows.size()==9&&title_top(9)>40&&title_top(9)+title_step(9)*8+title_height(9)<400);overlay_callback(nullptr,&o);
         // The table and the list disagree, or a message is open: the game's own.
         put(list+0xB0,8);frame_cb(nullptr);assert(!(get(tw+0x10)&4u)&&snapshot.view!=View::title_menu);put(list+0xB0,9);frame_cb(nullptr);assert(get(tw+0x10)&4u);
         put(game_addr,4);frame_cb(nullptr);assert((get(tw+0x10)&4u)&&!snapshot.title_screen); // hidden for the tick it comes back
         put(game_addr,3);frame_cb(nullptr);assert(snapshot.view==View::title_menu);
         // The title times out to "Press START" (play, then its movie) with the
         // menu still set as open: nothing of Native+ stays, and Start works.
         for(const uint32_t mode:{0u,1u}){
             constexpr uint16_t both=OPENRAC_PAD_CROSS|OPENRAC_PAD_START;
             put(game_addr,mode);frame_cb(nullptr);assert(!title_shown&&!snapshot.title_screen&&!snapshot.visible&&!(get(tw+0x10)&4u)&&get(state_addr+0x14)==tp);
             image_calls=0;overlay_callback(nullptr,&o);assert(image_calls==0);
             ++input_state.tick;press(0);++input_state.tick;assert(press(both)==both);press(0);
             put(state_addr+0x18,wr);++input_state.tick;assert(press(both)==both);press(0);put(state_addr+0x18,0);
             put(game_addr,3);frame_cb(nullptr);assert(snapshot.view==View::title_menu);
         }
         // Default + Classic keeps them native.
         {const auto w=weapon_theme_pref;weapon_theme_pref=0;settings_cb(nullptr);frame_cb(nullptr);assert(!themed_pages()&&!(get(tw+0x10)&4u));weapon_theme_pref=w;settings_cb(nullptr);}
         // Options.
         const uint32_t om=gui+0x3E1D8u,ol=om+0x188u;
         put(tw+4,0x002D5870);table({0x31E4,0x31E5,0x2D9A,0x2D99,0x7F01});put(ol+0xB0,5);put(ol+0x50,1);for(uint32_t i=0;i<16;++i)put(ol+0x5C+4*i,1);put(om+0x250,rows_at);
         frame_cb(nullptr);
         assert(snapshot.view==View::options&&snapshot.title_screen&&snapshot.rows.size()==5&&snapshot.cursor==1&&snapshot.rows[2].label=="Vibration"&&snapshot.rows[0].label=="Video"&&snapshot.rows[4].label=="Planets");
         // Without that lookup, Native+ still knows OpenRAC's Options rows, but not a mod's.
         {const auto kept_at=a.function_at;a.function_at=others;frame_cb(nullptr);assert(snapshot.view==View::options&&snapshot.rows[4].label=="Planets");a.function_at=kept_at;frame_cb(nullptr);}
         for(const auto& r:snapshot.rows)assert(native_menu::icon_for(r.value)!=native_menu::Icon::none);
         default_icon_draws=0;overlay_callback(nullptr,&o);assert(default_icon_draws>=5);
         {int hit=-1;for(float y=60;y<400&&hit!=4;y+=2){point(200,y);input_state.mouse_dy=1;++input_state.tick;press(0);hit=int(get(ol+0x50));}assert(hit==4&&get(om+0x16C)==4);still();press(0);}
         // The settings with one row.
         const auto setting=[&](uint32_t draw_at,uint32_t object,uint32_t bar_text){put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);put(tw+4,draw_at);put(gui+object+0x2A8u,0);put(gui+object+8u+0x198u+0x40u,bar_text);frame_cb(nullptr);assert(snapshot.view==View::toggles&&snapshot.title_screen&&snapshot.rows.size()==1&&(get(tw+0x10)&4u));};
         ram[0x001A7BB2]=1;setting(0x002D3050,0x3E5A8,str+0x80*2);assert(snapshot.title=="Vibration"&&snapshot.rows[0].value=="On"&&snapshot.note.empty());overlay_callback(nullptr,&o);
         ram[0x001A7BB2]=0;frame_cb(nullptr);assert(snapshot.rows[0].value=="Off");
         ram[0x001A7B96]=1;setting(0x002D2F98,0x3D900,str+0x80*3);assert(snapshot.title=="Subtitles"&&snapshot.rows[0].value=="On");overlay_callback(nullptr,&o);
         put(0x001A7BB8,1);setting(0x002D31D8,0x3DBB0,str+0x80);assert(snapshot.title=="Progressive Scan"&&snapshot.rows[0].value=="On"&&!snapshot.note.empty());overlay_callback(nullptr,&o);
         // Video, Planets and mods' pages: the shared prompt bar page.
         {
             constexpr uint32_t cells=0x00702000,strings=0x00703000;const uint32_t b=gui+0x3DE60u+8u;
             static const char* words[]={"Planets","\x10 Select","\x12 Exit"};for(uint32_t i=0;i<3;++i)std::strcpy(reinterpret_cast<char*>(ram+strings+0x40*i),words[i]);
             const auto bar=[&](uint32_t b_){
                 put(b_,cells+0x80);put(cells+0x80,float_bits(255.f));put(cells+0x84,float_bits(195.f));put(b_+0x188,0x0091u|(0x0092u<<16));put(b_+0x18C,0x0093u);put(b_+0x190,0);
                 for(uint32_t i=0;i<3;++i)put(b_+0x0C+0x4C*i+0x0C,cells+0x10*i);
                 put(cells,0x60442D00u);put(cells+0x10,0x70C08850u);put(cells+0x20,0x50302010u);put(b_+0x290,1);put(b_+0x294,1);put(b_+0x298,0xCDCDCDCDu);put(b_+0x29C,0xCDCDCDCDu);
                 put(b_+0x1D8,strings);put(b_+0x268,strings+0x40);put(b_+0x220,strings+0x80);};
             bar(b);put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(!(get(tw+0x10)&4u));put(tw+4,0x002D3290);add_port_menus(a);port_rows_now={{"V-Sync","On",4u|1u}};port_first=0;port_total=1;frame_cb(nullptr);
             assert(editor_source==tp&&snapshot.view==View::shell_submenu&&snapshot.title_screen&&snapshot.title=="Planets"&&rows_owner==OPENRAC_MENU_PAGES&&snapshot.editor_texts.size()==3&&!(get(tw+0x10)&4u));
             assert(drew("V-Sync: On"));
             // The movement keys (left stick) step through it, as in a level.
             input_state.tick+=60;stick(128);++input_state.tick;assert(stick(255)&OPENRAC_PAD_DOWN);++input_state.tick;stick(128);
             ++input_state.tick;assert(!(press(OPENRAC_PAD_CROSS|OPENRAC_PAD_START)&OPENRAC_PAD_START));press(0);
             // Timed out to "Press START" from here: OpenRAC keeps the pad while
             // the page is the current one, so its parent takes its place, also
             // when Triangle has asked for that already.
             for(const uint32_t next_page:{0u,uint32_t(tp+0x3000)}){
                 constexpr uint32_t parent=tp+0x3000;put(tp+0xE0,parent);
                 put(game_addr,0);put(state_addr+0x18,next_page);frame_cb(nullptr);
                 assert(!editor_source&&!snapshot.visible&&rows_owner==0&&get(state_addr+0x14)==parent&&get(state_addr+0x18)==next_page&&get(b+0x1D8)==strings&&get(b+0x268)==strings+0x40);
                 put(game_addr,1);frame_cb(nullptr);assert(get(state_addr+0x14)==parent&&!snapshot.visible);
                 ++input_state.tick;press(0);++input_state.tick;assert(press(OPENRAC_PAD_CROSS|OPENRAC_PAD_START)==(OPENRAC_PAD_CROSS|OPENRAC_PAD_START));press(0);
                 put(game_addr,3);put(state_addr+0x14,tp);put(state_addr+0x18,0);frame_cb(nullptr);assert(editor_source==tp&&snapshot.editor_texts.size()==3&&get(state_addr+0x14)==tp);
             }
             // The mouse there: the selection walks to the row under the pointer
             // and a click confirms it; a click beside the rows does nothing.
             const auto row_at=[&](int i){input_state.pointer_x=.5f;input_state.pointer_y=(116.3f+24.f*i+8)/448.f;};
             const auto choose=[&](int n){for(size_t i=0;i<port_rows_now.size();++i)port_rows_now[i].flags=4u|(int(i)==n?1u:0u);};
             const auto click=[&](uint16_t sent){input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;const auto got=press(sent);still();return got;};
             // Plays OpenRAC: a new press moves the selection past text rows.
             int at=0,confirmed=-1,presses=0;uint16_t before=0;
             const auto take=[&](uint16_t got){const uint16_t fresh=got&~before;before=got;
                 if(fresh&(OPENRAC_PAD_UP|OPENRAC_PAD_DOWN)){const int d=fresh&OPENRAC_PAD_UP?-1:1;++presses;do at+=d;while(port_rows_now[size_t(at)].kind==2);choose(at);}
                 if(fresh&OPENRAC_PAD_CROSS)confirmed=at;return got;};
             const auto play=[&](int ticks){for(int t=0;t<ticks;++t){++input_state.tick;take(press(0));}};
             port_rows_now={{"One","On",0},{"Words","",0,2},{"Two","On",0},{"Three","",0},{"Four","",0}};port_total=5;choose(0);click_guard={};
             row_at(3);assert(!(take(click(OPENRAC_PAD_CROSS))&OPENRAC_PAD_CROSS));play(20);assert(at==3&&confirmed==3&&presses==2);
             confirmed=-1;row_at(0);assert(!(take(click(OPENRAC_PAD_CROSS))&OPENRAC_PAD_CROSS));play(20);assert(at==0&&confirmed==0);
             confirmed=-1;assert(take(click(OPENRAC_PAD_CROSS))==OPENRAC_PAD_CROSS);confirmed=-1;play(10);assert(confirmed==-1);
             row_at(1);assert(click(OPENRAC_PAD_CROSS)==0);play(10);point(20,20);assert(click(OPENRAC_PAD_CROSS)==0);play(10);assert(at==0&&confirmed==-1);
             row_at(4);input_state.mouse_dy=1;++input_state.tick;take(press(0));still();play(20);assert(at==4&&confirmed==-1);
             // A button takes over, and a row that never comes is given up.
             row_at(0);click(0);++input_state.tick;press(OPENRAC_PAD_TRIANGLE);for(int t=0;t<12;++t){++input_state.tick;assert(press(0)==0);}
             click(0);for(int t=0;t<40;++t){++input_state.tick;press(0);}assert(row_walk.target==-1&&press(0)==0);
             // A key being bound may be a mouse button.
             port_rows_now[2].value="press a key";click_guard={};assert(click(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS);port_rows_now[2].value="On";press(0);
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);assert(!editor_source&&rows_owner==0&&!snapshot.title_screen&&get(b+0x1D8)==strings);
             // Native+'s own page there: its hints are Native+'s too.
             std::memset(ram+strings+0x40,0,0x80);fire(OPENRAC_UI_SHOW);assert(footer_now.size()==1&&footer_now[0]==" ");frame_cb(nullptr);
             assert(page_visible&&snapshot.view==View::shell_submenu&&snapshot.editor_texts.size()==3&&snapshot.title_screen);
             {const auto& d=snapshot.editor_texts;assert(std::any_of(d.begin(),d.end(),[](const EditorDraw& e){return e.kind==editor_prompt_exit&&e.text=="Back";}));}
             // After a level OpenRAC leaves the game's own hints there: not both.
             std::strcpy(reinterpret_cast<char*>(ram+strings+0x40),"\x10 Toggle");std::strcpy(reinterpret_cast<char*>(ram+strings+0x80),"\x12 Exit");frame_cb(nullptr);
             {const auto& d=snapshot.editor_texts;assert(d.size()==3&&get(b+0x268)!=strings+0x40&&std::none_of(d.begin(),d.end(),[](const EditorDraw& e){return e.text=="Toggle"||e.text=="Exit";}));}
             asking=true;frame_cb(nullptr);{const auto& d=snapshot.editor_texts;assert(d.size()==3&&d[1].text=="Yes"&&d[2].text=="No");}asking=false;frame_cb(nullptr);
             // Its mouse and movement keys: the cursor goes to the row at once.
             port_rows_now={{"One","",4u|1u},{"Two","",4u},{"Three","",4u}};port_total=3;port_first=0;click_guard={};
             a.ui_cursor(self,page,0);hover_sounds=0;row_at(2);input_state.mouse_dy=1;++input_state.tick;assert(press(0)==0&&a.ui_cursor(self,page,-1)==2&&hover_sounds==1);still();
             row_at(1);assert(click(OPENRAC_PAD_CROSS)==OPENRAC_PAD_CROSS&&a.ui_cursor(self,page,-1)==1);assert(press(OPENRAC_PAD_CROSS)==0);press(0);
             point(20,20);click_guard={};assert(click(OPENRAC_PAD_CROSS)==0&&a.ui_cursor(self,page,-1)==1);
             click_guard={};input_state.tick+=60;stick(128);++input_state.tick;assert(stick(255)&OPENRAC_PAD_DOWN);++input_state.tick;stick(128);
             overlay_callback(nullptr,&o);fire(OPENRAC_UI_HIDE);remove_port_menus(a);frame_cb(nullptr);
             // Save, with three hints in a label: drawn when it can be read.
             const uint32_t pop=gui+0x3CAA8u+8u;constexpr uint32_t slots=0x00700600;
             std::strcpy(reinterpret_cast<char*>(ram+strings),"Save Game");bar(pop);put(pop+0x294,0);ram[strings+0x40]=0;
             put(slots,0x002DD400);put(slots+4,0x002DDA10);put(slots+0x10,1);put(slots+0x40,0);put(tp+0xEC,slots);put(slots+0x30,0);
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);frame_cb(nullptr);
             assert(editor_source==tp&&snapshot.view==View::shell_save&&snapshot.title_screen);
             const auto hint=[&](int kind,const char* t){const auto& d=snapshot.editor_texts;return std::any_of(d.begin(),d.end(),[&](const EditorDraw& e){return e.kind==kind&&e.text==t;});};
             assert(hint(editor_prompt_equip,"Select file")&&hint(editor_prompt_circle,"Continue")&&hint(editor_centre,"without saving")&&hint(editor_prompt_exit,"Exit"));
             const auto closed=snapshot.fills.size();overlay_callback(nullptr,&o);
             const auto told=logs.size();frame_cb(nullptr);frame_cb(nullptr);assert(logs.size()==told);
             put(slots+0x30,0x2000);frame_cb(nullptr);frame_cb(nullptr);assert(logs.size()<=told+1);assert(!hint(editor_prompt_exit,"Exit")&&snapshot.fills.size()+1==closed);
             put(state_addr+0x18,wr);frame_cb(nullptr);put(state_addr+0x18,0);
         }
         // Back in a level: the question about quitting.
         phase=OPENRAC_PLAY_MENU;level_now=kept_level;o.phase=OPENRAC_OVERLAY_MENU;std::vector<uint8_t> modal_before(ram+modal,ram+modal+0x98),own_before(ram+0x001A8A4C,ram+0x001A8A5C);
         std::memset(ram+modal,0,0x98);std::memset(ram+0x001A8A4C,0,16);put(modal+0x40,9);put(game_addr,4);
         // The read of the pad before its first draw already holds the box back.
         assert(!question.active);press(0);assert(question.active&&(get(modal+0x7C)&0xFFFFu)==3u);frame_cb(nullptr);
         assert(question.active&&snapshot.view==View::question&&!snapshot.title_screen&&snapshot.title=="Quit Game"&&snapshot.note=="Are you sure you want to quit your current game?"&&(get(modal+0x7C)&0xFFFFu)==3u);
         assert(question.answers.size()==2);overlay_callback(nullptr,&o);
         for(const auto& answer:std::vector<QuestionAnswer>(question.answers)){point(answer.x,question_answers_y);input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==answer.button);still();assert(press(answer.button)==0);}
         point(256,200);input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==0);still();press(0);
         click_guard={};++input_state.tick;assert(press(OPENRAC_PAD_CIRCLE)==OPENRAC_PAD_CIRCLE);
         // Another text of the game has no title; an odd one stays the game's.
         put(0x001A8A54,str+0x80*13);frame_cb(nullptr);assert(snapshot.title.empty()&&snapshot.note=="Just words");
         put(0x001A8A4C,str+0x80*13);frame_cb(nullptr);assert(!question.active&&snapshot.view!=View::question);put(0x001A8A4C,0);
         // Challenge Mode's question: a wide window, one answer to a row (0.3.2-dev.7).
         {
             constexpr uint32_t body_at=0x00702000,first_at=0x00702400,second_at=0x00702480;
             std::strcpy(reinterpret_cast<char*>(ram+body_at),"Congratulations! You have the choice to go back in time before you defeated Qwark or play a new game in Challenge mode. Challenge mode is a good way to earn tons of bolts by playing a tougher version of the game. You get to keep all your weapons and you can upgrade them further by purchasing Mega upgrades at the vendor. Check out the Specials Menu for new features!");
             std::strcpy(reinterpret_cast<char*>(ram+first_at),"\x11 Challenge Mode");std::strcpy(reinterpret_cast<char*>(ram+second_at),"\x10 Timewarp to before you defeated Qwark.");
             put(0x001A8A54,body_at);put(0x001A8A4C,first_at);put(0x001A8A50,second_at);frame_cb(nullptr);
             assert(question.active&&snapshot.long_question&&snapshot.title.empty()&&question.answers.size()==2);
             assert(question.answers[0].x==question.answers[1].x&&question.answers[1].y-question.answers[0].y>=question.answers[0].tall+question.answers[1].tall);
             assert(question.answers[0].button==OPENRAC_PAD_CIRCLE&&question.answers[1].button==OPENRAC_PAD_CROSS);
             const float kept_aspect=o.aspect;for(const float shape:{4.f/3.f,16.f/9.f,21.f/9.f}){o.aspect=shape;overlay_callback(nullptr,&o);}
             o.aspect=kept_aspect;overlay_callback(nullptr,&o);
             for(const auto& answer:std::vector<QuestionAnswer>(question.answers)){point(answer.x,answer.y);input_state.mouse_pressed=OPENRAC_MOUSE_LEFT;++input_state.tick;assert(press(OPENRAC_PAD_CROSS)==answer.button);still();press(0);}
             click_guard={};put(0x001A8A54,0);put(0x001A8A4C,0);put(0x001A8A50,0);frame_cb(nullptr);assert(question.active&&!snapshot.long_question);
         }
         put(modal+0x40,10);frame_cb(nullptr);assert(!question.active);put(modal+0x40,9);frame_cb(nullptr);assert(question.active);
         put(game_addr,3);frame_cb(nullptr);assert(!question.active&&snapshot.view!=View::question);
         std::memcpy(ram+modal,modal_before.data(),modal_before.size());std::memcpy(ram+0x001A8A4C,own_before.data(),own_before.size());
         std::memcpy(ram+gui+0x3CAA8u,gui_before.data(),gui_before.size());put(0x001A7BB0,flags_before);put(0x001A7B94,wide_before);put(0x001A7BB8,prog_before);
         extra_lookup=nullptr;a.function_at=function_before;input_state=kept;a.input=kept_input;click_guard={};font_pref=font_before;read_prefs();
     }
     std::memcpy(ram+rt,table_before.data(),table_before.size());
     std::memset(ram+cp,0,0x130);std::memset(ram+sp,0,0x130);put(state_addr+0x14,mp);
     // Default + Classic leaves both native.
     put(state_addr+0x18,0);weapon_theme_pref=0;settings_cb(nullptr);frame_cb(nullptr);assert(!editor_source);
     put(0x00254EC8u,0);put(0x00254EC8u+4,0);extra_lookup=nullptr;put(state_addr+0x14,ip);std::memset(ram+lp,0,0x130);std::memset(ram+mp,0,0x130);
     put(0x001AA450u+1*4,0);put(0x001AA450u+2*4,0);put(fo+0x298,0);
     theme_pref=saved_theme;weapon_theme_pref=saved_weapon_theme;settings_cb(nullptr);frame_cb(nullptr);
 }
 // Quick Select shares the palette while the native editor owns assignment.
 constexpr uint32_t qp=0x00542000,qw=0x00543000,qo=gui+0x3a388;
 put(qp+0xe0,wr);put(qp+0xec+6*4,qw);put(qw,root_update+0x578);put(qw+4,root_update+0x608);
 put(qo+0xa58,1);put(qo+0x810,gui+0x36f10);overhaul_quick_select=true;
 put(state_addr+0x14,qp);std::vector<uint8_t> original_editor(ram+qo,ram+qo+0xa5c);
 for(int theme=0;theme<theme_count;++theme){
     weapon_theme_pref=theme;frame_cb(nullptr);assert(snapshot.view==View::quick_select&&snapshot.weapon_theme==theme);
     const int draws=image_calls;overlay_callback(nullptr,&o);assert(image_calls==draws+4);
 }
 assert(std::equal(original_editor.begin(),original_editor.end(),ram+qo));
 {
     // Quick Select text in the Native+ font: static labels are cleared and
     // drawn by Native+; the mouse places the cursor from the game's layout.
     constexpr uint32_t qt=0x00575000;
     const struct{uint32_t off;const char* text;} qlabels[]={{0x828,"Quick Select"},{0x948,"L1"},{0x990,"R1"},{0x8b8,"\x10 Equip"},{0x900,"\x11 Exit"}};
     for(unsigned i=0;i<5;++i){const auto label=qo+qlabels[i].off,pos=qt+i*0x40,txt=qt+0x400+i*0x40;
         put(label,pos);put(pos,float_bits(100.f));put(pos+4,float_bits(50.f));put(label+0x10,pos+0x10);put(pos+0x10,float_bits(1.f));
         std::strcpy(reinterpret_cast<char*>(ram+txt),qlabels[i].text);put(label+0x40,txt);put(label+0x44,1);}
     put(qo+0x80c,qt+0x800);put(qt+0x800,float_bits(250.f));put(qt+0x804,float_bits(207.f));
     put(0x1AE078,float_bits(54.f));put(0x1AE07C,float_bits(45.f));put(0x1AE088,float_bits(-200.f));put(0x1AE08C,float_bits(-130.f));
     put(0x1AE098,float_bits(54.f));put(0x1AE09C,float_bits(45.f));put(0x1AE0A8,float_bits(60.f));put(0x1AE0AC,float_bits(100.f));
     put(qo+0x81c,0);put(qo+0x814,0);put(qo+0x818,0);
     frame_cb(nullptr);
     for(const auto& l:qlabels)assert(get(qo+l.off+0x40)==0);
     auto has=[&](const char* t){return std::any_of(snapshot.editor_texts.begin(),snapshot.editor_texts.end(),[&](const EditorDraw& d){return d.text==t;});};
     assert(has("Quick Select")&&has("L1")&&has("R1"));
     assert(std::count_if(snapshot.editor_texts.begin(),snapshot.editor_texts.end(),[](const EditorDraw& d){return d.kind==editor_prompt_equip||d.kind==editor_prompt_exit;})==2);
     drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"Quick Select")!=drawn_text.end());
     // The framework's page line stands beside the title and its own is off.
     framework_claim=0;a.service_find=fake_service_find;find_weapon_framework();framework_now.screen=ORW_SCREEN_QUICK_SELECT;framework_now.page=framework_now.page_count=2;
     const auto title_x=[&]{for(const auto& d:snapshot.editor_texts)if(d.text=="Quick Select")return d.x;return -1.f;};
     frame_cb(nullptr);assert(snapshot.page_line=="LT < 2/2"&&framework_claim==1&&title_x()==quick_title_x-page_line_room);
     drawn_text.clear();overlay_callback(nullptr,&o);assert(std::find(drawn_text.begin(),drawn_text.end(),"LT < 2/2")!=drawn_text.end());
     framework_now.screen=ORW_SCREEN_WEAPONS;frame_cb(nullptr);assert(snapshot.page_line.empty()&&framework_claim==0&&title_x()==quick_title_x);
     // With the game's own title, the line stays the framework's too.
     framework_now.screen=ORW_SCREEN_QUICK_SELECT;put(qo+0x828+0x44,3);frame_cb(nullptr);assert(snapshot.page_line.empty()&&framework_claim==0);put(qo+0x828+0x44,1);
     weapon_framework=nullptr;page_line_claimed=false;a.service_find=nullptr;frame_cb(nullptr);
     // The selected item's name is blanked in the lookup and drawn by Native+.
     ram[0x00139568+17]=3;put(qo+0x820,17);put(qo+0x870,qt+0x700);put(qt+0x700,float_bits(1.f));put(qo+0x870+0x10,qt+0x710);put(qt+0x710,float_bits(1.f));
     put(qo+0x870+0x40,uint32_t(lookup_cb(0x3010)));assert(get(qo+0x870+0x40)==fake_blank);frame_cb(nullptr);assert(has("Swingshot")&&snapshot.typeface==overlay_typeface);put(qt+0x710,0);frame_cb(nullptr);assert(!has("Swingshot"));put(qt+0x710,float_bits(1.f));
     // Mouse over the grid cell at column 2, row 3.
     input_state.pointer_inside=1;input_state.mouse_dy=1;input_state.mouse_pressed=0;
     input_state.pointer_x=(54.f*2-200+250)/512.f;input_state.pointer_y=(45.f*3-130+207)/416.f;++input_state.tick;press(0);
     assert(get(qo+0x814)==2&&get(qo+0x818)==3&&get(qo+0x81c)==0);
     // The second grid (gadgets) switches mode.
     input_state.pointer_x=(54.f*1+60+250)/512.f;input_state.pointer_y=(45.f*1+100+207)/416.f;++input_state.tick;press(0);
     assert(get(qo+0x814)==1&&get(qo+0x818)==1&&get(qo+0x81c)==1);
     // Not while the cursor is on the wheel.
     put(qo+0x81c,5);input_state.pointer_x=(54.f*2-200+250)/512.f;input_state.pointer_y=(45.f*3-130+207)/416.f;++input_state.tick;press(0);assert(get(qo+0x81c)==5);
     put(qo+0x81c,0);input_state.mouse_dy=0;input_state.pointer_inside=0;
     // dev.105: the left stick moves like the D-pad on the grids and the wheel.
     weapon_stick_test();put(qo+0x81c,5);weapon_stick_test();put(qo+0x81c,0);
     // dev.125 wheel: each icon is hidden through its own colour's alpha and
     // drawn by Native+ in the middle of its slot; one Native+ has no picture
     // for (a custom weapon's, key 61520 up) stays the game's by itself.
     {   const uint32_t wt=0x00577000,size=wt+0x800;put(size,float_bits(32.f));put(size+4,float_bits(32.f));
         const float wx[]={348,406,430,406,348,290,266,290},wy[]={33,55,109,163,185,163,109,55};
         const auto colour=[&](uint32_t i){return wt+i*0x40+0x30;};
         const auto draws=[&]{return std::count_if(snapshot.icon_draws.begin(),snapshot.icon_draws.end(),[](const IconDraw& d){return d.icon>=0xEA40&&d.icon<0xEA48;});};
         for(uint32_t i=0;i<8;++i){const auto w=qo+0x5EC+0x3C*i,b=wt+i*0x40;
             put(w,b);put(b,float_bits(wx[i]));put(b+4,float_bits(wy[i]));put(w+4,size);put(w+0x10,b+0x10);put(b+0x10,float_bits(i==7?0.f:1.f));
             put(w+0x34,b+0x20);put(b+0x20,float_bits(float(0xEA40+i)));put(b+0x24,float_bits(0.f));put(w+0xc,b+0x30);put(b+0x30,0x60F0F0B0u);}
         hd_pref=true;frame_cb(nullptr);for(uint32_t i=0;i<8;++i)assert(get(colour(i))==0x60F0F0B0u); // icons not generated: native
         for(int i=0;i<7;++i){hd_weapon_images[40+i]=900+i;hd_weapon_ids[40+i]=0xEA40+i;hd_icon_frames[40+i]=0;}
         frame_cb(nullptr);for(uint32_t i=0;i<8;++i)assert(get(colour(i))==(i==7?0x60F0F0B0u:0x00F0F0B0u));
         assert(draws()==7&&get(size)==float_bits(32.f));
         for(uint32_t i=0;i<7;++i){const auto& d=*std::find_if(snapshot.icon_draws.begin(),snapshot.icon_draws.end(),[&](const IconDraw& x){return x.icon==0xEA40+i;});
             const float gx=64.f+(wx[i]+16.f)*.75f,gy=(wy[i]+16.f)*448.f/416.f;
             assert(std::abs(d.x-gx)<1.2f&&std::abs(d.y-gy)<1.2f&&std::abs(d.hw-11.25f)<.01f&&d.tint==guest_to_overlay(0x60F0F0B0u));}
         // Slim's Endgame's border, on the wheel and on the grid beside it.
         {const int item=preload_items[0];const uint8_t rec=ram[0x00139568+item];const uint32_t at=0x00239BA0+uint32_t(rec)*0xE0,icon=get(at+0x3c),text=get(at+8);
          ram[0x00139568+item]=rec;put(at+8,0x31F0);put(at+0x3c,0xEA42);extra_lookup=[](int32_t id)->int32_t{return id==0x31F0?0x00630F00:0;};
          std::strcpy(reinterpret_cast<char*>(ram+0x00630F00),"Platinum Hyper Heavy Lancer");endgame_loaded=true;frame_cb(nullptr);
          for(const auto& d:snapshot.icon_draws)assert(d.outline==(d.icon==0xEA42?0xFF9600FFu:0u));
          assert(draws()==7);endgame_loaded=false;extra_lookup=nullptr;put(at+8,text);put(at+0x3c,icon);frame_cb(nullptr);
          for(const auto& d:snapshot.icon_draws)assert(!d.outline);}
         // The game rewrites the RGB each tick and keeps the alpha.
         put(colour(2),0x00112233u);frame_cb(nullptr);assert(get(colour(2))==0x00112233u);
         assert(std::any_of(snapshot.icon_draws.begin(),snapshot.icon_draws.end(),[](const IconDraw& d){return d.icon==0xEA42&&d.tint==guest_to_overlay(0x60112233u);}));
         // A custom weapon in slot 3: only that slot is the game's.
         put(wt+3*0x40+0x20,float_bits(61520.f));frame_cb(nullptr);
         assert(get(colour(3))==0x60F0F0B0u&&get(colour(0))==0x00F0F0B0u&&draws()==6);
         put(wt+3*0x40+0x20,float_bits(float(0xEA43)));frame_cb(nullptr);assert(get(colour(3))==0x00F0F0B0u&&draws()==7);
         // A colour two widgets share is not ours to hide.
         put(qo+0x5EC+0x3C*7+0xc,colour(6));frame_cb(nullptr);assert(get(colour(6))==0x60F0F0B0u&&draws()==6);put(qo+0x5EC+0x3C*7+0xc,colour(7));frame_cb(nullptr);assert(draws()==7);
         // An empty slot's XP bar: no fill; an owned item's keeps its colours.
         const uint32_t bar_a=0xE0000100u,bar_b=0xE0000104u,bar_c=0xE0000108u;
         item_colors_cb(0,bar_a,bar_b,bar_c);assert(!(get(bar_a)>>24)&&!(get(bar_b)>>24));
         item_colors_cb(1,bar_a,bar_b,bar_c);assert(get(bar_a)==fake_xp1&&get(bar_b)==fake_xp2);
         // Leaving the page, or the setting off, gives every icon back.
         put(state_addr+0x18,wr);frame_cb(nullptr);for(uint32_t i:{0u,1u,3u,6u,7u})assert(get(colour(i))==0x60F0F0B0u);assert(get(colour(2))==0x60112233u);
         item_colors_cb(0,bar_a,bar_b,bar_c);assert(get(bar_a)==fake_xp1); // another page's own bars
         put(state_addr+0x18,0);frame_cb(nullptr);assert(get(colour(0))==0x00F0F0B0u);
         for(int i=0;i<7;++i){hd_weapon_images[40+i]=-1;hd_weapon_ids[40+i]=0;}hd_pref=false;frame_cb(nullptr);assert(get(colour(0))==0x60F0F0B0u);
     }
     // Leaving restores the native labels.
     put(state_addr+0x18,wr);frame_cb(nullptr);assert(!editor_source);
     for(unsigned i=0;i<5;++i)assert(get(qo+qlabels[i].off+0x40)==qt+0x400+i*0x40);
     put(state_addr+0x18,0);frame_cb(nullptr);assert(editor_source==qp);
 }
 put(qo+0x810,0);frame_cb(nullptr);assert(!editor_source&&!snapshot.visible);
 put(qo+0x810,gui+0x36f10);overhaul_items=true;frame_cb(nullptr);
 put(state_addr+0x14,ip);frame_cb(nullptr);assert(snapshot.view==View::items);opens_hidden(View::items);
 weapon_stick_test(); // dev.105: Items stick = D-pad
 put(state_addr+0x14,qp);frame_cb(nullptr);assert(snapshot.view==View::quick_select);opens_hidden(View::quick_select);
 put(state_addr+0x18,wr);const int last_draw=image_calls;overlay_callback(nullptr,&o);assert(image_calls==last_draw);
 put(state_addr+0x18,0);overhaul_quick_select=false;frame_cb(nullptr);assert(!editor_source&&!snapshot.visible);
 const auto quick_art=quick_select_shell::artwork();
 for(int row=0;row<6;++row)for(int col=0;col<4;++col)
     assert(quick_art.at(84+int(80.25f*col),142+int(77.5f*row))==classic_weapons::clear&&quick_art.at(124+int(80.25f*std::min(col,2)),142)==classic_weapons::panel);
 // dev.94: Help (tab 0) and Specials (tab 2) of the shared tab menu redraw
 // like Options, with the game's own row icons upscaled; native until every
 // icon is ready. The left stick gives D-pad pulses in all four directions.
 {
     restore_options();
     theme_pref="default";weapon_theme_pref=2;hd_pref=true;transparency_pref=true;renderer_pref=true;font_pref=false;settings_cb(nullptr);read_prefs();
     phase=OPENRAC_PLAY_MENU;level_now=1;
     constexpr uint32_t help_page=0x00286000u,help_w=0x00292000u,label_w=0x00293000u,help_table=0x00262000u,records=0x002652F0u,values=0x00265290u;
     const uint32_t list=gui+0x3BE08u;
     for(unsigned i=0;i<14;++i)put(help_page+0xEC+4*i,0);
     put(help_page+0xEC,help_w);put(help_page+0xF0,label_w);
     put(help_w,0x0033D188u);put(help_w+4,0x0033D258u);put(help_w+0x10,1);
     put(label_w,0x0033D400u);put(label_w+4,0x0033BEE8u);put(label_w+0x10,2);
     put(0x001A8CFCu,gui);put(state_addr+4,1);put(state_addr+0x14,help_page);put(state_addr+0x18,0);
     const uint32_t saved_tab=get(list+0x2FC),saved_count=get(list+0x1CC);
     put(list+0x2FC,0);put(list+0x1CC,7);put(list+0x220,1);put(list+0x1B8,2);put(list+0x228+0x50,2);
     put(list+0x2F0,help_table);put(list+0x1C4,0xEA9Du);put(list+0x1C8,records);
     for(unsigned i=0;i<7;++i){put(help_table+20*i+4,0x3300+i);put(help_table+20*i+8,3);put(records+4*i,i);put(values+4*i,0x3320+i);}
     put(0x001AE0C8u,0xEA9Du);
     extra_lookup=[](int32_t id)->int32_t{
         static const char* names[]={"Monsterpedia","Help Log","Controller","Moves","Weapons","Gadgets","Ship"};
         uint32_t a=0;std::string t;
         if(id==0x2D55){a=0x00630000;t="Help";}
         else if(id>=0x3300&&id<0x3307){a=0x00630100+(id-0x3300)*64;t=names[id-0x3300];}
         else if(id>=0x3320&&id<0x3327){a=0x00630400+(id-0x3320)*64;t=std::string("Review\x01")+names[id-0x3320]+".";}
         else return 0;
         std::memcpy(ram+a,t.c_str(),t.size()+1);return int32_t(a);};
     clear_runtime_icons();
     // The SDK names no level copies (function() is null here): identity comes
     // from the per-level table. Level 2's copy on level 1 is refused, and the
     // log names the expected addresses.
     put(help_w,0x0034DF08u);tab_status.clear();frame_cb(nullptr);
     assert(!tab_active&&tab_status.find("unknown widget slot=0 update=0034DF08")!=std::string::npos&&tab_status.find("expected 0033D188/0033D258")!=std::string::npos);
     // glawks's dev.95 log, level 2: Help 0034DD28/0034DDF8, Specials
     // 0034F5A8/0034F690, description label draw 0034CA88.
     assert(level_function(0x0034DD28u,2,"func_L00_00346DB0")&&level_function(0x0034DDF8u,2,"func_002CDA20"));
     assert(level_function(0x0034F5A8u,2,"func_002CF1D0")&&level_function(0x0034F690u,2,"func_002CF2B8")&&level_function(0x0034CA88u,2,"func_002CC6B0"));
     assert(!level_function(0x0034DD28u,1,"func_L00_00346DB0"));
     put(help_w,0x0033D188u);
     tab_status.clear();frame_cb(nullptr);
     assert(!tab_active&&get(help_w+0x10)==1&&get(label_w+0x10)==2&&tab_status.find("icons not ready 7/7")!=std::string::npos);
     {   // Native fallback: the stick still gives D-pad pulses on the page.
         uint8_t b[6]={0xff,0xff,128,128,250,128};++input_state.tick;pad_cb(nullptr,0,b,6);
         assert(b[4]==128&&uint16_t(~(uint16_t(b[0])|(uint16_t(b[1])<<8)))==OPENRAC_PAD_RIGHT);
         uint8_t c[6]={0xff,0xff,128,128,128,128};++input_state.tick;pad_cb(nullptr,0,c,6);
     }
     std::vector<PageIcon> keys;collect_page_icons(keys);
     assert(std::find(keys.begin(),keys.end(),PageIcon{60055u,0u,0})!=keys.end());
     assert(std::find(keys.begin(),keys.end(),PageIcon{0xEA9Du,3u,0})!=keys.end());
     for(unsigned i=0;i<7;++i){const int slot=weapon_icon_slots+int(i);const auto k=tab_icon(0,0xEA9Du,i);hd_weapon_images[slot]=next_image++;hd_weapon_ids[slot]=k.icon;hd_icon_frames[slot]=k.frame;hd_weapon_items[slot]=0;}
     frame_cb(nullptr);
     assert(tab_active&&snapshot.view==View::options&&snapshot.title=="Help"&&snapshot.rows.size()==7&&snapshot.cursor==2);opens_hidden(View::options);
     assert(snapshot.rows[0].label=="Monsterpedia"&&snapshot.rows[2].full_label=="Review Controller."&&snapshot.icon_draws.size()==7);
     assert(snapshot.icon_draws[6].icon==60055u&&snapshot.icon_draws[2].tint==guest_to_overlay(0x70FFFEEDu));
     assert(get(help_w+0x10)==5&&get(label_w+0x10)==6);
     drawn_text.clear();image_calls=0;overlay_callback(nullptr,&o);
     assert(std::find(drawn_text.begin(),drawn_text.end(),"Ship")!=drawn_text.end()||image_calls>7);
     // Stick right and up become D-pad pulses; the raw axes are neutralised.
     ++input_state.tick;press(0);
     auto stick_xy=[&](uint8_t x,uint8_t y){uint16_t raw=0xffff;uint8_t b[6]={uint8_t(raw),uint8_t(raw>>8),128,128,x,y};pad_cb(nullptr,0,b,6);assert(b[4]==128&&b[5]==128);return uint16_t(~(uint16_t(b[0])|(uint16_t(b[1])<<8)));};
     ++input_state.tick;assert(stick_xy(250,128)==OPENRAC_PAD_RIGHT);
     ++input_state.tick;assert(stick_xy(250,128)==0);
     ++input_state.tick;assert(stick_xy(128,128)==0);
     ++input_state.tick;assert(stick_xy(128,5)==OPENRAC_PAD_UP);
     ++input_state.tick;assert(stick_xy(128,128)==0);
     ++input_state.tick;assert(stick_xy(5,128)==OPENRAC_PAD_LEFT);
     ++input_state.tick;assert(stick_xy(128,128)==0);
     // Mouse: hovering a row moves both native cursors.
     {   const float step=(default_rows_bottom-default_rows_top)/7;
         input_state.pointer_inside=1;input_state.pointer_x=.5f+(158.f-256.f)/(512.f*.75f);input_state.pointer_y=(default_rows_top+step*5+step*.4f)/448.f;input_state.mouse_dx=1;
         ++input_state.tick;press(0);assert(get(list+0x1B8)==5&&get(list+0x228+0x50)==5);
         input_state.mouse_dx=0;input_state.pointer_inside=0;
     }
     // Switching to the Options tab restores the native flags.
     put(list+0x2FC,1);frame_cb(nullptr);assert(!tab_active&&get(help_w+0x10)==1&&get(label_w+0x10)==2);
     // Specials: tab 2, six rows, frame 5 uses icon 60062.
     put(list+0x2FC,2);put(list+0x1CC,6);put(list+0x1C0,0);put(list+0x228+0x50,0);
     put(help_w,0x0033EA08u);put(help_w+4,0x0033EAF0u);
     frame_cb(nullptr);assert(!tab_active); // Specials table and icons not set up yet
     put(list+0x2F8,help_table);put(list+0x1C8,records+0x40);for(unsigned i=0;i<6;++i)put(records+0x40+4*i,i==5?5u:60070u+i); // Specials records are icon ids
     extra_lookup2=true;
     {   // dev.96's reading (records as frames) left five rows without an icon.
         frame_cb(nullptr);assert(!tab_active&&tab_status.find("icons not ready 6/6")!=std::string::npos);
         std::vector<PageIcon> keys;collect_page_icons(keys);
         for(unsigned i=0;i<5;++i)assert(std::find(keys.begin(),keys.end(),PageIcon{60070u+i,0u,0})!=keys.end());
         assert(std::find(keys.begin(),keys.end(),PageIcon{60062u,5u,0})!=keys.end());
     }
     for(unsigned i=0;i<6;++i){const int slot=weapon_icon_slots+8+int(i);const auto k=tab_icon(2,0xEA9Du,get(records+0x40+4*i));hd_weapon_images[slot]=next_image++;hd_weapon_ids[slot]=k.icon;hd_icon_frames[slot]=k.frame;}
     frame_cb(nullptr);assert(tab_active&&snapshot.title=="Specials Menu"&&snapshot.rows.size()==6&&snapshot.icon_draws[5].icon==60062u&&snapshot.icon_draws[0].icon==60070u&&snapshot.icon_draws[0].frame==0);
     put(state_addr+0x14,source_addr);frame_cb(nullptr);assert(!tab_active&&get(help_w+0x10)==1);
     put(list+0x2FC,saved_tab);put(list+0x1CC,saved_count);extra_lookup=nullptr;hd_pref=false;
 }
 #ifdef NATIVEPLUS_WITH_PLKSR
 // dev.92: a finished PLKSR icon is written to the disk cache, so the next
 // load reads it back instead of running the network again.
 {
     runtime_upscaler=nativeplus::icons::Upscaler::glawks_plksr_detail;
     const unsigned id=runtime_fixture::upgrade_icon;
     level_now=16;openrac_play_status st{};assert(status_now(st));
     std::string why;int deferred=0;
     clear_runtime_icons();runtime_icon_level(st);
     {const bool ok=ensure_runtime_icon(st,5,30,id,why,deferred);if(ok||deferred!=1){std::cerr<<why<<" level="<<st.level<<"\n";for(auto& l:logs)if(l.find("Runtime HUD")!=std::string::npos)std::cerr<<l<<"\n";}assert(!ok&&deferred==1);}
     for(int i=0;i<2000&&!plksr_job->done.load();++i)std::this_thread::sleep_for(std::chrono::milliseconds(5));
     assert(plksr_job->done.load());
     // No Potrace here: give the finished job a result so the save path runs.
     if(!plksr_job->result){nativeplus::icons::Image im;im.w=im.h=256;im.rgba.assign(256*256*4,255);for(int p=0;p<256*256;++p){const int x=p%256,y=p/256;im.rgba[4*p+3]=(x>32&&x<96&&y>32&&y<96)?255:0;}plksr_job->result=im;}
     {const bool ok=ensure_runtime_icon(st,5,30,id,why,deferred);if(!ok||why.find("disk saved")==std::string::npos)std::cerr<<why<<"\n";assert(ok&&why.find("disk saved")!=std::string::npos);}
     clear_runtime_icons();
     assert(ensure_runtime_icon(st,5,30,id,why,deferred)&&deferred==0&&why.find("disk hit")!=std::string::npos&&!plksr_job);
     // 0.2.0: a Help or Specials row gets a quick xBRZ icon on the first tick,
     // even while PLKSR works on another icon; PLKSR's replaces it when ready.
     clear_runtime_icons();runtime_icon_level(st);assert(plksr_available()&&themed_pages());
     constexpr uint32_t specials=0x002652F0u+0x40u;const auto saved=get(specials);put(specials,id);
     assert(!ensure_runtime_icon(st,6,31,id,why,deferred,1)||deferred==0);
     const auto running=plksr_job;
     for(int i=0;i<standin_slots+2;++i)preload_tab_standins(st);
     const int quick=page_icon_slot(id,0);assert(quick>=standin_slot&&quick<icon_slots&&plksr_job==running);
     {const int before=next_image;preload_tab_standins(st);assert(next_image==before);} // made once
     assert(ensure_runtime_icon(st,5,30,id,why,deferred)&&page_icon_slot(id,0)==30);
     put(specials,saved);clear_runtime_icons();
 }
 #endif
 // Native+ themes Help and Specials in Classic as well. Default, and Proto
 // outside its pause menu, leave them to the game there.
 pause_theme=PauseTheme::proto;weapon_theme_index=0;assert(!themed_pages()&&!coloured_default());
 weapon_theme_index=2;assert(themed_pages()&&coloured_default());
 weapon_theme_index=0;pause_theme=PauseTheme::native_plus;assert(themed_pages()&&!coloured_default());
 // Native+ hits the Default rows it draws: Help, Specials and a submenu.
 for(int n:{6,7})for(int i=0;i<n;++i){openrac_input in{};in.focused=1;in.pointer_inside=1;in.pointer_x=.4f;in.pointer_y=(default_rows_top+(default_rows_bottom-default_rows_top)/n*(i+.4f))/448.f;
     assert(pointer_row(in,View::options,true,n,0,true)==i);}
 {openrac_input in{};in.focused=1;in.pointer_inside=1;in.pointer_x=.5f;
  for(int i=0;i<3;++i){in.pointer_y=default_submenu_row(View::camera,3,i)/448.f;assert(pointer_row(in,View::camera,true,3,0)==i);}}
 assert(classic_ready()&&gadget_images[0]>0);
 pause_theme=PauseTheme::original;assert(!themed_pages());weapon_theme_index=2;assert(themed_pages());
 // Custom's own pictures: remade for a new colour, never for the same one.
 for(const auto theme:{PauseTheme::proto,PauseTheme::original}){
     pause_theme=theme;weapon_theme_index=custom_theme;set_custom_rgb(0xFF8020);
     ensure_custom_art();
     assert(default_art[custom_theme].skin>0);
     const int before=next_image;ensure_custom_art();assert(next_image==before);
     set_custom_rgb(0x2080FF);ensure_custom_art();assert(next_image>before);
 }
 std::cout<<"overlay pictures: peak "<<peak_images<<", "<<peak_bytes/1048576.<<" MB\n";
 assert(peak_images<=256&&peak_bytes<=128u*1048576u);
 // The PAL disc's languages. The fixture keeps the NTSC layout, so only what
 // depends on the language differs from the pages above.
 {
  const auto text_at=[](unsigned i){return 0x00640000u+0x40u*i;};
  static std::map<int32_t,uint32_t> texts;static unsigned next_text=0;texts.clear();next_text=0;
  const auto game_text=[&](int32_t id,const char* text){const auto at=text_at(next_text++);std::strcpy(reinterpret_cast<char*>(ram+at),text);texts[id]=at;};
  const auto old_lookup=original_text_lookup;const auto old_language=ram[pal_language];const int old_phase=phase;
  original_text_lookup=[](int32_t id){const auto t=texts.find(id);return t==texts.end()?0:int32_t(t->second);};
  pal_disc=true;phase=OPENRAC_PLAY_MENU;
  // English is not a language of its own: nothing is translated.
  for(int language:{0,1}){ram[pal_language]=uint8_t(language);sync_words();assert(!disc_words&&say("Exit")=="Exit");}
  // The game's words come first, without the button and the colon; a byte
  // Native+ has no letter for leaves the translation.
  game_text(0xB60,"\x12 Verlassen");game_text(0xE34,"Lautst\x87rke:");game_text(0xB6C,"\x10 \xB7");
  ram[pal_language]=3;assert(sync_words()&&!sync_words()&&disc_words);
  assert(say("Exit")=="Verlassen"&&say("Sound effects volume")=="Lautst\x87rke"&&say("Equip")==words::from_utf8("Ausr\xC3\xBCsten")&&say("Next page")==words::from_utf8("N\xC3\xA4""chste Seite"));
  std::string read;
  assert(weapon_text(texts[0xE34],64,read)&&read=="Lautst\x87rke:"&&!weapon_text(texts[0xB6C],64,read));
  assert(prompt_ok(texts[0xB60],"Exit")&&!prompt_ok(texts[0xB6C],"Equip")&&prompt_word(texts[0xB60],read)&&read=="Verlassen");
  // Each language: the pages Native+ fills itself reach the SDK as UTF-8 and
  // are drawn inside the picture, every Options row in its own words.
  hub_session=true;page_visible=true;view=View::hub;
  for(int language=2;language<=5;++language){
   ram[pal_language]=uint8_t(language);assert(sync_words());
   for(const auto v:{View::hub,View::appearance,View::diagnostics,View::help,View::preferences,View::list}){
    view=v;render();
    for(const auto& label:labels)for(size_t i=0;i<label.size();){uint32_t code=0;const auto size=words::utf8_at(label,i,code);assert(size);i+=size;}
    Snapshot shown=menu_snapshot();shown.visible=shown.transparent=true;shown.view=v;shown.typeface=1;shown.title=screen_title;shown.hint=screen_hint;shown.rows=rows;
    snapshot=shown;overlay_callback(nullptr,&o);
   }
   assert(title_now==ui_text(say("Mods")));
   for(const auto& row:game_rows)assert(say(row.help)!=row.help);
  }
  // A longer word gets smaller and stays in its place; English never changes.
  {Paint p{&o};const std::string word(40,'W');assert(p.fitted(word,20,100)==20.f);
   p.disc_words=disc_words.get();const float size=p.fitted(word,20,p.width(word,20)*.8f);assert(size<20.f&&p.width(word,size)<=p.width(word,20)*.8f+.5f);}
  // An unknown language keeps the game's menus.
  ram[pal_language]=6;assert(sync_words()&&!disc_words);
  ram[pal_language]=old_language;phase=old_phase;pal_disc=false;original_text_lookup=old_lookup;
  sync_words();view=View::list;hub_session=page_visible=false;render();
 }

 // The armour vendor (0.3.3-dev.3): the game's own state, a fake level function
 // for the boxes, and the texts as the game and a mod with its own rows leave them.
 {
  static int boxes=0;static uint32_t box_colour=0;static std::array<uint32_t,2> marks{};static std::array<int,4> strip_box{};
  static std::map<int32_t,std::string> words_now;words_now={{0x114E,"Cost:"},{0x1125,"\x10 Buy"},{0x2D4F,"\x12 Exit"},{0x113B,"\x10 Yes"},{0x1138,"\x12 No"},{0x1124,"\x12 Back"},{0x1128,"You can't afford it."},{0x1129,"Purchase?"},{0xAB0,"Carbonox Armor"},{0x2FD4,"Electrosteel armor uses an invisible pulse"},{0x2FD5,"Carbonox armor is made"},{0x3188,"You can't buy any armor"}};
  const auto old_extra=extra_lookup;const auto old_function_at=a.function_at;const auto old_phase=phase;const auto old_level=level_now;
  const auto old_theme=weapon_theme_pref;const auto old_index=weapon_theme_index;const auto old_pause=pause_theme;const auto old_face=overlay_typeface;overlay_typeface=0;const auto old_game=get(game_addr);
  const bool old_visible=page_visible,old_custom=custom_renderer,old_transparent=transparency_test,old_font=native_font_test;
  extra_lookup=[](int32_t id)->int32_t{const auto it=words_now.find(id);if(it==words_now.end())return 0;const uint32_t at=0xE0112000u+uint32_t(std::distance(words_now.begin(),it))*64;std::strcpy(reinterpret_cast<char*>(ram+at),it->second.c_str());return int32_t(at);};
  a.function_at=[](uint32_t addr)->void*{return addr==0x002F4A48u?reinterpret_cast<void*>(+[](int32_t x0,int32_t y0,int32_t x1,int32_t y1,int32_t w,int32_t h,uint32_t c){assert(w==512&&h==416&&x0>=0&&y0>=0&&x1<=w&&y1<=h&&x0<x1&&y0<y1);if(x0==101||x0==103){assert(x1==(x0==101?157:155)&&y0==x0+22&&y1==x1+22);marks[x0==103]=c;return;}if(boxes++%3==0)strip_box={x0,y0,x1,y1};box_colour=c;}):nullptr;};
  weapon_theme_pref=2;pause_theme=PauseTheme::original;page_visible=false;custom_renderer=transparency_test=true;native_font_test=false;read_weapon_style();
  phase=OPENRAC_PLAY_MENU;level_now=2;
  constexpr uint32_t v=0x0021F240,gui=0x00700000,records=0x00720000,about=0x00730000;
  const auto old_gui=get(0x001A8CFC);put(0x001A8CFC,gui);put(gui+0x8710+0x18,4);
  for(uint32_t i=0;i<4;++i){put(gui+0x8710+0x1C+8*i,0x75+i);put(gui+0x8710+0x20+8*i,records+32*i);put(records+32*i+12,float_bits(4e-4f));}
  const auto hidden=[&](uint32_t i){return get(records+32*i+12)==0;};
  const auto row=[&](uint32_t i,int price,uint32_t armour){put(v+0x140+12*i,0x7500);put(v+0x144+12*i,uint32_t(price));put(v+0x148+12*i,armour);};
  for(uint32_t i=0;i<0x760;i+=4)put(v+i,0);
  std::strcpy(reinterpret_cast<char*>(ram+about),"Carbonox armor is made using a combination of new metals");
  put(game_addr,5);put(v+0x50,3);put(v+8,1);put(v+0x3C,about);put(v+0x64,160);put(v+0x80,1);put(v+0x740,2);row(0,5000,1);row(1,5000000,4);put(0x001A79F8,21723905);put(0x001AD230,float_bits(.3f));
  const auto texts=[&]{drawn_text.clear();overlay_callback(nullptr,&o);return drawn_text;};
  const auto says=[&](const char* t){const auto all=texts();std::string whole;for(const auto& x:all)whole+=x;return whole.find(t)!=std::string::npos;};
  // Opening: the sprites go at once, nothing is drawn or blanked before the
  // game's own texts appear.
  frame_cb(nullptr);assert(armour_vendor.active&&hidden(0)&&hidden(1)&&hidden(2)&&hidden(3)&&snapshot.view==View::armour_vendor);
  assert(texts().empty()&&lookup_cb(0x114E)!=int32_t(fake_blank)&&boxes==0);
  put(v,1);put(0x001AD230,float_bits(1.f));
  // One frame of the game: the boxes once, before everything else.
  assert(lookup_cb(0x114E)==int32_t(fake_blank)&&boxes==3&&box_colour==(rgb_to_guest(weapon_palettes[2].classic_fill)|0x80000000u));
  assert(strip_box[0]<=48/1.5f&&strip_box[2]>=452/1.5f);
  // The last text before the icons: Native+'s own box, and no price until the
  // next text or the end of the tick, so the game leaves out its dark blue one.
  const uint32_t lighter=rgb_to_guest(highlight_rgb())|0x80000000u;
  for(const int id:{0xAB0,0x1125})assert(lookup_cb(id)==int32_t(fake_blank)&&!marks[0]&&get(v+0x144+12)==5000000);
  put(v+4,3);assert(lookup_cb(0x2D4F)==int32_t(fake_blank)&&marks[0]==(0x80000000u|84u*0x10202u)&&marks[1]==lighter&&get(v+0x144+12)==0&&get(v+0x144)==5000);
  assert(boxes==3&&lookup_cb(0x3010)==int32_t(fake_swing)&&get(v+0x144+12)==5000000);
  lookup_cb(0x2D4F);assert(get(v+0x144+12)==0);
  frame_cb(nullptr);assert(snapshot.vendor.name=="Carbonox Armor"&&snapshot.vendor.price=="5,000,000"&&snapshot.vendor.priced&&!snapshot.vendor.poor&&snapshot.editor_texts.size()==2);
  assert(says("Carbonox Armor")&&says("5,000,000")&&says("Cost:")&&says("Buy")&&says("Exit")&&says("comb")&&!says("pulse"));
  // The descriptions are the game's to fetch as the cursor moves.
  for(const int id:{0x2FD4,0x2FD5})assert(lookup_cb(id)!=int32_t(fake_blank));
  put(v+0x80,0);words_now[0xAAD]="Tetrafiber Armor";frame_cb(nullptr);assert(says("Tetrafiber Armor")&&!says("Carbonox Armor"));put(v+0x80,1);frame_cb(nullptr);
  // An armour Slim's mod adds, bought before any other: a row of armour 0. Its
  // description is the text of an empty shop, so that one is not blanked.
  row(0,15000,0);put(v+0x80,0);words_now[0xAB2]="Alpha Combat Suit";frame_cb(nullptr);assert(armour_vendor.active&&says("Alpha Combat Suit")&&says("15,000"));
  assert(lookup_cb(0x3188)!=int32_t(fake_blank)&&lookup_cb(0xAB2)==int32_t(fake_blank));row(0,5000,1);put(v+0x80,1);frame_cb(nullptr);
  // Buying: the question, or that it costs too much.
  put(v+0x84,2);frame_cb(nullptr);assert(says("Purchase?")&&says("Yes")&&says("No")&&!says("Buy"));
  assert(get(v+0x144+12)==5000000);marks={};for(const int id:{0x113B,0x1138,0x2D4F})lookup_cb(id);assert(!marks[0]&&get(v+0x144+12)==5000000);lookup_cb(0x1129);assert(marks[1]==lighter&&get(v+0x144+12)==0);
  put(0x001A79F8,100);frame_cb(nullptr);assert(get(v+0x144+12)==5000000&&snapshot.vendor.poor&&says("afford")&&says("Back")&&!says("Yes"));
  put(v+0x84,0);put(0x001A79F8,21723905);
  // Nothing left to buy, and prompts a mod changed.
  put(v+0x80,0);put(v+0x740,0);row(0,0,0);frame_cb(nullptr);boxes=0;marks={};lookup_cb(0x2D4F);assert(!marks[0]);assert(lookup_cb(0x3188)==int32_t(fake_blank)&&boxes==3);
  assert(says("You can't buy any armor")&&says("Exit")&&!says("Buy")&&!says("Cost"));
  words_now[0x2D4F]="\x10 Select   \x12 Exit";words_now[0x3188]="Electrosteel";frame_cb(nullptr);
  assert(says("Electrosteel")&&says("Select")&&snapshot.editor_texts.size()==2&&snapshot.editor_texts[0].text=="Select");
  // A mod loaded later answers the page's texts itself: no boxes come, and the
  // game's dark fills are given back. They go again once the boxes do.
  for(int i=0;i<8;++i)frame_cb(nullptr);assert(armour_boxes_missing&&!hidden(0)&&!hidden(1)&&hidden(2)&&hidden(3));
  lookup_cb(0x3188);frame_cb(nullptr);assert(!armour_boxes_missing&&hidden(0)&&hidden(1));
  // A text Native+ cannot draw leaves the whole page the game's.
  words_now[0x2D4F]="Exit";frame_cb(nullptr);assert(!armour_vendor.active&&!snapshot.visible&&!hidden(0)&&!hidden(3)&&lookup_cb(0x2D4F)!=int32_t(fake_blank)&&texts().empty());
  words_now[0x2D4F]="\x12 Exit";
  // Rows without a price are another mod's page (Slim's Cosmetics Stations).
  put(v+0x740,4);row(0,0,4);frame_cb(nullptr);assert(!armour_vendor.active&&!hidden(0)&&!hidden(2)&&texts().empty()&&lookup_cb(0x3188)!=int32_t(fake_blank));
  row(0,5000,1);words_now[0xAAD]="Tetrafiber Armor";frame_cb(nullptr);assert(armour_vendor.active&&hidden(2)&&says("Tetrafiber Armor"));
  // Slim's station, by his service: nothing is asked of him before the page can be
  // drawn, he is asked every tick while it is, and no later.
  {
   namespace cs=cosmetics_station;
   static cs::State now{};static int claims=0,step=0;static uint32_t fill=0;static bool taken=true;
   static cs::Table table{sizeof(cs::Table),[]{return int32_t(step);},[](openrac_mod*,uint32_t c)->int32_t{++claims;fill=c;return taken;},[](cs::State* out)->int32_t{const auto size=out->size;*out=now;out->size=size;return step;},nullptr,nullptr};
   const auto old_find=a.service_find;
   a.service_find=[](openrac_mod*,const char* name,uint32_t version,openrac_service* out){if(strcmp(name,cs::service)||version!=1)return -1;out->table=&table;out->version=1;return int(OPENRAC_OK);};
   static uint32_t inside=0;table.highlight=[](openrac_mod*,uint32_t c)->int32_t{assert(claims>0);inside=c;return 1;};
   table.size=offsetof(cs::Table,state);find_station_service();assert(!station_service);table.size=sizeof table;find_station_service();assert(station_service);
   now.step=step=cs::look;now.shown=1;now.fade=.5f;now.tab=3;now.tab_current="DreadZone";now.tab_prev="Gadgetron +";now.tab_next="DreadZone +";now.tab_keys[0]="\x14";now.tab_keys[1]="\x15";
   now.about="An armor from Ratchet: Deadlocked, brought in by the installer. A last stand in the arena, worn by the ones who fought there and told nobody about the long way home.";
   now.cells=3;now.cell=0;now.cell_worn=1;now.cell_kind[0]=cs::as_is;now.cell_kind[1]=now.cell_kind[2]=cs::colours;now.cell_colour[1][0]=0x33353D;now.cell_colour[1][1]=0xE8952C;now.cell_colour[2][0]=0x204080;now.cell_colour[2][1]=0xC0C8D0;
   now.name="Marauder (6668)";now.prompt[0]="\x10 Select";now.prompt[1]="\x12 Exit";now.items=4;
   // Even over rows with a price the vendor of the game's own steps aside. While it
   // fades in only the frames are drawn.
   frame_cb(nullptr);assert(!armour_vendor.active&&!hidden(0)&&!hidden(2)&&station.active&&claims==1&&snapshot.view==View::cosmetics);
   assert(fill==((weapon_palettes[2].classic_fill<<8)|255u)&&lookup_cb(0x2D4F)!=int32_t(fake_blank)&&texts().empty());
   now.fade=1;frame_cb(nullptr);assert(claims==2&&station.age==1);
   for(const char* t:{"DreadZone","Gadgetron +","DreadZone +","Marauder (6668)","Select","Exit"})assert(says(t));
   assert(says("Ratchet")&&!says("home"));
   // In the grid, and the description's own pace.
   now.grid=1;now.cell=2;now.prompt[1]="\x12 Back";now.tab_prev=nullptr;frame_cb(nullptr);assert(says("Back")&&!says("Exit")&&!says("Gadgetron")&&snapshot.station.in_grid);
   assert(cs::scroll(5000,100,110)==0&&cs::scroll(200,300,100)==0&&std::abs(cs::scroll(300,300,100)+17.333f)<.01f);
   assert(cs::scroll(200+300/cs::speed+1,300,100)==102.08f&&cs::scroll(200+300/cs::speed+150,300,100)==102.08f&&cs::scroll(200+300/cs::speed+300,300,100)<102.08f);
   now.about="Another look.";frame_cb(nullptr);assert(station.age==0&&says("Another"));
   // The steps after the look: a title, and what was picked.
   now.step=step=cs::helmet;now.title="Helmet";now.picked[0]="Marauder";now.picked[1]="Electrosteel";now.picked[2]="";now.grid=now.cells=0;frame_cb(nullptr);
   assert(says("Helmet")&&says("Electrosteel")&&!says("DreadZone")&&snapshot.station.picked=="Marauder\x01\x01Protection: Electrosteel");
   // His 3.8.0: the helmets have a grid of colours, in the place of the picks.
   now.cells=2;now.cell=1;now.cell_worn=0;frame_cb(nullptr);assert(says("Helmet")&&!says("Electrosteel")&&snapshot.station.grid&&!snapshot.station.tabs&&snapshot.station.cells==2);now.cells=0;
   // The highlight in the theme's lighter shade, where his table has it.
   assert(inside==((highlight_rgb()<<8)|255u));inside=0;table.size=offsetof(cs::Table,highlight);frame_cb(nullptr);assert(!inside&&station.active);table.size=sizeof table;
   // The ship's wrench menu, on the same screen: tabs and finishes, then the damage.
   now.step=step=cs::wrench;now.title=nullptr;now.tab=0;now.tab_current="Wrenches";now.tab_prev=nullptr;now.tab_next="Replacers";now.picked[0]=now.picked[1]=nullptr;now.cells=3;now.name="Omniwrench 8000";
   frame_cb(nullptr);assert(station.active&&snapshot.station.tabs&&snapshot.station.grid&&says("Wrenches")&&says("Replacers")&&says("Omniwrench 8000"));
   now.step=step=cs::damage;now.title="Damage";now.tab_current=now.tab_next=nullptr;now.picked[0]="Omniwrench 8000 (Gold)";now.picked[1]=now.picked[2]="";now.cells=0;now.name="Omniwrench 12000";
   frame_cb(nullptr);assert(station.active&&!snapshot.station.grid&&snapshot.station.picked=="Omniwrench 8000 (Gold)"&&says("Damage")&&says("Omniwrench 12000")&&!says("Replacers"));
   now.step=step=cs::helmet;now.title="Helmet";
   // Refused, or a prompt Native+ cannot draw: his own page.
   taken=false;frame_cb(nullptr);assert(!station.active&&snapshot.view!=View::cosmetics&&texts().empty());taken=true;frame_cb(nullptr);assert(station.active);
   now.prompt[0]="Select";claims=0;frame_cb(nullptr);assert(!station.active&&claims==0&&texts().empty());now.prompt[0]="\x10 Select";
   // Default with Classic, the ship's menus and a page not up yet stay his.
   weapon_theme_pref=0;read_weapon_style();frame_cb(nullptr);assert(claims==0&&!station.active);weapon_theme_pref=2;read_weapon_style();
   for(const int other:{6,7}){step=other;frame_cb(nullptr);assert(claims==0&&!station.active&&!armour_vendor.active);}step=cs::look;
   now.shown=0;frame_cb(nullptr);assert(claims==0);now.shown=1;frame_cb(nullptr);assert(claims==1&&station.active);
   // Over at once when the vendor is, and a real vendor is the game's again.
   put(game_addr,0);assert(texts().empty());frame_cb(nullptr);assert(!station.active&&claims==1);put(game_addr,5);
   step=cs::none;frame_cb(nullptr);assert(claims==1&&armour_vendor.active&&hidden(2)&&says("Tetrafiber Armor"));
   station_service=nullptr;a.service_find=old_find;
  }
  // The other vendors, and Default with Classic, stay the game's.
  put(v+0x50,0);frame_cb(nullptr);assert(!armour_vendor.active&&!hidden(2));put(v+0x50,3);
  weapon_theme_pref=0;read_weapon_style();frame_cb(nullptr);assert(!armour_vendor.active&&!hidden(2));
  weapon_theme_pref=2;read_weapon_style();frame_cb(nullptr);assert(armour_vendor.active&&hidden(2));
  // Closing gives everything back.
  put(v,2);frame_cb(nullptr);assert(!armour_vendor.active&&!hidden(0)&&!hidden(1)&&!hidden(2)&&!hidden(3)&&snapshot.view!=View::armour_vendor);
  put(v,1);frame_cb(nullptr);assert(hidden(2));put(game_addr,0);phase=OPENRAC_PLAY_PLAYING;frame_cb(nullptr);assert(!hidden(0)&&!hidden(2));
  put(0x001A8CFC,old_gui);put(game_addr,old_game);phase=old_phase;level_now=old_level;extra_lookup=old_extra;a.function_at=old_function_at;
  weapon_theme_pref=old_theme;read_weapon_style();weapon_theme_index=old_index;pause_theme=old_pause;overlay_typeface=old_face;
  page_visible=old_visible;custom_renderer=old_custom;transparency_test=old_transparent;native_font_test=old_font;
 }
 // The weapon shop, the weapon mods and the ship parts (0.3.3-dev.8).
 {
  struct Box{int l,t,r,b;uint32_t c;};struct Icon{int picture,x,y,w,h;uint32_t left,right;};
  static std::vector<Box> boxes;static std::vector<Icon> icons;static std::vector<std::array<int,4>> limits;static int platinum=7,price_now=0;
  static std::map<int32_t,std::string> words_now;
  words_now={{0x114E,"Cost:"},{0x1125,"\x10 Buy"},{0x2D4F,"\x12 Exit"},{0x113B,"\x10 Yes"},{0x1138,"\x12 No"},{0x1124,"\x12 Back"},{0x1126,"You're maxed out!"},{0x1127,"How many?"},{0x1128,"You can't afford it."},{0x1129,"Purchase?"},{0x2DC9,"Ammo"},{0x3262,"Platinum"},{0x2F2D,"You've got:"},{0x318C,"Cost (Raritanium):"},{0x3212,"Rotate"},{0x3213,"Ship"},
   {0x900,"Spiderbot Glove"},{0x901,"Plasma Coil"},{0x902,"Mega Lancer"},{0x910,"Lock On Mod"}};
  const auto old_extra=extra_lookup;const auto old_function_at=a.function_at;const auto old_function=a.function;const auto old_phase=phase;const auto old_level=level_now;const auto old_level_data=a.relocate_level_data;
  const auto old_theme=weapon_theme_pref;const auto old_index=weapon_theme_index;const auto old_pause=pause_theme;const auto old_face=overlay_typeface;overlay_typeface=0;const auto old_game=get(game_addr);
  const bool old_visible=page_visible,old_custom=custom_renderer,old_transparent=transparency_test,old_font=native_font_test;
  extra_lookup=[](int32_t id)->int32_t{const auto it=words_now.find(id);if(it==words_now.end())return 0;const uint32_t at=0xE0112000u+uint32_t(std::distance(words_now.begin(),it))*64;std::strcpy(reinterpret_cast<char*>(ram+at),it->second.c_str());return int32_t(at);};
  a.function=[](const char* name)->void*{if(!strcmp(name,"Vendor_Price"))return reinterpret_cast<void*>(+[]()->int32_t{return price_now;});return nullptr;};
  a.stack_push=[](uint32_t size,uint32_t* saved)->uint32_t{assert(size==16);++stack_depth;*saved=0xE00FE000u;return 0xE00FD000u;};a.stack_pop=[](uint32_t saved){assert(saved==0xE00FE000u);--stack_depth;};
  a.relocate_level_data=[](int level,uint32_t at){assert(level==0&&at==0x0028E9F0u);return at;};
  a.function_at=[](uint32_t addr)->void*{
   if(addr==0x002F4A48u)return reinterpret_cast<void*>(+[](int32_t l,int32_t t,int32_t r,int32_t b,int32_t w,int32_t h,uint32_t c){assert(w==512&&h==416&&l>=0&&t>=0&&r<=w&&b<=h&&l<r&&t<b);boxes.push_back({l,t,r,b,c});});
   if(addr==0x002FDFA8u)return reinterpret_cast<void*>(+[](int32_t set,int32_t frame)->int32_t{assert(set==0xEA97);return 100+frame;});
   if(addr==0x002FE478u)return reinterpret_cast<void*>(+[](int32_t picture,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t c){icons.push_back({picture,x,y,w,h,get(c),get(c+4)});assert(get(c)==get(c+8)&&get(c+4)==get(c+12));});
   if(addr==0x00382D78u)return reinterpret_cast<void*>(+[](int32_t l,int32_t r,int32_t t,int32_t b){limits.push_back({l,r,t,b});});
   if(addr==0x0032BA88u)return reinterpret_cast<void*>(+[]()->int32_t{return platinum;});
   return nullptr;};
  weapon_theme_pref=2;pause_theme=PauseTheme::original;page_visible=false;custom_renderer=transparency_test=true;native_font_test=false;read_weapon_style();
  phase=OPENRAC_PLAY_MENU;level_now=2;
  constexpr uint32_t v=0x0021F240,gui=0x00700000,records=0x00720000,about=0x00730000,table=0x00239BA0,map=0x00139568,held=0x00139688,glyphs=0x00263EF0;
  std::vector<uint8_t> memory(ram+0x00100000,ram+0x00300000);
  put(0x001A8CFC,gui);constexpr uint32_t ids[]={0x67,0x68,0x69,0x6A,0x79,0x7A,0x7B,0x7C,0x7D,0x7E,0x7F};put(gui+0x8710+0x18,11);
  for(uint32_t i=0;i<11;++i){put(gui+0x8710+0x1C+8*i,ids[i]);put(gui+0x8710+0x20+8*i,records+32*i);put(records+32*i+12,float_bits(4e-4f));}
  const auto hidden=[&](uint32_t id){for(uint32_t i=0;i<11;++i)if(ids[i]==id)return get(records+32*i+12)==0;assert(false);return false;};
  const auto half=[&](uint32_t at,unsigned n){ram[at]=uint8_t(n);ram[at+1]=uint8_t(n>>8);};
  for(uint32_t i=0;i<0x760;i+=4)put(v+i,0);
  for(unsigned c=0;c<256;++c)put(glyphs+4*c,c>=' '?0x08000000u:0);
  std::strcpy(reinterpret_cast<char*>(ram+about),"Megacorp: If we make it, you buy it");
  ram[map+20]=40;ram[map+21]=41;put(table+0xE0*40+8,0x900);half(table+0xE0*40+0x88,50);half(table+0xE0*40+0x8E,8);put(table+0xE0*41+8,0x901);put(held+4*20,5);
  put(game_addr,5);put(v,1);put(v+8,1);put(v+0x3C,about);put(v+0x64,100);put(0x001A79F8,21230605);put(0x001A79FC,12);put(0x001AD230,float_bits(1.f));
  const auto texts=[&]{drawn_text.clear();overlay_callback(nullptr,&o);return drawn_text;};
  const auto says=[&](const char* t){const auto all=texts();std::string whole;for(const auto& x:all)whole+=x;return whole.find(t)!=std::string::npos;};
  const uint32_t fill=rgb_to_guest(weapon_palettes[2].classic_fill)|0x80000000u,lighter=rgb_to_guest(highlight_rgb())|0x80000000u;
  // One drawing of the game's: its texts in order, then its list's icons.
  const auto game=[&](std::initializer_list<int> looked){boxes.clear();icons.clear();limits.clear();for(const int id:looked)lookup_cb(id);if(get(v+0x50)<2)for(int i=0;i<3;++i)assert(version_colour_cb(i)==0xF0F0B0u+uint32_t(i));frame_cb(nullptr);};
  // Weapons: a weapon, its ammo, and ammo that is full.
  const auto item=[&](uint32_t i,uint32_t id,uint32_t ammo){put(v+0x140+24*i,id);put(v+0x144+24*i,ammo);};
  item(0,21,0);put(v+0x140+20,1);item(1,20,1);put(v+0x740,2);price_now=100000;
  frame_cb(nullptr);assert(shop.active&&hidden(0x67)&&hidden(0x68)&&hidden(0x69)&&hidden(0x6A)&&!hidden(0x79)&&snapshot.view==View::weapon_shop);
  version_colour_cb(0);assert(boxes.empty()); // the HUD's ammo icon, before the page's texts
  game({0x902,0x114E,0x1125,0x2D4F});
  assert(boxes.size()==4&&boxes[0].c==fill&&boxes[2].c==fill&&boxes[3].c==lighter&&boxes[3].l==231&&boxes[3].t==327&&boxes[3].r==283&&boxes[3].b==379);
  assert(snapshot.shop.name=="Mega Lancer"&&says("Mega Lancer")&&says("Cost:")&&says("100,000")&&says("Buy")&&says("Exit")&&says("Mega"));
  for(const int id:{0x902,0x114E,0x1125,0x2D4F,0x2DC9})assert(lookup_cb(id)!=int32_t(fake_blank));
  price_now=30000000;frame_cb(nullptr);assert(snapshot.shop.poor&&says("30,000,000")&&!says("Buy")&&says("Exit"));
  put(v+0x84,2);game({0x902,0x114E,0x1124});assert(lookup_cb(0x1128)==int32_t(fake_blank)&&says("afford")&&says("Back")&&!says("Yes"));
  price_now=100000;frame_cb(nullptr);assert(says("Purchase?")&&says("Yes")&&says("No"));put(v+0x84,0);
  // A custom weapon: its name is in a slot of OpenRAC's, which answers before any
  // hook sees the id. "Thank you" from the sale before is no name.
  words_now[0x2DCB]="THANK YOU";put(table+0xE0*41+8,0x7F10);put(v+0x140+20,0);
  {auto whole=a;whole.function=[](const char* name)->void*{return !strcmp(name,"Text_ById")?reinterpret_cast<void*>(&all_texts):!strcmp(name,"Vendor_Price")?reinterpret_cast<void*>(+[]()->int32_t{return price_now;}):nullptr;};
  const auto api_before=api;api=&whole;game({0x2DCB,0x114E,0x1125,0x2D4F});assert(snapshot.shop.name=="Shock Blaster"&&says("Shock Blaster"));api=api_before;}put(table+0xE0*41+8,0x901);put(v+0x140+20,1);
  put(v+0x80,1);frame_cb(nullptr);assert(snapshot.shop.name=="Spiderbot Glove-Ammo"&&snapshot.shop.price=="50");
  game({0x900,0x2DC9,0x114E,0x1125,0x2D4F});assert(snapshot.shop.name=="Spiderbot Glove-Ammo"&&says("Buy"));
  put(v+0x84,2);put(0x001B2248,3);frame_cb(nullptr);assert(snapshot.shop.counting&&says("How many?")&&says("3")&&says("150")&&says("Buy")&&says("Back"));put(v+0x84,0);
  put(held+4*20,8);game({0x900,0x2DC9,0x1126,0x2D4F});assert(snapshot.shop.maxed&&boxes.size()==4&&says("maxed out")&&!says("Cost")&&!says("Buy")&&says("Exit"));
  // A mod that answers every text itself: the game's dark fills come back.
  for(int i=0;i<8;++i)frame_cb(nullptr);assert(shop_boxes_missing&&!hidden(0x67)&&hidden(0x69));game({0x1126});assert(!shop_boxes_missing&&hidden(0x67));
  // The mods: both lines end where the game's do, its bolts show.
  put(v+0x80,0);put(v+0x50,1);put(v+0x140,1);put(v+0x144,21);put(v+0x148,1);put(v+0x740,1);
  frame_cb(nullptr);frame_cb(nullptr);assert(shop.active&&!hidden(0x67)&&!hidden(0x6A)&&hidden(0x79)&&hidden(0x7A)&&hidden(0x7B)&&snapshot.view==View::mod_shop);
  for(const bool turned:{false,true}){if(turned)game({0x901,0x910,0x114E,0x3262,0x1125,0x2D4F});else game({0x910,0x901,0x114E,0x3262,0x1125,0x2D4F});assert(snapshot.shop.name=="Lock On Mod for Plasma Coil");}
  assert(boxes.size()==5&&boxes[4].c==lighter&&boxes[4].l==229&&boxes[4].t==314&&boxes[4].r==285&&boxes[4].b==377);
  assert(snapshot.shop.cost=="Cost: 1 Platinum"&&snapshot.shop.got=="You've got: 7 Platinum"&&snapshot.shop.cost_bolt==256+64+4&&snapshot.shop.got_bolt==250+88+4&&!snapshot.shop.poor);
  assert(says("Lock On Mod for Plasma Coil")&&says("Cost: 1 Platinum")&&says("You've got: 7 Platinum")&&says("Buy"));
  put(v+0x84,2);platinum=0;frame_cb(nullptr);assert(snapshot.shop.poor&&says("afford")&&says("Yes"));platinum=7;frame_cb(nullptr);assert(says("Purchase?")&&says("No"));put(v+0x84,0);
  ram[0x001A7A80+21]=4;frame_cb(nullptr);assert(snapshot.shop.cost.empty()&&!says("Cost"));ram[0x001A7A80+21]=0;
  // The ship: its list asks for nothing, so the box and the icons over it are
  // drawn after it, at the price's label.
  put(v+0x50,2);put(v+0x80,1);put(v+0x740,3);
  for(uint32_t i=0;i<3;++i){put(v+0x140+28*i,i?4+i:0);put(v+0x144+28*i,10);put(v+0x154+28*i,about+0x100);put(v+0x158+28*i,0x3300+i);}
  std::strcpy(reinterpret_cast<char*>(ram+about+0x100),"Torpedo Launcher");put(0x0028E9F0,0x3300);put(0x0028E9F4,0x112233);put(0x0028E9F8,0);
  frame_cb(nullptr);frame_cb(nullptr);assert(shop.active&&!hidden(0x79)&&hidden(0x7C)&&hidden(0x7D)&&hidden(0x7E)&&hidden(0x7F)&&snapshot.view==View::ship_shop);
  game({0x1125,0x2D4F,0x3212,0x3213,0x318C});
  assert(boxes.size()==5&&boxes[0].c==fill&&boxes[4].c==lighter&&icons.size()==1&&icons[0].picture==105&&icons[0].x==235&&icons[0].y==332&&icons[0].w==40&&icons[0].h==40&&icons[0].left==((128u-15u)<<24|0xF0F0B0u)&&icons[0].right==((128u-12u)<<24|0xF0F0B0u));
  assert(limits.size()==2&&(limits[0]==std::array<int,4>{231,282,327,378})&&(limits[1]==std::array<int,4>{0,511,0,415}));
  assert(says("Torpedo Launcher")&&says("Cost (Raritanium):")&&says("10")&&says("12")&&says("Rotate")&&says("Ship")&&says("Buy")&&says("Exit"));
  // Moving: both icons over the box. A paint has its own colour under its frame.
  put(v+0x80,0);put(v+0x6C,uint32_t(-28));game({0x1125,0x2D4F,0x318C});
  assert(icons.size()==3&&icons[0].picture==101&&(icons[0].left&0xFFFFFF)==0x112233&&icons[1].picture==100&&icons[1].x==207&&icons[2].picture==105&&icons[2].x==263);put(v+0x6C,0);
  put(v+0x84,2);frame_cb(nullptr);assert(says("Purchase?")&&says("Yes")&&lookup_cb(0x1129)==int32_t(fake_blank));
  put(0x001A79FC,2);frame_cb(nullptr);assert(snapshot.shop.poor&&says("afford")&&says("Back")&&!says("No"));put(v+0x84,0);
  // Slim's Browse Customs can sell paints for bolts: paid from those, not the raritanium.
  words_now[0x318C]="Cost (\x0c" "Bolts\x08):";put(v+0x144,500);frame_cb(nullptr);assert(!snapshot.shop.poor&&says("Bolts")&&says("500"));
  {const auto bolts=get(0x001A79F8);put(0x001A79F8,499);frame_cb(nullptr);assert(snapshot.shop.poor);put(0x001A79F8,bolts);}words_now[0x318C]="Cost (Raritanium):";put(v+0x144,10);
  // Prompts a mod changed, Default with Classic, closing: the game's again.
  words_now[0x2D4F]="Exit";frame_cb(nullptr);assert(!shop.active&&!hidden(0x7C)&&!hidden(0x7E)&&texts().empty());words_now[0x2D4F]="\x12 Exit";
  frame_cb(nullptr);assert(hidden(0x7E));weapon_theme_pref=0;read_weapon_style();frame_cb(nullptr);assert(!shop.active&&!hidden(0x7E));
  weapon_theme_pref=2;read_weapon_style();frame_cb(nullptr);assert(hidden(0x7E));put(v,2);frame_cb(nullptr);assert(!shop.active&&!hidden(0x7C)&&!hidden(0x7E)&&!shop_view(snapshot.view));
  std::memcpy(ram+0x00100000,memory.data(),memory.size());
  put(game_addr,old_game);phase=old_phase;level_now=old_level;extra_lookup=old_extra;a.function_at=old_function_at;a.function=old_function;a.relocate_level_data=old_level_data;assert(stack_depth==0);a.stack_push=nullptr;a.stack_pop=nullptr;
  weapon_theme_pref=old_theme;read_weapon_style();weapon_theme_index=old_index;pause_theme=old_pause;overlay_typeface=old_face;
  page_visible=old_visible;custom_renderer=old_custom;transparency_test=old_transparent;native_font_test=old_font;
 }
 // The HUD in play (0.3.3-dev.9): the game's own widgets, on each disc.
 hud_pref=true;
 for(const int which:{0,1,2}){
  const auto old_gui=get(0x001A8CFC),old_game=get(game_addr);const auto old_phase=phase;const auto old_level=level_now;const auto old_theme=weapon_theme_pref;const auto old_pause=pause_theme;const auto old_face=overlay_typeface;
  const bool old_custom=custom_renderer,old_font=native_font_test,old_hd=hd_pref;const auto old_disc=disc;const bool old_pal=pal_disc;const auto old_gui2=get(0x001A8DAC),old_gui3=get(0x001A8D04);
  custom_renderer=true;native_font_test=false;weapon_theme_pref=2;pause_theme=PauseTheme::original;overlay_typeface=1;hd_pref=false;read_weapon_style();
  pal_disc=which==1;disc=which==1?&pal::layout:which==2?&ntsc2::layout:&ntsc_layout;
  phase=OPENRAC_PLAY_PLAYING;level_now=2;
  constexpr uint32_t gui=0x00800000,records=0x00850000,pool=0x00860000;const auto& at=hud_places();
  put(relocate(0x001A8CFC),gui);
  const uint32_t ids[]={1,2,3,4,5,17,18,19,20,21,22,24,25,26,27,178,179};put(gui+0x8710+0x18,std::size(ids));
  for(uint32_t i=0;i<std::size(ids);++i){put(gui+0x8710+0x1C+8*i,ids[i]);put(gui+0x8710+0x20+8*i,records+32*i);put(records+32*i+12,float_bits(4e-4f));}
  const auto sprite_gone=[&](uint32_t i){return get(records+32*i+12)==0;};
  uint32_t cells=0;
  const auto cell=[&](std::initializer_list<uint32_t> v){const auto c=pool+16*cells++;uint32_t i=0;for(auto x:v)put(c+4*i++,x);return c;};
  const auto widget=[&](uint32_t w,float size,uint32_t colour){put(w,cell({0,0}));put(w+4,cell({float_bits(size),float_bits(size)}));put(w+0xC,cell({colour,colour}));put(w+0x10,cell({float_bits(1.f)}));};
  const uint32_t ammo=gui+at.hud,bolts_label=gui+at.bolt_label,meter=gui+at.meter;
  for(uint32_t i=gui+0x36F28;i<gui+0x3FB00;i+=4)put(i,0);
  widget(ammo+0x4C,1,0x55F0C070);widget(ammo+0x98,1,0x80001EFF);put(ammo+0x98+0x38,cell({float_bits(15.f)}));
  widget(ammo+0x100,.9f,0x80F0F0F0);put(ammo+0x100+0x40,ammo+0xE4);std::strcpy(reinterpret_cast<char*>(ram+ammo+0xE4),"8/8");
  widget(gui+at.weapon_icon,32,0x60F0F0B0);put(gui+at.weapon_icon+0x34,cell({float_bits(float(0x7001)),0}));
  widget(gui+at.bolt_frame,1,0x55F0C070);widget(bolts_label,.9f,0x80F0F0F0);put(bolts_label+0x40,gui+at.bolt_text);std::strcpy(reinterpret_cast<char*>(ram+gui+at.bolt_text),"21230605");
  widget(gui+at.bolt_icon,32,0x60F0F0B0);put(gui+at.bolt_icon+0x34,cell({float_bits(float(0x7567)),0}));
  put(meter,19);put(meter+4,20);put(meter+0xC,1);widget(meter+0xA8,1,0x55F0C070);widget(meter+0xF4,3,0x8049C1FF);put(meter+0xF4+0x3C,146);put(get(meter+0xF4+4),float_bits(73.f));put(get(meter+0xF4+0xC)+4,0x80001EFF);put(meter+0x1C8,cell({0x80F0F0F0}));
  const uint32_t times=relocate(0x001AE4C0)+0x248,change=0x001A8E00,rows=0x001B1928,factor=relocate(0x001A7A32);
  const auto old_factor=ram[factor];const std::array<uint32_t,2> old_words{{get(times),get(change)}};
  put(times,0x00642578);ram[factor]=5;if(!which){std::strcpy(reinterpret_cast<char*>(ram+change),"%d");for(uint32_t i=0;i<8;++i)put(rows+4*i,0);put(rows,uint32_t(-250));put(rows+4,3);put(rows+12,2u<<16);}
  std::vector<uint8_t> untouched(ram+gui,ram+0x00870000);const auto same=[&]{return !std::memcmp(ram+gui,untouched.data(),untouched.size())&&get(times)==0x00642578u&&(which||get(change)==0x00006425u);};
  // A picture for the weapon's icon; the bolt's is the game's until it has one.
  const int slot=weapon_icon_slots+3,other=weapon_icon_slots+4;const auto keep_images=hd_weapon_images;const auto keep_ids=hd_weapon_ids;const auto keep_frames=hd_icon_frames;hd_weapon_images.fill(-1);
  const auto give=[&](int i,unsigned id,int image){hd_weapon_images[size_t(i)]=image;hd_weapon_ids[size_t(i)]=id;hd_icon_frames[size_t(i)]=0;};give(slot,0x7001,9001);
  hd_pref=true;
  static std::vector<int> used;static std::vector<std::array<float,4>> places;
  openrac_overlay ho=o;ho.aspect=16.f/9.f;ho.image_quad=[](void*,int image,const float* q,const float*,uint32_t c){assert(q[2]>=q[0]&&q[5]>=q[1]);if(c&255u){used.push_back(image);places.push_back({q[0],q[1],q[2],q[5]});}};
  const auto play=[&](uint32_t ph,uint32_t layer){used.clear();places.clear();ho.phase=ph;ho.layer=layer;draw_hud(&ho);return used.size();};
  const auto times_used=[&](int image){return std::count(used.begin(),used.end(),image);};
  const auto tick=[&](bool game_draws=true){if(game_draws)put(gui+at.drawn,0);sync_hud();};
  // Hidden at once, drawn once the game has drawn its own.
  assert(hud_art_ready());tick();assert(!hud_now.shown&&!play(OPENRAC_OVERLAY_PLAYING,1));
  for(uint32_t i=0;i<15;++i)assert(sprite_gone(i));assert(sprite_gone(15)==!which&&sprite_gone(16)==!which);
  tick();assert(hud_now.shown&&hud_now.health==19&&hud_now.most==20&&hud_now.multiplier==5&&hud_now.ammo.text=="8/8"&&hud_now.bolts.text=="21,230,605"&&std::abs(hud_now.ammo_xp-.5f)<.01f&&std::abs(hud_now.xp-.5f)<.01f&&hud_now.low==0);
  assert(hud_now.popups[0].alpha==(which?0.f:1.f)&&(which||hud_now.popups[0].value==-250));
  assert(get(get(ammo+0x100+4))==0&&get(get(bolts_label+4))==0&&get(get(meter+0xF4+4)+4)==0&&get(get(meter+0xF4+4))==float_bits(73.f)&&(get(times)&255u)==0);
  assert(get(get(gui+at.weapon_icon+4))==0&&get(get(gui+at.bolt_icon+4))==float_bits(32.f)&&hud_now.bolts.game_icon&&!hud_now.ammo.game_icon);
  // In play under the game's 2D, in a vendor over it, never both.
  assert(!play(OPENRAC_OVERLAY_PLAYING,0)&&!play(OPENRAC_OVERLAY_MENU,1));
  assert(play(OPENRAC_OVERLAY_MENU,0)&&times_used(hud_art.side[0])==6);
  // Over the vendor the game's own bolt (482.75 across) is left open, and only there.
  const auto covered=[&]{for(size_t i=0;i<used.size();++i)if(used[i]==hud_art.side[0]&&places[i][0]<483&&places[i][2]>482)return true;return false;};
  assert(!covered());
  assert(play(OPENRAC_OVERLAY_PLAYING,1)&&covered()&&times_used(hud_art.side[0])==6&&times_used(9001)==1&&times_used(hud_art.ring)==20&&times_used(hud_art.meter[0][0])==1&&times_used(hud_art.popup[2])==(which?0:3));
  for(const auto& q:places)assert(q[0]>=-1&&q[1]>=0&&q[2]<=513&&q[3]<=80);
  // The bolt's picture arrives, then the weapon changes to one without.
  give(other,0x7567,9002);tick();assert(!hud_now.bolts.game_icon&&get(get(gui+at.bolt_icon+4))==0&&play(OPENRAC_OVERLAY_PLAYING,1)&&times_used(9002)==1);
  put(get(gui+at.weapon_icon+0x34),float_bits(float(0x7002)));tick();assert(hud_now.ammo.game_icon&&get(get(gui+at.weapon_icon+4))==float_bits(32.f));
  put(get(gui+at.weapon_icon+0x34),float_bits(float(0x7001)));tick();assert(!hud_now.ammo.game_icon&&get(get(gui+at.weapon_icon+4)+4)==0);
  // No weapon in the hand: no icon, and it comes back.
  put(get(gui+at.weapon_icon+0x10),0);tick();assert(hud_now.ammo.icon<0&&!hud_now.ammo.game_icon);tick();put(get(gui+at.weapon_icon+0x10),float_bits(1.f));tick();assert(hud_now.ammo.icon==slot);
  // Bigger health panels, fading, little ammo.
  for(const int most:{24,40,44,80}){put(meter+4,uint32_t(most));tick();assert(play(OPENRAC_OVERLAY_PLAYING,1)&&times_used(hud_art.ring)==most&&times_used(hud_art.meter[most>40?2:1][0])==1);}
  put(get(ammo+0x4C+0xC),0x2AF0C070);tick();assert(hud_now.ammo.alpha>.4f&&hud_now.ammo.alpha<.6f);
  put(get(ammo+0x4C+0xC),0x00F0C070);put(get(meter+0xA8+0xC),0);tick();assert(play(OPENRAC_OVERLAY_PLAYING,1)&&!times_used(9001)&&!times_used(hud_art.ring)&&times_used(hud_art.side[0])==3);
  put(get(ammo+0x4C+0xC),0x55F0C070);put(get(meter+0xA8+0xC),0x55F0C070);put(gui+at.low_ammo+0x28,1);tick();assert(hud_now.low==1.f);put(gui+at.low_ammo+0x28,0);
  // The game does not draw it (a scene, the pause menu): nothing of Native+'s either.
  tick(false);assert(!hud_now.shown&&!play(OPENRAC_OVERLAY_SCENE,1)&&sprite_gone(0));tick();assert(hud_now.shown);
  phase=OPENRAC_PLAY_LOADING;tick();assert(!hud_now.shown);phase=OPENRAC_PLAY_PLAYING;tick();assert(hud_now.shown);
  // The next level has the game's texts elsewhere, and other values in the old
  // places (the Weapons grid's origin): those are left alone.
  {static uint32_t text_at=0;text_at=times-0x248;const auto old_relocate=a.relocate_data;
   const std::array<uint32_t,2> keep{{get(times-0x40),get(change+0x40)}};
   phase=OPENRAC_PLAY_LOADING;tick();
   a.relocate_data=[](uint32_t addr){return addr==text_at?addr-0x40u:addr==0x001A8E00u?addr+0x40u:addr;};
   put(times,34);put(times-0x40,0x00642578);if(!which){put(change,35);put(change+0x40,0x00006425);}
   phase=OPENRAC_PLAY_PLAYING;tick();tick();
   assert(hud_now.shown&&hud_now.multiplier==5&&get(times)==34&&(get(times-0x40)&255u)==0);
   assert(which||(get(change)==35&&(get(change+0x40)&255u)==0&&hud_now.popups[0].value==-250));
   leave_hud();assert(get(times)==34&&get(times-0x40)==0x00642578u&&(which||(get(change)==35&&get(change+0x40)==0x00006425u)));
   a.relocate_data=old_relocate;put(times,0x00642578);put(times-0x40,keep[0]);if(!which)put(change,0x00006425);put(change+0x40,keep[1]);
   tick();tick();assert(hud_now.shown);}
  // Centred, both panels stand in the middle 4:3 picture.
  hud_edges_pref=false;tick();play(OPENRAC_OVERLAY_PLAYING,1);for(const auto& q:places)assert(q[0]>=64&&q[2]<=448);hud_edges_pref=true;
  // Off, or Default with Classic: every value is the game's again.
  put(get(gui+at.weapon_icon+0x34),float_bits(float(0x7001)));put(meter+4,20);
  hud_pref=false;sync_hud();put(gui+at.drawn,0);assert(!hud_now.shown&&same());hud_pref=true;
  tick();tick();assert(hud_now.shown&&!same());weapon_theme_pref=0;read_weapon_style();sync_hud();assert(!hud_now.shown&&same());
  weapon_theme_pref=2;read_weapon_style();tick();tick();assert(hud_now.shown);leave_hud();assert(same());
  // The ship shop has plates of its own where the two stand, and the game shows neither.
  {const auto shop_mode=relocate(vendor_state_at)+0x50;const auto old_mode=get(shop_mode);tick();tick();phase=OPENRAC_PLAY_MENU;put(relocate(0x001A8BB0),5);put(shop_mode,2);tick();assert(!hud_now.shown);put(shop_mode,1);tick();assert(hud_now.shown);put(shop_mode,old_mode);put(relocate(0x001A8BB0),0);phase=OPENRAC_PLAY_PLAYING;leave_hud();assert(same());}
  // A sprite missing leaves the whole HUD the game's.
  put(gui+0x8710+0x1C,999);std::memcpy(untouched.data(),ram+gui,untouched.size());tick();assert(!hud_now.shown&&same());
  hd_weapon_images=keep_images;hd_weapon_ids=keep_ids;hd_icon_frames=keep_frames;put(times,old_words[0]);put(change,old_words[1]);ram[factor]=old_factor;
  put(0x001A8CFC,old_gui);put(0x001A8DAC,old_gui2);put(0x001A8D04,old_gui3);put(game_addr,old_game);phase=old_phase;level_now=old_level;weapon_theme_pref=old_theme;pause_theme=old_pause;overlay_typeface=old_face;
  custom_renderer=old_custom;native_font_test=old_font;hd_pref=old_hd;disc=old_disc;pal_disc=old_pal;read_weapon_style();
 }
 openrac_mod_unload();
 assert(live_images.empty());
 // An older OpenRAC only knows the pause menu.
 assert(pages_opened==17);
 // Slim fills two boxes with the theme's colour (512 x 416): they hold their
 // openings whole, and nothing of them shows anywhere else.
 {const auto m=vendor_shell::station();constexpr int n=classic_weapons::samples;
  const std::pair<std::array<float,4>,vendor_shell::Window> boxes[]={{{9.2f,323.f,503.2f,390.8f},vendor_shell::station_strip},{{168.6f,106.1f,349.9f,232.6f},vendor_shell::station_model}};
  for(const auto& [b,w]:boxes){
   const float l=b[0]*1.5f,t=b[1]*672/416,r=b[2]*1.5f,e=b[3]*672/416;assert(l<w.l&&t<w.t&&r>w.r&&e>w.b);
   int open=0;for(int y=int(t*n);y<=int(e*n);++y)for(int x=int(l*n);x<=int(r*n);++x)if(m.ink[size_t(y)*m.w*n+size_t(x)]==classic_weapons::clear){++open;const float cx=(x+.5f)/n,cy=(y+.5f)/n;assert(cx>w.l&&cx<w.r&&cy>w.t&&cy<w.b);}
   assert(open>1000);}}
 // The window pictures made ahead are the ones the page would draw itself.
 {start_window_art();window_thread.thread.join();assert(window_art->sets.size()==std::size(window_sets));
  for(const auto& set:window_art->sets){WindowLayers own;assert(draw_window(set.first,own));for(size_t i=0;i<4;++i){size_t n=0;assert(own[i].size()==(*set.second)[i].size());for(size_t k=0;k<own[i].size();++k){assert(own[i][k].count==(*set.second)[i][k].count&&own[i][k].pixel==(*set.second)[i][k].pixel);n+=own[i][k].count;}assert(n==size_t(gadget_shell::w)*gadget_shell::h);}}
  stop_window_art();}
 refuse_title=true;assert(openrac_mod_load(&a,&m)==0&&!title_overlay&&overlay_registered);openrac_mod_unload();refuse_title=false;
 munmap(ram,0x100000000ULL);
 // PAL draws the same pages shorter; the pointer goes back the same way.
 assert(pal_pointer(.5f)==.5f);
 pal_disc=true;disc=&pal::layout;
 assert(std::abs(pal_down(0.f)-1.3f)<.01f&&std::abs(pal_down(448.f)-414.7f)<.1f);
 assert(std::abs(pal_pointer(pal_down(300.f)/448.f)*448.f-300.f)<.01f);
 // Proto's pages are Default's, so PAL's height too; only its pause menu is not.
 assert(pal_height(View::pause_root,true,false)&&!pal_height(View::pause_root,true,true)&&pal_height(View::options,true,true));
 assert(!pal_height(View::options,false,false)&&pal_height(View::weapons,false,false)&&pal_height(View::shell_save,false,false));
 {
  static std::vector<std::array<float,4>> drawn;
  openrac_overlay o{};o.size=sizeof o;o.rect=[](void*,float x,float y,float w,float h,uint32_t){drawn.push_back({x,y,w,h});};
  o.text=[](void*,float x,float y,float h,uint32_t,const char*){drawn.push_back({x,y,h,h});};
  const auto page=pal_page_overlay(&o);
  page.rect(nullptr,10,100,20,50,0);page.text(nullptr,10,100,20,0,"x");
  assert(drawn.size()==2&&std::abs(drawn[0][1]-pal_down(100))<.01f&&std::abs(drawn[0][1]+drawn[0][3]-pal_down(150))<.01f);
  assert(drawn[1][2]==20.f&&std::abs(drawn[1][1]+10.f-pal_down(110))<.01f);
  assert(!page.image_quad);
  // OpenRAC searches every function of the game for a name it does not have,
  // and the other discs have none of the v1.01 names: never ask there.
  static int asked=0;
  openrac_api counting=*api;counting.function=[](const char*)->void*{++asked;return nullptr;};
  const auto* const host=api;api=&counting;
  assert(!level_function(0x00300000,1,"func_002CC6B0")&&!native_function(0x00300000,0x002CE818u,"func_002CD878")&&asked==0);
  pal_disc=false;disc=&ntsc2::layout;
  assert(!level_function(0x00300000,1,"func_002CC6B0")&&!native_function(0x00300000,0x002CE830u,"func_002CD878")&&asked==0);
  // USA v2.00: v1.01's height and rows, its own places and texts.
  assert(hud_lines()==416.f&&pal_pointer(.5f)==.5f&&option_rows()==10u&&disc_text(0x2D4F)==0x2BE5&&disc_text(0xB44)==0xB44);
  assert(guest_address(menu_object(0x00500000u,0x39590u)+0x4FCu)==0x00500000u+0x39620u+0x4C4u&&guest_address(menu_object(0x00500000u,0x39590u)+0x2E8u)==0);
  assert(native_options_page(1)==0x00285740u);
  disc=&ntsc_layout;assert(!native_function(0x00300000,0x002CD878u,"func_002CD878")&&asked==1);
  api=host;
 }
 pal_disc=false;disc=&ntsc_layout;
 std::cout<<"Mock menu integration tests passed\n";
}
