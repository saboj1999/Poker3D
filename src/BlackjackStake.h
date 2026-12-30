#pragma once
#include "Blackjack.h"
#include <array>
namespace Poker3D::BlackjackStake {
// Client presentation presets only; unchanged host rule still accepts even
// values 2..1000. New client submits exact presets; current release remains unchanged until integration.
inline constexpr std::array<int,8> presets{10,50,100,200,300,400,500,1000};
inline constexpr int defaultBet=10;
inline constexpr bool preset(int value){for(int n:presets)if(n==value)return true;return false;}
inline int maxPreset(int wallet){const int cap=BlackjackRound::maxInitialStake(wallet);int best=0;for(int n:presets)if(n<=cap)best=n;return best;}
inline bool canSelect(int wallet,int value){return preset(value)&&BlackjackRound::canFundInitial(wallet,value);}
inline int clamp(int selected,int wallet){const int cap=maxPreset(wallet);if(cap<defaultBet)return 0;int result=defaultBet;for(int n:presets)if(n<=cap&&n<=selected)result=n;return result;}
inline int adjust(int selected,int wallet,int direction,bool /*legacyCoarse*/=false,bool maximum=false){const int cap=maxPreset(wallet);if(!cap)return 0;if(maximum)return cap;const int base=clamp(selected,wallet);if(!direction)return base;auto it=std::find(presets.begin(),presets.end(),base);auto end=std::find(presets.begin(),presets.end(),cap);if(direction>0)return it==end?presets.front():*(it+1);return it==presets.begin()?*end:*(it-1);}
}
