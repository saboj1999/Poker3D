#pragma once
#include "SlotBonusHost.h"
namespace Poker3D::Slots::Bonus {
// Public-only view adapter. Rendering and input routing can be linked without host odds or wallet calls.
struct Screen {std::string title,sub,detail,clock,result;std::array<std::string,6> buttons{};std::array<bool,6> enabled{};};
inline Screen screen(View const& v){Screen s;s.title=profile(v.machine).name;s.sub=spec(v.machine).name;s.detail=v.description;s.enabled=v.enabled;
 if(v.phase==Phase::Idle){s.detail="Choose stake. Bonus rules available before spin.";return s;}
 if(v.phase==Phase::Spinning){s.detail="Spinning...";return s;}
 if(v.phase==Phase::Settling){s.detail="Finishing bonus in the host wallet...";return s;}
 if(!v.own&&v.phase!=Phase::Result){s.detail="Bonus in progress";return s;}
 if(v.phase==Phase::Preview||v.phase==Phase::Choosing){s.clock=std::to_string((v.remaining+999)/1000)+"s";s.detail+= " Free bonus: no extra stake.";}
 switch(v.kind){case Kind::Hold:for(unsigned i=0;i<3;++i)s.buttons[i]=v.visible[i]>=0?("LOCK "+std::to_string(v.visible[i])+"x"):"";break;
 case Kind::Pick:for(unsigned i=0;i<4;++i)s.buttons[i]=v.visible[i]>=0?std::to_string(v.visible[i])+"x":(machineProfiles[v.machine]==11?"VAULT ":"SEALED ")+std::to_string(i+1);break;
 case Kind::Match:for(unsigned i=0;i<6;++i)s.buttons[i]=v.visible[i]>=0?"TOKEN "+std::to_string(v.visible[i]):(machineProfiles[v.machine]==8?"SHELL ":"TILE ")+std::to_string(i+1);break;
 case Kind::Route:s.buttons[0]="SAFE / 2x";s.buttons[1]="1 in 2 / 4x";s.buttons[2]=machineProfiles[v.machine]==9?"1 in 4 / 8x":"1 in 3 / 6x";break;
 case Kind::Collect:s.buttons[0]="COLLECT "+std::to_string(v.banked)+"x";s.buttons[1]="FREE BOOST / 50%";break;
 case Kind::Memory:if(v.phase==Phase::Preview){s.detail=std::string(spec(v.machine).feature)+" MEMORIZE the sequence.";for(unsigned i=0;i<3&&v.visible[i]>=0;++i)s.buttons[i]=(machineProfiles[v.machine]==5?"PLANET ":"SEAL ")+std::to_string(v.visible[i]+1);}else{unsigned n=machineProfiles[v.machine]==2||machineProfiles[v.machine]==12?4:3;for(unsigned i=0;i<n;++i)s.buttons[i]=(machineProfiles[v.machine]==5?"PLANET ":"SEAL ")+std::to_string(i+1);s.detail=std::string(spec(v.machine).feature)+" Entries: "+std::to_string(v.matchedSteps)+" / "+std::to_string(machineProfiles[v.machine]==12?3:2);}break;}
 if(v.phase==Phase::Result){s.clock.clear();s.enabled={};s.result="GROSS "+std::to_string(v.gross)+" CHIPS / NET "+std::to_string(std::int64_t(v.gross)-v.stake);if(v.description.empty()){s.sub="BASE RESULT";s.detail="Reels: "+symbol(v.reels[0])+" / "+symbol(v.reels[1])+" / "+symbol(v.reels[2]);s.buttons={};}else{if(v.kind==Kind::Hold)for(unsigned i=0;i<3;++i)s.buttons[i]=std::to_string(v.visible[i])+"x";if(v.kind==Kind::Memory){s.buttons={};unsigned len=machineProfiles[v.machine]==12?3:2;for(unsigned i=0;i<len;++i){s.buttons[i]="KEY "+std::to_string(v.visible[i]+1);s.buttons[i+3]="YOU "+std::to_string(v.visible[i+3]+1);}}if(v.kind==Kind::Route&&v.selected[0]>=0)s.detail="Routed prize: "+std::to_string(v.visible[v.selected[0]])+"x";if(v.kind==Kind::Collect)s.detail="Final bank: "+std::to_string(v.banked)+"x";} }
 return s;}
}
