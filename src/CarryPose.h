#pragma once

#include "../assets/models/avatar/rig/PreviewRigData.h"
#include <glm/gtc/quaternion.hpp>
#include <array>
#include <cmath>

namespace Poker3D::CarryPose {
struct Transform { glm::vec3 position{}; glm::quat rotation{1,0,0,0}; };
using Arm=std::array<Transform,3>;

// Gameplay avatars face +Z. Caldera's camera right is forward x up,
// i.e. -X in that bind space, even though the exported part names are
// labeled from the opposite side. Existing action clips use the +X arm.
inline constexpr unsigned dominantShoulder=5, authoredShoulder=11;
inline constexpr unsigned dominantHand=dominantShoulder+2;
inline constexpr glm::vec3 shoulder{-.10f,1.217f,0.f};
inline constexpr glm::vec3 elbow{-.365f,1.217f,0.f};
inline constexpr glm::vec3 wrist{-.625f,1.217f,0.f};
inline constexpr glm::vec3 grip{-.675f,1.250f,0.f};

inline Transform reflectAcrossBody(Transform t) {
    t.position.x=-t.position.x;
    // Apply S*R*S to the bone rotation, not a negative scale to the mesh.
    t.rotation.y=-t.rotation.y;
    t.rotation.z=-t.rotation.z;
    return t;
}

inline constexpr unsigned mirroredActionBone(unsigned bone) {
    if(bone>=dominantShoulder && bone<=dominantHand) return authoredShoulder+bone-dominantShoulder;
    if(bone>=authoredShoulder && bone<=authoredShoulder+2) return dominantShoulder+bone-authoredShoulder;
    return bone;
}

inline glm::vec3 point(const Transform& d,glm::vec3 bindPoint) { return d.position+d.rotation*bindPoint; }
inline Transform sample(const StickRig::Pose& a,const StickRig::Pose& b,float t) {
    return {glm::mix(glm::vec3(a.position[0],a.position[1],a.position[2]),
                     glm::vec3(b.position[0],b.position[1],b.position[2]),t),
            glm::normalize(glm::slerp(
                glm::quat(a.quaternionWXYZ[0],a.quaternionWXYZ[1],a.quaternionWXYZ[2],a.quaternionWXYZ[3]),
                glm::quat(b.quaternionWXYZ[0],b.quaternionWXYZ[1],b.quaternionWXYZ[2],b.quaternionWXYZ[3]),t))};
}
inline float settleStance(float previous,bool seated,float dt) {
    const float target=seated?1.f:0.f;
    const float next=glm::mix(previous,target,1.f-std::exp(-13.f*glm::clamp(dt,0.f,.05f)));
    return std::abs(next-target)<.002f?target:next;
}
inline Transform blend(const Transform& a,const Transform& b,float t) {
    return {glm::mix(a.position,b.position,t),glm::normalize(glm::slerp(a.rotation,b.rotation,t))};
}

// Both carry loops have identical timing. Put both in their own torso-neutral
// space before crossfading, so the sit clip's vertical offset isn't applied
// twice and the active torso (walk/run/crouch/seated) still owns placement.
inline Arm authored(float time,bool seated) {
    const auto& clip=StickRig::Clips[seated?12:11];
    const auto& base=StickRig::Clips[seated?3:0].frames[0][2];
    const auto torso=sample(base,base,0.f);
    const auto inverse=glm::conjugate(torso.rotation);
    const float frame=std::fmod(time*StickRig::SampleRate,float(clip.frameCount-1));
    const auto first=static_cast<std::size_t>(frame);
    Arm arm{};
    for(std::size_t i=0;i<arm.size();++i) {
        auto p=sample(clip.frames[first][authoredShoulder+i],clip.frames[first+1][authoredShoulder+i],frame-float(first));
        arm[i]=reflectAcrossBody({inverse*(p.position-torso.position),inverse*p.rotation});
    }
    return arm;
}

inline Arm target(const Transform& torso,float time,float seatedWeight) {
    auto arms=authored(time,false);
    const auto seated=authored(time,true);
    for(std::size_t i=0;i<arms.size();++i) arms[i]=blend(arms[i],seated[i],seatedWeight);

    // A small shoulder reach plus a forearm lift improves the silhouette and
    // raises a seated prop off the lap. Reconnect at the actual bind pivots
    // after the crossfade so neither arm segment can stretch or separate.
    const auto upper=glm::angleAxis(glm::radians(glm::mix(-10.f,-23.f,seatedWeight)),glm::vec3(1,0,0));
    const auto lower=glm::angleAxis(glm::radians(glm::mix(-5.f,2.f,seatedWeight)),glm::vec3(1,0,0));
    const auto shoulderPoint=point(arms[0],shoulder);
    arms[0].rotation=glm::normalize(upper*arms[0].rotation);
    arms[0].position=shoulderPoint-arms[0].rotation*shoulder;
    arms[1].rotation=glm::normalize(lower*upper*arms[1].rotation);
    arms[1].position=point(arms[0],elbow)-arms[1].rotation*elbow;
    arms[2].rotation=glm::normalize(lower*upper*arms[2].rotation);
    arms[2].position=point(arms[1],wrist)-arms[2].rotation*wrist;

    for(auto& bone:arms) {
        bone.position=torso.position+torso.rotation*bone.position;
        bone.rotation=glm::normalize(torso.rotation*bone.rotation);
    }
    return arms;
}

inline glm::mat4 gripSocket(const glm::mat4& realHand) { return glm::translate(realHand,grip); }
}
