// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// PLKSR-Rep C++ inference against Icon Lab's PyTorch reference (tiny random
// network from tests/plksr_fixture.hpp), Pillow bicubic parity, weight-file
// validation, and, when the build embedded the real weights, a timed run.
#include "../src/glawks_trace.hpp"
#include "plksr_fixture.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nativeplus;
int main(){
    std::string error;
    auto net=plksr::parse(plksr_fixture::weights,sizeof plksr_fixture::weights,error);
    if(!net){std::cerr<<error<<"\n";return 1;}
    assert(net->blocks.size()==2&&net->dim==8&&net->scale==4&&net->blocks[0].lk.k==7&&net->blocks[0].lk.in==4);
    const int w=plksr_fixture::mask_w,h=plksr_fixture::mask_h;
    std::vector<std::uint8_t> m(plksr_fixture::mask,plksr_fixture::mask+w*h);
    for(int threads:{1,3}){
        auto mean=plksr::upscale_mean(*net,m,w,h,threads);assert(mean&&mean->size()==std::size_t(16*w*h));
        float worst=0;for(std::size_t i=0;i<mean->size();++i)worst=std::max(worst,std::abs((*mean)[i]-plksr_fixture::mean[i]));
        std::cout<<"PLKSR threads="<<threads<<" max |C++ - PyTorch| = "<<worst<<"\n";assert(worst<1e-3f);
        auto bytes=plksr::upscale_mask(*net,m,w,h,threads);assert(bytes);
        int off=0;for(std::size_t i=0;i<bytes->size();++i){int d=std::abs(int((*bytes)[i])-int(plksr_fixture::mask4[i]));assert(d<=1);off+=d;}
        assert(off<=2);
    }
    // Pillow BICUBIC parity on the network output and on random noise.
    {std::vector<icons::Byte> a(plksr_fixture::mask4,plksr_fixture::mask4+16*w*h);
     auto b=icons::bicubic_pil(a,4*w,4*h,8*w,8*h);int off=0;
     for(std::size_t i=0;i<b.size();++i){int d=std::abs(int(b[i])-int(plksr_fixture::bicubic8[i]));assert(d<=1);off+=d;}assert(off<=4);
     std::vector<icons::Byte> n(plksr_fixture::noise,plksr_fixture::noise+plksr_fixture::noise_w*plksr_fixture::noise_h);
     auto c=icons::bicubic_pil(n,plksr_fixture::noise_w,plksr_fixture::noise_h,22,14);
     for(std::size_t i=0;i<c.size();++i)assert(std::abs(int(c[i])-int(plksr_fixture::noise_bicubic[i]))<=1);}
    // Cancellation and malformed files are refused, never run.
    {std::atomic<bool> stop{true};assert(!plksr::upscale_mask(*net,m,w,h,1,&stop));}
    std::vector<unsigned char> bad(plksr_fixture::weights,plksr_fixture::weights+sizeof plksr_fixture::weights);
    assert(!plksr::parse(bad.data(),bad.size()-1,error));
    bad[0]='X';assert(!plksr::parse(bad.data(),bad.size(),error));bad[0]='N';
    // Corrupt the first dimension of the head weight (3 input channels expected at byte 8+4+2+6+1+4).
    bad[8+4+2+6+1+4]=4;assert(!plksr::parse(bad.data(),bad.size(),error));
    assert(!plksr::upscale_mask(*net,m,w,h+1));
#ifdef NATIVEPLUS_WITH_POTRACE
    // The full Glawks pipeline accepts the tiny network's mask (shape only).
    icons::Image icon{w,h,std::vector<icons::Byte>(std::size_t(w)*h*4,255)};
    for(int i=0;i<w*h;++i)icon.rgba[4*i+3]=m[i];
    int sw=0,sh=0;auto source=icons::plksr_source(*net,icon,sw,sh);assert(source&&sw==8*w&&sh==8*h);
    auto traced=icons::generate_plksr_detail(*net,icon,false);
    std::cout<<"PLKSR tiny-network trace: "<<(traced?"ok":"rejected (expected for random weights)")<<"\n";
    if(traced)assert(icons::valid(*traced)&&traced->w==256);
#endif
#ifdef NATIVEPLUS_PLKSR_BIN
    {   // Real converted weights from the build: run a 32 px synthetic weapon-like mask and time it.
        std::ifstream f(NATIVEPLUS_PLKSR_BIN,std::ios::binary);assert(f);
        std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)),{});
        auto real=plksr::parse(data.data(),data.size(),error);if(!real){std::cerr<<error<<"\n";return 1;}
        icons::Image icon{32,32,std::vector<icons::Byte>(32*32*4,0)};
        for(int y=12;y<20;++y)for(int x=5;x<27;++x)icon.rgba[4*(y*32+x)+3]=255;
        for(int y=20;y<27;++y)for(int x=9;x<13;++x)icon.rgba[4*(y*32+x)+3]=255;
        for(int i=0;i<32*32;++i)icon.rgba[4*i]=icon.rgba[4*i+1]=icon.rgba[4*i+2]=255;
        const unsigned hw=std::thread::hardware_concurrency();
        for(int threads:{1,int(std::clamp(hw/2,1u,4u))}){
            const auto t0=std::chrono::steady_clock::now();
            int sw=0,sh=0;auto source=icons::plksr_source(*real,icon,sw,sh,threads);assert(source&&sw==256&&sh==256);
            const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
            std::cout<<"PLKSR real weights: "<<real->blocks.size()<<" blocks dim "<<real->dim<<", 32x32 -> 256x256 in "<<ms<<" ms with "<<threads<<" thread(s)"<<std::endl;
            assert((*source)[128*256+128]>200&&(*source)[2*256+2]<40);
        }
#ifdef NATIVEPLUS_WITH_POTRACE
        auto traced=icons::generate_plksr_detail(*real,icon,false);assert(traced&&icons::valid(*traced)&&traced->rgba[3]==0);
#endif
    }
#endif
    std::cout<<"PASS: PLKSR-Rep C++ matches the PyTorch reference (<1e-3), Pillow bicubic parity, cancellation, malformed weights refused\n";
}
