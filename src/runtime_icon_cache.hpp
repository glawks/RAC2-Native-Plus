// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// Native+ generated mask cache. No shipped game assets. Store only alpha;
// reconstruct neutral white RGB on load so tint is always applied at draw time.
#include "native_icon.hpp"
#include <filesystem>
#include <fstream>
#include <string>
#include <iomanip>
#include <sstream>
namespace nativeplus::icons {
constexpr unsigned cache_size=256, cache_revision=1;
inline std::uint64_t hash_bytes(const Byte* b,std::size_t n,std::uint64_t h=14695981039346656037ull){
    for(std::size_t i=0;i<n;++i){h^=b[i];h*=1099511628211ull;}return h;
}
inline std::string hex_hash(std::uint64_t h){std::ostringstream s;s<<std::hex<<std::setw(16)<<std::setfill('0')<<h;return s.str();}
inline std::filesystem::path mask_path(const std::filesystem::path& root,unsigned id,const Image& source,bool outline,Upscaler upscaler=Upscaler::bicubic,const std::string& variant=""){
    if(root.empty()||!valid(source))return {};
    return root/("v"+std::to_string(cache_revision)+"_"+std::to_string(id)+"_"+std::to_string(source.w)+"x"+std::to_string(source.h)+"_"+std::to_string(cache_size)+"_"+(outline?"outline_":"filled_")+upscaler_name(upscaler)+(variant.empty()?"":"_"+variant)+"_"+hex_hash(hash_bytes(source.rgba.data(),source.rgba.size()))+".mask");
}
inline std::optional<Image> read_mask(const std::filesystem::path& path){
    if(path.empty())return {};
    std::ifstream f(path,std::ios::binary);if(!f)return {};
    constexpr char magic[]="NATIVEPLUS-MASK-1\n";
    std::array<char,sizeof(magic)-1> signature{};
    if(!f.read(signature.data(),signature.size())||!std::equal(signature.begin(),signature.end(),magic))return {};
    std::array<char,16> checksum{};if(!f.read(checksum.data(),checksum.size())||f.get()!='\n')return {};
    std::vector<Byte> a(cache_size*cache_size);
    if(!f.read(reinterpret_cast<char*>(a.data()),a.size())||f.peek()!=std::char_traits<char>::eof()||hex_hash(hash_bytes(a.data(),a.size()))!=std::string(checksum.data(),checksum.size()))return {};
    if(std::none_of(a.begin(),a.end(),[](Byte b){return b>0;}))return {};
    Image out{int(cache_size),int(cache_size),std::vector<Byte>(a.size()*4,255)};
    for(std::size_t i=0;i<a.size();++i)out.rgba[4*i+3]=a[i];return out;
}
inline bool write_mask(const std::filesystem::path& path,const Image& im){
    if(path.empty()||!valid(im)||im.w!=int(cache_size)||im.h!=int(cache_size))return false;
    std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);if(ec)return false;
    auto temp=path;temp+=".tmp";
    std::vector<Byte> a(cache_size*cache_size);for(std::size_t i=0;i<a.size();++i)a[i]=im.rgba[4*i+3];
    {std::ofstream f(temp,std::ios::binary|std::ios::trunc);if(!f)return false;
    f<<"NATIVEPLUS-MASK-1\n"<<hex_hash(hash_bytes(a.data(),a.size()))<<'\n';f.write(reinterpret_cast<const char*>(a.data()),a.size());f.close();if(!f){std::filesystem::remove(temp,ec);return false;}}
    std::filesystem::rename(temp,path,ec);
    // Windows cannot replace an existing file with rename; remove a corrupt
    // entry only, then retry. If a different process wrote a valid one keep it.
    if(ec){if(read_mask(path)){std::filesystem::remove(temp,ec);return true;}ec.clear();std::filesystem::remove(path,ec);ec.clear();std::filesystem::rename(temp,path,ec);}
    if(ec){std::filesystem::remove(temp,ec);return false;}return true;
}
}
