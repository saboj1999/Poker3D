#pragma once
#include "ServiceQueues.h"
namespace Poker3D::RecoveryClipboard {
inline constexpr char model[]="assets/models/recovery-clipboard/wh-broke-lost-clipboard-v001-caldera.glb";
inline constexpr char texture[]="assets/textures/recovery-clipboard-v001.png";
inline constexpr char runtimeMarker[]="BROKE LOST clipboard v001 ready.";
inline constexpr auto& frame=ServiceQueues::main;
// Countertop triangles measured y1.1125; bar-facing negative-B flank outside both teller apertures.
// +Z faces guests; full model front z=1.236 < cage security face 1.24.
inline constexpr float front=1.206f,top=1.1125f,side=-2.10f;
inline constexpr auto origin=frame.at(front,top,side);
inline constexpr float yaw=frame.yaw;
inline constexpr glm::vec3 aimCenter{side,top+.322f,front+.008f};
inline constexpr glm::vec3 aimHalf{.24f,.324f,.022f};
inline bool publicReach(bool casino,glm::vec3 actor){
 if(!casino)return false;
 const auto p=frame.local(actor);
 // No overlap with either authenticated teller zone: nearest negative teller ends at tangent -1.658m; clipboard zone ends at -1.74m.
 if(std::abs(p.y-1.464f)>.35f||std::abs(p.x-side)>.36f||p.z<1.46f||p.z>2.15f)return false;
 if(ServiceQueues::blocksAtFloor(actor,frame.origin.y))return false;
 return !ServiceQueues::blocksQueue(ServiceQueues::queues[0],actor,frame.at(1.46f,p.y,side),ServiceQueues::playerRadius);
}
inline bool aimed(bool casino,glm::vec3 actor,glm::vec3 eye,glm::vec3 fwd){
 return publicReach(casino,actor)&&frame.local(eye).z>ServiceQueues::mainFront&&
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
