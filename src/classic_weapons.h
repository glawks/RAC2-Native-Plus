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
using Mask=std::vector<uint8_t>;
enum Ink : uint8_t { clear=0, panel=1, trim=2, light=3, shadow=4 };
inline void polygon_on(Mask& mask,int w,int h,Poly pts,Ink ink){
    // Scanline rasterisation at reference resolution. The host smooths
    // the texture on display. All layers are mutually exclusive.
    for(int y=0;y<h;++y){
        const float sy=y+.5f;
        float hits[32];int n=0;
        auto a=*(pts.end()-1);
        for(auto b:pts){if((a.y>sy)!=(b.y>sy)&&n<32)hits[n++]=a.x+(sy-a.y)*(b.x-a.x)/(b.y-a.y);a=b;}
        std::sort(hits,hits+n);
        for(int i=0;i+1<n;i+=2){int l=std::clamp(int(std::ceil(hits[i]-.5f)),0,w),r=std::clamp(int(std::ceil(hits[i+1]-.5f)),0,w);std::fill(mask.begin()+y*w+l,mask.begin()+y*w+r,ink);}
    }
}
inline void polygon(Mask& mask,Poly pts,Ink ink){polygon_on(mask,width,height,pts,ink);}
inline void octagon(Mask& m,float l,float t,float r,float b,float cut,Ink ink){polygon(m,{{l+cut,t},{r-cut,t},{r,t+cut},{r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut},{l,t+cut}},ink);}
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
    Mask m(width*height,clear);
    // Connected left shell and preview; outer blue bevel, dark inset and panel.
    polygon(m,{{225,82},{270,36},{1323,36},{1392,105},{1392,185},{1373,205},{1373,421},{1316,478},{814,478},{792,500},{792,676},{817,700},{785,762},{276,758},{225,713},{225,694},{246,694},{246,133},{225,133}},trim);
    polygon(m,{{235,85},{275,45},{1320,45},{1381,109},{1381,180},{1363,198},{1363,417},{1311,468},{809,468},{781,495},{781,680},{804,703},{766,752},{280,752},{254,728},{254,124},{235,132}},shadow);
    polygon(m,{{254,82},{283,53},{1316,53},{1369,108},{1369,416},{1306,459},{805,459},{772,492},{772,680},{794,705},{755,748},{281,748},{254,724}},panel);
    // Continuous lower title bevel joins the left grid rail. The native
    // fill starts on a diagonal here, so do not leave a clear notch.
    polygon(m,{{246,133},{274,106},{764,106},{764,45},{772,45},
        {772,113},{278,113},{254,137},{246,137}},trim);
    // title recess. Separate outlines preserve the characteristic slanted left end.
    polygon(m,{{257,71},{280,49},{758,49},{758,101},{257,101}},light);
    polygon(m,{{261,73},{282,53},{753,53},{753,96},{261,96}},panel);
    // The original native preview image is still rendered; leave its entire
    // chamfered image clear, with a small margin for filtering.
    polygon(m,{{786,83},{813,55},{1320,55},{1363,96},{1363,414},{1317,458},{814,458},{786,431}},trim);
    // Exact preview bounds with a small safety margin; the wide lower blue
    // lip contains the original-style dark decorative XP trough.
    // The original has a narrow blue inner rail, then a dark right bevel.
    polygon(m,{{811,55},{1322,55},{1363,96},{1363,414},{1317,458},
        {1314,451},{1353,412},{1353,99},{1319,61},{811,61}},shadow);
    polygon(m,{{812,60},{1320,60},{1347,86},{1347,408},{1321,433},{812,433}},clear);
    polygon(m,{{884,441},{1293,441},{1293,456},{884,456}},shadow);
    polygon(m,{{887,443},{1290,443},{1290,453},{887,453}},panel);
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
    Mask m(width*height,clear);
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
    Mask m(width*height,clear);
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){float x=269.f+129.8f*c,y=124.f+104.9f*r;
        octagon(m,x+6,y+6,x+110,y+78,16,shadow);
        // Conservative content envelope: allow for all icon shapes, filtering,
        // and per-row fractional placement. Never shade the meter.
        polygon(m,{{x+17,y+7},{x+100,y+7},{x+100,y+78},{x+17,y+78}},clear);
        xp_opening(m,x,y);
    }
    return m;
}
inline std::vector<uint8_t> rgba(const Mask& m,Ink ink){std::vector<uint8_t> out(m.size()*4,255);for(size_t i=0;i<m.size();++i)out[i*4+3]=m[i]==ink?255:0;return out;}
}
