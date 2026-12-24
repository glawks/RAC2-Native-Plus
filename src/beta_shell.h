// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include "gadget_shell.h"
#include "save_shell.h"
#include "specials_shell.h"

// The Beta pause theme's own windows for every page (dev.119). They follow
// beta_menu.h: a thick rim, a thin dark line inside it, long cuts on the
// top-left and bottom-right corners with a light stripe in them, short cuts
// on the other two, and the row's light arrowheads beside a title.
//
// Each window stands where the Default one does (gadget_shell.h and the
// others, traced from glawks's captures): it covers at least what that one
// covers, so no game art shows round it, and its openings are the same, so
// the game's icons, pictures and bars stay clear.
namespace beta_shell {
using namespace classic_weapons;
using Shape=std::vector<Point>;
constexpr int w=gadget_shell::w,h=gadget_shell::h;
// Move every edge of a closed outline inwards by d (outwards if negative).
// A canvas unit is wider than it is high (768 x 672 over 4:3): `ax` is that
// ratio, so a rim is as thick at the sides as at the top.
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
// A box with Beta's corners: c on the long cuts, s on the short ones.
inline Shape box(float l,float t,float r,float b,float c=18.f,float s=5.f){
    if(c<=0&&s<=0)return {{l,t},{r,t},{r,b},{l,b}};
    if(c<=0)return {{l,t},{r-s,t},{r,t+s},{r,b},{l+s,b},{l,b-s}};
    if(s<=0)return {{l+c,t},{r,t},{r,b-c},{r-c,b},{l,b},{l,t+c}};
    return {{l+c,t},{r-s,t},{r,t+s},{r,b-c},{r-c,b},{l+s,b},{l,b-s},{l,t+c}};
}
struct Sheet {
    Mask mask;float ax,unit;
    explicit Sheet(int width_=w,int height_=h,float ax_=7.f/6.f,float unit_=1.f):mask(width_,height_),ax(ax_),unit(unit_){}
    void fill(const Shape& p,Ink ink){polygon_on(mask,mask.w,mask.h,p.data(),p.data()+p.size(),ink);}
    void rim(const Shape& p,float thick){
        fill(p,trim);
        // The light stripe in each long cut.
        const auto a=inset(p,thick*.3f*unit,ax),b=inset(p,thick*.7f*unit,ax);
        for(size_t i=0,n=p.size();i<n;++i){
            const size_t j=(i+1)%n;
            const float dx=p[j].x-p[i].x,dy=p[j].y-p[i].y;
            if(dx*dy>=0||std::min(std::abs(dx),std::abs(dy))<10.f*unit)continue;
            const auto at=[](Point u,Point v,float t){return Point{u.x+(v.x-u.x)*t,u.y+(v.y-u.y)*t};};
            fill({at(a[i],a[j],.1f),at(a[i],a[j],.9f),at(b[i],b[j],.9f),at(b[i],b[j],.1f)},light);
        }
    }
    // A filled window. The outer frame of a page is the thick one.
    void window(const Shape& p,float thick=4.5f,Ink centre=panel){
        rim(p,thick);
        fill(inset(p,thick*unit,ax),shadow);
        fill(inset(p,(thick+2.f)*unit,ax),centre);
    }
    // A window on the game's own picture: rim, solid dark surround, opening.
    void view(const Shape& p,const Shape& opening,float thick=4.5f){
        rim(p,thick);
        fill(inset(p,thick*unit,ax),shadow);
        this->opening(opening);
    }
    // An opening that the page's own rim frames: the dark surround alone.
    void opening(const Shape& p){
        fill(inset(p,-2.f*unit,ax),shadow);
        fill(p,clear);
    }
    // The Beta row's arrowheads at both ends of a title.
    void arrows(float l,float r,float cy,float half){
        const float d=half*.95f/ax;
        fill({{l,cy},{l+d,cy-half},{l+d,cy+half}},light);
        fill({{r,cy},{r-d,cy+half},{r-d,cy-half}},light);
    }
    void page(const Shape& outline){window(outline,6.5f);}
    // The title on a page's top-left tab: a rule under it and the arrowheads.
    void title(float l,float r,float rule,float left,float right,float cy){
        fill({{l,rule-2.f*unit},{r,rule-2.f*unit},{r,rule+2.f*unit},{l,rule+2.f*unit}},trim);
        arrows(left,right,cy,11.f*unit);
    }
    // A title in a banner of its own: the Beta row's outline, pointed ends.
    void banner(float l,float t,float r,float b,Ink centre=panel){
        const float cy=(t+b)*.5f,e=(b-t)*.46f/ax;
        window({{l,cy},{l+e,t},{r-e,t},{r,cy},{r-e,b},{l+e,b}},5.f,centre);
        arrows(l+13,r-13,cy,(b-t)*.27f);
    }
};

inline Mask weapons(){
    // 1649 x 928 reference pixels, square: 1.38 of them to a canvas unit.
    Sheet s(width,height,1.f,1.38f);
    // The shell and preview, joined as on Default. The game's own fill is
    // seen through the grid, so the inner edge there stays where it was.
    s.window({{225,96},{285,36},{1370,36},{1392,58},{1392,185},{1373,205},{1373,408},{1303,478},{814,478},{792,500},{792,676},{817,700},{785,762},{240,762},{225,747},{225,694},{246,694},{246,133},{225,133}},5.f);
    // Title.
    s.fill({{246,133},{274,105},{796,105},{796,112},{278,112},{253,137},{246,137}},trim);
    s.arrows(264,780,75,16);
    // Preview, then the plain strip under it.
    s.view(box(796,50,1358,462,26,14),{{812,60},{1320,60},{1347,86},{1347,408},{1321,433},{812,433}},5.f);
    s.fill({{884,441},{1293,441},{1293,449},{884,449}},light);
    // Openings for the game's icons, XP bars and cursor, as on Default.
    for(int r=0;r<6;++r)for(int c=0;c<4;++c){
        const float x=269.f+129.8f*c,y=124.f+104.9f*r;
        cell_outline(s.mask,x,y,clear);xp_opening(s.mask,x,y);
    }
    // Ammo plate.
    s.window({{809,691},{1381,691},{1393,703},{1393,778},{778,778},{750,753}},4.5f);
    // Name and Exit: a full Beta row.
    s.window({{501,820},{545,776},{1349,776},{1393,820},{1335,879},{1189,879},{1171,863},{779,863},{761,879},{560,879}},5.5f);
    s.arrows(520,1376,820,24);
    return std::move(s.mask);
}
// One slot's frame at twice the reference size (116 x 94): the game's own
// outline, clear where Default's is, with the light stripe in its two long
// cuts. `meter` leaves room for the Weapons XP bar.
constexpr int slot_w=232,slot_h=188;
inline Mask slot(bool meter){
    Mask m(slot_w,slot_h);
    polygon_on(m,slot_w,slot_h,{{38,0},{192,0},{232,38},{232,150},{196,188},{36,188},{0,150},{0,38}},trim);
    polygon_on(m,slot_w,slot_h,{{3.5f,40},{40,3.5f},{44,7.5f},{7.5f,44}},light);
    polygon_on(m,slot_w,slot_h,{{228.5f,148},{194,182.5f},{190,178.5f},{224.5f,144}},light);
    if(meter){
        polygon_on(m,slot_w,slot_h,{{42,10},{190,10},{222,42},{222,126},{190,158},{42,158},{10,126},{10,42}},clear);
        polygon_on(m,slot_w,slot_h,{{38,158},{196,158},{196,184},{38,184}},clear);
    }else polygon_on(m,slot_w,slot_h,{{42,10},{190,10},{222,42},{222,146},{190,178},{42,178},{10,146},{10,42}},clear);
    return m;
}
inline Mask gadgets(){
    Sheet s;
    s.page({{11.5f,59},{44,26.2f},{247,26.2f},{291,77},{727,77},{737,87},{737,229.8f},{724.5f,245},{724.5f,436.3f},{670.5f,490},
            {373,490},{373,571.7f},{340,610.8f},{24,610.8f},{11.5f,598},{11.5f,498.8f},{24.5f,483.6f},{24.5f,322.6f},{33.5f,311.5f},{33.5f,170.9f},{11.5f,170.9f}});
    s.title(18,292,79,36,250,54);
    // One window a category, its heading in a lighter-edged plate.
    s.window({{35,104},{51,88.1f},{341.5f,88.1f},{346.5f,93},{346.5f,283.5f},{329,300.4f},{187.5f,300.4f},{172.5f,281.8f},{96,281.8f},{91,276.8f},{91,159.8f},{35,159.8f}});
    s.window({{35,322},{51,306.2f},{341.5f,306.2f},{346.5f,311},{346.5f,428.2f},{331,444.5f},{184.5f,444.5f},{170.5f,427.6f},{170.5f,377.4f},{35,377.4f}});
    s.window({{35,469},{51,453.2f},{341.5f,453.2f},{346.5f,458},{346.5f,574},{328,592.1f},{96,592.1f},{91,587},{91,524.4f},{35,524.4f}});
    for(float top:{94.f,312.f,459.f}){
        s.fill({{43,top+42},{338,top+42},{338,top+44.5f},{43,top+44.5f}},trim);
        s.arrows(45,337,top+22,11);
    }
    s.view(box(356.5f,88.7f,712.5f,365.8f,26,6),{{371.5f,102.7f},{683.5f,102.7f},{701.5f,123.1f},{701.5f,335.4f},{690.5f,348.2f},{371.5f,348.2f}},5.f);
    s.view(box(354,369.4f,708,409.8f,0,5),{{359,374.5f},{703,374.5f},{703,404.8f},{359,404.8f}},4.f);
    s.view({{354,412},{708,412},{708,435.8f},{682,461.7f},{591,461.7f},{585,452.9f},{465,452.9f},{457.5f,461.7f},{354,461.7f}},
           {{359,417.1f},{703,417.1f},{703,433.4f},{690.5f,446.8f},{359,446.8f}},4.f);
    return std::move(s.mask);
}
inline Mask items(){
    Sheet s;
    s.page({{11.5f,59},{44,26.2f},{246.5f,26.2f},{291,77},{726,77},{736.5f,87},{736.5f,382},{737,390},{737,606.7f},{710.5f,637.6f},{601,637.6f},{593,628.8f},{476,628.8f},{468.5f,637.6f},{22,637.6f},{11.5f,627},
            {11.5f,592.7f},{24.5f,585},{24.5f,325.5f},{11.5f,310.3f}});
    s.opening({{34,53.7f},{47.5f,37.9f},{239.5f,37.9f},{267.5f,69.4f},{34,69.4f}});
    s.fill({{16,74},{286,74},{289,78},{16,78}},trim);
    s.view({{20,108},{39,87.5f},{190,87.5f},{197,95},{271,95},{278,87.5f},{346,87.5f},{351.5f,93},{351.5f,150.5f},{333,170},{275,170},{268,163},{197,163},{189.5f,171.5f},{26,171.5f},{20,165}},
           {{24,107.9f},{37,93.3f},{187.5f,93.3f},{195,100.3f},{272.5f,100.3f},{280,92.8f},{333,92.8f},{346.5f,108.5f},{346.5f,149.3f},{333,163.9f},{277,163.9f},{270,157.5f},{195.5f,157.5f},{187.5f,165.7f},{38,165.7f},{24,149.9f}},3.2f);
    s.view(box(20,172,351.5f,328.5f,18,6),{{24.5f,191.3f},{37,176.8f},{333,176.8f},{346.5f,192.5f},{346.5f,308.6f},{334.5f,323.2f},{37.5f,323.2f},{24.5f,308.6f}},3.2f);
    s.view(box(33,330,351.5f,627.5f,0,6),{{37.5f,334.8f},{334.5f,334.8f},{347.5f,350.6f},{347.5f,366.9f},{37.5f,366.9f}},3.2f);
    s.fill({{37.5f,369.8f},{347.5f,369.8f},{347.5f,623.6f},{48,623.6f},{37.5f,611.3f}},clear);
    s.view(box(356,88,712,382.5f,26,6),{{372.5f,101.5f},{684.5f,101.5f},{701,120.8f},{701,332.5f},{688,349.4f},{372.5f,349.4f}},5.f);
    s.fill({{417,365.2f},{675,365.2f},{675,376.2f},{417,376.2f}},clear);
    s.window(box(358,387,732,632,20,6));
    s.fill({{380,412.4f},{546,412.4f},{546,564.7f},{380.5f,564.7f}},clear);
    s.view({{546,427.f},{558.5f,413.f},{720,413.f},{726,419.f},{726,599},{710,617.3f},{380,617.3f},{380,565.2f},{546,565.2f}},
           {{549.5f,431.1f},{560.5f,419.4f},{711,419.4f},{720.5f,431.1f},{720.5f,596.8f},{708,611.3f},{385.5f,611.3f},{385.5f,568.8f},{549.5f,568.8f}},3.f);
    return std::move(s.mask);
}
inline Mask quick_select(){
    Sheet s;
    s.page({{18,75},{54,36},{123,36},{134,48},{339,48},{360,24},{711,24},{721,34},{721,175},{730,187},{730,316},{652,402},{652,552},{720,552},{730,562},{730,611},{704,642},{40,642},{30,632},{30,185},{18,177}});
    s.fill({{24,91},{311,91},{331,67},{331,50},{335,50},{335,68.5f},{313,95},{24,95}},trim);
    s.opening({{28,76},{54,55},{327,55},{327,65},{310,87},{44,87}});
    for(int row=0;row<6;++row)for(int col=0;col<4;++col){
        const float x=46.f+80.7f*col,y=106.f+77.6f*row;
        s.fill({{x,y},{x+76,y},{x+76,y+73},{x,y+73}},clear);
    }
    s.view({{372,58},{398,28},{708,28},{717,37},{717,304},{655,381},{378,381},{372,375}},
           {{378,57},{400,33},{691,33},{713,57},{713,303},{653,376},{395,376},{378,355}},3.f);
    s.view({{379,426},{405,396},{543,396},{553,406},{639,406},{645,412},{645,552},{627,573},{385,573},{379,567}},
           {{387,428},{409,410},{623,410},{635,426},{635,550},{624,561},{403,561},{387,547}},5.f);
    s.view({{43,600},{58,585},{216,585},{216,630},{49,630},{43,624}},{{50,600},{58,592},{210,592},{210,623},{72,623}},4.f);
    s.view(box(219,585,540,630,0,4),{{223,592},{535,592},{535,623},{223,623}},4.f);
    s.view({{543,585},{710,585},{716,591},{716,604},{693,630},{543,630}},{{548,592},{692,592},{703,601},{688,623},{548,623}},4.f);
    return std::move(s.mask);
}
inline Mask items_help(){
    Sheet s;
    s.page({{11,62},{44,29},{310,29},{353,79},{661,79},{665,74},{736,74},{746,84},{746,603},{711,644},{373,644},{365,634},{99,634},{91,642},{24,642},{14,632},{14,498},{24,488},{24,152},{11,152}});
    s.title(17,353,81,38,316,56);
    s.view(box(34,87,119,566,16,5),{{44,105},{52,97},{101,97},{109,105},{109,548},{102,555},{51,555},{44,548}});
    s.window(box(120,88,358,565,18,5));
    s.view(box(346,86,702,352,12,5),{{356,97},{692,97},{692,341},{356,341}});
    s.window(box(362,353,735,632,26,6));
    return std::move(s.mask);
}
inline Mask help_log(){
    Sheet s;
    s.page({{13,56},{46,23},{335,23},{375,72},{740,72},{750,82},{750,524},{712,564},{394,564},{394,628},{384,639},{23,639},{13,629},{13,576},{26,566},{26,218},{13,206}});
    s.title(19,374,77,40,341,54);
    s.window(box(38,87,374,613,20,6));
    s.window(box(378,85,722,512,20,6));
    s.window({{382,515},{718,515},{724,521},{693,554},{382,554}},4.f);
    return std::move(s.mask);
}
inline Mask help_moves(){
    Sheet s;
    s.page({{13,56},{46,23},{321,23},{359,72},{742,72},{752,82},{752,603},{725,639},{26,639},{16,629},{16,503},{27,493},{27,152},{13,138}});
    s.title(19,360,77,40,327,54);
    s.window(box(38,85,358,613,20,6));
    s.view(box(356,81,723,344,10,5),{{365,92},{701,92},{701,333},{365,333}});
    s.window(box(362,351,738,626,24,6));
    return std::move(s.mask);
}
// Beta's stack for the popup pages: a banner, the body and a prompt box,
// tied together by slanted links as the pause rows are.
inline void prompt_box(Sheet& s,float l,float t,float r,float b,float join,float cut=20){
    s.fill({{l+30,join},{r-30,join},{r-30,t+16},{l+30,t+16}},trim);
    s.fill({{l+36,join},{r-36,join},{r-36,t+16},{l+36,t+16}},shadow);
    s.window(box(l,t,r,b,cut,6),5.f);
}
inline Mask help_controller(){
    Sheet s;
    s.view(box(7,157,761,467,23,8),{{34,163},{734,163},{755,184},{755,440},{736,461},{32,461},{13,442},{13,184}},5.f);
    s.fill({{280,148},{486,148},{486,164},{280,164}},trim);
    // Solid: the game's picture carries its own title underneath.
    s.banner(172,86,596,154,shadow);
    prompt_box(s,254,478,512,618,463,13);
    return std::move(s.mask);
}
inline Mask help_ship(){
    Sheet s;
    s.page({{12,54},{52,14},{420,14},{446,40},{747,40},{757,50},{757,352},{731,380},{731,524},{750,544},{750,630},{734,648},{28,648},{18,638},{18,548},{38,528},{38,390},{12,364}});
    s.arrows(40,424,42,11);
    s.view(box(26,64,597,361,16,5),{{50,76},{574,76},{588,90},{588,336},{572,352},{52,352},{36,336},{36,90}},5.f);
    s.window(box(599,64,746,265,0,5));
    s.fill({{608,80},{736,80},{736,168},{608,168}},clear);
    s.window(box(599,269,746,359,14,5));
    s.window(box(38,362,731,508,20,6));
    s.opening({{60,524},{708,524},{724,540},{724,608},{708,624},{60,624},{44,608},{44,540}});
    return std::move(s.mask);
}
inline Mask help_monsterpedia(){
    Sheet s;
    // Behind everything: the game's light backdrop must not show in a join.
    s.fill({{18,390},{756,390},{756,430},{18,430}},trim);
    s.window({{18,56},{52,22},{436,22},{436,404},{24,404},{18,398}},6.f);
    s.arrows(38,424,52,12);
    s.fill({{26,77},{428,77},{428,81},{26,81}},trim);
    for(const float top:{125.5f,173.5f,223.5f,272.5f}){
        s.fill(box(38,top-5,420,top+21,10,3),trim);
        // Solid tracks for the Native+ stat bars.
        s.fill({{45,top},{413,top},{413,top+12},{45,top+12}},shadow);
    }
    s.fill({{26,352},{428,352},{428,356},{26,356}},trim);
    s.window(box(434,22,756,412,0,24),6.f);
    s.view({{444,51},{738,51},{747,60},{747,397},{444,397}},{{448,56},{736,56},{742,62},{742,392},{448,392}},3.f);
    s.fill({{18,396},{756,396},{756,440},{18,440}},trim);
    s.window(box(16,410,756,640,24,8),6.f);
    s.window(box(50,436,736,482,0,4),4.f);
    s.fill({{58,445},{82,445},{82,473},{58,473}},clear);
    s.fill({{706,445},{730,445},{730,473},{706,473}},clear);
    return std::move(s.mask);
}
inline Mask popup(float left,bool picture=false){
    Sheet s;
    const float right=768.f-left;
    s.window(box(left,164,right,473,22,8),5.5f);
    s.fill({{282,150},{486,150},{486,168},{282,168}},trim);
    s.banner(174,89,594,157);
    prompt_box(s,257,482,511,622,469);
    if(picture)s.view(box(463,201,682,437,0,0),{{471.5f,210.5f},{673.f,210.5f},{673.f,427.5f},{471.5f,427.5f}});
    return std::move(s.mask);
}
// The five-row lists: the chosen row stands on a bright, solid Beta row.
constexpr float lane_top=500.5f,lane_bottom=544.5f;
inline Mask preview(bool skill){
    Sheet s;
    s.page({{20,62},{54,28},{489,28},{517,62},{736,62},{746,72},{746,612},{713,645},{30,645},{20,635},{20,578},{42,578},{42,442},{20,442}});
    s.title(26,740,83,46,488,58);
    s.fill({{42,436},{742,436},{742,440},{42,440}},trim);
    s.view(box(54,440,102,602,0,0),{{61.5f,449.f},{94.5f,449.f},{94.5f,593.f},{61.5f,593.f}},4.f);
    s.fill({{106,lane_top},{734,lane_top},{734,lane_bottom},{106,lane_bottom}},trim);
    s.fill({{108.5f,503},{731.5f,503},{731.5f,542},{108.5f,542}},light);
    if(skill){
        s.view(box(33,92,512,396,0,0),{{40.5f,99.5f},{504.5f,99.5f},{504.5f,388.5f},{40.5f,388.5f}});
        s.window(box(517,92,734,396,0,6));
        s.fill({{521,350},{730,350},{730,358},{521,358}},trim);
    }else{
        s.window(box(32,92,138,396,20,5));
        s.view(box(142,92,621,396,0,0),{{149.f,98.5f},{614.5f,98.5f},{614.5f,388.5f},{149.f,388.5f}});
        s.window(box(626,92,736,396,20,5));
    }
    return std::move(s.mask);
}
// Keyboard and mouse, Video, Save and Load: rims round openings only, as in
// save_shell.h and in its units. One thick rim and its dark line take the
// place of Default's double one.
inline Shape bar(std::initializer_list<Point> in){Shape p(in);for(auto& q:p){q.x*=.5f;q.y*=7.f/12.f;}return p;}
inline Mask submenu(){
    Sheet s;
    s.fill(bar({{595,208},{935,208},{961,250},{569,250}}),trim);
    s.fill(bar({{569,745},{961,745},{961,830},{569,830}}),trim);
    s.fill(bar({{581,745},{949,745},{949,830},{581,830}}),shadow);
    s.view(bar({{160,288},{201,248},{1354,248},{1370,264},{1370,731},{1329,770},{176,770},{160,754}}),
           bar({{182,297},{210,269},{1320,269},{1348,297},{1348,721},{1320,748},{210,748},{182,721}}),7.f);
    s.view(bar({{346,176},{405,118},{1125,118},{1184,176},{1125,234},{405,234}}),
           bar({{427,138},{1103,138},{1103,212},{427,212}}),5.f);
    s.arrows(188,577,102.7f,18);
    s.view(bar({{512,814},{535,791},{1008,791},{1018,801},{1018,1010},{995,1031},{522,1031},{512,1021}}),
           bar({{537,815},{553,815},{577,838},{953,838},{977,815},{993,815},{993,985},{537,985}}),6.f);
    return std::move(s.mask);
}
inline Mask save(){
    Sheet s;
    s.fill(bar({{80,93},{118,54},{651,54},{669,73},{669,93}}),trim);
    s.fill(bar({{78,1066},{505,1066},{505,1085},{95,1085}}),trim);
    for(int i=0;i<3;++i){const float y=326.f+save_shell::slot_step*float(i);s.fill(bar({{80,y},{124,y},{124,y+13},{80,y+13}}),trim);}
    // Title window.
    s.view(bar({{505,73},{1058,73},{1077,54},{1475,54},{1491,70},{1491,175},{1443,223},{505,223}}),
           bar({{513,115},{1434,115},{1434,192},{513,192}}),6.f);
    s.fill(bar({{505,212},{515,212},{515,276},{505,276}}),trim);
    // Picture and place name.
    s.view(bar({{505,266},{1475,266},{1491,282},{1491,684},{1417,756},{1070,756},{1052,738},{505,738}}),
           bar({{512,309},{1434,309},{1434,587},{512,587}}),6.f);
    s.fill(bar({{512,594},{1434,594},{1434,690},{512,690}}),clear);
    s.fill(bar({{505,727},{515,727},{515,1085},{505,1085}}),trim);
    s.fill(bar({{531,752},{1052,752},{1070,770},{1412,770},{1412,1085},{531,1085}}),trim);
    s.fill(bar({{536,775},{1064,775},{1064,1081},{536,1081}}),shadow);
    s.fill(bar({{1064,775},{1404,775},{1404,1079},{1064,1079}}),shadow);
    s.fill(bar({{540,779},{1060,779},{1060,1077},{540,1077}}),clear);
    s.fill(bar({{1068,779},{1378,779},{1378,1075},{1068,1075}}),clear);
    // The first slot's frame alone in the panel ink, as save_shell::save().
    s.fill(bar({{42,128},{78,91},{487,91},{487,328},{50,328},{42,320}}),panel);
    s.fill(bar({{50,131},{82,100},{473,100},{473,319},{82,319},{50,288}}),clear);
    return std::move(s.mask);
}
}
