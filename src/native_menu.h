// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "classic_weapons.h"

// Original procedural artwork for the Default pause theme's Options screens,
// traced by eye from the maintainer's native 2560x1440 captures. Coordinates
// are in a 2000-pixel-wide reference of that capture; each element renders
// at its own resolution with supersampled edges, so it stays sharp when
// scaled. No game assets are embedded.
namespace native_menu {
using classic_weapons::Point;
using Shape=std::vector<Point>;
enum Ink : uint8_t { none=0, panel=1, trim=2, light=3, shadow=4, cap=5 };
struct Layer { Shape points; uint8_t ink; };
using Art=std::vector<Layer>;

// Scanline fill of one polygon at `scale` output pixels per reference unit.
inline void fill(std::vector<uint8_t>& mask,int w,int h,const Shape& pts,uint8_t ink,float scale){
    if(pts.size()<3)return;
    std::vector<float> hits;
    for(int y=0;y<h;++y){
        const float sy=(y+.5f)/scale;
        hits.clear();
        auto a=pts.back();
        for(const auto& b:pts){if((a.y>sy)!=(b.y>sy))hits.push_back(a.x+(sy-a.y)*(b.x-a.x)/(b.y-a.y));a=b;}
        std::sort(hits.begin(),hits.end());
        for(size_t i=0;i+1<hits.size();i+=2){
            const int l=std::clamp(int(std::ceil(hits[i]*scale-.5f)),0,w),r=std::clamp(int(std::ceil(hits[i+1]*scale-.5f)),0,w);
            std::fill(mask.begin()+y*w+l,mask.begin()+y*w+r,ink);
        }
    }
}
// Render `art` (reference size rw x rh) to straight RGBA at `scale` output
// pixels per unit. colours[ink] is 0xRRGGBBAA; ink 0 is transparent.
inline std::vector<uint8_t> render(const Art& art,float rw,float rh,float scale,const std::array<uint32_t,6>& colours,int& w,int& h){
    constexpr int ss=3;
    w=std::max(1,int(std::lround(rw*scale)));h=std::max(1,int(std::lround(rh*scale)));
    const int bw=w*ss,bh=h*ss;
    std::vector<uint8_t> mask(size_t(bw)*bh,none);
    for(const auto& layer:art)fill(mask,bw,bh,layer.points,layer.ink,scale*ss);
    std::vector<uint8_t> pixels(size_t(w)*h*4,0);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        unsigned a=0,r=0,g=0,b=0;
        for(int j=0;j<ss;++j)for(int i=0;i<ss;++i){
            const uint32_t c=colours[mask[size_t(y*ss+j)*bw+x*ss+i]%colours.size()];const unsigned al=c&255u;
            a+=al;r+=((c>>24)&255u)*al;g+=((c>>16)&255u)*al;b+=((c>>8)&255u)*al;
        }
        auto* v=&pixels[(size_t(y)*w+x)*4];
        v[0]=uint8_t(a?r/a:0);v[1]=uint8_t(a?g/a:0);v[2]=uint8_t(a?b/a:0);v[3]=uint8_t(a/(ss*ss));
    }
    return pixels;
}
inline Shape rect(float l,float t,float r,float b){return {{l,t},{r,t},{r,b},{l,b}};}
inline Shape octagon(float l,float t,float r,float b,float c){return {{l+c,t},{r-c,t},{r,t+c},{r,b-c},{r-c,b},{l+c,b},{l,b-c},{l,t+c}};}
// Annulus segment, angles in degrees, 0 = right, counter-clockwise on screen.
inline Shape arc(float cx,float cy,float r0,float r1,float a0,float a1){
    Shape s;const int n=std::max(8,int(std::abs(a1-a0)/4));
    for(int i=0;i<=n;++i){const float a=(a0+(a1-a0)*i/n)*3.14159265f/180.f;s.push_back({cx+r1*std::cos(a),cy-r1*std::sin(a)});}
    for(int i=n;i>=0;--i){const float a=(a0+(a1-a0)*i/n)*3.14159265f/180.f;s.push_back({cx+r0*std::cos(a),cy-r0*std::sin(a)});}
    return s;
}
inline Shape disc(float cx,float cy,float r){Shape s;for(int i=0;i<48;++i){const float a=i*3.14159265f/24.f;s.push_back({cx+r*std::cos(a),cy+r*std::sin(a)});}return s;}
// A bar from (x0,y0) to (x1,y1), `t` thick.
inline Shape bar(float x0,float y0,float x1,float y1,float t){
    const float dx=x1-x0,dy=y1-y0,l=std::sqrt(dx*dx+dy*dy),nx=-dy/l*t/2,ny=dx/l*t/2;
    return {{x0+nx,y0+ny},{x1+nx,y1+ny},{x1-nx,y1-ny},{x0-nx,y0-ny}};
}

