#pragma once
#include "BaccaratRules.h"
#include "CardTableLook.h"
#include "PlayView.h"
#include <optional>

namespace Poker3D::BaccaratPresentation {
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
// Physical card width .063m: 72mm pitch along the rotated card's own
// right vector leaves 9mm between faces, including outer chairs.
inline CardPlacement card(unsigned side,unsigned count,unsigned index,std::optional<unsigned> viewer={}) {
    const float x=side?.255f:-.255f;
    const float yaw=viewer&&*viewer<seats.size()?std::atan2(seats[*viewer].x-x,seats[*viewer].z-.126f):0.f;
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
    return in(less)||in(more)||in(clear)||in(exit)||in(amount);
}
// Keep both hands, the actual deal/discard path and this chair's three bet
// zones in the close frame. Other seats' betting circles need not fill it.
inline std::array<glm::vec3,32> focusPoints(glm::vec3 origin,unsigned chair) {
    chair=std::min(chair,3u);
    std::array<glm::vec3,32> out{};
    auto hand=PlayView::corners({origin+glm::vec3(-.40f,.795f,-.005f),origin+glm::vec3(.40f,.95f,.257f)});
    auto flight=PlayView::corners({origin+glm::vec3(-.68f,.795f,-.29f),origin+glm::vec3(.68f,.95f,-.19f)});
    std::copy(hand.begin(),hand.end(),out.begin());std::copy(flight.begin(),flight.end(),out.begin()+8);
    // Two extremes plus center represent all three adjacent equal-radius disks;
    // use actual 3D conservative box corners for the whole row.
    auto lo=bets[chair][0],hi=lo;
    for(auto p:bets[chair]){lo=glm::min(lo,p);hi=glm::max(hi,p);}
    const auto row=PlayView::corners({origin+lo-glm::vec3(.075f,0,.075f),origin+hi+glm::vec3(.075f,.14f,.075f)});
    std::copy(row.begin(),row.end(),out.begin()+16);
    const auto spread=PlayView::corners({origin+glm::vec3(-.43f,.795f,-.245f),origin+glm::vec3(.43f,.95f,.19f)});
    std::copy(spread.begin(),spread.end(),out.begin()+24);
    return out;
}
template<class Camera> float focus(Camera& camera,glm::vec3 origin,unsigned chair,float ratio) {
    chair=std::min(chair,3u);
    const auto own=origin+seats[chair];const auto pts=focusPoints(origin,chair);
    // Center the screen on the actual card corridor and betting row, not on
    // the full table furniture; up still points away from the player's chair.
    auto target=origin+glm::vec3(0,.795f,.10f);
    CardTableLook::overhead(camera,target,own,1.68f);
    float lx=100.f,hx=-100.f,ly=100.f,hy=-100.f;
    for(auto p:pts){const auto d=p-target;const float x=glm::dot(d,camera.right),y=glm::dot(d,camera.up);lx=std::min(lx,x);hx=std::max(hx,x);ly=std::min(ly,y);hy=std::max(hy,y);}
    target+=camera.right*((lx+hx)*.5f)+camera.up*((ly+hy)*.5f);
    CardTableLook::overhead(camera,target,own,1.68f);
    return PlayView::fov(PlayView::basis(camera),pts,ratio,24.f,.88f,.68f);
}
// After the final dealt card rests, the closed-round focus can omit the wager
// zones entirely and let the two actual hands occupy the center. It never
// changes the player's stored camera or the open-round physical hit test.
inline std::array<glm::vec3,8> resultPoints(glm::vec3 origin) {
    return PlayView::corners({origin+glm::vec3(-.40f,.795f,-.005f),origin+glm::vec3(.40f,.805f,.257f)});
}
template<class Camera> float resultFocus(Camera& camera,glm::vec3 origin,unsigned chair,float ratio) {
    chair=std::min(chair,3u);
    CardTableLook::overhead(camera,origin+glm::vec3(0,.795f,.126f),origin+seats[chair],.90f);
    return PlayView::fov(PlayView::basis(camera),resultPoints(origin),ratio,24.f,.88f,.61f);
}
inline std::optional<unsigned> pick(glm::vec3 hit,unsigned chair) {
    if(chair>=bets.size())return {};
    for(unsigned i=0;i<3;++i)if(glm::distance(hit,bets[chair][i])<=hitRadius)return i;
    return {};
}
}
