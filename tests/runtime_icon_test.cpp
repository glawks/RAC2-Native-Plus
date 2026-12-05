// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#include "../src/native_icon.hpp"
#include "../src/glawks_trace.hpp"
#include "../src/rac2_hud_reader.hpp"
#include "../src/runtime_icon_cache.hpp"
#include "runtime_icon_fixture.hpp"
#include <cassert>
#include <iostream>
using namespace nativeplus::icons;
int main(){
    Image src{32,32,std::vector<Byte>(32*32*4)};
    auto fill=[&](int x,int y,std::array<Byte,4> v){std::copy(v.begin(),v.end(),src.rgba.begin()+4*(y*32+x));};
    for(int y=0;y<32;++y)for(int x=0;x<32;++x)fill(x,y,{90,110,230,255});
    for(int y=12;y<20;++y)for(int x=5;x<27;++x)fill(x,y,{12,12,12,255});
    for(int y=20;y<26;++y)for(int x=9;x<13;++x)fill(x,y,{12,12,12,255});
    auto out=generate(src);assert(out&&out->w==256&&out->h==256);
    auto alpha=[&](int x,int y){return out->rgba[4*(y*out->w+x)+3];};
    assert(alpha(0,0)==0&&alpha(128,100)>240);assert(alpha(250,250)==0);
    int x0=256,x1=-1;int soft=0;for(int y=0;y<256;y++)for(int x=0;x<256;x++){auto a=alpha(x,y);if(a>128){x0=std::min(x0,x);x1=std::max(x1,x);}soft+=a>0&&a<255;}
    assert(x0>=20&&x1<=235&&std::abs(x0-(255-x1))<=1&&soft>0);
    for(int y=0;y<32;y++)for(int x=0;x<32;x++)if(src.rgba[4*(y*32+x)]==90)fill(x,y,{0,0,0,0});
    out=generate(src,{128,0.12f,0.8f});assert(out&&out->rgba[3]==0);
    Image empty{32,32,std::vector<Byte>(4096,0)};assert(!generate(empty));
    Image flat{32,32,std::vector<Byte>(4096,255)};assert(!generate(flat));
    assert(!generate(src,{1000,.1f,1.f}));assert(!generate(src,{128,NAN,1.f}));
    // Synthetic RAC2 header, two separate palette/texture banks.
    std::vector<Byte> head(0xf0),pal(1024),tex(64,8);
    auto put16=[&](int p,unsigned v){head[p]=Byte(v);head[p+1]=Byte(v>>8);};
    auto put32=[&](int p,unsigned v){put16(p,v);put16(p+2,v>>16);};
    put16(0,2);put16(2,1);put32(4,0xb4);put32(8,0xc4);put32(12,0xc8);put32(16,0xd0);
    for(int b=0;b<5;b++){put32(0x14+4*b,1);put32(0x34+4*b,b?1:0);}
    put16(0xb4,0xea92);put16(0xb6,1);put16(0xb8,0);put16(0xbc,0xffff);
    put32(0xc8,0x80000000);put32(0xd0,0x80000000);head[0xd6]=3;head[0xd7]=3;
    pal[16*4]=100;pal[16*4+3]=128;
    std::array<View,5> banks{{{pal.data(),pal.size()},{tex.data(),tex.size()},{},{},{}}};
    auto decoded=rac2_icon({head.data(),head.size()},banks,0xea92);assert(decoded&&decoded->w==8&&decoded->rgba[0]==100&&decoded->rgba[3]==255);
    assert(!rac2_icon({head.data(),head.size()},banks,3));assert(!rac2_icon({head.data(),head.size()},banks,0xea92,1));
    put32(0xd0,0x80000040);assert(!rac2_icon({head.data(),head.size()},banks,0xea92));
    // Local extraction from a split sector map and GC TOC, no game assets.
    runtime_fixture::Fixture fixture;LocalHud local;std::string reason;
    assert(local.load(fixture.root/"iso_data"/"rac2",1,reason));
    for(unsigned item=1;item<=24;++item){auto source=local.icon(runtime_fixture::hud_id(item));assert(source&&source->w==32&&generate(*source));}
    auto icon=local.icon(runtime_fixture::hud_id(1));assert(icon);
    auto outline=generate(*icon,{256,0.07f,1.1f,true});auto filled=generate(*icon,{256,0.07f,1.1f,false});
    assert(outline&&filled);assert(outline->rgba[(128*256+128)*4+3]==0&&filled->rgba[(128*256+128)*4+3]>200);
    int strokes=0;for(std::size_t i=3;i<outline->rgba.size();i+=4){assert(outline->rgba[i]<=filled->rgba[i]);strokes+=outline->rgba[i]>128;}assert(strokes>500);
    auto root=fixture.root/"mask-test";auto path=mask_path(root,60100,*icon,true);
    assert(!read_mask(path));assert(write_mask(path,*outline));auto saved=read_mask(path);assert(saved&&saved->rgba==outline->rgba);
    assert(path!=mask_path(root,60100,*icon,false));assert(path!=mask_path(root,60101,*icon,true));
    assert(path!=mask_path(root,60100,*icon,true,Upscaler::xbrz));
    assert(mask_path(root,60100,*icon,true,Upscaler::xbrz)!=mask_path(root,60100,*icon,true,Upscaler::hybrid));
#ifdef NATIVEPLUS_WITH_XBRZ
    // True upstream scaler, both modes and both styles, no game artwork.
    for(auto method:{Upscaler::xbrz,Upscaler::hybrid}){
        auto hi=generate(*icon,{256,.07f,1.1f,false,method});
        auto edge=generate(*icon,{256,.07f,1.1f,true,method});
        assert(hi&&edge&&valid(*hi)&&valid(*edge));
        assert(hi->rgba[3]==0&&edge->rgba[3]==0);
        assert(hi->rgba[(128*256+128)*4+3]>200&&edge->rgba[(128*256+128)*4+3]==0);
        unsigned count=0;for(std::size_t i=3;i<edge->rgba.size();i+=4){assert(edge->rgba[i]<=hi->rgba[i]);count+=edge->rgba[i]>128;}assert(count>500);
        auto p=mask_path(root,60100,*icon,true,method);assert(write_mask(p,*edge));assert(read_mask(p)->rgba==edge->rgba);
    }
#else
    assert(!generate(*icon,{256,.07f,1.1f,true,Upscaler::xbrz}));
#endif
    // Adaptive dev.66 selection, exact override parameters, and selective cache invalidation.
    std::array<int,24> items{{30,42,22,24,23,41,26,45,31,29,37,27,28,25,32,16,18,12,53,14,17,43,44,9}};
    std::array<int,8> profile_counts{};
    for(int item:items)++profile_counts[int(adaptive_profile(item))];
    assert((profile_counts==std::array<int,8>{{8,8,0,4,1,1,1,1}}));
    using P=GlawksProfile;
    const std::array<P,24> legacy{{P::detail,P::standard,P::detail,P::detail,P::detail,P::precision,P::standard,P::detail,P::standard,P::precision,P::standard,P::standard,P::detail,P::precision,P::precision,P::precision,P::standard,P::detail,P::standard,P::standard,P::detail,P::precision,P::precision,P::precision}};
    const std::array<P,24> current{{P::detail,P::standard,P::detail,P::detail,P::detail,P::miniturret_glove,P::standard,P::detail,P::standard,P::precision,P::standard,P::standard,P::detail,P::hoverbomb_gun,P::precision,P::precision,P::standard,P::detail,P::standard,P::standard,P::detail,P::zodiac,P::precision,P::clank_zapper}};
    int invalidated=0;
    for(unsigned i=0;i<items.size();++i){
        const auto item=items[i]; const auto p=selected_profile(Upscaler::glawks_adaptive,item);
        assert(p==current[i]);
        for(bool hollow:{false,true}){
            const auto oldpath=mask_path(root,60100+i,*icon,hollow,Upscaler::glawks_adaptive,std::string("g1_")+profile_name(legacy[i]));
            const auto newpath=mask_path(root,60100+i,*icon,hollow,Upscaler::glawks_adaptive,profile_cache_tag(p));
            assert(write_mask(oldpath,*filled));
            const bool changed=p!=legacy[i]; assert((oldpath!=newpath)==changed);
            assert(bool(read_mask(newpath))==!changed);
            if(!hollow&&changed)++invalidated;
        }
        assert(selected_profile(Upscaler::glawks_standard,item)==P::standard);
        assert(selected_profile(Upscaler::glawks_detail,item)==P::detail);
        assert(selected_profile(Upscaler::glawks_thin,item)==P::thin);
        assert(selected_profile(Upscaler::glawks_precision,item)==P::precision);
    }
    assert(invalidated==4);
    auto exact=[](P p,TraceParams e){auto q=trace_params(p);assert(q.blur==e.blur&&q.close==e.close&&q.contrast==e.contrast&&q.sharpen==e.sharpen&&q.threshold==e.threshold&&q.stroke==e.stroke&&q.alphamax==e.alphamax&&q.tolerance==e.tolerance);};
    exact(P::clank_zapper,{.60,1.0,3.00,200,198,-1,1.34,1.00});
    exact(P::miniturret_glove,{1.05,1.5,1.15,200,182,-1,1.34,1.00});
    exact(P::hoverbomb_gun,{1.10,0,2.65,150,254,0,.05,.03});
    exact(P::zodiac,{.40,0,1.95,0,230,1,.79,.62});
    assert(adaptive_profile(32)==GlawksProfile::precision&&adaptive_profile(999)==GlawksProfile::standard);
    assert(mask_path(root,60100,*icon,false,Upscaler::glawks_adaptive,"g1_detail")!=mask_path(root,60100,*icon,false,Upscaler::glawks_adaptive,"g1_precision"));
    Image ring{256,256,std::vector<Byte>(256*256*4,255)};
    for(int y=0;y<256;++y)for(int x=0;x<256;++x){int d=(x-128)*(x-128)+(y-128)*(y-128);ring.rgba[4*(y*256+x)+3]=(d<90*90&&d>40*40)||(x>26&&x<36&&y>25&&y<35)?255:0;}
    for(auto p:{GlawksProfile::standard,GlawksProfile::detail,GlawksProfile::thin,GlawksProfile::precision,GlawksProfile::clank_zapper,GlawksProfile::miniturret_glove,GlawksProfile::hoverbomb_gun,GlawksProfile::zodiac}){
        auto input=trace_input(ring,p);assert(input.size()==256*256&&input[128*256+128]==0&&input[128*256+190]==255);
#ifdef NATIVEPLUS_WITH_POTRACE
        auto traced=trace_mask(ring,p);assert(traced&&valid(*traced));
        assert(traced->rgba[3]==0&&traced->rgba[(128*256+128)*4+3]==0&&traced->rgba[(128*256+190)*4+3]>200);
        // Detached asymmetric mark must not be dropped or vertically mirrored.
        unsigned top_left=0,bottom_left=0;for(int y=0;y<50;++y)for(int x=0;x<50;++x){top_left+=traced->rgba[4*(y*256+x)+3]>127;bottom_left+=traced->rgba[4*((255-y)*256+x)+3]>127;}
        assert(top_left>bottom_left+10);
        auto traced_again=trace_mask(ring,p);assert(traced_again&&traced->rgba==traced_again->rgba);
        auto hollow=trace_mask(ring,p,true);assert(hollow&&valid(*hollow));
        for(std::size_t i=3;i<hollow->rgba.size();i+=4)assert(hollow->rgba[i]<=traced->rgba[i]);
#endif
    }
#if defined(NATIVEPLUS_WITH_POTRACE) && defined(NATIVEPLUS_WITH_XBRZ)
    for(auto p:{GlawksProfile::standard,GlawksProfile::detail,GlawksProfile::thin,GlawksProfile::precision,GlawksProfile::clank_zapper,GlawksProfile::miniturret_glove,GlawksProfile::hoverbomb_gun,GlawksProfile::zodiac}){auto result=generate_glawks(*icon,p,false);assert(result&&valid(*result)&&result->rgba[3]==0);}
    for(unsigned i=0;i<items.size();++i){auto source=local.icon(runtime_fixture::hud_id(i+1));assert(source);auto result=generate_glawks(*source,adaptive_profile(items[i]),false);assert(result&&valid(*result));}
#endif
    std::cout<<"PASS: Adaptive dev.66 mapping, exact override values, 20 retained and 4 invalidated cache entries, prefilters; Potrace and combined scaler tests when compiled in\n";
    auto changed=*icon;changed.rgba[0]^=1;assert(path!=mask_path(root,60100,changed,true));
    {std::fstream f(path,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put(char(123));}
    assert(!read_mask(path));assert(write_mask(path,*outline));assert(read_mask(path)->rgba==outline->rgba);
    {std::ofstream f(path,std::ios::trunc|std::ios::binary);f<<"truncated";}
    assert(!read_mask(path));assert(write_mask(path,*outline));assert(read_mask(path));
    assert(!local.icon(60001));assert(local.icon(runtime_fixture::upgrade_icon));assert(!local.load(fixture.root/"iso_data"/"rac2",2,reason));assert(!local.icon(60001));
    // Literal packet followed by a near match: ABCDABCD, bounded and validated.
    std::vector<Byte> compressed(23);compressed[0]='W';compressed[1]='A';compressed[2]='D';runtime_fixture::w32(compressed,3,23);
    compressed[16]=1;compressed[17]='A';compressed[18]='B';compressed[19]='C';compressed[20]='D';compressed[21]=0x6c;compressed[22]=0;
    auto expanded=unpack_lump(compressed);assert(expanded&&std::string(expanded->begin(),expanded->end())=="ABCDABCD");
    compressed[22]=255;assert(!unpack_lump(compressed));
    std::cout<<"PASS: opaque mask, transparent mask, centred crop, smooth alpha, invalid input, CSM1/GS decode, HUD bank lookup, local disc extraction, WAD decoding, missing IDs, bounds checks, outline vs filled, disk roundtrip, style/source key separation, corrupted and truncated cache recovery\n";
}
