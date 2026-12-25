// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include <string>
#include <cstring>
#include <initializer_list>
namespace hd_weapons {
inline std::string normal(std::string s){std::string out;for(unsigned char c:s){if(c>='A'&&c<='Z')c+=32;if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out+=char(c);}return out;}
inline int slot(std::string name){
    name=normal(name);
    // Challenge-mode versions use the same art; keep exact matching after the prefix.
    for(const char* prefix:{"mega","ultra"})if(name.rfind(prefix,0)==0){const int n=int(std::strlen(prefix));if(name.size()>size_t(n)){const int found=slot(name.substr(n));if(found>=0)return found;}}
    if(name=="lancer"||name=="heavylancer")return 0;
    if(name=="gravitybomb"||name=="mininuke")return 1;
    if(name=="chopper"||name=="multistar")return 2;
    if(name=="seekergun"||name=="hk22gun"||name=="hk22gun")return 3;
    if(name=="pulserifle"||name=="vaporizer")return 4;
    if(name=="miniturretglove"||name=="megaturretglove"||name=="miniturret"||name=="megaturret")return 5;
    if(name=="blitzgun"||name=="blitzcannon")return 6;
    if(name=="shieldcharger"||name=="teslabarrier")return 7;
    if(name=="synthenoid"||name=="synthenoids"||name=="kilonoid"||name=="kilonoids")return 8;
    if(name=="lavagun"||name=="meteorgun")return 9;
    if(name=="bouncer"||name=="heavybouncer")return 10;
    if(name=="minirockettube"||name=="minirocket"||name=="megarocketcannon"||name=="megarocket")return 11;
    if(name=="plasmacoil"||name=="plasmastorm")return 12;
    if(name=="hoverbombgun"||name=="tetrabombgun")return 13;
    if(name=="spiderbotglove"||name=="tankbotglove")return 14;
    if(name=="sheepinator"||name=="blacksheepinator")return 15;
    if(name=="teslaclaw")return 16;
    if(name=="bombglove")return 17;
    if(name=="walloper")return 18;
    if(name=="visibombgun")return 19;
    if(name=="decoyglove"||name=="decoy")return 20;
    if(name=="zodiac")return 21;
    if(name=="rynoii"||name=="ryno2")return 22;
    if(name=="clankzapper"||name=="clankshocker")return 23;
    return -1;
}
}
