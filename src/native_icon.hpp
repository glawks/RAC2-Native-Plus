// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// Native+ icon processing, with optional upstream xBRZ edge-aware scaling.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include <utility>
#ifdef NATIVEPLUS_WITH_XBRZ
#include <xbrz.h>
#endif

namespace nativeplus::icons {
using Byte = std::uint8_t;
struct Image { int w=0, h=0; std::vector<Byte> rgba; };
struct View { const Byte* data=nullptr; std::size_t size=0; };
enum class Upscaler { bicubic=0, xbrz=1, hybrid=2, glawks_adaptive=3, glawks_standard=4, glawks_detail=5, glawks_thin=6, glawks_precision=7, glawks_plksr_detail=8 };
inline const char* upscaler_name(Upscaler value) {
    switch(value){case Upscaler::xbrz:return "xbrz";case Upscaler::hybrid:return "hybrid";case Upscaler::glawks_adaptive:return "glawks_adaptive";case Upscaler::glawks_standard:return "glawks_standard";case Upscaler::glawks_detail:return "glawks_detail";case Upscaler::glawks_thin:return "glawks_thin";case Upscaler::glawks_precision:return "glawks_precision";case Upscaler::glawks_plksr_detail:return "glawks_plksr_detail";default:return "bicubic";}
}
struct Options { int size=256; float padding=0.10f; float contrast=1.0f; bool outline=false; Upscaler upscaler=Upscaler::bicubic; };
inline bool valid(const Image& im) { return im.w>0 && im.h>0 && im.w<=1024 && im.h<=1024 && im.rgba.size()==std::size_t(im.w)*im.h*4; }
inline Byte quantize(float x) {return Byte(std::lround(std::clamp(x,0.f,1.f)*255.f));}
inline float ramp(float a,float b,float x) { float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3-2*t); }

// Decode PS2 indexed texture. CSM1 interchanges entries 8..15 and 16..23
// within each block of 32; GS 0x80 is fully opaque. The caller owns the input.
inline std::optional<Image> decode_indexed(View indices, View clut, int w, int h, bool csm1=true, bool gs_alpha=true) {
    if(w<=0||h<=0||w>1024||h>1024||!indices.data||!clut.data||indices.size<std::size_t(w)*h||clut.size<1024) return {};
    Image out{w,h,std::vector<Byte>(std::size_t(w)*h*4)};
    for(std::size_t i=0;i<std::size_t(w)*h;++i) {
        unsigned p=indices.data[i];
        if(csm1) p=(p & ~24u)|((p&8u)<<1)|((p&16u)>>1);
        const Byte* c=clut.data+4*p;
        std::copy_n(c,4,out.rgba.data()+4*i);
        if(gs_alpha) out.rgba[4*i+3]=Byte(std::min(255u,(unsigned(c[3])*255u+64u)/128u));
    }
    return out;
}

// Derive an opacity mask. Transparent input keeps its existing alpha.
// For opaque backgrounds, model the background using edge samples and an RGB
// distance metric. This is independent of the Spiral Wheel implementation.
// Reject doubtful masks instead of replacing a valid native icon with garbage.
inline std::optional<std::vector<float>> mask(const Image& im) {
    if(!valid(im)||im.w<4||im.h<4) return {};
    const int w=im.w,h=im.h; const std::size_t n=std::size_t(w)*h;
    std::vector<std::size_t> border;
    for(int y=0;y<h;++y) for(int x=0;x<w;++x)
        if(x==0||y==0||x==w-1||y==h-1) border.push_back(std::size_t(y)*w+x);
    std::vector<float> a(n); std::size_t transparent=0;
    for(auto i:border) transparent+=im.rgba[4*i+3]<32;
    if(transparent*2>=border.size()) {
        for(std::size_t i=0;i<n;++i) a[i]=im.rgba[4*i+3]/255.f;
    } else {
        // Pick the most representative edge colour (mode over quantised RGB
        // bins); include only similar samples so a dark frame won't dominate
        // the background model when corners contain decoration.
        // Use an inset ring as well: it tends to lie inside a decorative rim.
        if(w>=8&&h>=8) {
            border.clear();
            for(int y=1;y<h-1;++y) for(int x=1;x<w-1;++x)
                if(x==1||y==1||x==w-2||y==h-2) border.push_back(std::size_t(y)*w+x);
        }
        std::array<unsigned,512> hist{};
        auto bin=[&](std::size_t i){const auto* p=im.rgba.data()+4*i;return unsigned(p[0]>>5)*64u+unsigned(p[1]>>5)*8u+unsigned(p[2]>>5);};
        for(auto i:border) ++hist[bin(i)];
        unsigned peak=unsigned(std::max_element(hist.begin(),hist.end())-hist.begin());
        std::array<float,3> bg{}; unsigned count=0;
        for(auto i:border) if(bin(i)==peak) { for(int k=0;k<3;++k) bg[k]+=im.rgba[4*i+k]; ++count; }
        if(!count) return {};
        for(auto& v:bg) v/=float(count);
        auto distance=[&](std::size_t i){const auto* p=im.rgba.data()+4*i;float r=p[0]-bg[0],g=p[1]-bg[1],b=p[2]-bg[2];return std::sqrt((r*r+g*g+b*b)/3.f);};
        std::vector<float> samples; samples.reserve(border.size());
        for(auto i:border) samples.push_back(distance(i));
        std::sort(samples.begin(),samples.end());
        const float low=std::max(12.f,samples[samples.size()*3/4]+5.f);
        if(low>75.f) return {}; // no coherent background
        std::vector<float> ds(n);for(std::size_t i=0;i<n;++i) ds[i]=distance(i);
        auto sorted=ds; std::sort(sorted.begin(),sorted.end());
        const float high=std::max(low+18.f,sorted[n*9/10]*0.78f);
        if(sorted[n*9/10]<low+18.f) return {};
        for(std::size_t i=0;i<n;++i) a[i]=ramp(low,high,ds[i])*im.rgba[4*i+3]/255.f;
        // The outermost pixels often represent the old icon's tile border.
        for(int y=0;y<h;++y) for(int x=0;x<w;++x)
            if(x==0||y==0||x==w-1||y==h-1) a[std::size_t(y)*w+x]=0.f;
    }
    std::size_t filled=0;for(float v:a) filled+=v>0.5f;
    if(filled<4||filled*100>n*85) return {};
    return a;
}

