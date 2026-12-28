#pragma once
#include "ServiceQueues.h"
#include <cstdint>
namespace Poker3D::RecoveryClipboard {
inline constexpr char model[]="assets/models/recovery-clipboard/wh-broke-lost-clipboard-v001-caldera.glb";
inline constexpr char texture[]="assets/textures/recovery-clipboard-v001.png";
inline constexpr char runtimeMarker[]="BROKE LOST clipboard v002 literal side ready.";
inline constexpr std::uintmax_t modelBytes=17056,textureBytes=424880;
inline constexpr auto& frame=ServiceQueues::main;
// Literal exterior side nearest the Main Bar: negative tangent, face -T.
// Actual attached side shelf supports the original clipboard at y1.1125.
inline constexpr float front=.20f,top=1.1125f,side=-2.755f;
inline constexpr auto origin=frame.at(front,top,side);
inline constexpr float yaw=frame.yaw-1.57079632679f;
inline constexpr glm::vec3 aimCenter{side-.008f,top+.322f,front};
inline constexpr glm::vec3 aimHalf{.022f,.324f,.24f};
inline bool publicReach(bool casino,glm::vec3 actor){
 if(!casino)return false;
 const auto p=frame.local(actor);
 // Exterior side only, away from public teller front and the locked rear strip.
 if(std::abs(p.y-1.464f)>.35f||p.z<.02f||p.z>.50f||p.x< -3.65f||p.x> -3.02f)return false;
 if(ServiceQueues::blocksAtFloor(actor,frame.origin.y))return false;
 return !ServiceQueues::blocksQueue(ServiceQueues::queues[0],actor,frame.at(front,p.y,-3.02f),ServiceQueues::playerRadius);
}
inline bool aimed(bool casino,glm::vec3 actor,glm::vec3 eye,glm::vec3 fwd){
 return publicReach(casino,actor)&&frame.local(eye).x< -ServiceQueues::mainHalfWidth&&
   rayBox(frame.local(eye),frame.localVector(fwd),aimCenter,aimHalf,4.5f).has_value();
}
// Sample real E every frame, including early branches. Focus loss requires a
// genuine neutral key before entering again; hidden mode never queues a press.
class OpenKey {
 bool held_{},fenced_{};
public:
 bool poll(bool raw,bool focused){
  if(!focused)fenced_=true;
  else if(fenced_&&!raw)fenced_=false;
  bool edge=focused&&!fenced_&&raw&&!held_;
  held_=raw;return edge;
 }
};
}
