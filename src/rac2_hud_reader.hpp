// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "native_icon.hpp"
namespace nativeplus::icons {
// Reads already-decompressed, unrelocated RAC2 HUD header and banks.
// Format reference: OpenRAC SDK v1.42.0 port/assets/world/hud.h.
// No disk path or memory address assumptions; the caller supplies verified lumps.
inline bool range(View v,std::size_t pos,std::size_t len) {return v.data&&pos<=v.size&&len<=v.size-pos;}
inline unsigned le16(View v,std::size_t p) {return unsigned(v.data[p])|(unsigned(v.data[p+1])<<8);}
inline std::uint32_t le32(View v,std::size_t p) {return le16(v,p)|(std::uint32_t(le16(v,p+2))<<16);}
inline std::optional<Image> rac2_icon(View header,const std::array<View,5>& banks,unsigned icon_id,unsigned step=0) {
    if(!range(header,0,0xb4)||icon_id>=0xffff) return {};
    const unsigned ni=le16(header,0),nf=le16(header,2);
    const auto io=le32(header,4),fo=le32(header,8),po=le32(header,12),to=le32(header,16);
    if(!ni||ni>4096||nf>16384||!range(header,io,std::size_t(ni)*8)||!range(header,fo,std::size_t(nf)*4))return {};
    std::array<unsigned,5> pc{},tc{};
    for(unsigned b=0;b<5;++b){pc[b]=le32(header,0x14+b*4);tc[b]=le32(header,0x34+b*4);if(pc[b]>4096||tc[b]>4096||(b&&(pc[b]<pc[b-1]||tc[b]<tc[b-1])))return {};}
    if(!range(header,po,std::size_t(pc.back())*8)||!range(header,to,std::size_t(tc.back())*8))return {};
    unsigned frame=nf;
    for(unsigned i=0;i<ni;++i){std::size_t p=std::size_t(io)+8*i;unsigned id=le16(header,p);if(id==0xffff)break;if(id==icon_id){if(step>=le16(header,p+2))return {};frame=le16(header,p+4)+step;break;}}
    if(frame>=nf)return {};
    unsigned pi=le16(header,std::size_t(fo)+4*frame),ti=le16(header,std::size_t(fo)+4*frame+2);
    if(pi>=pc.back()||ti>=tc.back())return {};
    auto pb=std::upper_bound(pc.begin(),pc.end(),pi)-pc.begin();auto tb=std::upper_bound(tc.begin(),tc.end(),ti)-tc.begin();
    const std::size_t p=std::size_t(po)+8*pi,t=std::size_t(to)+8*ti;
    auto paddr=le32(header,p),taddr=le32(header,t);
    // Disk records have flagged offsets; never treat linked RAM pointers as offsets.
    if(!(paddr&0x80000000u)||!(taddr&0x80000000u))return {};
    paddr&=0x7fffffffu;taddr&=0x7fffffffu;
    unsigned lw=header.data[t+6],lh=header.data[t+7];if(lw>8||lh>8)return {};
    int w=1<<lw,h=1<<lh;
    if(!range(banks[pb],paddr,1024)||!range(banks[tb],taddr,std::size_t(w)*h))return {};
    return decode_indexed({banks[tb].data+taddr,std::size_t(w)*h},{banks[pb].data+paddr,1024},w,h);
}
}