// Catmull-Rom reconstruction with clamping to prevent ringing at alpha edges.
inline float cubic(float a,float b,float c,float d,float t) {
    return b+0.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
}
inline float sample(const std::vector<float>& m,int w,int h,float x,float y) {
    int ix=int(std::floor(x)),iy=int(std::floor(y));float tx=x-ix,ty=y-iy;
    auto at=[&](int px,int py){return px<0||py<0||px>=w||py>=h?0.f:m[std::size_t(py)*w+px];};
    float v[4];for(int k=-1;k<=2;++k) v[k+1]=cubic(at(ix-1,iy+k),at(ix,iy+k),at(ix+1,iy+k),at(ix+2,iy+k),tx);
    float low=std::min({at(ix,iy),at(ix+1,iy),at(ix,iy+1),at(ix+1,iy+1)}),high=std::max({at(ix,iy),at(ix+1,iy),at(ix,iy+1),at(ix+1,iy+1)});
    return std::clamp(cubic(v[0],v[1],v[2],v[3],ty),low,high);
}
// White straight-alpha silhouette: render with the current Native+ theme tint.
inline std::optional<Image> generate(const Image& source, Options opt={}) {
    if(opt.size<32||opt.size>512||!std::isfinite(opt.padding)||opt.padding<0.03f||opt.padding>0.35f||!std::isfinite(opt.contrast)||opt.contrast<0.5f||opt.contrast>2.f) return {};
    if(int(opt.upscaler)<0||int(opt.upscaler)>2)return {}; // Glawks uses its separate tracing pipeline.
    auto m=mask(source);if(!m)return {};
    int w=source.w,h=source.h;
    // xBRZ sees an alpha-aware neutral silhouette, not the coloured HUD tile.
    // Scale before outlining; otherwise the low-res outline itself gets enlarged.
    if(opt.upscaler!=Upscaler::bicubic){
#ifdef NATIVEPLUS_WITH_XBRZ
        const int factor=std::min(6,1024/std::max(w,h));
        if(factor<2)return {}; // keep native fallback for oversized source textures
        std::vector<std::uint32_t> input(m->size()),output(std::size_t(w*factor)*h*factor);
        for(std::size_t i=0;i<input.size();++i)input[i]=(std::uint32_t(quantize((*m)[i]))<<24)|0x00ffffffu;
        // Unbuffered ARGB avoids the large one-time colour lookup allocation.
        xbrz::scale(factor,input.data(),output.data(),w,h,xbrz::ColorFormat::ARGB_UNBUFFERED);
        w*=factor;h*=factor;m->resize(output.size());
        for(std::size_t i=0;i<output.size();++i)(*m)[i]=float(output[i]>>24)/255.f;
        // Hybrid: a small, symmetric binomial filter rounds residual corners
        // before bicubic reconstruction. Blend with the unsmoothed mask to
        // preserve thin features; constant regions are unchanged.
        if(opt.upscaler==Upscaler::hybrid){
            const auto raw=*m;
            auto at=[&](int x,int y){return x<0||y<0||x>=w||y>=h?0.f:raw[std::size_t(y)*w+x];};
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                const auto i=std::size_t(y)*w+x;
                float sum=0;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)sum+=at(x+dx,y+dy)*float((dx==0?2:1)*(dy==0?2:1));
                (*m)[i]=0.45f*raw[i]+0.55f*sum/16.f;
            }
        }
