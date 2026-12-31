#pragma once
#include "CasinoGameplayLayout.h"
#include <cmath>
#include <algorithm>
#include <optional>
#include <string_view>
#include <string>
namespace Poker3D::CasinoArrivalDirectory {
inline constexpr auto key="casino.arrival.directory";
// Lobby only, viewed toward the Grand Hall (the actual post-entry heading).
// Directions refer to the entrance, not a player-relative compass after turns.
inline bool atFoyer(glm::vec3 worldFeet,glm::vec3 forward){
    const auto p=worldFeet-CasinoGameplayLayout::shellOrigin;
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||
       !std::isfinite(forward.x)||!std::isfinite(forward.z))return false;
    const float heading=std::hypot(forward.x,forward.z);
    return std::abs(p.y)<.15f&&std::abs(p.x)<=5.f&&p.z>=12.f&&p.z<=16.2f&&
           heading>.001f&&forward.z/heading<-.60f;
}
inline std::string text(bool mapReady,bool arcadeReady) {
    std::string s="FROM THE ENTRANCE\nCashier right | Prizes left\nMain Bar past stairs | Reserve upstairs";
    if(arcadeReady)s+="\nArcade past stairs";
    if(mapReady)s+=arcadeReady?"  |  M Map":"\nM Map";
    return s;
}
}
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
#include "NeutralHud.h"
namespace Poker3D::CasinoArrivalDirectory {
inline std::optional<HudStyleLayout::Box> layout(int width,int height,std::string_view text,bool deco) {
    if(width<640||height<400||text.empty())return {};
    float row=0,longest=0;unsigned lines=1;
    for(char c:text){if(c=='\n'){longest=std::max(longest,row);row=0;++lines;}
        else row+=HudStyleLayout::advance(c,deco);}
    const float designW=48.f+std::max(longest,row),designH=44.f+16.f+24.f*(lines-1);
    const float maxScale=std::min((width-16.f)/designW,(height*.29f)/designH);
    if(maxScale<.75f)return {};
    const float scale=std::min(std::max(HudViewport::scale(width,height),.75f),maxScale);
    const float w=designW*scale,h=designH*scale;
    return HudStyleLayout::Box{(width-w)*.5f,height*.56f,w,h,scale};
}
inline void draw(NeutralHud& hud,const HudViewport& vp,bool allowed,glm::vec3 feet,
                 glm::vec3 forward,bool mapReady,bool arcadeReady) {
    if(!allowed||!atFoyer(feet,forward)||!hud.rulesPointerReady()){hud.remove(key);return;}
    auto t=text(mapReady,arcadeReady);
    const auto b=layout(vp.width,vp.height,t,hud.usesDecoTypography());
    if(!b){hud.remove(key);return;}
    hud.setRuleBox(key,std::move(t),*b,NeutralHud::Tone::Normal,true);
}
}
#endif
