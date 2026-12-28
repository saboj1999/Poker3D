#pragma once
#include "RouletteRound.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace Poker3D::RouletteSelector {
struct Rect { float x{},y{},w{},h{}; constexpr bool contains(float px,float py)const {return px>=x&&py>=y&&px<x+w&&py<y+h;} };
inline constexpr std::array<std::string_view,9> labels{"1","5","10","25","50","100","500","1K","5K"};
inline constexpr std::array<const char*,9> icons{"hud-roulette-chip-1.png","hud-roulette-chip-5.png","hud-roulette-chip-10.png","hud-roulette-chip-25.png","hud-roulette-chip-50.png","hud-roulette-chip-100.png","hud-roulette-chip-500.png","hud-roulette-chip-1000.png","hud-roulette-chip-5000.png"};
struct Layout {
    float s{}; Rect band{}; std::array<Rect,9> cells{};
    static Layout make(int w,int h) {
        Layout l;
        l.s=std::max(0.f,std::min(h/900.f,w/1100.f));
        const auto s=l.s;
        l.band={(w-990*s)*.5f,h-232*s,990*s,78*s};
        for(unsigned i=0;i<l.cells.size();++i) l.cells[i]={l.band.x+(9+108*i)*s,l.band.y+3*s,100*s,72*s};
        return l;
    }
    std::optional<unsigned> pick(float x,float y)const {
        if(!std::isfinite(x)||!std::isfinite(y))return {};
        for(unsigned i=0;i<cells.size();++i)if(cells[i].contains(x,y))return i;
        return {};
    }
};
inline constexpr bool open(RouletteRound::Phase p){return p==RouletteRound::Phase::Waiting||p==RouletteRound::Phase::Betting;}
inline constexpr bool affordable(unsigned pick,std::optional<unsigned> balance) {
    return pick<RouletteRound::chipAmounts.size()&&balance&&*balance<=RouletteRound::chipLimit&&RouletteRound::chipAmounts[pick]<=*balance;
}
inline constexpr unsigned cycleAffordable(unsigned selected,int direction,std::optional<unsigned> balance) {
    if(!balance || !direction)return selected;
    constexpr int n=static_cast<int>(RouletteRound::chipAmounts.size());
    auto pick=static_cast<int>(selected%n);
    for(int i=0;i<n;++i){pick=(pick+n+(direction>0?1:-1))%n;if(affordable(static_cast<unsigned>(pick),balance))return static_cast<unsigned>(pick);}
    return selected;
}
inline constexpr unsigned maximumAffordable(unsigned selected,std::optional<unsigned> balance) {
    for(unsigned i=static_cast<unsigned>(RouletteRound::chipAmounts.size());i>0;--i)
        if(affordable(i-1,balance))return i-1;
    return selected;
}
inline constexpr std::string_view status(unsigned pick,bool open,bool pending,std::optional<unsigned> balance) {
    if(!open)return "Closed";
    if(pending)return "Pending";
    if(!balance)return "Syncing";
    if(*balance>RouletteRound::chipLimit)return "Balance limit";
    return affordable(pick,balance)?"":"Low balance";
}
}
