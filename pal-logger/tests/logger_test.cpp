// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// The logger against a small fake game: it logs pages, texts and cursor moves,
// and leaves every byte of game memory as it was.
#undef NDEBUG
#include "../src/logger.cpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <sys/mman.h>

static uint8_t* ram;
static openrac_frame_fn on_frame_fn;
static int phase=OPENRAC_PLAY_MENU;
static const char* disc_folder="/tmp/pal-logger-test";
static void set(uint32_t a,uint32_t v){std::memcpy(ram+a,&v,4);}
static int32_t game_text(int32_t){return 0x300000;}
static std::string read_log(){std::ifstream f("/tmp/pal-logger-test/pal-menu-log.txt");std::stringstream s;s<<f.rdbuf();return s.str();}

int main(){
    std::filesystem::remove_all(disc_folder);std::filesystem::create_directories(disc_folder);
    ram=static_cast<uint8_t*>(mmap(nullptr,0x100000000ull,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0));
    assert(ram!=MAP_FAILED);
    openrac_api a{};a.game="rac2";a.version="pal";a.api_minor=42;a.memory=ram;
    a.log=[](openrac_mod*,int,const char*){};a.fail=[](openrac_mod*,const char*){};
    a.data_dir=[](openrac_mod*){return disc_folder;};
    a.relocate_data=[](openrac_gaddr x){return x;};
    a.hook=[](openrac_mod*,const char*,const char*,void*,void** o){*o=reinterpret_cast<void*>(&game_text);return int(OPENRAC_HOOK_OK);};
    a.on_frame=[](openrac_mod*,openrac_frame_fn f,void*){on_frame_fn=f;return int(OPENRAC_HOOK_OK);};
    a.play_status=[](openrac_play_status* s){s->phase=phase;s->level=1;s->loads=2;return int(OPENRAC_HOOK_OK);};
    a.version="ntsc";assert(openrac_mod_load(&a,nullptr)==1);a.version="pal";
    assert(openrac_mod_load(&a,nullptr)==0);

    const uint32_t gui=0x00800000,source=0x00285000,widget=0x001AB450;
    on_frame_fn(nullptr);                                  // no gui yet: said, not followed
    set(gui_pointer,gui);set(pause_state+4,1);set(pause_state+0x14,source);
    set(source+0xEC,widget);set(widget,0x3449B0);set(widget+4,0x344B48);
    set(gui+0x3C210+0x1D0,0x00290000);set(0x00290004,0xBA9);
    std::memcpy(ram+0x300000,"Cam\xE9ra",7);
    const std::vector<uint8_t> before(ram,ram+0x2000000);
    for(int i=0;i<20;++i){on_frame_fn(nullptr);assert(text_lookup(0xBA9)==0x300000);}
    assert(!std::memcmp(before.data(),ram,before.size()));
    set(gui+0x3C210+0x2F0,3);on_frame_fn(nullptr);          // the cursor moves
    for(int i=0;i<50;++i){set(gui+0x39160+0x10,i+1);on_frame_fn(nullptr);} // an animation
    set(pause_state+0x14,0x00286000);for(int i=0;i<20;++i)on_frame_fn(nullptr);
    set(pause_state+0x14,source);for(int i=0;i<20;++i)on_frame_fn(nullptr);
    phase=OPENRAC_PLAY_NONE;on_frame_fn(nullptr);openrac_mod_unload();

    const auto log=read_log();
    const auto count=[&](const std::string& s){size_t n=0;for(size_t p=0;(p=log.find(s,p))!=std::string::npos;p+=s.size())++n;return n;};
    assert(count("menu objects not found")==1);
    assert(count("PAGE level=1")==3&&count("seen before")==1&&count("CLOSED")==3);
    assert(count("update=003449B0 draw=00344B48")==1);
    assert(count("text 0BA9 at=00300000 \"Cam\\xE9ra\"")==1);
    assert(count("table 00290000 from tab_menu+1D0")==1);
    assert(count("change tab_menu+2F0 00000000 -> 00000003")==1);
    assert(count("change page_menu+010")==8);
    assert(openrac_mod_load(&a,nullptr)==0);openrac_mod_unload();
    assert(std::filesystem::exists("/tmp/pal-logger-test/pal-menu-log-previous.txt"));
    std::puts("logger_test: all checks passed");
}
