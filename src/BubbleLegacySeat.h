#pragma once
#include "BubblePreview.h"
#include "BubbleRoomHost.h"
#include "PokerWire.h"
#include "PlayView.h"
namespace Poker3D::BubbleLegacySeat {
namespace BP=BubblePreview; namespace BR=BubbleRoom;
struct Pose {glm::vec3 root;float yaw;};
// Exact legacy cushion center .650m; rig seated hip bottom .480m.
inline std::optional<Pose> visual(unsigned seat){
 if(seat>=BR::seats)return {};
 const auto p=BP::seat[seat];
 return Pose{BP::origin+p+glm::vec3(0,.170f,0),std::atan2(-p.x,-p.z)};
}
inline std::optional<unsigned> occupied(const BR::OwnState& s,unsigned peer){
 for(unsigned i=0;i<BR::seats;++i)if(s.occupants[i]==peer)return i;
 return {};
}
inline bool accept(const std::optional<BR::OwnState>& old,const BR::OwnState& next){
 if(!old)return true;
 if(next.token.peerGeneration!=old->token.peerGeneration)return next.token.peerGeneration>old->token.peerGeneration;
 return next.version.round>=old->version.round&&next.version.revision>=old->version.revision&&next.acknowledged>=old->acknowledged&&
  (next.version.revision!=old->version.revision||next.display.seconds<=old->display.seconds);
}
class Fence {
 std::array<std::optional<glm::vec3>,BR::seats> anchors_{};
public:
 void clear(unsigned p){if(p<BR::seats)anchors_[p].reset();}
 void capture(unsigned p,glm::vec3 feet){if(p<BR::seats)anchors_[p]=feet;}
 bool admit(unsigned p,unsigned stand,const Net::Pose& next)const{
  const glm::vec3 feet(next.x,next.y,next.z);
  return p<BR::seats&&anchors_[p]&&next.active&&next.scene==Net::PoseScene::Interior&&
   next.motion==0&&std::abs(next.phase)<.001f&&BP::near(true,stand,feet)&&glm::distance(*anchors_[p],feet)<.045f;
 }
};
struct View {PlayView::Basis basis;float lens,ratio;unsigned seat;};
inline std::optional<View> focus(unsigned seat,float ratio){
 if(seat>=BR::seats||!std::isfinite(ratio)||ratio<=0)return {};
 const auto p=BP::seat[seat];
 const auto b=PlayView::look(BP::origin+glm::vec3(p.x*.3f,3.65f,p.z>0?2.20f:-2.20f),BP::origin+glm::vec3(0,1.15f,0));
 const auto bounds=PlayView::corners({BP::origin+glm::vec3(-1.11f,.98f,-.91f),BP::origin+glm::vec3(1.11f,1.65f,.91f)});
 return View{b,PlayView::fov(b,bounds,ratio,32.f,.76f,.61f),ratio,seat};
}
}
