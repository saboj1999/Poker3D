#pragma once
#include "RouletteOutcome.h"
#include <algorithm>
#include <array>
#include <string>
namespace Poker3D::RouletteHud {
struct OutcomeRow {
    unsigned peer{};
    std::string player,net,returned;
    bool hasBet{};
};
struct OutcomeRows {
    std::array<OutcomeRow,RouletteRound::SeatCount> rows{};
    unsigned count{},winners{};
};
inline OutcomeRows resultRows(const RouletteOutcome::Last& last,unsigned viewer,bool compact) {
    OutcomeRows out{};
    if(!last.round)return out;
    const auto add=[&](unsigned p,bool winner) {
        const auto result=last.players[p];
        auto& row=out.rows[out.count++];row.peer=p;
        row.player=winner?(compact?"P":"Player ")+std::to_string(p+1)+(p==viewer?" (You)":""):
            (result.stake?(result.net()<0?"YOUR LOSS":"YOUR PUSH"):"YOUR RESULT");
        row.hasBet=result.stake>0;
        row.net=row.hasBet?RouletteOutcome::signedNet(result.net()):"No bet";
        row.returned=row.hasBet?RouletteOutcome::amount(result.gross):"--";
    };
    // A public winner must have a positive overall net. A mixed paying
    // wager that lost overall, or a push, belongs in its owner's row only.
    for(unsigned p=0;p<last.players.size();++p)if(last.players[p].net()>0){add(p,true);++out.winners;}
    if(viewer<last.players.size()&&last.players[viewer].net()<=0)add(viewer,false);
    return out;
}
struct OutcomeLayout {
    float s{},x{},y{},w{},h{};
    bool compact{};
    static OutcomeLayout make(int w,int h,unsigned rows) {
        const float scene=std::max(0.f,std::min(h/900.f,w/1100.f));
        const float avail=std::max(0.f,w-(328+312+16)*scene);
        const float scale=std::min(std::max(scene,12.f/14.f),avail/330.f);
        const float width=330*scale,height=(rows?49+20*rows:48)*scale;
        const float left=328*scene+8*scene;
        return {scale,left+(avail-width)*.5f,44*scene,width,height,scene<.95f};
    }
};
}
