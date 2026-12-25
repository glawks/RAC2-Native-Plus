// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
// Original procedural artwork, traced from the 1649x928 reference screenshot.
// Coordinates are reference-picture pixels, mapped by the existing native aspect
// transform. No game assets are embedded. Masks contain no native content pixels.
namespace classic_weapons {
constexpr int width=1649,height=928;
struct Point { float x,y; };
using Poly=std::initializer_list<Point>;
enum Ink : uint8_t { clear=0, panel=1, trim=2, light=3, shadow=4 };
// Ink per sample, `samples` x `samples` of them for each texture pixel, so
// slanted edges get partial coverage instead of whole-pixel steps (dev.115).
constexpr int samples=4;
struct Mask {
    int w,h;
    std::vector<uint8_t> ink;
    Mask(int width_,int height_):w(width_),h(height_),ink(size_t(width_)*samples*height_*samples,uint8_t(clear)){}
    // The ink at the centre of texture pixel (x, y).
    uint8_t at(int x,int y) const {return ink[(size_t(y)*samples+samples/2)*w*samples+size_t(x)*samples+samples/2];}
};
inline void polygon_on(Mask& mask,int w,int h,const Point* first,const Point* last,Ink ink){
    // Scanline rasterisation on the sample grid. Later polygons replace
    // earlier ones, so every sample belongs to one ink.
    const int sw=w*samples,sh=h*samples;
    for(int y=0;y<sh;++y){
        const float sy=(y+.5f)/samples;
        float hits[32];int n=0;
        auto a=*(last-1);
        for(const Point* at=first;at!=last;++at){const auto b=*at;if((a.y>sy)!=(b.y>sy)&&n<32)hits[n++]=a.x+(sy-a.y)*(b.x-a.x)/(b.y-a.y);a=b;}
        std::sort(hits,hits+n);
        for(int i=0;i+1<n;i+=2){int l=std::clamp(int(std::ceil(hits[i]*samples-.5f)),0,sw),r=std::clamp(int(std::ceil(hits[i+1]*samples-.5f)),0,sw);std::fill(mask.ink.begin()+size_t(y)*sw+l,mask.ink.begin()+size_t(y)*sw+r,uint8_t(ink));}
    }
}
inline void polygon_on(Mask& mask,int w,int h,Poly pts,Ink ink){polygon_on(mask,w,h,pts.begin(),pts.end(),ink);}
inline void polygon(Mask& mask,Poly pts,Ink ink){polygon_on(mask,width,height,pts,ink);}
inline void octagon(Mask& m,float l,float t,float r,float b,float cut,Ink ink){polygon(m,{{l+cut,t},{r-cut,t},{r,t+cut},{r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut},{l,t+cut}},ink);}
using Shape=std::vector<Point>;
// Move every edge of a closed outline inwards by d (outwards if negative).
// `ax` is how much wider than high one unit of the picture is.
inline Shape inset(const Shape& in,float d,float ax){
    const size_t n=in.size();Shape p=in,out(n);
    for(auto& q:p)q.x*=ax;
    float area=0;
    for(size_t i=0;i<n;++i){const auto a=p[i],b=p[(i+1)%n];area+=a.x*b.y-b.x*a.y;}
    if(area<0)d=-d;
    const auto normal=[](Point a,Point b){const float x=b.x-a.x,y=b.y-a.y,l=std::max(1e-3f,std::sqrt(x*x+y*y));return Point{-y/l,x/l};};
    for(size_t i=0;i<n;++i){
        const auto u=normal(p[(i+n-1)%n],p[i]),v=normal(p[i],p[(i+1)%n]);
        const float k=d/std::max(.3f,1.f+u.x*v.x+u.y*v.y);
        out[i]={(p[i].x+(u.x+v.x)*k)/ax,p[i].y+(u.y+v.y)*k};
    }
    return out;
}
// The Default theme's frames (dev.123), all taken from the first pause menu:
// 45-degree cuts, rims of one thickness, and a solid dark line or surround
// where the game's art would show. A rim is as thick at the sides as at the
// top: a 768 x 672 canvas unit is 7/6 as wide as it is high (`ax`).
struct Frame {
    Mask& mask;float ax=7.f/6.f,unit=1.f;
    void fill(const Shape& p,Ink ink) const {polygon_on(mask,mask.w,mask.h,p.data(),p.data()+p.size(),ink);}
    // One rim: a page's outline, or a window inside a page.
    void rim(const Shape& p,float thick=4.5f,Ink centre=panel) const {fill(p,trim);fill(inset(p,thick*unit,ax),centre);}
    // The first menu's double rim: outer rim, dark line, inner line. For
    // everything that stands on its own.
    void twin(const Shape& p,Ink centre=panel) const {
        fill(p,trim);fill(inset(p,5.f*unit,ax),shadow);
        fill(inset(p,7.5f*unit,ax),trim);fill(inset(p,9.5f*unit,ax),centre);
    }
    // A window on the game's own picture: rim, surround, opening.
    void view(const Shape& p,const Shape& opening,float thick=4.5f,Ink surround=shadow) const {rim(p,thick,surround);fill(opening,clear);}
};
inline Shape cut_box(float l,float t,float r,float b,float cx,float cy){
    return {{l+cx,t},{r-cx,t},{r,t+cy},{r,b-cy},{r-cx,b},{l+cx,b},{l,b-cy},{l,t+cy}};
}
// Classic cells have a distinct lower XP tab, not a simple octagon.
inline void cell_outline(Mask& m,float x,float y,Ink ink){
    polygon(m,{{x+19,y},{x+96,y},{x+116,y+19},{x+116,y+75},
       {x+98,y+94},{x+18,y+94},{x,y+75},{x,y+19}},ink);
}
inline void xp_opening(Mask& m,float x,float y){
    // Native bar runs from reference y=204 to 215 in row 0, including
    // the filter fringe. Keep the bar above the replacement bottom lip.
    polygon(m,{{x+19,y+79},{x+98,y+79},{x+98,y+92},{x+19,y+92}},clear);
}
inline Mask shell(){
    Mask m(width,height);
    // Connected left shell and preview: an outer rim and one fill. The dark
    // inset it had until dev.115 was a second shade that broke off at the
    // title plate and the grid (dev.116).
    polygon(m,{{225,82},{270,36},{1323,36},{1392,105},{1392,185},{1373,205},{1373,421},{1316,478},{814,478},{792,500},{792,676},{817,700},{785,762},{276,762},{225,713},{225,694},{246,694},{246,133},{225,133}},trim);
    polygon(m,{{235,86},{275,45},{1319,45},{1382,109},{1382,181},{1363,201},{1363,417},{1312,468},{809,468},{781,495},{781,680},{804,703},{766,752},{280,752},{254,727},{254,124},{235,124}},panel);
    // Continuous lower title bevel joins the left grid rail. The native
    // fill starts on a diagonal here, so do not leave a clear notch.
    polygon(m,{{246,133},{274,106},{764,106},{764,45},{772,45},
        {772,113},{278,113},{254,137},{246,137}},trim);
    // title recess. Separate outlines preserve the characteristic slanted left end.
    polygon(m,{{257,71},{280,49},{758,49},{758,101},{257,101}},light);
    polygon(m,{{261,73},{282,53},{753,53},{753,96},{261,96}},panel);
    // The original native preview image is still rendered; leave its entire
    // chamfered image clear, with a small margin for filtering.
    polygon(m,{{786,83},{813,55},{1323,55},{1353,84},{1353,412},{1307,458},{814,458},{786,431}},trim);
    // Exact preview bounds with a small safety margin; the wide lower blue
    // lip contains the original-style dark decorative XP trough.
    Frame{m,1.f,1.38f}.fill(inset({{786,83},{813,55},{1323,55},{1353,84},{1353,412},{1307,458},{814,458},{786,431}},6.f,1.f),shadow);
    polygon(m,{{812,60},{1320,60},{1347,86},{1347,408},{1321,433},{812,433}},clear);
    polygon(m,{{884,440},{1293,440},{1293,446},{884,446}},trim);
    // Safe openings around all native icons, XP bars and the animated cursor.
    // Match the outer slot silhouette to avoid a scenery-coloured halo.
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){float x=269.f+129.8f*c,y=124.f+104.9f*r;cell_outline(m,x,y,clear);xp_opening(m,x,y);}
    // Ammo plate and long name/footer plate, with the original stepped exit end.
    polygon(m,{{809,691},{1348,691},{1393,735},{1393,778},{778,778},{750,753}},trim);
    polygon(m,{{812,701},{1344,701},{1383,739},{1383,777},{786,777},{762,753}},shadow);
    polygon(m,{{810,705},{1340,705},{1378,742},{1378,776},{787,776},{763,751}},light);
    polygon(m,{{812,710},{1337,710},{1373,745},{1373,772},{790,772},{771,751}},panel);
    polygon(m,{{520,780},{1393,780},{1393,836},{1348,879},{1189,879},{1171,863},{795,863},{779,879},{590,879},{501,791}},trim);
    polygon(m,{{524,782},{1383,782},{1383,831},{1344,869},{1193,869},{1175,854},{578,854},{511,791}},shadow);
    polygon(m,{{527,783},{1378,783},{1378,829},{1341,866},{1195,866},{1179,852},{580,852},{518,791}},light);
    polygon(m,{{530,788},{1373,788},{1373,827},{1339,861},{1198,861},{1181,847},{582,847},{525,791}},panel);
    return m;
}
inline Mask slots(){
    Mask m(width,height);
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){float x=269.f+129.8f*c,y=124.f+104.9f*r;
        // Separate eight-sided ring, never fill over the native backdrop or icon.
        cell_outline(m,x,y,trim);
        octagon(m,x+5,y+5,x+111,y+79,16,clear);
        xp_opening(m,x,y);
    }
    return m;
}
// Shade only the empty side/corner margins of unselected cells. This is
// a separate translucent layer; the icon envelope and meter stay clear.
// The selected slot is omitted at draw time to preserve its animated cursor.
inline Mask slot_margins(){
    Mask m(width,height);
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){float x=269.f+129.8f*c,y=124.f+104.9f*r;
        octagon(m,x+6,y+6,x+110,y+78,16,shadow);
        // Conservative content envelope: allow for all icon shapes, filtering,
        // and per-row fractional placement. Never shade the meter.
        polygon(m,{{x+17,y+7},{x+100,y+7},{x+100,y+78},{x+17,y+78}},clear);
        xp_opening(m,x,y);
    }
    return m;
}
// Samples of each ink in every texture pixel, 0 to samples * samples.
using Coverage=std::array<std::vector<uint8_t>,5>;
inline Coverage coverage(const Mask& m){
    Coverage out;for(auto& plane:out)plane.assign(size_t(m.w)*m.h,0);
    const uint8_t* s=m.ink.data();
    for(int y=0;y<m.h*samples;++y){
        size_t i=size_t(y/samples)*m.w;
        for(int x=0;x<m.w;++x,++i)for(int k=0;k<samples;++k)++out[*s++][i];
    }
    return out;
}
constexpr unsigned bit(Ink ink){return 1u<<ink;}
// White texture of one ink for a page whose inks are separate tinted images.
// `over` names the opaque inks drawn after it. Where two inks share a pixel,
// plain coverage would let the game show through the seam (half over half is
// only three quarters), so this ink fills all that the inks over it leave,
// and runs one pixel under them so that smooth sampling stays closed too.
inline std::vector<uint8_t> rgba(const Coverage& c,int w,int h,Ink ink,unsigned over=0){
    constexpr int full=samples*samples;
    const size_t n=size_t(w)*h;
    std::vector<uint8_t> hidden(n,0),out(n*4,255);
    for(int k=1;k<5;++k)if(over&(1u<<k))for(size_t i=0;i<n;++i)hidden[i]=uint8_t(hidden[i]+c[k][i]);
    for(size_t i=0;i<n;++i){const int left=full-hidden[i];out[4*i+3]=left?uint8_t((c[ink][i]*255+left/2)/left):0;}
    if(over)for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const size_t i=size_t(y)*w+x;if(hidden[i]!=full)continue;
        uint8_t alpha=0;
        for(int yy=std::max(0,y-1);yy<=std::min(h-1,y+1);++yy)for(int xx=std::max(0,x-1);xx<=std::min(w-1,x+1);++xx){
            const size_t j=size_t(yy)*w+xx;if(hidden[j]!=full)alpha=std::max(alpha,out[4*j+3]);
        }
        out[4*i+3]=alpha;
    }
    return out;
}
// One finished texture: colours[ink] is 0xRRGGBBAA. Averaged premultiplied,
// stored as straight RGBA.
inline std::vector<uint8_t> resolve(const Mask& m,const std::array<uint32_t,5>& colours){
    const auto c=coverage(m);
    std::vector<uint8_t> out(size_t(m.w)*m.h*4);
    for(size_t i=0;i<size_t(m.w)*m.h;++i){
        unsigned a=0,r=0,g=0,b=0;
        for(int k=0;k<5;++k){const uint32_t v=colours[k];const unsigned al=(v&255u)*c[k][i];
            a+=al;r+=(v>>24)*al;g+=((v>>16)&255u)*al;b+=((v>>8)&255u)*al;}
        if(a){out[4*i]=uint8_t(r/a);out[4*i+1]=uint8_t(g/a);out[4*i+2]=uint8_t(b/a);out[4*i+3]=uint8_t(a/(samples*samples));}
    }
    return out;
}
}
