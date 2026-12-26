#pragma once
#include "NeutralHud.h"
#include <array>

namespace Poker3D::RouletteHud {
#ifdef POKER3D_SCREEN_HUD
inline constexpr std::array<const char*,11> keys{
    "roulette.status","roulette.balance","roulette.stake","roulette.bet",
    "roulette.detail","roulette.control.0","roulette.control.1","roulette.control.2",
    "roulette.control.3","roulette.control.4","roulette.control.5"};
inline void clear(NeutralHud& hud) {
    for(const auto* key:keys) hud.remove(key);
    hud.remove("roulette.prompt");
}
// Presentation only. Each label is its own real inventory-atlas nine-slice.
// Coordinates share NeutralHud's viewport scale, including narrow/HiDPI views.
inline void update(NeutralHud& hud,const std::string& phase,const std::string& balance,
                   unsigned stake,const std::string& event,bool required,bool menu,
                   bool wheel,bool inventory,bool result,bool online,unsigned chip,
                   const std::string& detail) {
    hud.setPassive("roulette.status",phase,HudAnchor::TopLeft,22,22,event,required);
    hud.setPassive("roulette.balance","Chips "+balance,HudAnchor::TopLeft,22,68,event,required);
    hud.setPassive("roulette.stake","Felt "+std::to_string(stake),HudAnchor::TopLeft,22,114,event,required);
    hud.remove("roulette.prompt");
    const bool betting=menu && !inventory && !wheel;
    hud.set("roulette.bet",betting?"Chip "+std::to_string(chip):"",HudAnchor::BottomLeft,22,-170);
    hud.set("roulette.detail",betting?detail:"",HudAnchor::BottomLeft,22,-124);
    std::array<std::string,6> controls{};
    if(menu && !inventory) {
        // The persistent inventory hotbar already owns I: Inventory in both
        // cameras. Do not repeat that prompt among the roulette-only actions.
        if(wheel) controls={"B / Esc:\nRelax",result && !online?"N:\nNext":""};
        else controls={"Up / Down:\nChip","Click:\nAdd","Backspace:\nUndo","B / Esc:\nRelax",
            result && !online?"N:\nNext":""};
    } else if(!menu) {
        if(wheel) controls={"B:\nWatch wheel"};
        else if(result && !online) controls={"N:\nNext","B:\nPlay roulette","E:\nStand"};
        else controls={"B:\nPlay roulette","E:\nStand"};
    }
    float x=22;
    for(unsigned i=0;i<controls.size();++i) {
        hud.set(keys[5+i],controls[i],HudAnchor::BottomLeft,x,-28);
        if(!controls[i].empty()) {
            const auto b=HudStyleLayout::box(controls[i],HudAnchor::TopLeft,0,0,1920,1080,0.f,hud.usesDecoTypography());
            x+=b.w+12;
        }
    }
}
#endif
}
