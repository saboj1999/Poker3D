#pragma once
#include "JukeboxStationLayout.h"
#include "CasinoGameplayLayout.h"
#include "CasinoReservePlan.h"

namespace Poker3D::JukeboxStations {
constexpr Station shellCabinet(unsigned wireSource,std::string_view name,glm::vec3 atShell,GuestArea area,float yaw=0.f) {
    constexpr auto o=CasinoGameplayLayout::shellOrigin;
    const glm::vec2 shift{o.x,o.z};
    return at(name,atShell+o,{area.min+shift,area.max+shift},yaw,wireSource);
}
constexpr Station upperCabinet(unsigned wireSource,unsigned index,std::string_view name,GuestArea area) {
    const auto p=ReservePlan::slots[index];
    return shellCabinet(wireSource,name,p.shellOrigin,area,p.yaw);
}
inline constexpr float quarter=1.570796327f;
// Keep the released packet IDs; these are not indices into the five cabinets.
inline constexpr std::array<Station,5> casinoStations{{
    shellCabinet(1,"Grand Hall and Bar Lounge",{-4.f,0.f,-25.1f},{{-21.f,-34.f},{21.f,9.5f}},quarter),
    shellCabinet(4,"Baccarat and Chess Lounge",{-44.7f,0.f,3.5f},{{-49.f,-6.4f},{-27.65f,9.0f}},quarter),
    shellCabinet(5,"Roulette Room",{45.8f,0.f,-22.7f},{{27.65f,-31.f},{49.f,-15.0f}},-quarter),
    upperCabinet(10,7,"Reserve Bar Lounge",{{-38.f,-14.8f},{-27.65f,-6.55f}}),
    upperCabinet(12,11,"Reserve Card Salon",{{27.65f,-31.f},{49.f,-15.f}}),
}};
}
