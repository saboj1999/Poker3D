#pragma once
#include "VipSeating.h"
#include "ServiceQueues.h"
#include <array>
#include <span>
namespace Poker3D::MainBarLounge {
// Ground-only shell-local placement. Stable non-interactive scenery IDs.
// The 1.0155m cocktail table is a standing drink rest, not a seated coffee table.
inline constexpr char tableModel[]="assets/models/lounge-tables/cocktail-table-static.glb";
inline constexpr std::array<VipSeating::Box,1> tableBoxes{{{{-.310f,0,-.310f},{.310f,1.0155f,.310f}}}};
struct Prop {const char* id;VipSeating::Prop visual;};
inline constexpr std::array<Prop,8> props{{
 {"MBL-W-SOFA",{"assets/models/vip-seating/vip-loveseat-caldera.glb",{-5.35f,0,-31.50f},false,VipSeating::loveseatBoxes,VipSeating::loveseatSeats}},
 {"MBL-W-CHAIR",{"assets/models/vip-seating/vip-accent-caldera.glb",{-3.35f,0,-31.50f},true,VipSeating::accentBoxes,VipSeating::accentSeats}},
 {"MBL-E-SOFA",{"assets/models/vip-seating/vip-loveseat-caldera.glb",{5.35f,0,-30.60f},true,VipSeating::loveseatBoxes,VipSeating::loveseatSeats}},
 {"MBL-E-CHAIR",{"assets/models/vip-seating/vip-accent-caldera.glb",{3.35f,0,-30.60f},false,VipSeating::accentBoxes,VipSeating::accentSeats}},
 {"MBL-W-BAR",{tableModel,{-3.90f,0,-33.70f},false,tableBoxes,{}}},
 {"MBL-E-BAR",{tableModel,{3.90f,0,-33.10f},false,tableBoxes,{}}},
 {"MBL-W-ENTRY",{tableModel,{-3.15f,0,-28.10f},false,tableBoxes,{}}},
 {"MBL-E-ENTRY",{tableModel,{3.15f,0,-27.60f},false,tableBoxes,{}}}
}};
// Activation is a build-time choice, not a per-peer asset probe. The normal
// build stays completely unchanged (no scenery, blockers, or nav changes).
#ifdef POKER3D_MAIN_BAR_LOUNGE
inline constexpr bool enabled=true;
#else
inline constexpr bool enabled=false;
#endif
inline bool blocksSegment(glm::vec3 a,glm::vec3 b,float radius=.20f) {
 if(!enabled) return false;
 for(const auto& item:props)for(const auto& local:item.visual.boxes){auto q=VipSeating::shellBox(item.visual,local);
  if(ServiceQueues::segmentRect({a.x,a.z},{b.x,b.z},{q.min.x-radius,q.min.z-radius},{q.max.x+radius,q.max.z+radius}))return true;
 }return false;
}
inline bool blocks(glm::vec3 p,float radius=.20f) {
 return blocksSegment(p,p,radius);
}
}
