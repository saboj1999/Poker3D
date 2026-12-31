#pragma once
#include "PlayView.h"
#include "RouletteSelectorLayout.h"
#include "RouletteOutcomeLayout.h"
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
    case G::Roulette:l={-1.58f,1.00f,-.76f};h={1.58f,1.40f,.76f};break;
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
// Authored actionable felt envelope retained for picking/coverage validation.
inline PlayView::Box rouletteFeltBounds(glm::vec3 origin) {
    glm::vec2 lo(100.f),hi(-100.f);
    for(const auto& zone:RoulettePreview::zones)for(unsigned i=0;i<zone.count;++i) {
        lo=glm::min(lo,zone.polygon[i]);hi=glm::max(hi,zone.polygon[i]);
    }
    // Small real-world surround margin for felt labels and chip stacks.
    lo-=glm::vec2(.012f);hi+=glm::vec2(.012f);
    return {origin+glm::vec3(lo.x,RoulettePreview::feltHeight,lo.y),
            origin+glm::vec3(hi.x,RoulettePreview::feltHeight+.12f,hi.y)};
}
// B is the betting surface, not an overview of the furniture. Fit only
// the actual authored actionable felt (with chip-stack envelope) into the
// unobstructed viewport. The wheel is intentionally offscreen/cropped in this
// camera; existing RouletteCinematic::composeFitted owns the spin watch/return.
// No dependence on stool, no perspective rotation, no extra physical targets.
inline Frame roulette(glm::vec3 origin,glm::vec3 guest,int w,int h){
    (void)guest;
    const auto feltBox=rouletteFeltBounds(origin);
    const auto c=(feltBox.lo+feltBox.hi)*.5f;
    const auto pts=PlayView::corners(feltBox);
    const float ratio=w>0&&h>0?float(w)/h:16.f/9.f;
    const auto selector=RouletteSelector::Layout::make(w,h);
    const float hf=float(std::max(1,h));
    // The existing top-left status/selector and centered last-result card
    // may show at the same time. Keep conservative 181-scaled-pixel clear
    // band; denomination strip owns every pixel at and below band.y.
    const auto outcome=RouletteHud::OutcomeLayout::make(w,h,4);
    const float upperPixels=std::max({.12f*hf,181.f*selector.s,outcome.y+outcome.h});
    const float gap=std::max(.008f*hf,8.f*selector.s);
    const float top=std::clamp(1.f-2.f*(upperPixels+gap)/hf,.30f,.90f);
    const float lower=std::clamp(2.f*(selector.band.y-gap)/hf-1.f,.05f,.90f);
    constexpr float horizontal=.915f; // use nearly all usable width
    const float half=(feltBox.hi.x-feltBox.lo.x)*.5f;
    const float height=std::max(3.05f,half/(std::max(.1f,ratio)*horizontal*1.1917536f)+.20f);
    const auto sample=[&](float offset){
        const auto aim=c+glm::vec3(0,0,offset);
        const auto eye=aim+glm::vec3(0,height,height*.00349067f);
        const auto basis=PlayView::look(eye,aim);
        const auto tangent=PlayView::needTangent(basis,pts,ratio,horizontal,1.f);
        float required=tangent;
        // Asymmetric vertical bounds leave only the real UI safety bands.
        for(const auto p:pts){
            const auto d=p-basis.eye;
            const float z=glm::dot(d,basis.forward),y=glm::dot(d,basis.up);
            required=std::max(required,std::abs(y)/(z*(y>=0?top:lower)));
        }
        const auto dir=basis.forward;
        return Frame{basis,glm::degrees(std::atan2(dir.z,dir.x)),
            glm::degrees(std::atan2(dir.y,std::hypot(dir.x,dir.z))),
            std::clamp(glm::degrees(2.f*std::atan(required)),12.f,110.f)};
    };
    float lo=-.70f,hi=.70f;
    for(int i=0;i<32;++i){
        const float a=(2*lo+hi)/3,b=(lo+2*hi)/3;
        if(sample(a).fov<sample(b).fov)hi=b;else lo=a;
    }
    return sample((lo+hi)*.5f);
}
template<class Camera> float apply(Camera& c,const Frame& f){
 c.position=f.basis.eye;c.yaw=f.yaw;c.pitch=f.pitch;c.fov=f.fov;c.updateVectors();return f.fov;
}
}
