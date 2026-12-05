// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// Native+ local-disc HUD input. Format reference: OpenRAC sdk-v1.42.0
// extractor/wads.py, extractor/formats.py, tools/openrac_common/disc_files.py.
// Independent implementation: no code or artwork from another mod.
#include "rac2_hud_reader.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <limits>

namespace nativeplus::icons {
constexpr std::size_t sector_bytes=2048, max_lump=32u*1024u*1024u;
inline View view(const std::vector<Byte>& b){return {b.data(),b.size()};}
inline std::optional<std::vector<Byte>> unpack_lump(const std::vector<Byte>& raw){
    const auto v=view(raw);
    if(raw.size()<3||raw[0]!='W'||raw[1]!='A'||raw[2]!='D')return raw;
    if(!range(v,0,16))return {};
    const std::size_t end=le32(v,3);
    if(end<16||end>raw.size())return {};
    std::size_t cursor=16;std::vector<Byte> output;bool ok=true;
    auto byte=[&]()->unsigned{if(cursor>=end){ok=false;return 0;}return raw[cursor++];};
    auto literal=[&](std::size_t n){if(!ok||n>end-cursor||n>max_lump-output.size()){ok=false;return;}output.insert(output.end(),raw.begin()+cursor,raw.begin()+cursor+n);cursor+=n;};
    auto repeat=[&](std::size_t distance,std::size_t count){if(!ok||!distance||distance>output.size()||count>max_lump-output.size()){ok=false;return;}while(count--)output.push_back(output[output.size()-distance]);};
    bool prior_literal=false;
    while(ok&&cursor<end){
        const unsigned tag=byte();
        if(tag<16){if(prior_literal)return {};const unsigned len=tag?tag+3:byte()+18;literal(len);prior_literal=true;continue;}
        unsigned count=0,back=0,tail=0;
        if(tag>=64){const unsigned b=byte();count=(tag>>5)+1;back=(b<<3)+((tag>>2)&7)+1;tail=tag&3;}
        else if(tag>=32){unsigned n=tag&31;if(!n)n=byte()+31;const unsigned a=byte(),b=byte();count=n+2;back=(a>>2)+(b<<6)+1;tail=a&3;}
        else {unsigned n=tag&7;if(!n)n=byte()+7;const unsigned a=byte(),b=byte();const unsigned extra=(a>>2)+(b<<6);tail=a&3;
            if(!ok)return {};
            if(!(tag&8)&&!extra){
                if(n==1){literal(tail);prior_literal=tail!=0;continue;}
                const std::size_t next=16+((cursor-16+8191)/8192)*8192;
                if(next<=cursor||next>end)return {};
                cursor=next;prior_literal=false;continue;
            }
            count=n+2;back=16384u+((tag&8)?16384u:0u)+extra;
        }
        repeat(back,count);literal(tail);prior_literal=tail!=0;
    }
    if(!ok)return {};
    return output;
}
struct SectorPiece{std::uint64_t start=0,length=0,bytes=0;std::filesystem::path file;};
class DiscReader {
    std::filesystem::path root_;std::vector<SectorPiece> pieces_;
    static bool safe_path(const std::filesystem::path& p){if(p.empty()||p.is_absolute()||p.has_root_name())return false;for(const auto& c:p)if(c=="..")return false;return true;}
    static bool file_read(const std::filesystem::path& path,std::uint64_t off,Byte* dst,std::size_t size){
        if(off>std::uint64_t(std::numeric_limits<std::streamoff>::max()))return false;
        std::ifstream file(path,std::ios::binary);if(!file)return false;file.seekg(static_cast<std::streamoff>(off));return bool(file.read(reinterpret_cast<char*>(dst),static_cast<std::streamsize>(size)));
    }
public:
    bool open(const std::filesystem::path& root){root_=root;pieces_.clear();std::ifstream file(root/"sectors.tsv");std::string line;
        while(std::getline(file,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);std::uint64_t first,count,bytes;std::string name;if(!(row>>first>>count>>bytes))continue;std::getline(row,name);const auto begin=name.find_first_not_of(" \t");if(begin==std::string::npos)continue;name.erase(0,begin);if(!name.empty()&&name.back()=='\r')name.pop_back();auto p=std::filesystem::u8path(name);
            if(!count||first>0xffffffffu||count>0xffffffffu||bytes>count*sector_bytes||!safe_path(p)||pieces_.size()>100000){pieces_.clear();return false;}
            pieces_.push_back({first*sector_bytes,count*sector_bytes,bytes,std::move(p)});
        }
        std::sort(pieces_.begin(),pieces_.end(),[](const auto& a,const auto& b){return a.start<b.start;});
        for(std::size_t i=1;i<pieces_.size();++i)if(pieces_[i].start<pieces_[i-1].start+pieces_[i-1].length){pieces_.clear();return false;}
        std::error_code ec;return !pieces_.empty()||std::filesystem::is_regular_file(root_/"disc.iso",ec);
    }
    bool read(std::uint64_t offset,std::size_t count,std::vector<Byte>& out)const{
        out.clear();if(!count||count>max_lump||offset>std::numeric_limits<std::uint64_t>::max()-count)return false;out.resize(count);
        if(pieces_.empty())return file_read(root_/"disc.iso",offset,out.data(),count);
        std::size_t done=0;
        while(done<count){const auto current=offset+done;auto it=std::upper_bound(pieces_.begin(),pieces_.end(),current,[](auto v,const auto& p){return v<p.start;});if(it==pieces_.begin())return false;--it;const auto local=current-it->start;if(local>=it->length)return false;
            const auto n=std::size_t(std::min<std::uint64_t>(count-done,it->length-local));const auto avail=local<it->bytes?std::size_t(std::min<std::uint64_t>(n,it->bytes-local)):0;
            if(avail&&!file_read(root_/it->file,local,out.data()+done,avail))return false;
            std::fill_n(out.data()+done+avail,n-avail,Byte(0));done+=n;
        }return true;
    }
};
class LocalHud {
    std::vector<Byte> header_;std::array<std::vector<Byte>,5> banks_{};
public:
    bool load(const std::filesystem::path& data_root,int level,std::string& why){
        header_.clear();for(auto& bank:banks_)bank.clear();DiscReader disc;
        if(level<0||level>99||!disc.open(data_root)){why="no sector map or disc.iso";return false;}
        // GC's TOC begins at LBA 1001; the level records start on sector
        // boundaries and have a 0x60-byte header. Match the actual level ID,
        // not the table slot (museum differs).
        std::vector<Byte> toc;if(!disc.read(1001ull*sector_bytes,0x200000,toc)){why="TOC read failed";return false;}
        const auto tv=view(toc);std::uint64_t data_at=0,data_size=0;unsigned matches=0;
        for(std::size_t p=sector_bytes;range(tv,p,0x60);p+=sector_bytes){if(le32(tv,p)!=0x60||le32(tv,p+8)!=unsigned(level))continue;
            const auto base=le32(tv,p+4),rel=le32(tv,p+0x10),size=le32(tv,p+0x14);
            if(base<=1001||base>0x7fffffffu||rel>0x7fffffffu||!size||size>0x100000u)continue;
            data_at=(std::uint64_t(base)+rel)*sector_bytes;data_size=std::uint64_t(size)*sector_bytes;++matches;
        }
        if(matches!=1){why="level TOC record absent or ambiguous";return false;}
        std::vector<Byte> table;if(!disc.read(data_at,88,table)){why="level data table read failed";return false;}
        const auto t=view(table);
        auto lump=[&](unsigned slot,std::vector<Byte>& out){const auto off=le32(t,slot*8),size=le32(t,slot*8+4);if(!size){out.clear();return true;}if(off<88||off>data_size||size>data_size-off||size>max_lump)return false;std::vector<Byte> bytes;if(!disc.read(data_at+off,size,bytes))return false;auto decoded=unpack_lump(bytes);if(!decoded)return false;out=std::move(*decoded);return true;};
        // GC/UYA 0x60 layout: HUD header is section 3, banks 4 through 8.
        if(!lump(3,header_)||!range(view(header_),0,0xb4)){why="HUD header unavailable";header_.clear();return false;}
        for(unsigned b=0;b<5;++b)if(!lump(4+b,banks_[b])){why="HUD bank "+std::to_string(b)+" unavailable";header_.clear();return false;}
        const auto h=view(header_);const unsigned n=le16(h,0);const auto at=le32(h,4);if(!n||n>4096||!range(h,at,std::size_t(n)*8)||le16(h,at+std::size_t(n-1)*8)!=0xffff){why="unsupported HUD header layout";header_.clear();return false;}
        why="HUD header "+std::to_string(header_.size())+" bytes; "+std::to_string(n)+" icon records";return true;
    }
    std::optional<Image> icon(unsigned id,unsigned frame=0)const{std::array<View,5> v{};for(unsigned i=0;i<5;++i)v[i]=view(banks_[i]);return rac2_icon(view(header_),v,id,frame);}
    void clear(){header_.clear();for(auto& b:banks_)b.clear();}
};
}