#else
        return {}; // no pretending bicubic is xBRZ in an offline test build
#endif
    }
    int x0=w,y0=h,x1=-1,y1=-1;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)if((*m)[std::size_t(y)*w+x]>0.12f){x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);}
    if(x1<x0||y1<y0)return {};
    const float cw=float(x1-x0+1),ch=float(y1-y0+1),scale=opt.size*(1-2*opt.padding)/std::max(cw,ch);
    const float cx=(x0+x1)*0.5f,cy=(y0+y1)*0.5f;
    Image out{opt.size,opt.size,std::vector<Byte>(std::size_t(opt.size)*opt.size*4,255)};
    // Bicubic reconstruction is separable. Compute the horizontal pass once
    // per source row and subpixel column, instead of repeating it for each
    // output row. Preserve the original four samples and local alpha clamp.
    struct Axis { int i; float t; };
    const int steps=opt.size*2;
    std::vector<Axis> xs(steps),ys(steps);
    auto axis=[](float v){const int i=int(std::floor(v));return Axis{i,v-i};};
    for(int i=0;i<steps;++i){
        const float sub=(i&1)?0.25f:-0.25f;
        xs[i]=axis(cx+(i/2+0.5f+sub-out.w*0.5f)/scale);
        ys[i]=axis(cy+(i/2+0.5f+sub-out.h*0.5f)/scale);
    }
    auto at=[&](int x,int y){return x<0||y<0||x>=w||y>=h?0.f:(*m)[std::size_t(y)*w+x];};
    std::vector<float> horizontal;
    if(opt.upscaler!=Upscaler::xbrz)horizontal.resize(std::size_t(h)*steps);
    if(opt.upscaler!=Upscaler::xbrz)for(int y=0;y<h;++y)for(int i=0;i<steps;++i){
        const auto a=xs[i];horizontal[std::size_t(y)*steps+i]=cubic(at(a.i-1,y),at(a.i,y),at(a.i+1,y),at(a.i+2,y),a.t);
    }
    auto h_at=[&](int i,int y){return y<0||y>=h?0.f:horizontal[std::size_t(y)*steps+i];};
    auto reconstructed=[&](int i,int j){
        const int x=xs[i].i,y=ys[j].i;
        const float a=at(x,y),b=at(x+1,y),c=at(x,y+1),d=at(x+1,y+1);
        const float lo=std::min({a,b,c,d}),hi=std::max({a,b,c,d});
        if(lo==hi)return lo;
        if(opt.upscaler==Upscaler::xbrz){
            const float tx=xs[i].t,ty=ys[j].t;
            return (a+(b-a)*tx)*(1-ty)+(c+(d-c)*tx)*ty;
        }
        return std::clamp(cubic(h_at(i,y-1),h_at(i,y),h_at(i,y+1),h_at(i,y+2),ys[j].t),lo,hi);
    };
    for(int y=0;y<out.h;++y)for(int x=0;x<out.w;++x){
        float alpha=0;
        for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)alpha+=reconstructed(2*x+dx,2*y+dy)*0.25f;
        if(alpha>0.f&&alpha<1.f&&opt.contrast!=1.f){const float a=std::pow(alpha,opt.contrast),b=std::pow(1.f-alpha,opt.contrast);alpha=a/(a+b);}
        out.rgba[4*(std::size_t(y)*out.w+x)+3]=quantize(alpha);
    }
    if(opt.outline) {
        // Inside contour: subtract an eroded copy of the reconstructed alpha.
        // A circular kernel preserves corners and keeps narrow details visible.
        // Scale the stroke with the texture size (8 px at 256 px).
        const int r=std::max(1,opt.size/32);
        std::vector<Byte> alpha(std::size_t(out.w)*out.h);
        for(std::size_t i=0;i<alpha.size();++i)alpha[i]=out.rgba[4*i+3];
        std::vector<std::pair<int,int>> disk;
        for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)
            if(dx*dx+dy*dy<=r*r)disk.emplace_back(dx,dy);
        for(int y=0;y<out.h;++y)for(int x=0;x<out.w;++x){
            const auto i=std::size_t(y)*out.w+x;
            if(!alpha[i])continue;
            Byte inner=alpha[i];
            for(auto [dx,dy]:disk){
                const int px=x+dx,py=y+dy;
                if(px<0||py<0||px>=out.w||py>=out.h){inner=0;break;}
                inner=std::min(inner,alpha[std::size_t(py)*out.w+px]);
                if(!inner)break;
            }
            out.rgba[4*i+3]=Byte(alpha[i]-inner);
        }
    }
    return out;
}
} // namespace nativeplus::icons
