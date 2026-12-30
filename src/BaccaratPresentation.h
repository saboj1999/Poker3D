#pragma once
#include "BaccaratRules.h"
#include "CasinoTableWire.h"
#include "CardTableLook.h"
#include "PlayView.h"
#include <optional>

namespace Poker3D::BaccaratPresentation {
inline bool hideWallet(const CasinoTableWire::State& s,bool cardsReady) {
    return s.key.game==CasinoTableWire::Game::Baccarat && bool(s.ownSeat) &&
        (s.ownStakes[0]||s.ownStakes[1]||s.ownStakes[2]) &&
        (s.phase!=CasinoTableWire::Phase::Resolved||!cardsReady);
}
// Regular 20-chip increments are intentional: the unchanged 5% Banker
// commission is exact in whole chips. Preserve the original 200 selector cap.
inline constexpr auto amounts=[] {
    std::array<unsigned,10> a{};
    for(unsigned i=0;i<a.size();++i)a[i]=(i+1)*Baccarat::Rules{}.chipStep;
    return a;
}();
inline constexpr float feltY=.795f;
inline constexpr std::array<std::array<glm::vec3,3>,4> bets{{
    {{{-.99987f,feltY,.13351f},{-.92701f,feltY,.22228f},{-.85415f,feltY,.31105f}}},
    {{{-.54366f,feltY,.55514f},{-.43178f,feltY,.58110f},{-.31991f,feltY,.60706f}}},
    {{{.31991f,feltY,.60706f},{.43178f,feltY,.58110f},{.54366f,feltY,.55514f}}},
    {{{.85415f,feltY,.31105f},{.92701f,feltY,.22228f},{.99987f,feltY,.13351f}}},
}};
inline constexpr std::array<glm::vec3,4> seats{{
    {-1.5186f,0,.70787f},{-.58342f,0,1.23449f},{.58342f,0,1.23449f},{1.5186f,0,.70787f}
}};
inline constexpr float hitRadius=.058f;
struct CardPlacement {glm::vec3 center;float yaw;};
// Exact Rev11 felt UV fit: x=2.8u-1.4, z=1.575v-.6. Printed
// Player rectangle x[-.4197,-.0902], Banker [.0916,.4211],
// z[.0152,.1971], label ends z=.065. Upright common rows preserve
// those boxes from every chair, in solo and network presentation.
inline CardPlacement card(unsigned side,unsigned count,unsigned index,std::optional<unsigned> viewer={}) {
    const float x=side?.255f:-.255f;
    (void)viewer;const float yaw=0.f;
    const float d=.072f*(float(index)-(float(count)-1.f)*.5f);
    return {{x+d*std::cos(yaw),feltY+.00055f,.126f-d*std::sin(yaw)},yaw};
}
struct Rect {float x,y,w,h;};
inline constexpr std::array<Rect,3> betButtons{{{-366,347,236,48},{-118,347,236,48},{130,347,236,48}}};
inline constexpr Rect less{-366,407,92,46},more{-90,407,92,46},clear{130,407,236,46},
    amount{-261,407,158,46},exit{14,407,104,46};
inline float edgeShift(int width,int height) {
    if(width<=0||height<=0)return 0.f;
    const float s=std::min(width/1920.f,height/1080.f);
    return std::max(0.f,height*.5f/s-540.f);
}
inline bool coversControl(glm::vec2 ndc,int width,int height) {
    const float s=std::min(width/1920.f,height/1080.f);
    const auto px=glm::vec2((ndc.x+1)*width*.5f,(1-ndc.y)*height*.5f);
    auto in=[&](Rect r){const float x=width*.5f+r.x*s,y=height*.5f+(r.y+edgeShift(width,height))*s;return px.x>=x&&px.x<x+r.w*s&&px.y>=y&&px.y<y+r.h*s;};
    for(auto b:betButtons)if(in(b))return true;
    const auto topIn=[&](Rect r){const float x=width*.5f+r.x*s,y=height*.5f+(r.y-edgeShift(width,height))*s;return px.x>=x&&px.x<x+r.w*s&&px.y>=y&&px.y<y+r.h*s;};
    for(auto r:std::array<Rect,6>{{{-366,-419,232,48},{-118,-419,236,48},{130,-419,236,48},{-366,-355,732,50},{-366,-300,360,45},{10,-300,356,45}}})
        if(topIn(r))return true;
    return in(less)||in(more)||in(clear)||in(exit)||in(amount);
}
// Exact Rev11 tabletop padded-rail AABB (GLB accessor) conservatively
// includes all four bet zones, both printed card boxes, dealer tray,
// rail/coasters, and the entire existing deal/discard motion corridor.
inline constexpr glm::vec3 topLo{-1.386f,.789f,-.564f},topHi{1.386f,.855f,.980f};
inline std::array<glm::vec3,16> focusPoints(glm::vec3 origin,unsigned chair) {
    (void)chair;
    std::array<glm::vec3,16> out{};
    auto tabletop=PlayView::corners({origin+topLo,origin+topHi});
    auto flight=PlayView::corners({origin+glm::vec3(-.68f,.795f,-.29f),origin+glm::vec3(.68f,.95f,-.19f)});
    std::copy(tabletop.begin(),tabletop.end(),out.begin());
    std::copy(flight.begin(),flight.end(),out.begin()+8);
    return out;
}
template<class Camera> float focus(Camera& camera,glm::vec3 origin,unsigned chair,float ratio) {
    const auto pts=focusPoints(origin,chair);
    if(!std::isfinite(ratio)||ratio<=0)ratio=16.f/9.f;
    const float height=2.25f*std::max(1.f,.5f/ratio);
    // A horizontal north-up table, shared by all four chairs: the printed
    // labels and both result hands remain upright. Physical hit testing
    // continues to use the authenticated chair's original three anchors.
    const auto target=origin+glm::vec3(0,feltY,(topLo.z+topHi.z)*.5f);
    CardTableLook::overhead(camera,target,origin+glm::vec3(0,0,1.4f),height);
    return PlayView::fov(PlayView::basis(camera),pts,ratio,24.f,.96f,.88f);
}
// No zoom jump on result: same complete tabletop, same card/zone positions;
// the result is readable without hiding other seats' bets or table rail.
inline auto resultPoints(glm::vec3 origin) {return focusPoints(origin,0);}
template<class Camera> float resultFocus(Camera& camera,glm::vec3 origin,unsigned chair,float ratio) {
    return focus(camera,origin,chair,ratio);
}
inline std::optional<unsigned> pick(glm::vec3 hit,unsigned chair) {
    if(chair>=bets.size())return {};
    for(unsigned i=0;i<3;++i)if(glm::distance(hit,bets[chair][i])<=hitRadius)return i;
    return {};
}
}