// Title banner with arrow end caps; 820 x 112.
constexpr float banner_w=820,banner_h=112;
inline Art banner(){
    return {
        {{{0,55},{55,0},{765,0},{820,55},{765,104},{600,104},{588,112},{232,112},{220,104},{55,104}},trim},
        {{{11,55},{59,7},{761,7},{809,55},{761,97},{597,97},{585,105},{235,105},{223,97},{59,97}},shadow},
        {{{17,55},{62,11},{758,11},{803,55},{758,93},{62,93}},panel},
        {{{20,55},{56,19},{56,91}},cap},
        {{{800,55},{764,19},{764,91}},cap},
        {rect(70,15,750,89),light},
        {rect(74,19,746,85),panel},
    };
}
// An Options row with chevrons at both ends; 570 x 66. The icon box sits just past the right point.
constexpr float row_w=570,row_h=66;
inline Art row(){
    return {
        {{{0,33},{33,0},{537,0},{570,33},{537,66},{33,66}},trim},
        {{{9,33},{36,6},{534,6},{561,33},{534,60},{36,60}},shadow},
        {{{15,33},{39,9},{531,9},{555,33},{531,57},{39,57}},panel},
    };
}
// Icon box at the end of each Options row; 136 x 76.
constexpr float box_w=136,box_h=76;
inline Art box(){
    return {
        {octagon(0,0,136,76,18),trim},
        {octagon(6,6,130,70,14),shadow},
        {octagon(9,9,127,67,12),panel},
    };
}
// Dark tie between a banner and the panel under it; 400 x 30.
constexpr float tab_w=400,tab_h=30;
inline Art tab(){return {
    {{{0,30},{0,0},{400,0},{400,30}},trim},
    {{{8,30},{8,0},{392,0},{392,30}},shadow}};}

// Row icons as white masks; 128 x 128. Unknown labels draw no icon.
enum class Icon { none, help, save, load, controller, keyboard, sound, camera, video, subtitles, quit, mods, star, television, vibration, planet };
inline Icon icon_for(const std::string& label){
    static const std::pair<const char*,Icon> known[]={{"HelpDesk",Icon::help},{"Save",Icon::save},{"Load",Icon::load},
        {"Controller",Icon::controller},{"Keyb. and Mouse",Icon::keyboard},{"Sound",Icon::sound},{"Camera",Icon::camera},
        {"Video",Icon::video},{"Subtitles",Icon::subtitles},{"Quit Game",Icon::quit},{"Mods",Icon::mods},{"Native+",Icon::star},
        {"Progressive Scan",Icon::television},{"Vibration",Icon::vibration},{"Planets",Icon::planet}};
    for(const auto& k:known)if(label==k.first)return k.second;
    return Icon::none;
}
inline Art icon(Icon which){
    Art a;
    const auto add=[&](Shape s,uint8_t ink=uint8_t(trim)){a.push_back({std::move(s),ink});};
    switch(which){
    case Icon::help: add(rect(48,14,80,114));add(rect(14,48,114,80));break;
    case Icon::save: add(octagon(16,18,112,110,10));add(octagon(26,28,102,100,6),none);
        add(arc(60,64,12,22,0,360));add(rect(82,56,96,72));break;
    case Icon::load: add(arc(64,64,30,44,50,330));add({{84,20},{108,52},{70,56}});break;
    case Icon::controller:
        add({{12,60},{30,38},{98,38},{116,60},{118,96},{102,108},{86,94},{42,94},{26,108},{10,96}});
        add(rect(26,62,50,70),none);add(rect(34,54,42,78),none);
        add(disc(84,58,6),none);add(disc(98,70,6),none);break;
    case Icon::keyboard:
        add(rect(8,34,120,98));add(rect(16,42,112,90),none);
        for(int r=0;r<2;++r)for(int c=0;c<6;++c)add(rect(22+15*c,48+14*r,32+15*c,57+14*r));
        add(rect(34,78,94,85));break;
    case Icon::sound: add({{14,48},{36,48},{62,24},{62,104},{36,80},{14,80}});
        add(arc(62,64,20,28,-50,50));add(arc(62,64,36,44,-50,50));break;
    case Icon::camera: add(rect(18,56,84,102));add(disc(36,38,17));add(disc(68,36,17));
        add(disc(36,38,6),none);add(disc(68,36,6),none);add({{84,70},{114,54},{114,106},{84,90}});break;
    case Icon::video: add(rect(10,30,118,98));add(rect(18,38,110,90),none);
        add(rect(38,60,90,68));add({{22,64},{42,46},{42,82}});add({{106,64},{86,46},{86,82}});break;
    case Icon::subtitles: add(rect(18,18,110,110));add(rect(26,26,102,102),none);
        add({{57,34},{71,34},{48,96},{34,96}});add({{57,34},{71,34},{94,96},{80,96}});add(rect(46,70,82,78));break;
    case Icon::quit: add(arc(64,64,40,52,0,360));add(bar(38,38,90,90,10));add(bar(90,38,38,90,10));break;
    case Icon::mods: add(rect(30,30,98,98));add(disc(64,30,13));add(disc(98,64,13));
        add(disc(30,64,13),none);add(disc(64,98,13),none);break;
    case Icon::star:{Shape s;for(int i=0;i<10;++i){const float r=i%2?22.f:54.f,an=(-90+36*i)*3.14159265f/180.f;s.push_back({64+r*std::cos(an),68+r*std::sin(an)});}add(s);break;}
    case Icon::television: add(rect(14,40,114,106));add(rect(24,50,84,96),none);add(disc(99,60,6),none);add(disc(99,80,6),none);
        add(bar(36,12,62,42,6));add(bar(92,12,66,42,6));add(rect(28,106,44,114));add(rect(84,106,100,114));break;
    case Icon::vibration: add({{44,34},{84,34},{92,48},{84,62},{72,62},{72,110},{56,110},{56,62},{44,62},{36,48}});
        add(arc(64,48,38,45,-40,40));add(arc(64,48,52,59,-40,40));add(arc(64,48,38,45,140,220));add(arc(64,48,52,59,140,220));break;
    case Icon::planet: add(disc(64,64,34));add(bar(10,88,118,40,12),none);add(bar(8,89,120,39,6));break;
    case Icon::none: break;
    }
    return a;
}
constexpr int icon_count=16;
}
