#pragma once
#include "JukeboxStationLayout.h"
#include "CasinoGameplayLayout.h"
#include "CasinoReservePlan.h"

namespace Poker3D::JukeboxStations {
constexpr Station shellCabinet(std::string_view name,glm::vec3 atShell,GuestArea area,float yaw=0.f) {
    constexpr auto o=CasinoGameplayLayout::shellOrigin;
    const glm::vec2 shift{o.x,o.z};
    return at(name,atShell+o,{area.min+shift,area.max+shift},yaw);
}
constexpr Station upperCabinet(unsigned index,std::string_view name,GuestArea area) {
    const auto p=ReservePlan::slots[index];
    return shellCabinet(name,p.shellOrigin,area,p.yaw);
}
inline constexpr float quarter=1.570796327f;
inline constexpr std::array<Station,16> casinoStations{{
    shellCabinet("Entry Lobby",{-10.8f,0.f,13.7f},{{-18.f,9.65f},{18.f,17.f}}),
    shellCabinet("Grand Hall and Bar Lounge",{-4.f,0.f,-25.1f},{{-21.f,-34.f},{21.f,9.5f}},quarter),
    shellCabinet("Poker Room",{-45.2f,0.f,-22.f},{{-49.f,-31.f},{-27.65f,-15.0f}},quarter),
    shellCabinet("Quiet Lounge",{-34.45f,0.f,-10.4f},{{-37.8f,-14.7f},{-27.65f,-6.55f}},quarter),
    shellCabinet("Baccarat and Chess Lounge",{-44.7f,0.f,3.5f},{{-49.f,-6.4f},{-27.65f,9.0f}},quarter),
    shellCabinet("Roulette Room",{45.8f,0.f,-22.7f},{{27.65f,-31.f},{49.f,-15.0f}},-quarter),
    shellCabinet("East Social Room",{43.8f,0.f,-9.6f},{{27.65f,-14.7f},{49.f,-6.55f}},-quarter),
    shellCabinet("East South Room",{45.8f,0.f,1.7f},{{27.65f,-6.4f},{49.f,9.0f}},-quarter),
    upperCabinet(3,"Reserve Poker Room",{{-49.f,-31.f},{-27.65f,-15.f}}),
    upperCabinet(5,"Reserve Roulette Room",{{-49.f,-6.4f},{-27.65f,9.f}}),
    upperCabinet(7,"Reserve Bar Lounge",{{-38.f,-14.8f},{-27.65f,-6.55f}}),
    upperCabinet(8,"West Amenities",{{-49.f,-10.2f},{-39.9f,-6.55f}}),
    upperCabinet(11,"Reserve Card Salon",{{27.65f,-31.f},{49.f,-15.f}}),
    upperCabinet(14,"Reserve Social Nook",{{27.65f,-14.8f},{38.7f,-6.55f}}),
    upperCabinet(17,"Reserve East South Room",{{27.65f,-6.4f},{49.f,9.f}}),
    upperCabinet(18,"East Amenities",{{39.f,-14.8f},{49.f,-6.55f}}),
}};
}
