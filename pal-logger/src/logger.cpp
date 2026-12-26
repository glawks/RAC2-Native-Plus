// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// Read-only logger of the PAL pause menus, for the Native+ port. See README.md.
#include <openrac/openrac_mod.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr char id[]="native-plus-pal-logger", version[]="0.1.0";
const openrac_api* api=nullptr;
openrac_mod* self=nullptr;
std::FILE* file=nullptr;
size_t written=0;
constexpr size_t file_limit=24u*1024u*1024u;

// PAL executable addresses (v1.01's 001F2840, 001A8BB0, 001A8CFC).
constexpr uint32_t pause_state=0x001F2840u, game_state=0x001A8C60u, gui_pointer=0x001A8DACu;
// Shared settings and unlock bytes, the same place in every program.
constexpr uint32_t shared_begin=0x001A7A80u, shared_end=0x001A7D00u;

struct Object{const char* name;uint32_t at;};
// The front end's objects; each ends where the next begins.
constexpr Object objects[]={
    {"page_menu",0x39160},{"item_grid",0x39620},{"selection_menu",0x39BA0},{"grid_menu",0x3A0B0},
    {"radial_menu",0x3A570},{"list_screen",0x3B030},{"mission_screen",0x3B4C8},{"map_screen",0x3B7A8},
    {"info_panel",0x3BB08},{"tab_menu",0x3C210},{"item_menu",0x3C530},{"simple_page",0x3C898},
    {"small_grid",0x3CBD0},{"entry_list",0x3CDF8},{"popup",0x3CF50},{"two_toggle",0x3D288},
    {"four_option",0x3D568},{"prompt_menu",0x3D848},{"audio_menu",0x3DB28},{"single_toggle_a",0x3DE98},
    {"screen_adjust",0x3E178},{"onoff_menu",0x3E458},{"attach_list",0x3E738},{"list_menu",0x3E810},
    {"small_list",0x3EA78},{"single_toggle_c",0x3EC00},{"single_toggle_d",0x3EEE0},{"single_toggle_e",0x3F1C0},
    {"list_page",0x3F4A0},{"title_screen",0x3F860},{"end",0x3FBC8}};
constexpr uint32_t block_begin=objects[0].at, block_end=objects[std::size(objects)-1].at;
constexpr uint32_t sprite_table=0x8710u;

constexpr uint32_t ram_end=0x02000000u, statics_begin=0xE0200000u, statics_end=0xE0600000u;
bool readable(uint32_t a,size_t n){
    if(!api||!api->memory||(a&3u))return false;
    return (a>=0x10000u&&a<ram_end&&n<=ram_end-a)||(a>=statics_begin&&a<statics_end&&n<=statics_end-a);
}
uint32_t word(uint32_t a){uint32_t v=0;if(readable(a,4))std::memcpy(&v,api->memory+a,4);return v;}

void put(const std::string& line){
    if(!file||written>=file_limit)return;
    std::fwrite(line.data(),1,line.size(),file);std::fputc('\n',file);written+=line.size()+1;
    if(written>=file_limit)std::fputs("LOG FULL\n",file);
}
std::string hex(uint32_t v,int digits=8){char b[16];std::snprintf(b,sizeof b,"%0*X",digits,unsigned(v));return b;}
std::string dec(long long v){return std::to_string(v);}

// Rows of eight words; rows of zeros are left out.
void dump(uint32_t base,uint32_t begin,uint32_t end){
    for(uint32_t at=begin;at<end;at+=32){
        std::string row="  +"+hex(at,5)+":";bool any=false;
        for(uint32_t i=0;i<32&&at+i<end;i+=4){const auto v=word(base+at+i);any|=v!=0;row+=" "+hex(v);}
        if(any)put(row);
    }
}
std::string text_at(uint32_t a){
    std::string s;
    for(unsigned i=0;i<200;++i,++a){
        if(!readable(a&~3u,4))return s+"<bad>";
        const unsigned char c=api->memory[a];
        if(!c)return s;
        if(c>=32&&c<127&&c!='\\')s+=char(c);else s+="\\x"+hex(c,2);
    }
    return s+"...";
}

