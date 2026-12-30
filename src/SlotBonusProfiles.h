#pragma once
#include "SlotGame.h"
#include <string>
namespace Poker3D::Slots::Bonus {
#include "SlotBonusBaseProfiles.inl"
// Separate experimental game mode. The old 0x3E Host, profile and packet layouts are untouched.
enum class Kind:unsigned {Hold,Pick,Match,Route,Collect,Memory};
struct Spec {const char* name;Kind kind;const char* feature;const char* controls;int tripleReduction;std::array<Reels,4> trigger;};
constexpr Reels r(unsigned a,unsigned b,unsigned c){return {Symbol(a),Symbol(b),Symbol(c)};}
// All four combinations are explicitly losing under each existing base profile.
// Total reduction applied to base triples in the new mode; maintains payout ordering.
inline constexpr std::array<Spec,13> specs{{
 {"Circuit Lock",Kind::Hold,"Lock one token, respin two; 0/1/2x each equally likely.","Pick a visible token; free respin.",20,{r(1,2,3),r(2,3,4),r(3,4,5),r(4,5,1)}},
 {"Heritage Seals",Kind::Pick,"Pick one shuffled seal: 1, 2, 3, 6x.","Pick a seal; reveal its prize.",0,{r(0,1,2),r(1,3,5),r(2,4,0),r(3,5,1)}},
 {"Royal Memory",Kind::Memory,"Watch two of FOUR royal seals, repeat in order: 4x correct, 1x otherwise.","Watch then select two symbols.",8,{r(0,2,4),r(1,3,5),r(2,4,0),r(3,5,1)}},
 {"Mirage Match",Kind::Match,"Three shuffled pairs: pick two; match (1 in 5) 2x token value, miss 1x.","Pick two different tiles.",0,{r(0,1,2),r(1,2,3),r(2,3,4),r(3,4,5)}},
 {"Chain Path",Kind::Route,"Choose safe 2x, 50/50 0/4x, or 1-in-3 6x.","Choose a clearly labeled route.",0,{r(0,2,4),r(1,3,5),r(2,4,0),r(3,5,1)}},
 {"Orbit Memory",Kind::Memory,"Watch two colored planets; repeat in order: 4x or 1x.","Watch then select two planet symbols.",5,{r(0,1,2),r(1,0,3),r(2,3,4),r(4,5,0)}},
 {"Comet Boost",Kind::Collect,"Start with 2x; collect or try up to two fair double-or-zero draws.","Collect or launch a free boost.",0,{r(0,1,2),r(1,2,3),r(2,3,4),r(3,4,5)}},
 {"Reserve Comet Lock",Kind::Hold,"Lock 1, 2 or 4x; respin two; 0/1/2x each equally likely.","Choose one token; free respins.",7,{r(0,1,2),r(1,3,5),r(2,4,0),r(3,5,1)}},
 {"Reef Pearls",Kind::Match,"Three shuffled shell pairs: match (1 in 5) 3x token value, miss 0x.","Open two different shells.",0,{r(0,1,2),r(1,2,3),r(2,3,5),r(3,5,0)}},
 {"Rail Junction",Kind::Route,"Safe 2x, 50/50 0/4x, or 1-in-4 8x; same mean.","Choose a switch route.",0,{r(0,1,2),r(1,2,3),r(2,3,4),r(3,4,5)}},
 {"Serpent Ember",Kind::Collect,"Start with 2x; collect or try up to THREE fair double-or-zero draws.","Collect or try a free ember boost.",0,{r(0,2,4),r(1,3,5),r(2,4,0),r(3,5,1)}},
 {"Vault Keys",Kind::Pick,"Choose a sealed vault: 0, 1, 3, 8x prizes shuffled.","Pick one vault door.",0,{r(0,1,2),r(1,2,3),r(2,3,4),r(3,4,5)}},
 {"Grand Vault Recall",Kind::Memory,"Watch THREE of FOUR seals; repeat exactly: 5x or 1x.","Watch then select three seal symbols.",8,{r(0,1,2),r(1,2,3),r(2,3,4),r(3,4,5)}}
}};
constexpr Spec const& spec(unsigned machine){return specs[machineProfiles[machine]];}
constexpr bool trigger(unsigned m,Reels reels){for(auto t:spec(m).trigger)if(t==reels)return true;return false;}
constexpr Profile adjusted(unsigned m){auto p=profile(m);auto i=machineProfiles[m];if(i==0)p.triple={4,9,12,15,19,23};else if(i==5){p.triple[4]-=2;p.triple[5]-=3;}else p.triple[5]-=spec(m).tripleReduction;return p;}
constexpr int base(unsigned m,Reels reels){return award(adjusted(m),reels).multiple;}
constexpr int bonusMax(Kind k){switch(k){case Kind::Hold:return 7;case Kind::Pick:return 6;case Kind::Match:return 6;case Kind::Route:return 6;case Kind::Collect:return 8;case Kind::Memory:return 4;}return 0;}
constexpr int bonusMaximum(unsigned m){switch(machineProfiles[m]){case 7:return 8;case 8:return 9;case 9:return 8;case 10:return 16;case 11:return 8;case 12:return 5;default:return bonusMax(spec(m).kind);}}
constexpr int maximum(unsigned m){auto p=adjusted(m);return std::max(*std::max_element(p.triple.begin(),p.triple.end()),bonusMaximum(m));}
constexpr bool validated(){for(unsigned j=0;j<specs.size();++j){const auto& sp=specs[j];if(sp.tripleReduction<0||profiles[j].triple[5]<sp.tripleReduction)return false;for(unsigned k=0;k<sp.trigger.size();++k){if(!valid(sp.trigger[k])||award(profiles[j],sp.trigger[k]).multiple!=0)return false;for(unsigned l=0;l<k;++l)if(sp.trigger[k]==sp.trigger[l])return false;}}return true;}
static_assert(validated());
inline std::string symbol(Symbol s){constexpr const char* names[]={"Cherry","Lemon","Plum","Bell","Diamond","BAR"};return s<Symbol::Count?names[unsigned(s)]:"?";}
inline std::string rules(unsigned m){auto const& s=spec(m);std::string out=profile(m).name;out+=" / ";out+=s.name;out+="\nAdjusted base triples: ";auto p=adjusted(m);for(unsigned i=0;i<6;++i)out+=symbol(Symbol(i))+" "+std::to_string(p.triple[i])+"x ";out+="\n";out+=p.special;out+="\n";out+=p.detail;out+="\nEach of 216 base reel lines equally likely.\nTrigger: exactly one of four ordered losing lines (4/216):\n";for(auto a:s.trigger)out+=symbol(a[0])+" / "+symbol(a[1])+" / "+symbol(a[2])+"\n";out+=s.feature;out+="\n";out+=s.controls;out+=" No extra stake. All bonus amounts are GROSS.";return out;}
}
