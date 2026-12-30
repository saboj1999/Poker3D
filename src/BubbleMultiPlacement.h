#pragma once
#include "BubbleMultiMachine.h"
#include "BubblePreview.h"
namespace Poker3D::BubbleMultiPlacement {
using BubbleMultiMachine::Id;using BubbleMultiMachine::validId;using BubbleMultiMachine::seatCount;
using ChairCollisions::Box;
// Exact source+mesh proposal, not installed; no existing anchor is modified.
inline constexpr glm::vec3 crownOrigin{48.8f,0,8.2f},personalOrigin{34.6f,0,15.3f};
inline constexpr std::array<glm::vec3,4> crownDirection{{{0,0,-1},{-1,0,0},{0,0,1},{1,0,0}}};
inline constexpr std::array<Box,9> crownBodies{{
 {crownOrigin+glm::vec3(0,1.3345f,0),{.70f,1.3345f,.70f}},
 {crownOrigin+glm::vec3(0,.60f,-1.02f),{.42f,.60f,.32f}},
 {crownOrigin+glm::vec3(1.02f,.60f,0),{.32f,.60f,.42f}},
 {crownOrigin+glm::vec3(0,.60f,1.02f),{.42f,.60f,.32f}},
 {crownOrigin+glm::vec3(-1.02f,.60f,0),{.32f,.60f,.42f}},
 {crownOrigin+glm::vec3(0,.56f,-1.72f),{.268f,.56f,.268f}},
 {crownOrigin+glm::vec3(1.72f,.56f,0),{.268f,.56f,.268f}},
 {crownOrigin+glm::vec3(0,.56f,1.72f),{.268f,.56f,.268f}},
 {crownOrigin+glm::vec3(-1.72f,.56f,0),{.268f,.56f,.268f}}
}};
inline constexpr std::array<Box,2> personalBodies{{
 {personalOrigin+glm::vec3(0,1.194f,-.015f),{.44f,1.194f,.655f}},
 {personalOrigin+glm::vec3(0,.56f,-.95f),{.268f,.56f,.268f}}
}};
inline constexpr glm::vec3 origin(Id id){return id==Id::Existing?BubblePreview::origin:id==Id::Crown?crownOrigin:personalOrigin;}
inline constexpr glm::vec3 stand(Id id,unsigned seat){
    if(id==Id::Existing)return BubblePreview::origin+BubblePreview::approach[seat];
    if(id==Id::Crown)return crownOrigin+crownDirection[seat]*2.4f;
    return personalOrigin+glm::vec3(0,0,-1.75f);
}
inline constexpr glm::vec3 facing(Id id,unsigned seat){
    if(id==Id::Existing)return {0,0,BubblePreview::approach[seat].z>0?-1.f:1.f};
    if(id==Id::Crown)return -crownDirection[seat];
    return {0,0,1};
}
inline std::span<const Box> body(Id id){
    if(id==Id::Existing)return BubblePreview::bodies;
    if(id==Id::Crown)return crownBodies;
    if(id==Id::Personal)return personalBodies;
    return {};
}
inline bool blocksFeet(Id id,bool installed,glm::vec3 feet){
    if(!installed||!validId(id))return false;
    const auto boxes=body(id);
    return std::any_of(boxes.begin(),boxes.end(),[&](const auto& b){
        return feet.y>=-.06f&&feet.y<b.center.y+b.half.y&&b.blocks(feet);
    });
}
inline bool blocksCamera(Id id,bool installed,glm::vec3 p,float r){
    if(!installed||!validId(id)||r<0)return false;
    const auto boxes=body(id);return std::any_of(boxes.begin(),boxes.end(),[&](const auto& b){
        return glm::all(glm::lessThan(glm::abs(p-b.center),b.half+glm::vec3(r)));
    });
}
inline bool near(Id id,bool installed,unsigned seat,glm::vec3 feet){
    if(!validId(id)||!installed||seat>=seatCount(id)||!std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)||std::abs(feet.y)>.06f)return false;
    if(id==Id::Existing)return BubblePreview::near(true,seat,feet);
    const auto v=feet-stand(id,seat),f=facing(id,seat);
    const glm::vec3 t{f.z,0,-f.x};
    // A guest stands behind each actual dedicated chair, no central overlap.
    return std::abs(glm::dot(v,t))<=.22f&&std::abs(glm::dot(v,f))<=.20f&&!blocksFeet(id,true,feet);
}
inline bool aimed(Id id,bool installed,unsigned seat,glm::vec3 feet,glm::vec3 forward){
    if(!near(id,installed,seat,feet))return false;
    const auto f=facing(id,seat);const glm::vec2 d{forward.x,forward.z};
    return std::isfinite(d.x)&&std::isfinite(d.y)&&glm::dot(d,d)>.04f&&glm::dot(glm::normalize(d),glm::vec2(f.x,f.z))>.65f;
}
}
