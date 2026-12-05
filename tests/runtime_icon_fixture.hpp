// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "../src/rac2_disc_icons.hpp"
#include <chrono>
#include <cassert>
namespace runtime_fixture {
using namespace nativeplus::icons;
inline void w16(std::vector<Byte>& b,std::size_t p,unsigned v){b.at(p)=Byte(v);b.at(p+1)=Byte(v>>8);}
inline void w32(std::vector<Byte>& b,std::size_t p,unsigned v){w16(b,p,v);w16(b,p+2,v>>16);}
inline void save(const std::filesystem::path& path,const std::vector<Byte>& b){std::ofstream f(path,std::ios::binary);assert(f.write(reinterpret_cast<const char*>(b.data()),b.size()));}
// Original synthetic shape, not taken from any game. Fixture has 24 HUD IDs,
// one indexed picture and separate palette and texture banks.
inline unsigned hud_id(unsigned item){return 60100u+((item*7u)%29u);}
constexpr unsigned upgrade_icon=60200;
struct Fixture {
    std::filesystem::path root;
    Fixture(){
        root=std::filesystem::temp_directory_path()/("nativeplus-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto folder=root/"iso_data"/"rac2";std::filesystem::create_directories(folder);
        std::vector<Byte> toc(0x200000),level(8192),header(0x1c0),palette(1024),tex(1024,0);
        w32(toc,2048,0x60);w32(toc,2052,3000);w32(toc,2056,1);w32(toc,2064,0);w32(toc,2068,4);
        w32(toc,4096,0x60);w32(toc,4100,3000);w32(toc,4104,16);w32(toc,4112,0);w32(toc,4116,4);
        constexpr unsigned ni=26,io=0xb4,fo=io+ni*8,po=fo+4,to=po+8;
        w16(header,0,ni);w16(header,2,1);w32(header,4,io);w32(header,8,fo);w32(header,12,po);w32(header,16,to);
        for(unsigned i=0;i<5;++i){w32(header,0x14+i*4,1);w32(header,0x34+i*4,i?1:0);}
        for(unsigned i=0;i<24;++i){w16(header,io+i*8,hud_id(i+1));w16(header,io+i*8+2,1);w16(header,io+i*8+4,0);}w16(header,io+24*8,upgrade_icon);w16(header,io+24*8+2,1);w16(header,io+24*8+4,0);w16(header,io+25*8,0xffff);
        w32(header,po,0x80000000);w32(header,to,0x80000000);header[to+6]=5;header[to+7]=5;
        palette[0]=90;palette[1]=110;palette[2]=230;palette[3]=128;palette[4]=palette[5]=palette[6]=12;palette[7]=128;
        for(int y=10;y<22;++y)for(int x=5;x<27;++x)tex[y*32+x]=1;
        for(int y=22;y<27;++y)for(int x=8;x<13;++x)tex[y*32+x]=1;
        auto lump=[&](unsigned i,unsigned off,const std::vector<Byte>& b){w32(level,8*i,off);w32(level,8*i+4,b.size());std::copy(b.begin(),b.end(),level.begin()+off);};
        lump(3,128,header);lump(4,1024,palette);lump(5,2048,tex);
        save(folder/"toc.bin",toc);save(folder/"level.bin",level);
        std::ofstream map(folder/"sectors.tsv");map<<"# synthetic sector map\n1001\t1024\t2097152\ttoc.bin\n3000\t4\t8192\tlevel.bin\n";
    }
    ~Fixture(){std::error_code ec;std::filesystem::remove_all(root,ec);}
};
}
