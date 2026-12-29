#pragma once
#include "PlayView.h"
#include "RouletteSelectorLayout.h"
#include <glm/glm.hpp>
#include <array>
#include <cmath>
#include <vector>
namespace Poker3D::TableFocus {
enum class Game { Poker,Blackjack,Roulette,Chess,Craps,Bubble };
// Exact runtime tabletop plans; only active table presentation, never locomotion,
// seat, collider, cards, rules or authority. Margins leave HUD rows usable.
inline constexpr float halfX=.91f,halfY=.76f;
inline PlayView::Box bounds(Game game,glm::vec3 origin){
    using G=Game;glm::vec3 l,h;
    switch(game){
    case G::Poker:l={-1.25f,.654f,-.58f};h={1.25f,.88f,.58f};break;
    case G::Blackjack:l={-1.326f,.76f,-.4755f};h={1.326f,.92f,.8745f};break;
    case G::Roulette:l={-1.58f,1.00f,-.76f};h={1.58f,1.34f,.76f};break;
    case G::Chess:l={-.43f,.74f,-.38f};h={.43f,.94f,.38f};break;
    case G::Craps:l={-2.07f,.886f,-.987f};h={2.07f,1.15f,.987f};break;
    case G::Bubble:l={-1.333f,1.06f,-.885f};h={1.333f,1.5664f,.885f};break;
    }
    return {origin+l,origin+h};
}
inline float verticalLimit(Game game){return game==Game::Chess||game==Game::Bubble?.84f:halfY;}
inline std::vector<glm::vec3> points(Game game,glm::vec3 origin){
 std::vector<glm::vec3> result;auto add=[&](glm::vec3 lo,glm::vec3 hi){const auto c=PlayView::corners({origin+lo,origin+hi});result.insert(result.end(),c.begin(),c.end());};
 if(game==Game::Chess){ // furniture rim and raised board/pieces, exact separate surfaces
  add({-.43f,.74f,-.38f},{.43f,.7604f,.38f});add({-.24f,.7604f,-.24f},{.24f,.94f,.24f});
 } else if(game==Game::Bubble){ // large table, localized tall dome and displays
  add({-1.333f,1.06f,-.885f},{1.333f,1.1645f,.885f});
  add({-.319f,1.164f,-.185f},{.319f,1.5664f,.368f});
  for(float x:{-.91f,.91f})add({x-.204f,1.057f,-.08f},{x+.204f,1.3255f,.08f});
  add({-.82f,1.06f,-.68f},{.82f,1.20f,.68f});
 } else {const auto b=bounds(game,origin);add(b.lo-origin,b.hi-origin);}
 return result;
}
struct Frame { PlayView::Basis basis;float yaw,pitch,fov; };
inline Frame fit(Game game,glm::vec3 origin,glm::vec3 guest,float aspect){
    const auto b=bounds(game,origin);const auto c=(b.lo+b.hi)*.5f,extent=b.hi-b.lo;
    const bool vertical=aspect<.95f&&game!=Game::Chess&&extent.x>1.4f*extent.z;
    const glm::vec3 side=vertical?glm::vec3(guest.x<c.x?-1.f:1.f,0,0):glm::vec3(0,0,guest.z<c.z?-1.f:1.f);
    // Near-vertical avoids singular SDK yaw, preserves large rectangular felt,
    // and aims away from the guest on the same board side as their actual seat.
    const float height=game==Game::Chess?1.30f:game==Game::Craps?2.65f:game==Game::Roulette?2.40f:2.25f;
    const auto eye=c+glm::vec3(0,height,0)+side*(height*.00349067f);
    const auto basis=PlayView::look(eye,c);const auto pts=points(game,origin);
    const auto lens=PlayView::fov(basis,pts,aspect,12.f,halfX,verticalLimit(game));
    const auto dir=basis.forward;
    return {basis,glm::degrees(std::atan2(dir.z,dir.x)),glm::degrees(std::atan2(dir.y,std::hypot(dir.x,dir.z))),lens};
}
// The nine-chip selector owns the bottom band; choose the smallest fitting
// lens with all of the actual tabletop above it. Keep betting labels upright
// and leave the existing wheel-spin cinematic separate.
inline Frame roulette(glm::vec3 origin,int w,int h){
 const auto b=bounds(Game::Roulette,origin);const auto c=(b.lo+b.hi)*.5f;const auto pts=PlayView::corners(b);
 const float ratio=PlayView::aspect(w,h),top=.88f;
 const float lower=std::clamp(2.f*RouletteSelector::Layout::make(w,h).band.y/std::max(1,h)-1.f-.035f,.20f,.88f);
 const auto sample=[&](float offset){
  const auto aim=c+glm::vec3(0,0,offset);const float height=std::max(2.40f,1.58f/(ratio*halfX*1.1917536f)+.18f);const auto eye=aim+glm::vec3(0,height,height*.00349067f);
  const auto v=PlayView::look(eye,aim);float tangent=0;
  for(auto p:pts){const auto d=p-v.eye;const float z=glm::dot(d,v.forward),y=glm::dot(d,v.up);
   tangent=std::max({tangent,std::abs(glm::dot(d,v.right))/(z*ratio*halfX),std::abs(y)/(z*(y>=0?top:lower))});}
  const auto dir=v.forward;return Frame{v,glm::degrees(std::atan2(dir.z,dir.x)),glm::degrees(std::atan2(dir.y,std::hypot(dir.x,dir.z))),std::clamp(glm::degrees(2.f*std::atan(tangent)),12.f,110.f)};
 };
 float lo=-1.1f,hi=1.1f;for(int i=0;i<24;++i){const float a=(2*lo+hi)/3,b=(lo+2*hi)/3;if(sample(a).fov<sample(b).fov)hi=b;else lo=a;}
 return sample((lo+hi)*.5f);
}
template<class Camera> float apply(Camera& c,const Frame& f){
 c.position=f.basis.eye;c.yaw=f.yaw;c.pitch=f.pitch;c.fov=f.fov;c.updateVectors();return f.fov;
}
}