// Texts the game asked for since the last frame's write; the hook only looks.
using TextLookup=int32_t(*)(int32_t);
TextLookup original_text=nullptr;
std::vector<std::pair<int32_t,uint32_t>> asked;
bool collect=false;
int32_t text_lookup(int32_t text){
    const int32_t at=original_text(text);
    if(collect&&asked.size()<4096)asked.emplace_back(text,uint32_t(at));
    return at;
}

struct Page{
    uint32_t loads=0,source=0;int level=-1;unsigned steady=0;bool open=false;
    std::vector<uint32_t> last;std::map<uint32_t,unsigned> changes;std::set<int32_t> texts;
};
Page page;
std::string waiting;
std::set<std::pair<int,uint32_t>> dumped;
std::set<std::pair<int,uint32_t>> followed;

void note(const std::string& s){if(s!=waiting){waiting=s;put("STATE "+s);if(file)std::fflush(file);}}

std::vector<uint32_t> block(uint32_t gui){
    std::vector<uint32_t> v((block_end-block_begin)/4);
    std::memcpy(v.data(),api->memory+gui+block_begin,v.size()*4);return v;
}
std::string field(uint32_t at){
    const Object* o=objects;
    for(const auto& x:objects)if(x.at<=at)o=&x;
    return std::string(o->name)+"+"+hex(at-o->at,3);
}
void write_page(uint32_t gui){
    put("");put("PAGE level="+dec(page.level)+" loads="+dec(page.loads)+" source="+hex(page.source)+" gui="+hex(gui)+
        " game_state="+dec(word(api->relocate_data(game_state))));
    if(!dumped.insert({page.level,page.source}).second){put("  seen before on this level: changes only");return;}
    const auto state=api->relocate_data(pause_state);
    put(" pause state "+hex(state));dump(state,0,0x120);
    put(" page record");dump(page.source,0,0x130);
    std::set<uint32_t> widgets;
    for(uint32_t slot=0;slot<17;++slot){
        const auto w=word(page.source+0xEC+4*slot);
        if(!readable(w,0x80)||!widgets.insert(w).second)continue;
        const auto u=word(w),d=word(w+4);
        put(" widget slot="+dec(slot)+" at="+hex(w)+" update="+hex(u)+" draw="+hex(d));
        dump(w,0,0x80);
    }
    for(size_t i=0;i+1<std::size(objects);++i){
        put(std::string(" object ")+objects[i].name+" gui+"+hex(objects[i].at,5)+" at="+hex(gui+objects[i].at));
        dump(gui+objects[i].at,0,objects[i+1].at-objects[i].at);
    }
    const auto count=word(gui+sprite_table+0x18);
    put(" sprites count="+dec(count));
    dump(gui+sprite_table,0,0x1C+8*std::min(count,512u));
    put(" shared bytes "+hex(shared_begin));dump(shared_begin,0,shared_end-shared_begin);
    // Tables the objects point at (menu rows, cells), once per level load.
    unsigned tables=0;
    for(uint32_t at=block_begin;at<block_end&&tables<160;at+=4){
        const auto p=word(gui+at);
        if(p<0x00100000u||(p>=gui&&p<gui+block_end)||!readable(p,0x100)||!followed.insert({int(page.loads),p}).second)continue;
        ++tables;put(" table "+hex(p)+" from "+field(at));dump(p,0,0x100);
    }
}
void write_texts(){
    for(const auto& [text,at]:asked)
        if(page.texts.insert(text).second)put(" text "+hex(uint32_t(text),4)+" at="+hex(at)+" \""+text_at(at)+"\"");
    asked.clear();
}
void write_changes(const std::vector<uint32_t>& now){
    unsigned lines=0;
    for(uint32_t i=0;i<now.size();++i){
        if(now[i]==page.last[i])continue;
        // A word that keeps changing is an animation: eight times, then quiet.
        auto& n=page.changes[i];
        if(++n>8||++lines>64)continue;
        put(" change "+field(block_begin+4*i)+" "+hex(page.last[i])+" -> "+hex(now[i]));
    }
    page.last=now;
}
void close_page(){
    collect=false;asked.clear();
    if(page.open){put("CLOSED source="+hex(page.source));if(file)std::fflush(file);}
    page={};
}

