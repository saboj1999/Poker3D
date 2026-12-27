#pragma once
#include <array>
#include <span>
#include <cmath>
#include <glm/glm.hpp>

namespace Poker3D::VipSeating {
struct Box { glm::vec3 min,max; };
struct SeatAnchor { glm::vec3 surface; float yawDegrees; };
struct Prop { const char* model; glm::vec3 origin; bool faceWest; std::span<const Box> boxes; std::span<const SeatAnchor> seats; };
// Authored seat positions and independent UCX proxy bounds derived from VIP
// Seating v006. Seat positions are data only: no interaction or game assignment.
inline constexpr std::array<Box,8> crescentBoxes{{
    {{-1.418371f,0.005000f,-0.351087f},{-0.536062f,0.495000f,0.551655f}},
    {{-1.587855f,0.455000f,-0.548301f},{-0.825161f,0.985000f,0.045092f}},
    {{-0.706864f,0.005000f,-0.549007f},{0.021962f,0.495000f,0.235133f}},
    {{-0.824730f,0.455000f,-0.741944f},{-0.020875f,0.985000f,-0.396414f}},
    {{-0.021962f,0.005000f,-0.549007f},{0.706864f,0.495000f,0.235133f}},
    {{0.020875f,0.455000f,-0.741944f},{0.824730f,0.985000f,-0.396414f}},
    {{0.536062f,0.005000f,-0.351087f},{1.418371f,0.495000f,0.551655f}},
    {{0.825161f,0.455000f,-0.548301f},{1.587855f,0.985000f,0.045092f}},
}};
inline constexpr std::array<SeatAnchor,4> crescentSeats{{
    {{-0.971757f,0.485000f,0.108662f}, 33.09f},
    {{-0.340538f,0.485000f,-0.147122f}, 11.03f},
    {{0.340538f,0.485000f,-0.147122f}, -11.03f},
    {{0.971757f,0.485000f,0.108662f}, -33.09f},
}};
inline constexpr std::array<Box,4> loveseatBoxes{{
    {{-0.880000f,0.005000f,-0.415000f},{0.880000f,0.495000f,0.415000f}},
    {{-0.885000f,0.450000f,-0.450000f},{0.885000f,0.990000f,-0.250000f}},
    {{-0.960000f,0.260000f,-0.415000f},{-0.720000f,0.760000f,0.415000f}},
    {{0.720000f,0.260000f,-0.415000f},{0.960000f,0.760000f,0.415000f}},
}};
inline constexpr std::array<SeatAnchor,2> loveseatSeats{{
    {{-0.360000f,0.507000f,0.110000f}, 0.00f},
    {{0.360000f,0.507000f,0.110000f}, 0.00f},
}};
inline constexpr std::array<Box,4> accentBoxes{{
    {{-0.440000f,0.005000f,-0.380000f},{0.440000f,0.495000f,0.380000f}},
    {{-0.395000f,0.480000f,-0.420000f},{0.395000f,1.000000f,-0.180000f}},
    {{-0.500000f,0.270000f,-0.370000f},{-0.320000f,0.710000f,0.370000f}},
    {{0.320000f,0.270000f,-0.370000f},{0.500000f,0.710000f,0.370000f}},
}};
inline constexpr std::array<SeatAnchor,1> accentSeats{{
    {{0.000000f,0.511500f,0.090000f}, 0.00f},
}};
inline constexpr std::array<Prop,3> props{{
    {"assets/models/vip-seating/vip-crescent-caldera.glb",{36.6f,5.44f,-11.1f},true,crescentBoxes,crescentSeats},
    {"assets/models/vip-seating/vip-loveseat-caldera.glb",{-43.9f,5.44f,-27.5f},false,loveseatBoxes,loveseatSeats},
    {"assets/models/vip-seating/vip-accent-caldera.glb",{34.1f,5.44f,-12.65f},true,accentBoxes,accentSeats},
}};
inline constexpr float yaw(const Prop& p) { return p.faceWest?-1.570796327f:1.570796327f; }
inline constexpr Box shellBox(const Prop& p,const Box& bounds) {
    const auto a=bounds.min,b=bounds.max;
    return p.faceWest?Box{p.origin+glm::vec3(-b.z,a.y,a.x),p.origin+glm::vec3(-a.z,b.y,b.x)}
                     :Box{p.origin+glm::vec3(a.z,a.y,-b.x),p.origin+glm::vec3(b.z,b.y,-a.x)};
}
inline bool blocks(glm::vec3 shell,float feet,float radius=.20f) {
    for(const auto& p:props) for(const auto& b:p.boxes) {
        const auto q=shellBox(p,b);
        if(feet>=q.max.y || feet+1.464f<=q.min.y || shell.x<=q.min.x-radius ||
            shell.x>=q.max.x+radius || shell.z<=q.min.z-radius || shell.z>=q.max.z+radius) continue;
        return true;
    }
    return false;
}
}
