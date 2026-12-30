#pragma once
#include "PlayView.h"
#include "RouletteSelectorLayout.h"
#include "RouletteBettingPreview.h"
#include <glm/glm.hpp>
#include <array>
#include <cmath>
#include <vector>
namespace Poker3D::TableFocus {
enum class Game { Poker,Blackjack,Roulette,Chess,Craps,Bubble };
// RMB in seated first person is a lens-only gesture: it must not replace the
// eye/aim with an unrelated seat-wide fitted frame. Third person retains the
// established oblique overview, and H/K card peeks have absolute priority.
inline bool pokerOverview(bool controls,bool cardView,bool thirdPerson,
                          float zoomFov,float ordinaryFov) noexcept {
    return controls && !cardView && thirdPerson && zoomFov<ordinaryFov;
}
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
inline Frame fromOblique(PlayView::ObliqueFrame frame){
    const auto d=frame.basis.forward;
    return {frame.basis,glm::degrees(std::atan2(d.z,d.x)),glm::degrees(std::atan2(d.y,std::hypot(d.x,d.z))),frame.fov};
}
inline Frame fit(Game game,glm::vec3 origin,glm::vec3 guest,float aspect){
    const auto b=bounds(game,origin);const auto c=(b.lo+b.hi)*.5f;
    const auto pts=points(game,origin);
    const float distance=game==Game::Chess?.88f:game==Game::Craps?2.45f:game==Game::Bubble?2.05f:1.65f;
    return fromOblique(PlayView::oblique(c,guest,pts,aspect,distance,halfX,verticalLimit(game),verticalLimit(game)));
}
// Bet mode frames the actual clickable felt rather than the separate wheel
// and bulky table shell. Full wheel framing belongs to the spin cinematic.
inline PlayView::Box rouletteFeltBounds(glm::vec3 origin) {
    glm::vec2 lo(100.f),hi(-100.f);
    for(const auto& zone:RoulettePreview::zones)for(unsigned i=0;i<zone.count;++i) {
        lo=glm::min(lo,zone.polygon[i]);hi=glm::max(hi,zone.polygon[i]);
    }
    // Small real-world surround margin for felt labels and chip stacks.
    lo-=glm::vec2(.025f);hi+=glm::vec2(.025f);
    return {origin+glm::vec3(lo.x,RoulettePreview::feltHeight,lo.y),
            origin+glm::vec3(hi.x,RoulettePreview::feltHeight+.12f,hi.y)};
}
inline Frame roulette(glm::vec3 origin,glm::vec3 guest,int w,int h){
    const auto b=rouletteFeltBounds(origin);const auto c=(b.lo+b.hi)*.5f;
    const auto pts=PlayView::corners(b);
    const float ratio=w>0&&h>0?float(w)/h:16.f/9.f,top=.88f;
    const float lower=std::clamp(2.f*RouletteSelector::Layout::make(w,h).band.y/std::max(1,h)-1.f-.035f,.05f,.88f);
    auto side=guest-c;side.y=0.f;
    side=glm::length(side)>.001f?glm::normalize(side):glm::vec3(0,0,1);
    // A steep but still oblique seat-side view places the eye in front of the
    // stool in normal viewports. Narrow displays may widen the lens instead
    // of moving behind the local avatar. Shift the target toward the near side
    // to keep all physical felt cells above the denomination selector.
    PlayView::ObliqueFrame best{};float bestScore=-1.f;
    for(int i=0;i<=32;++i){
        const auto aim=c+side*(.025f*i);
        auto f=PlayView::oblique(aim,aim+side,pts,ratio,1.05f,halfX,top,lower,78.f,58.f);
        float xmin=1.f,xmax=-1.f,ymin=1.f,ymax=-1.f;
        for(auto p:pts){const auto q=PlayView::project(f.basis,p,f.fov,ratio);xmin=std::min(xmin,q.x);xmax=std::max(xmax,q.x);ymin=std::min(ymin,q.y);ymax=std::max(ymax,q.y);}
        const float score=((xmax-xmin)/(2.f*halfX))*((ymax-ymin)/(top+lower));
        if(score>bestScore){bestScore=score;best=f;}
    }
    return fromOblique(best);
}
template<class Camera> float apply(Camera& c,const Frame& f){
 c.position=f.basis.eye;c.yaw=f.yaw;c.pitch=f.pitch;c.fov=f.fov;c.updateVectors();return f.fov;
}
}
