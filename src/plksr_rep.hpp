// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// Plain C++ CPU inference of PLKSR-Rep (team VIPSL, NTIRE 2026 Mobile
// Real-World SR), the network Icon Lab 0.13 uses before Glawks Detail.
// No AI runtime: direct "same"-padded convolutions on float32 planes.
// Weights come from tools/plksr_convert.py (RepVGG 1x1 branches already
// folded into the 3x3 centre tap); every shape is checked before use.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#if defined(_M_X64)||defined(__SSE2__)
#include <emmintrin.h>
#define NATIVEPLUS_PLKSR_SSE 1
#else
#define NATIVEPLUS_PLKSR_SSE 0
#endif

namespace nativeplus::plksr {
struct Conv { int out=0,in=0,k=0; std::vector<float> w,b; };
struct Block { Conv mix1,mix2,lk,attn,refine; };
struct Network { Conv head,tail; std::vector<Block> blocks; int dim=0,scale=0; };
// C x H x W, channel planes stored one after another.
struct Tensor { int c=0,h=0,w=0; std::vector<float> v; float* plane(int i){return v.data()+std::size_t(i)*h*w;} const float* plane(int i)const{return v.data()+std::size_t(i)*h*w;} };

// File layout (little-endian): "NPPLKSR1", u32 tensor count, then per tensor
// u16 name length, name, u8 rank, u32 dims[rank], float32 data.
inline std::optional<Network> parse(const unsigned char* data,std::size_t size,std::string& error){
    std::size_t at=0;
    auto need=[&](std::size_t n){if(size-at<n||at>size){error="truncated weights";return false;}return true;};
    auto u32=[&](std::uint32_t& v){if(!need(4))return false;v=std::uint32_t(data[at])|std::uint32_t(data[at+1])<<8|std::uint32_t(data[at+2])<<16|std::uint32_t(data[at+3])<<24;at+=4;return true;};
    if(!data||size<12||std::memcmp(data,"NPPLKSR1",8)!=0){error="not a Native+ PLKSR weight file";return {};}
    at=8;std::uint32_t count=0;if(!u32(count)||count>4096){if(error.empty())error="bad tensor count";return {};}
    struct Raw { std::vector<int> dims; std::vector<float> v; };
    std::map<std::string,Raw> t;
    for(std::uint32_t i=0;i<count;++i){
        if(!need(2))return {};std::size_t len=data[at]|data[at+1]<<8;at+=2;
        if(!need(len+1))return {};std::string name(reinterpret_cast<const char*>(data+at),len);at+=len;
        const int rank=data[at++];if(rank<1||rank>4){error="bad rank for "+name;return {};}
        Raw r;std::size_t n=1;
        for(int d=0;d<rank;++d){std::uint32_t v=0;if(!u32(v))return {};if(v<1||v>4096){error="bad dimension for "+name;return {};}r.dims.push_back(int(v));n*=v;if(n>(std::size_t(1)<<26)){error="tensor too large: "+name;return {};}}
        if(!need(n*4))return {};r.v.resize(n);
        for(std::size_t k=0;k<n;++k){std::uint32_t bits=std::uint32_t(data[at])|std::uint32_t(data[at+1])<<8|std::uint32_t(data[at+2])<<16|std::uint32_t(data[at+3])<<24;at+=4;float f;std::memcpy(&f,&bits,4);if(!std::isfinite(f)){error="non-finite weight in "+name;return {};}r.v[k]=f;}
        if(!t.emplace(name,std::move(r)).second){error="duplicate tensor "+name;return {};}
    }
    if(at!=size){error="trailing bytes in weight file";return {};}
    auto conv=[&](const std::string& name,int out,int in,int k,Conv& c){
        auto w=t.find(name+"_w"),b=t.find(name+"_b");
        if(w==t.end()||b==t.end()){error="missing "+name;return false;}
        const auto& d=w->second.dims;
        if(d.size()!=4||d[2]!=d[3]||d[2]%2==0||(out&&d[0]!=out)||(in&&d[1]!=in)||(k&&d[2]!=k)||d[2]>31){error="unexpected shape for "+name;return false;}
        if(b->second.dims.size()!=1||b->second.dims[0]!=d[0]){error="unexpected bias for "+name;return false;}
        c.out=d[0];c.in=d[1];c.k=d[2];c.w=std::move(w->second.v);c.b=std::move(b->second.v);t.erase(w);t.erase(b);return true;
    };
    Network net;
    if(!conv("head",0,3,0,net.head))return {};
    net.dim=net.head.out;
    for(int i=0;t.count("b"+std::to_string(i)+"_mix1_w");++i){
        Block b;const std::string s="b"+std::to_string(i)+"_";
        if(!conv(s+"mix1",0,net.dim,3,b.mix1)||!conv(s+"mix2",net.dim,b.mix1.out,3,b.mix2)||!conv(s+"lk",0,0,0,b.lk))return {};
        if(b.lk.out!=b.lk.in||b.lk.in>net.dim){error="unexpected shape for "+s+"lk";return {};}
        if(!conv(s+"attn",net.dim,net.dim,0,b.attn)||!conv(s+"refine",net.dim,net.dim,0,b.refine))return {};
        net.blocks.push_back(std::move(b));
    }
    if(net.blocks.empty()){error="no PLKSR blocks";return {};}
    if(!conv("tail",0,net.dim,0,net.tail))return {};
    net.scale=int(std::lround(std::sqrt(net.tail.out/3.0)));
    if(net.scale<1||net.scale*net.scale*3!=net.tail.out){error="unexpected output layer";return {};}
    if(!t.empty()){error="unexpected tensor "+t.begin()->first;return {};}
    return net;
}

// out = conv(in[first..first+c.in)), zero "same" padding. The input is
// copied into zero-bordered planes so each kernel tap is one long
// contiguous multiply-add over all rows (the 2r spare columns per row are
// computed and discarded). Output channels go four at a time, split
// across threads.
inline void conv2d(const Tensor& in,int first,const Conv& c,Tensor& out,int threads){
    const int h=in.h,w=in.w,r=c.k/2,wp=w+2*r,hp=h+2*r;const std::size_t plane=std::size_t(hp)*wp,span=std::size_t(h)*wp-2*r,chunk=512;
    std::vector<float> pad(std::size_t(c.in)*plane,0.f);
    for(int i=0;i<c.in;++i)for(int y=0;y<h;++y)std::copy_n(in.plane(first+i)+std::size_t(y)*w,w,pad.data()+i*plane+std::size_t(y+r)*wp+r);
    out.c=c.out;out.h=h;out.w=w;out.v.assign(std::size_t(c.out)*h*w,0.f);
    auto work=[&](int o0,int o1){
        std::vector<float> acc(4*std::size_t(h)*wp);
        for(int o=o0;o<o1;o+=4){const int n=std::min(4,o1-o);
            float* d0=acc.data();float* d1=d0+std::size_t(h)*wp;float* d2=d1+std::size_t(h)*wp;float* d3=d2+std::size_t(h)*wp;
            for(int j=0;j<4;++j)std::fill(acc.data()+j*std::size_t(h)*wp,acc.data()+(j+1)*std::size_t(h)*wp,j<n?c.b[o+j]:0.f);
            // Pixel chunks keep the four accumulators in L1.
            for(std::size_t p0=0;p0<span;p0+=chunk){const std::size_t p1=std::min(span,p0+chunk);
            for(int i=0;i<c.in;++i)for(int ky=0;ky<c.k;++ky)for(int kx=0;kx<c.k;++kx){
                const float* kw=c.w.data()+(std::size_t(i)*c.k+ky)*c.k+kx;const std::size_t step=std::size_t(c.in)*c.k*c.k;
                const float k0=kw[o*step],k1=n>1?kw[(o+1)*step]:0.f,k2=n>2?kw[(o+2)*step]:0.f,k3=n>3?kw[(o+3)*step]:0.f;
                if(k0==0.f&&k1==0.f&&k2==0.f&&k3==0.f)continue;
                const float* s=pad.data()+i*plane+std::size_t(ky)*wp+kx;
                std::size_t p=p0;
#if NATIVEPLUS_PLKSR_SSE
                // Explicit SSE (every x64 CPU): MSVC and GCC -O2 do not
                // reliably vectorise four possibly-aliasing accumulators.
                const __m128 v0=_mm_set1_ps(k0),v1=_mm_set1_ps(k1),v2=_mm_set1_ps(k2),v3=_mm_set1_ps(k3);
                for(;p+4<=p1;p+=4){const __m128 v=_mm_loadu_ps(s+p);
                    _mm_storeu_ps(d0+p,_mm_add_ps(_mm_loadu_ps(d0+p),_mm_mul_ps(v0,v)));_mm_storeu_ps(d1+p,_mm_add_ps(_mm_loadu_ps(d1+p),_mm_mul_ps(v1,v)));
                    _mm_storeu_ps(d2+p,_mm_add_ps(_mm_loadu_ps(d2+p),_mm_mul_ps(v2,v)));_mm_storeu_ps(d3+p,_mm_add_ps(_mm_loadu_ps(d3+p),_mm_mul_ps(v3,v)));}
#endif
                for(;p<p1;++p){const float v=s[p];d0[p]+=k0*v;d1[p]+=k1*v;d2[p]+=k2*v;d3[p]+=k3*v;}
            }}
            for(int j=0;j<n;++j)for(int y=0;y<h;++y)std::copy_n(acc.data()+j*std::size_t(h)*wp+std::size_t(y)*wp,w,out.plane(o+j)+std::size_t(y)*w);
        }
    };
    threads=std::clamp(threads,1,std::max(1,(c.out+3)/4));
    if(threads==1){work(0,c.out);return;}
    std::vector<std::thread> pool;const int per=((c.out+threads-1)/threads+3)/4*4;
    for(int t=1;t<threads;++t){const int a=t*per,b=std::min(c.out,a+per);if(a<b)pool.emplace_back(work,a,b);}
    work(0,std::min(c.out,per));for(auto& t:pool)t.join();
}

// x: 3 x H x W in 0..1. Returns scale x larger, unclamped (as the network).
// idle > 0 paces the work for background use: after each convolution the
// thread sleeps idle x the time it took (1 = at most half of one core).
inline std::optional<Tensor> forward(const Network& net,const Tensor& x,int threads=1,const std::atomic<bool>* cancel=nullptr,float idle=0){
    if(x.c!=3||x.h<1||x.w<1||x.v.size()!=std::size_t(3)*x.h*x.w)return {};
    auto stop=[&]{return cancel&&cancel->load(std::memory_order_relaxed);};
    auto conv2d=[&](const Tensor& in,int first,const Conv& c,Tensor& out,int n){
        const auto t0=std::chrono::steady_clock::now();
        plksr::conv2d(in,first,c,out,n);
        if(idle>0){auto rest=std::chrono::duration_cast<std::chrono::microseconds>((std::chrono::steady_clock::now()-t0)*idle);
            while(rest.count()>0&&!stop()){const auto step=std::min(rest,std::chrono::microseconds(10000));std::this_thread::sleep_for(step);rest-=step;}}
    };
    Tensor f,t,u,a;conv2d(x,0,net.head,f,threads);
    for(const auto& b:net.blocks){
        if(stop())return {};
        conv2d(f,0,b.mix1,t,threads);
        for(auto& v:t.v)v=0.5f*v*(1.f+std::erf(v*0.70710678118654752f));
        conv2d(t,0,b.mix2,u,threads);
        conv2d(u,0,b.lk,t,threads); // large kernel on the first n channels only
        std::copy(t.v.begin(),t.v.end(),u.v.begin());
        conv2d(u,0,b.attn,a,threads);
        for(std::size_t i=0;i<u.v.size();++i)u.v[i]*=1.f/(1.f+std::exp(-a.v[i]));
        conv2d(u,0,b.refine,t,threads);
        for(std::size_t i=0;i<f.v.size();++i)f.v[i]+=t.v[i];
    }
    if(stop())return {};
    conv2d(f,0,net.tail,t,threads);
    const int s=net.scale;Tensor y{3,x.h*s,x.w*s,std::vector<float>(std::size_t(3)*x.h*s*x.w*s)};
    for(int c=0;c<3;++c)for(int i=0;i<s;++i)for(int j=0;j<s;++j){const float* src=t.plane((c*s+i)*s+j);float* dst=y.plane(c);
        for(int yy=0;yy<x.h;++yy)for(int xx=0;xx<x.w;++xx)dst[std::size_t(yy*s+i)*y.w+xx*s+j]=src[std::size_t(yy)*x.w+xx]+x.plane(c)[std::size_t(yy)*x.w+xx];
    }
    return y;
}

// Icon Lab plksr_rep.upscale + plksr_compare: grey mask (0..255) to R=G=B,
// reflect-pad by up to 8 px, run, crop, clamp, average the three channels.
inline std::optional<std::vector<float>> upscale_mean(const Network& net,const std::vector<std::uint8_t>& mask,int w,int h,int threads=1,const std::atomic<bool>* cancel=nullptr,float idle=0){
    if(w<2||h<2||w>256||h>256||mask.size()!=std::size_t(w)*h)return {};
    const int m=std::min({8,w-1,h-1}),pw=w+2*m,ph=h+2*m;
    auto reflect=[](int i,int n){if(i<0)i=-i;if(i>=n)i=2*(n-1)-i;return i;};
    Tensor x{3,ph,pw,std::vector<float>(std::size_t(3)*pw*ph)};
    for(int y=0;y<ph;++y)for(int xx=0;xx<pw;++xx){const float v=mask[std::size_t(reflect(y-m,h))*w+reflect(xx-m,w)]/255.f;for(int c=0;c<3;++c)x.plane(c)[std::size_t(y)*pw+xx]=v;}
    auto y=forward(net,x,threads,cancel,idle);if(!y)return {};
    const int s=net.scale,ow=w*s,oh=h*s,o=m*s;std::vector<float> out(std::size_t(ow)*oh);
    for(int yy=0;yy<oh;++yy)for(int xx=0;xx<ow;++xx){float sum=0;for(int c=0;c<3;++c)sum+=std::clamp(y->plane(c)[std::size_t(yy+o)*y->w+xx+o],0.f,1.f);
        if(!std::isfinite(sum))return {};out[std::size_t(yy)*ow+xx]=sum/3.f;}
    return out;
}
// (mean * 255 + 0.5) truncated to 8 bits, as plksr_compare.py saves it.
inline std::optional<std::vector<std::uint8_t>> upscale_mask(const Network& net,const std::vector<std::uint8_t>& mask,int w,int h,int threads=1,const std::atomic<bool>* cancel=nullptr,float idle=0){
    auto f=upscale_mean(net,mask,w,h,threads,cancel,idle);if(!f)return {};
    std::vector<std::uint8_t> out(f->size());
    for(std::size_t i=0;i<out.size();++i)out[i]=std::uint8_t(std::clamp(std::floor((*f)[i]*255.f+.5f),0.f,255.f));
    return out;
}
}
