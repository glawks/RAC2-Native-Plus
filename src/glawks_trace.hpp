// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "native_icon.hpp"
#include "plksr_rep.hpp"
#include <memory>
#include <string>
#ifdef NATIVEPLUS_WITH_POTRACE
#include <potracelib.h>
#endif
namespace nativeplus::icons {
// Icon Lab 0.12 profiles. Radii refer to a 128-pixel mask; stroke is in
// working-mask pixels (256px for xBRZ). The port uses native Gaussian and
// supersampled vector rasterisation, not Pillow / the Potrace PGM backend.
// plksr_detail (Icon Lab 0.13) traces a PLKSR-Rep mask with Detail settings.
enum class GlawksProfile { standard, detail, thin, precision, plksr_detail };
// Adaptive v3 (tools/glawks-adaptive-v3.json): PLKSR + Detail everywhere
// except Blitz Gun (item 26) and Visibomb Gun (item 14), which stay Standard.
inline GlawksProfile adaptive_profile(int item) {
    return item==26||item==14?GlawksProfile::standard:GlawksProfile::plksr_detail;
}
inline const char* profile_name(GlawksProfile p){
    switch(p){case GlawksProfile::detail:return "detail";case GlawksProfile::thin:return "thin";case GlawksProfile::precision:return "precision";
    case GlawksProfile::plksr_detail:return "plksr_detail";
    default:return "standard";}
}
// Keep the g1 cache identifiers byte-for-byte for the xBRZ profiles; PLKSR
// masks get their own g3 tag so no v2 (dev.66) mask is ever reused.
inline std::string profile_cache_tag(GlawksProfile p){
    return std::string(p==GlawksProfile::plksr_detail?"g3_":"g1_")+profile_name(p);
}
inline bool is_glawks(Upscaler s){return int(s)>=3&&int(s)<=8;}
inline GlawksProfile selected_profile(Upscaler s,int item){
    return s==Upscaler::glawks_adaptive?adaptive_profile(item):s==Upscaler::glawks_detail?GlawksProfile::detail:s==Upscaler::glawks_thin?GlawksProfile::thin:s==Upscaler::glawks_precision?GlawksProfile::precision:s==Upscaler::glawks_plksr_detail?GlawksProfile::plksr_detail:GlawksProfile::standard;
}
struct TraceParams { double blur,close,contrast; int sharpen,threshold,stroke; double alphamax,tolerance; };
inline TraceParams trace_params(GlawksProfile p){
    switch(p){
    // blur, close, contrast, sharpen %, threshold, stroke, alphamax, tolerance
    case GlawksProfile::detail:case GlawksProfile::plksr_detail:return {.85,0,1.75,100,112,0,.65,.05};
    case GlawksProfile::thin:return {1.25,.5,2.5,75,112,0,.65,.05};
    case GlawksProfile::precision:return {.60,0,2,100,128,-1,.40,.01};
    default:return {1.50,1,1,75,112,0,.65,.05};
    }
}
inline std::vector<Byte> gaussian_mask(const std::vector<Byte>& a,int w,int h,double sigma){
    if(sigma<=0)return a;
    int r=std::max(1,int(std::ceil(3*sigma)));std::vector<double> weights(2*r+1);double sum=0;
    for(int k=-r;k<=r;++k){auto v=std::exp(-double(k*k)/(2*sigma*sigma));weights[k+r]=v;sum+=v;}
    for(auto& v:weights)v/=sum;
    std::vector<double> tmp(a.size());std::vector<Byte> out(a.size());
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){double v=0;for(int k=-r;k<=r;++k)v+=a[std::size_t(y)*w+std::clamp(x+k,0,w-1)]*weights[k+r];tmp[std::size_t(y)*w+x]=v;}
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){double v=0;for(int k=-r;k<=r;++k)v+=tmp[std::size_t(std::clamp(y+k,0,h-1))*w+x]*weights[k+r];out[std::size_t(y)*w+x]=Byte(std::clamp(std::lround(v),0l,255l));}
    return out;
}
inline std::vector<Byte> square_filter(const std::vector<Byte>& a,int w,int h,int r,bool dilate){
    std::vector<Byte> out(a.size());
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){int v=dilate?0:255;
        for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx){int px=x+dx,py=y+dy;int s=(px<0||px>=w||py<0||py>=h)?0:a[std::size_t(py)*w+px];v=dilate?std::max(v,s):std::min(v,s);}
        out[std::size_t(y)*w+x]=Byte(v);
    }return out;
}
inline std::vector<Byte> trace_input(const Image& im,GlawksProfile p){
    if(!valid(im))return {};
    auto q=trace_params(p);const int w=im.w,h=im.h;double scale=std::max(w,h)/128.;std::vector<Byte> a(std::size_t(w)*h);
    for(std::size_t i=0;i<a.size();++i)a[i]=im.rgba[i*4+3];
    a=gaussian_mask(a,w,h,q.blur*scale);
    if(q.close>0){int r=std::max(1,int(q.close*scale+.5));a=square_filter(square_filter(a,w,h,r,true),w,h,r,false);}
    if(q.contrast!=1)for(auto& v:a)v=Byte(std::clamp(std::lround(128+(v-128)*q.contrast),0l,255l));
    if(q.sharpen){auto b=gaussian_mask(a,w,h,std::max(.1,.8*scale));for(std::size_t i=0;i<a.size();++i)a[i]=Byte(std::clamp(std::lround(a[i]+(int(a[i])-int(b[i]))*q.sharpen/100.),0l,255l));}
    if(q.stroke)a=square_filter(a,w,h,std::abs(q.stroke),q.stroke>0);
    for(auto& v:a)v=v>=q.threshold?255:0;
    return a;
}
inline void apply_trace_outline(Image& im){
    const int w=im.w,h=im.h,r=std::max(1,w/32);std::vector<Byte> a(std::size_t(w)*h);
    for(std::size_t i=0;i<a.size();++i)a[i]=im.rgba[4*i+3];
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){auto i=std::size_t(y)*w+x;if(!a[i])continue;int inner=a[i];
        for(int dy=-r;dy<=r&&inner;++dy)for(int dx=-r;dx<=r&&inner;++dx)if(dx*dx+dy*dy<=r*r){int px=x+dx,py=y+dy;inner=std::min(inner,px<0||px>=w||py<0||py>=h?0:int(a[std::size_t(py)*w+px]));}
        im.rgba[4*i+3]=Byte(a[i]-inner);
    }
}
#ifdef NATIVEPLUS_WITH_POTRACE
// Potrace returns closed contours; fill by even-odd scanline coverage to
// retain holes and disjoint shapes. All work is CPU only, with bounded sizes.
struct TracePoint { double x,y; };
struct TraceEdge { TracePoint a,b; };
inline std::optional<Image> trace_mask(const Image& source,GlawksProfile profile,bool outline=false){
    if(!valid(source)||source.w>512||source.h>512)return {};
    const auto a=trace_input(source,profile);const int w=source.w,h=source.h;
    if(std::none_of(a.begin(),a.end(),[](Byte v){return v!=0;}))return {};
    constexpr int bits=8*sizeof(potrace_word);const int stride=(w+bits-1)/bits;
    std::vector<potrace_word> words(std::size_t(stride)*h,0);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(a[std::size_t(y)*w+x])words[std::size_t(y)*stride+x/bits]|=potrace_word(1)<<(bits-1-x%bits);
    potrace_bitmap_t bm{w,h,stride,words.data()};
    std::unique_ptr<potrace_param_t,decltype(&potrace_param_free)> params(potrace_param_default(),potrace_param_free);
    if(!params)return {};
    auto q=trace_params(profile);params->turdsize=0;params->alphamax=q.alphamax;params->opttolerance=q.tolerance;params->opticurve=1;
    std::unique_ptr<potrace_state_t,decltype(&potrace_state_free)> state(potrace_trace(params.get(),&bm),potrace_state_free);
    if(!state||state->status!=POTRACE_STATUS_OK||!state->plist)return {};
    std::vector<TraceEdge> edges;double x0=w,y0=h,x1=0,y1=0;
    auto edge=[&](TracePoint p,TracePoint v){
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(v.x)||!std::isfinite(v.y))return false;
        x0=std::min({x0,p.x,v.x});x1=std::max({x1,p.x,v.x});y0=std::min({y0,p.y,v.y});y1=std::max({y1,p.y,v.y});
        if(p.y!=v.y)edges.push_back({p,v});return edges.size()<500000;
    };
    auto point=[](const potrace_dpoint_t& p){return TracePoint{p.x,p.y};};
    for(auto* path=state->plist;path;path=path->next){
        const auto& c=path->curve;if(c.n<=0||c.n>100000)return {};
        TracePoint start=point(c.c[c.n-1][2]);
        for(int j=0;j<c.n;++j){TracePoint end=point(c.c[j][2]);
            if(c.tag[j]==POTRACE_CORNER){auto mid=point(c.c[j][1]);if(!edge(start,mid)||!edge(mid,end))return {};}
            else if(c.tag[j]==POTRACE_CURVETO){auto p1=point(c.c[j][0]),p2=point(c.c[j][1]);TracePoint prev=start;
                double len=std::hypot(p1.x-start.x,p1.y-start.y)+std::hypot(p2.x-p1.x,p2.y-p1.y)+std::hypot(end.x-p2.x,end.y-p2.y);
                if(!std::isfinite(len))return {};int n=int(std::clamp(std::ceil(len*2),8.,256.));
                for(int k=1;k<=n;++k){double t=double(k)/n,u=1-t;TracePoint v{u*u*u*start.x+3*u*u*t*p1.x+3*u*t*t*p2.x+t*t*t*end.x,u*u*u*start.y+3*u*u*t*p1.y+3*u*t*t*p2.y+t*t*t*end.y};if(!edge(prev,v))return {};prev=v;}
            }else return {};
            start=end;
        }
    }
    if(edges.empty()||x1<=x0||y1<=y0)return {};
    // Normalize to the same 80% content area as Icon Lab's report.
    constexpr int size=256,ss=4,dim=size*ss;const double scale=204.8/std::max(x1-x0,y1-y0)*ss;
    const double ox=dim*.5-(x0+x1)*.5*scale,oy=dim*.5-(y0+y1)*.5*scale;
    for(auto& e:edges)for(auto* v:{&e.a,&e.b}){v->x=v->x*scale+ox;v->y=v->y*scale+oy;}
    std::vector<unsigned> coverage(size*size);std::vector<double> intersections;intersections.reserve(edges.size());
    for(int y=0;y<dim;++y){const double yy=y+.5;intersections.clear();
        for(const auto& e:edges)if((e.a.y<=yy&&yy<e.b.y)||(e.b.y<=yy&&yy<e.a.y))intersections.push_back(e.a.x+(yy-e.a.y)*(e.b.x-e.a.x)/(e.b.y-e.a.y));
        std::sort(intersections.begin(),intersections.end());
        for(std::size_t i=1;i<intersections.size();i+=2){int left=int(std::clamp(std::ceil(intersections[i-1]-.5),0.,double(dim))),right=int(std::clamp(std::ceil(intersections[i]-.5),0.,double(dim)));for(int x=left;x<right;++x)++coverage[std::size_t(y/ss)*size+x/ss];}
    }
    Image out{size,size,std::vector<Byte>(size*size*4,255)};
    for(std::size_t i=0;i<coverage.size();++i)out.rgba[4*i+3]=Byte((coverage[i]*255+ss*ss/2)/(ss*ss));
    if(std::none_of(coverage.begin(),coverage.end(),[](unsigned v){return v>0;}))return {};
    if(outline)apply_trace_outline(out);return out;
}
#endif
inline std::optional<Image> generate_glawks(const Image& src,GlawksProfile profile,bool outline){
    if(profile==GlawksProfile::plksr_detail)profile=GlawksProfile::detail; // xBRZ source for the same preset
#if defined(NATIVEPLUS_WITH_POTRACE) && defined(NATIVEPLUS_WITH_XBRZ)
    auto raw=generate(src,{256,.10f,1.f,false,Upscaler::xbrz});
    if(raw)return trace_mask(*raw,profile,outline);
#endif
    return {};
}
// Pillow Image.resize(..., BICUBIC) for 8-bit greyscale enlargement: Keys
// a=-0.5, support 2, window clipped at the edges and renormalised,
// horizontal pass to 8 bits first, then vertical (Pillow's order).
inline std::vector<Byte> bicubic_pil(const std::vector<Byte>& a,int w,int h,int ow,int oh){
    auto kernel=[](double x){x=std::abs(x);constexpr double A=-.5;return x<1?((A+2)*x-(A+3))*x*x+1:x<2?(((x-5)*x+8)*x-4)*A:0.;};
    struct Tap{int first;std::vector<double> k;};
    auto taps=[&](int in,int out){std::vector<Tap> t(out);const double scale=double(in)/out,support=2*std::max(1.,scale),ss=1/std::max(1.,scale);
        for(int o=0;o<out;++o){const double centre=(o+.5)*scale;int lo=std::max(0,int(centre-support+.5)),hi=std::min(in,int(centre+support+.5));
            std::vector<double> k;double sum=0;for(int x=lo;x<hi;++x){double v=kernel((x-centre+.5)*ss);k.push_back(v);sum+=v;}
            if(sum!=0)for(auto& v:k)v/=sum;t[o]={lo,std::move(k)};}
        return t;};
    // Pillow rounds coefficients to 22 fractional bits and accumulates in integers.
    auto apply=[](const Tap& t,auto at){long long acc=1ll<<21;for(std::size_t i=0;i<t.k.size();++i)acc+=std::llround(t.k[i]*(1<<22))*at(t.first+int(i));return Byte(std::clamp<long long>(acc>>22,0,255));};
    const auto tx=taps(w,ow),ty=taps(h,oh);std::vector<Byte> mid(std::size_t(ow)*h),out(std::size_t(ow)*oh);
    for(int y=0;y<h;++y)for(int x=0;x<ow;++x)mid[std::size_t(y)*ow+x]=apply(tx[x],[&](int i){return int(a[std::size_t(y)*w+i]);});
    for(int y=0;y<oh;++y)for(int x=0;x<ow;++x)out[std::size_t(y)*ow+x]=apply(ty[y],[&](int i){return int(mid[std::size_t(i)*ow+x]);});
    return out;
}
// Icon Lab 0.13 "PLKSR + Glawks Detail": neutral mask at native size ->
// PLKSR-Rep 4x -> Pillow bicubic 2x (256px for a 32px icon, the size the
// Glawks presets were tuned on) -> Potrace with the Detail preset. Returns
// nothing on any failure; the caller falls back to xBRZ Detail.
inline std::optional<std::vector<Byte>> plksr_source(const plksr::Network& net,const Image& src,int& w,int& h,int threads=1,const std::atomic<bool>* cancel=nullptr,float idle=0){
    auto m=mask(src);if(!m||src.w>64||src.h>64)return {};
    std::vector<Byte> grey(m->size());for(std::size_t i=0;i<grey.size();++i)grey[i]=quantize((*m)[i]);
    auto up=plksr::upscale_mask(net,grey,src.w,src.h,threads,cancel,idle);if(!up)return {};
    const int uw=src.w*net.scale,uh=src.h*net.scale;w=uw*2;h=uh*2;
    if(w>512||h>512)return {};
    return bicubic_pil(*up,uw,uh,w,h);
}
inline std::optional<Image> generate_plksr_detail(const plksr::Network& net,const Image& src,bool outline,int threads=1,const std::atomic<bool>* cancel=nullptr,float idle=0){
#ifdef NATIVEPLUS_WITH_POTRACE
    int w=0,h=0;auto a=plksr_source(net,src,w,h,threads,cancel,idle);if(!a)return {};
    Image im{w,h,std::vector<Byte>(std::size_t(w)*h*4,255)};
    for(std::size_t i=0;i<a->size();++i)im.rgba[4*i+3]=(*a)[i];
    return trace_mask(im,GlawksProfile::detail,outline);
#else
    (void)net;(void)src;(void)outline;(void)threads;(void)cancel;(void)idle;return {};
#endif
}
}
