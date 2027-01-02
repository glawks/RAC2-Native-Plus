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
    // 1.38: this canvas is that much finer than the other pages', so the
    // rims come out as thick as theirs.
    const Frame frame{m,1.f,1.38f};
    // One outline round everything: grid, preview, ammo and name. Until
    // 0.2.1-dev.5 the lower two had outlines of their own, whose points ran
    // into the grid's corner and into each other.
    frame.rim({{225,82},{270,36},{1323,36},{1392,105},{1392,185},{1373,205},{1373,421},{1316,478},{814,478},{792,500},
        {792,669},{814,691},{1348,691},{1393,736},{1393,834},{1348,879},{587,879},{470,762},{276,762},{225,713},{225,694},{246,694},{246,133},{225,133}},5.5f);
    // Title plate.
    polygon(m,{{257,71},{280,49},{758,49},{758,101},{257,101}},light);
    polygon(m,{{261,73},{282,53},{753,53},{753,96},{261,96}},panel);
    // The original native preview image is still rendered; leave its entire
    // chamfered image clear, with a small margin for filtering.
    frame.rim({{786,83},{813,55},{1323,55},{1353,84},{1353,412},{1307,458},{814,458},{786,431}});
    polygon(m,{{812,60},{1320,60},{1347,86},{1347,408},{1321,433},{812,433}},clear);
    // Safe openings around all native icons, XP bars and the animated cursor.
    // Match the outer slot silhouette to avoid a scenery-coloured halo.
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){float x=269.f+129.8f*c,y=124.f+104.9f*r;cell_outline(m,x,y,clear);xp_opening(m,x,y);}
    // Ammo plate, and the name plate with Exit under it: the same gap to the
    // outline and to each other.
    polygon(m,{{812,708},{1341,708},{1376,743},{1376,778},{803,778},{786,761},{786,734}},light);
    polygon(m,{{814,713},{1339,713},{1371,745},{1371,773},{805,773},{791,759},{791,736}},panel);
    polygon(m,{{516,785},{1376,785},{1376,828},{1342,862},{593,862}},light);
    polygon(m,{{528,790},{1371,790},{1371,826},{1340,857},{595,857}},panel);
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
// One bought weapon mod: its icon in a dark well, its name beside it. The two
// rows stand where the game has them, between the preview and the ammo plate,
// with the same gap to the page's outline and to each other. `open` leaves the
// well clear for the game's own icon.
namespace mod_row {
constexpr float left=801,right=1393,rows[]={487,589},height=93,pad=2; // on the page's canvas
constexpr int w=int(right-left+2*pad),h=int(height+2*pad);
constexpr float well=112,icon_x=left+well*.5f+2,text_l=left+well+12,text_r=right-22;
inline Mask mask(bool open){
    Mask m(w,h);
    const Frame frame{m,1.f,1.38f};
    constexpr float l=pad,r=w-pad,t=pad,b=h-pad,c=20;
    frame.rim({{l+c,t},{r-c,t},{r,t+c},{r,b-c},{r-c,b},{l+c,b},{l,b-c},{l,t+c}},5.5f);
    polygon_on(m,w,h,{{l+well,t+3},{l+well+5,t+3},{l+well+5,b-3},{l+well,b-3}},trim);
    polygon_on(m,w,h,{{l+c+2,t+5.5f},{l+well,t+5.5f},{l+well,b-5.5f},{l+c+2,b-5.5f},{l+5.5f,b-c-2},{l+5.5f,t+c+2}},open?clear:shadow);
    return m;
}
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
