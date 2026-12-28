#pragma once
#include "NeutralHud.h"
#include "RouletteSelectorLayout.h"
#include "RouletteOutcome.h"
#include <array>

namespace Poker3D::RouletteHud {
#ifdef POKER3D_SCREEN_HUD
inline constexpr std::array<const char*,13> keys{
    "roulette.status","roulette.balance","roulette.stake","roulette.bet",
    "roulette.detail","roulette.control.0","roulette.control.1","roulette.control.2",
    "roulette.control.3","roulette.control.4","roulette.control.5","roulette.selector","roulette.last"};
inline void clear(NeutralHud& hud) {
    for(const auto* key:keys) hud.remove(key);
    hud.remove("roulette.prompt");
}
// Presentation only. Each label is its own real inventory-atlas nine-slice.
// Coordinates share NeutralHud's viewport scale, including narrow/HiDPI views.
inline void update(NeutralHud& hud,const std::string& phase,const std::string& balance,
                   unsigned stake,const std::string& event,bool required,bool menu,
                   bool wheel,bool inventory,bool result,bool online,unsigned chip,
                   const std::string& detail,bool betsOpen=true,bool pending=false,std::optional<unsigned> spendable={},
                   RouletteOutcome::Last last={},unsigned lastPocket=RouletteRound::noPocket,unsigned viewer=0) {
    hud.setPassive("roulette.status",phase,HudAnchor::TopLeft,22,22,event,required);
    hud.setPassive("roulette.balance","Chips "+balance,HudAnchor::TopLeft,22,68,event,required);
    hud.setPassive("roulette.stake","Felt "+std::to_string(stake),HudAnchor::TopLeft,22,114,event,required);
    hud.remove("roulette.prompt");
    std::string lastText="Last result: "+RouletteOutcome::pocketText(lastPocket);
    if(last.round) {
        unsigned winners=0;
        for(unsigned p=0;p<last.players.size();++p)if(last.players[p].net()>0) {
            const auto row=last.players[p];++winners;
            lastText+="\nP"+std::to_string(p+1)+": "+RouletteOutcome::signedNet(row.net())+" net / "+RouletteOutcome::amount(row.gross)+" returned";
        }
        if(!winners)lastText+="\nNo winners";
        if(viewer<last.players.size() && last.players[viewer].net()<=0) {
            const auto p=last.players[viewer];
            lastText+=p.stake?"\nYou: "+RouletteOutcome::signedNet(p.net())+" net / "+RouletteOutcome::amount(p.gross)+" returned":"\nYou: No bet";
        }
    }
    hud.set("roulette.last",lastText,HudAnchor::Center,0,-470);
    const bool betting=menu && !inventory && !wheel;
    hud.set("roulette.selector",betting&&betsOpen&&!pending?"UP / DOWN: Chip size":"",HudAnchor::TopLeft,22,160);
    const auto selected=std::find(RouletteRound::chipAmounts.begin(),RouletteRound::chipAmounts.end(),chip)-RouletteRound::chipAmounts.begin();
    const auto chipStatus=RouletteSelector::status(static_cast<unsigned>(selected),betsOpen,pending,spendable);
    hud.set("roulette.bet",betting?"Chip "+std::to_string(chip)+(chipStatus.empty()?"":" / "+std::string(chipStatus)):"",HudAnchor::BottomLeft,22,-170);
    hud.set("roulette.detail",betting?detail:"",HudAnchor::BottomLeft,22,-124);
    std::array<std::string,6> controls{};
    if(menu && !inventory) {
        // The persistent inventory hotbar already owns I: Inventory in both
        // cameras. Do not repeat that prompt among the roulette-only actions.
        if(wheel||!betsOpen||pending||result) controls={"B / ESC\nSeat view","E\nLeave",result && !online?"N\nNext round":""};
        else controls={"UP / DOWN\nChip size","LMB\nAdd chip","BACKSPACE\nUndo","B / ESC\nSeat view","E\nLeave"};
    } else if(!menu) {
        if(wheel) controls={"B\nWatch wheel","E\nLeave"};
        else if(result && !online) controls={"B\nFocus","E\nLeave"};
        else controls={"B\nFocus","E\nLeave"};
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
