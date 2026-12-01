#pragma once
#include <array>
#include <QString>

struct DevfestEntry { const char *name; int id; bool routed; int seconds; const char *description; };
inline constexpr std::array<DevfestEntry,10> devfestEntries{{
    {"Portal Courier",3,true,32,"A parcel robot throws, jumps and lands across your panels."},
    {"Pixel Relay",4,true,24,"Hinged signal flags pass a packet and return its acknowledgement."},
    {"Foldwing Heron",5,true,40,"Paper folds into a waterfront bird, then a boat."},
    {"Pinball Portals",6,true,24,"One glossy ball, bumpers and timed crossings."},
    {"Stencil Gecko",7,true,32,"Peeking eyes, gripping feet and a trailing tail."},
    {"Falling Blocks",28,false,48,"An autonomous falling-block game with a DevFest finale."},
    {"Toronto Blue Hour",29,false,40,"The waterfront lights up toward the CN Tower."},
    {"Split-Flap Compiler",30,false,24,"Mechanical tiles flip from brackets to a successful build."},
    {"Overprint Waves",31,false,24,"Broad ribbons weave through colourful diamond apertures."},
    {"Packet Bloom",32,false,32,"A branching signal unfolds a geometric flower."}
}};
inline bool isDevfestPattern(int id){return id>=28&&id<=32;}
inline bool isDevfestRoute(int id){return id>=3&&id<=7;}
inline const DevfestEntry *devfestEntry(int id,bool routed){
    for(const auto &entry:devfestEntries)if(entry.id==id&&entry.routed==routed)return &entry;
    return nullptr;
}
// Routed catalogue values cannot collide with stable per-surface pattern IDs.
inline int devfestCatalogKey(const DevfestEntry &entry){return entry.routed?1000+entry.id:entry.id;}
