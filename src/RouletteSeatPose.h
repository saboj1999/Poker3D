#pragma once
#include <glm/vec3.hpp>
#include "PokerWire.h"

namespace Poker3D::RouletteSeatPose {
// v006 leather cushion top under the hips is .859 m in the mesh; at
// the placed .84 vertical scale that is .72156 m. The baked Sit hips
// bottom is .477-.483 m above the visual root. Keep the seat, walk,
// and protocol anchors unchanged and raise only the rendered rig.
inline constexpr float stoolVerticalScale=.84f;
inline constexpr float visualLift=.245f;
inline constexpr float facing=3.14159265f;
inline constexpr unsigned endSeat=3;
inline constexpr std::array<glm::vec3,4> anchors{{{-.82f,0,1.14f},{.08f,0,1.14f},{.98f,0,1.14f},{2.0f,0,0}}};
inline constexpr float heading(unsigned stool) {return stool==endSeat?-1.57079632679f:facing;}
inline constexpr float cameraYaw(unsigned stool) {return stool==endSeat?180.f:-90.f;}
inline constexpr glm::vec3 firstPersonOffset(unsigned stool) {return stool==endSeat?glm::vec3(-.07f,0,0):glm::vec3(0,0,-.07f);}
inline unsigned nearest(glm::vec3 local) {
    float best=1e30f;unsigned answer=0;
    for(unsigned i=0;i<anchors.size();++i){
        const auto d=local-anchors[i];const auto distance=d.x*d.x+d.z*d.z;
        if(distance<best){best=distance;answer=i;}
    }
    return answer;
}
// Legacy IDs 16-21 are stable across versions; append end stools 22/23.
inline constexpr unsigned cushionBase=16,cushionEnd=24;
inline constexpr unsigned cushionId(unsigned table,unsigned stool) {
    return stool==endSeat?22+table:cushionBase+table*3+stool;
}
inline constexpr unsigned cushionTable(unsigned id){return id>=22?id-22:(id-cushionBase)/3;}
inline constexpr unsigned cushionStool(unsigned id){return id>=22?endSeat:(id-cushionBase)%3;}


inline constexpr glm::vec3 visualRoot(glm::vec3 seat) {
    return seat+glm::vec3(0.f,visualLift,0.f);
}

inline void useVisualSeat(Net::Pose& p,glm::vec3 seat,unsigned stool=0) {
    const auto root=visualRoot(seat);
    p.x=root.x;
    p.y=root.y;
    p.z=root.z;
    p.yaw=heading(stool);
    p.motion=Net::seatedPoseMotion;
}
}
