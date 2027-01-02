// Test-only subset of SDK 1.42.0 declarations, with the menu rows and mod
// settings of interface 1.43 at the end. NOT binary ABI-compatible.
#pragma once
#include <stdint.h>
#define OPENRAC_MOD_EXPORT
#define OPENRAC_MOD_DEFINE(i,v)
#define OPENRAC_HOOK_OK 0
#define OPENRAC_LOG_WARN 2
#define OPENRAC_LOG_INFO 1
#define OPENRAC_UI_OPTIONS "options"
#define OPENRAC_PAD_UP 0x0010u
#define OPENRAC_PAD_LEFT 0x0080u
#define OPENRAC_PAD_RIGHT 0x0020u
#define OPENRAC_PAD_DOWN 0x0040u
#define OPENRAC_PAD_CROSS 0x4000u
#define OPENRAC_PAD_L1 0x0400u
#define OPENRAC_PAD_R1 0x0800u
#define OPENRAC_PAD_TRIANGLE 0x1000u
#define OPENRAC_BUTTONS_PLAYSTATION 1
#define OPENRAC_BUTTONS_LETTERS 2
#define OPENRAC_BUTTONS_KEYS 3
#define OPENRAC_UI_CROSS "\x10"
#define OPENRAC_UI_L1 "\x14"
#define OPENRAC_UI_R1 "\x15"
#define OPENRAC_UI_TRIANGLE "\x12"
#define OPENRAC_PAD_CIRCLE 0x2000u
#define OPENRAC_UI_CIRCLE "\x11"
#define OPENRAC_UI_BUTTON 0u
#define OPENRAC_UI_CHOICE 1u
#define OPENRAC_UI_TEXT 2u
#define OPENRAC_UI_OWN_BACK 1u
#define OPENRAC_UI_SHOW 0u
#define OPENRAC_UI_FRAME 1u
#define OPENRAC_UI_HIDE 6u
#define OPENRAC_OVERLAY_PLAYING 1u
#define OPENRAC_OVERLAY_MENU 2u
#define OPENRAC_OVERLAY_SCENE 4u
#define OPENRAC_OVERLAY_TITLE 16u
#define OPENRAC_PAD_START 0x0008u
#define OPENRAC_OVERLAY_UNDER_HUD 8u
#define OPENRAC_OVERLAY_LAYER_TOP 0u
#define OPENRAC_OVERLAY_LAYER_UNDER_HUD 1u
#define OPENRAC_OVERLAY_BLEND_ALPHA 0u
#define OPENRAC_OVERLAY_BLEND_ADD 1u
#define OPENRAC_OVERLAY_BLEND_SUBTRACT 2u
#define OPENRAC_PLAY_FRONT_END 1
#define OPENRAC_PLAY_LOADING 2
#define OPENRAC_PLAY_PLAYING 3
#define OPENRAC_PLAY_SCENE 4
#define OPENRAC_PLAY_MENU 5
#define OPENRAC_UI_CHOOSE 2u
#define OPENRAC_UI_CHANGE 3u
#define OPENRAC_UI_BACK 4u
#define OPENRAC_UI_ANSWER 5u
#define OPENRAC_UI_GO_BACK -1
#define OPENRAC_MOUSE_LEFT 1u
struct openrac_input {uint32_t size,tick; uint32_t mouse_held,mouse_pressed; float mouse_dx,mouse_dy,wheel_x,wheel_y; uint8_t focused,captured,overlay,reserved;float pointer_x,pointer_y;uint8_t pointer_inside;};
struct openrac_mod {};
struct openrac_mod_entry {uint32_t size; const char *id,*name,*version; int32_t party,settings;};
struct openrac_mod_setting {uint32_t size; const char *key,*name,*value,*shown; int32_t party,is_default;};
struct openrac_ui_item {uint32_t kind,flags; const char* label; const char* const* choices; uint32_t choice_count,choice;};
struct openrac_ui_content {uint32_t size; const char* title; const openrac_ui_item* items; uint32_t item_count; const char* const* footer; uint32_t footer_count;};
struct openrac_ui_event {uint32_t size,kind; int32_t item,value; uint32_t tag; int32_t cursor;};
using openrac_ui_fn = void(*)(void*,int,const openrac_ui_event*);
#ifndef OPENRAC_OK
#define OPENRAC_OK 0
#endif
struct openrac_service {uint32_t size,version,table_size,reserved; const void* table; const char* provider;};
struct openrac_play_status {uint32_t size; int32_t phase,level,levels;uint32_t loads;};
#define OPENRAC_OVERLAY_IMAGE_SMOOTH 1u
struct openrac_overlay_image {uint32_t size; int32_t width,height; const uint8_t* rgba; uint32_t flags;};
struct openrac_overlay {uint32_t size;void* context;void(*rect)(void*,float,float,float,float,uint32_t);void(*text)(void*,float,float,float,uint32_t,const char*);float(*text_width)(void*,float,const char*);uint32_t phase; int(*set_blend)(void*,uint32_t); void(*image_quad)(void*,int,const float*,const float*,uint32_t); float aspect;uint32_t layer;};
using openrac_overlay_fn=void(*)(void*,const openrac_overlay*);
#define OPENRAC_MENU_PAGES 1u
#define OPENRAC_MENU_SAVE_MARKS 2u
#define OPENRAC_MENU_ROW_BUTTON 0
#define OPENRAC_MENU_ROW_CHOICE 1
#define OPENRAC_MENU_ROW_TEXT 2
#define OPENRAC_MENU_ROW_SELECTED 1u
#define OPENRAC_MENU_ROW_DISABLED 2u
#define OPENRAC_MENU_ROW_PLACED 4u
#define OPENRAC_SETTING_BOOL 0
#define OPENRAC_SETTING_INT 1
#define OPENRAC_SETTING_FLOAT 2
#define OPENRAC_SETTING_CHOICE 3
#define OPENRAC_SETTING_STRING 4
#define OPENRAC_SETTING_KEYBIND 5
#define OPENRAC_SETTING_HAS_MINIMUM 1u
#define OPENRAC_SETTING_HAS_MAXIMUM 2u
#define OPENRAC_SETTING_HAS_STEP 4u
#define OPENRAC_SETTING_LOCKED 8u
#define OPENRAC_SETTING_LIVE 16u
#define OPENRAC_SETTING_OTHER_GAME 32u
#define OPENRAC_UI_PAUSE_LIST_ITEMS_MAX 8
struct openrac_ui_pause_item_info {uint32_t size;int32_t mod;const char* label;};
struct openrac_menu_view {uint32_t size;int32_t rows,total,first;const char *title,*question;};
struct openrac_menu_row {uint32_t size,kind,flags;int32_t item;const char *label,*value;float x,y,width,height;};
struct openrac_mod_setting_info {uint32_t size,type,flags,choices;double minimum,maximum,step;uint32_t max_length,binds;const char *fallback,*description,*section;};
struct openrac_api {uint16_t api_minor; const char* game; const char* version; uint8_t* memory; uint32_t(*relocate_data)(uint32_t); uint32_t(*relocate_level_data)(int,uint32_t); void*(*hook_entry)(const char*,const char*); void*(*function_at)(uint32_t); int(*on_frame)(openrac_mod*,void(*)(void*),void*);
const char*(*setting_string)(openrac_mod*,const char*); int(*setting_set_string)(openrac_mod*,const char*,const char*);
void(*log)(openrac_mod*,int,const char*); void(*fail)(openrac_mod*,const char*); int64_t(*setting_int)(openrac_mod*,const char*); int(*setting_set_int)(openrac_mod*,const char*,int64_t); int(*setting_bool)(openrac_mod*,const char*); int(*setting_set_bool)(openrac_mod*,const char*,int);
int(*mod_count)(); int(*mod_entry)(int,openrac_mod_entry*); int(*mod_setting)(int,int,openrac_mod_setting*);
int(*ui_page)(openrac_mod*,uint32_t,openrac_ui_fn,void*); int(*ui_main_item)(openrac_mod*,const char*,const char*,int); int(*ui_pause_item)(openrac_mod*,const char*,int); int(*ui_set)(openrac_mod*,int,const openrac_ui_content*); int(*ui_cursor)(openrac_mod*,int,int); int(*ui_open)(openrac_mod*,int); int(*ui_confirm)(openrac_mod*,int,const char*,uint32_t);
int(*hud_hide)(openrac_mod*,int); int(*overlay_image_create)(openrac_mod*,const openrac_overlay_image*); int(*overlay_image_destroy)(openrac_mod*,int); void*(*function)(const char*); int(*on_mods_loaded)(openrac_mod*,void(*)(void*),void*);
const openrac_input*(*input)();
int(*on_pad)(openrac_mod*,void(*)(void*,int,uint8_t*,int),void*);
int(*button_label)(openrac_mod*,uint32_t,char*,uint32_t);
int(*hook)(openrac_mod*,const char*,const char*,void*,void**); uint32_t(*guest_text)(openrac_mod*,const char*); uint32_t(*stack_push)(uint32_t,uint32_t*); void(*stack_pop)(uint32_t);
int(*on_settings)(openrac_mod*,void(*)(void*),void*);
const char*(*data_dir)(openrac_mod*);
int(*game_data_dir)(openrac_mod*,const char*,char*,uint32_t);
int(*service_find)(openrac_mod*,const char*,uint32_t,openrac_service*);
int(*play_status)(openrac_play_status*); int(*on_overlay_phases)(openrac_mod*,openrac_overlay_fn,void*,uint32_t);
uint32_t size;
int(*mod_setting_info)(openrac_mod*,int,int,openrac_mod_setting_info*); int(*mod_setting_choice)(openrac_mod*,int,int,int,const char**,const char**); int(*mod_setting_set)(openrac_mod*,int,const char*,const char*);
int(*menu_view)(openrac_mod*,int,openrac_menu_view*); int(*menu_row)(openrac_mod*,int,int,openrac_menu_row*); int(*menu_rows_take)(openrac_mod*,uint32_t);
int(*ui_pause_list_take)(openrac_mod*,int); int(*ui_pause_item_info)(openrac_mod*,int,openrac_ui_pause_item_info*); int(*ui_pause_item_open)(openrac_mod*,int);
};