void frame(void*){
    if(!file)return;
    openrac_play_status status{};status.size=sizeof status;
    if(api->play_status(&status)!=OPENRAC_HOOK_OK||status.phase!=OPENRAC_PLAY_MENU){close_page();note("no menu, phase="+dec(status.phase)+" level="+dec(status.level));return;}
    const auto state=api->relocate_data(pause_state),pointer=api->relocate_data(gui_pointer);
    const auto gui=word(pointer);
    if(!readable(state,0x120)||!readable(gui,block_end)){
        close_page();note("menu objects not found: state="+hex(state)+" gui pointer="+hex(pointer)+" gui="+hex(gui));return;}
    const auto source=word(state+0x14),next=word(state+0x18);
    if(!readable(source,0x130)){close_page();note("no page: source="+hex(source)+" next="+hex(next)+" count="+dec(word(state+4)));return;}
    if(page.source!=source||page.loads!=status.loads||page.level!=status.level){
        close_page();page.source=source;page.loads=status.loads;page.level=status.level;}
    collect=true;
    // Written once the page has settled, so the opening animation is over.
    if(!page.open){
        if(next&&next!=source){page.steady=0;return;}
        if(++page.steady<15)return;
        page.open=true;note("page open");write_page(gui);page.last=block(gui);write_texts();std::fflush(file);return;
    }
    const auto before=written;
    write_changes(block(gui));write_texts();
    if(written!=before)std::fflush(file);
}
}

extern "C" {
OPENRAC_MOD_DEFINE(id,version)
OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* a,openrac_mod* m){
    api=a;self=m;page={};asked.clear();waiting.clear();dumped.clear();followed.clear();collect=false;written=0;original_text=nullptr;
    if(std::strcmp(a->game,"rac2")||std::strcmp(a->version,"pal")){a->fail(m,"The PAL Menu Logger is for the PAL disc of Going Commando");return 1;}
    const char* dir=a->data_dir(m);
    if(!dir||!*dir){a->fail(m,"No folder to write the log in");return 1;}
    const auto path=std::filesystem::u8path(dir)/"pal-menu-log.txt";
    std::error_code e;
    if(std::filesystem::exists(path,e))std::filesystem::rename(path,std::filesystem::u8path(dir)/"pal-menu-log-previous.txt",e);
#ifdef _WIN32
    file=_wfopen(path.c_str(),L"wb");
#else
    file=std::fopen(path.c_str(),"wb");
#endif
    if(!file){a->fail(m,"The log file cannot be written");return 1;}
    put(std::string("Native+ PAL Menu Logger ")+version+" interface 1."+dec(a->api_minor));
    void* previous=nullptr;
    const int hook=a->hook(m,"Text_ById","i32(i32)",reinterpret_cast<void*>(&text_lookup),&previous);
    if(hook==OPENRAC_HOOK_OK)original_text=reinterpret_cast<TextLookup>(previous);
    put("text hook="+dec(hook));
    if(a->on_frame(m,frame,nullptr)!=OPENRAC_HOOK_OK){a->fail(m,"No frame callback");std::fclose(file);file=nullptr;return 1;}
    a->log(m,OPENRAC_LOG_INFO,("Writing the menu log to "+path.u8string()).c_str());
    std::fflush(file);return 0;
}
OPENRAC_MOD_EXPORT void openrac_mod_unload(){if(file){close_page();std::fclose(file);file=nullptr;}}
}
