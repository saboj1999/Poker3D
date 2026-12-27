#include "../src/PokerResultUi.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::PokerResultUi;
int main(){
    assert(!inventoryContext(false,Context{}));
    assert(inventoryContext(true,Context{})->stateKnown);
    assert(!inventoryContext(true,{})->stateKnown);
    assert(!explorationHotbar(true)&&explorationHotbar(false));
    const std::array<Card,7> straight{{{8,2},{9,3},{5,1},{6,0},{7,1},{13,3},{2,0}}};
    auto best=Holdem::rankVisible(straight,7);assert(rankName(best.score)=="Straight"&&best.used==31);
    const std::array<Card,7> flush{{{4,1},{2,1},{13,1},{9,1},{7,1},{3,3},{14,0}}};
    best=Holdem::rankVisible(flush,7);assert(rankName(best.score)=="Flush"&&best.used==31);
    assert(!Holdem::rankVisible(straight,4).score);
    auto duplicate=straight;duplicate[6]=straight[2];assert(!Holdem::rankVisible(duplicate,7).score);
    Phase2::Snapshot s;s.street=Street::Turn;s.recipient=0;s.actor=1;s.toCall=10;s.boardCount=4;s.board={straight[2],straight[3],straight[4],straight[5],{}};s.ownHole={straight[0],straight[1]};
    s.players[0]={true,true,false,0,100,0,{},0};s.players[1]={true,true,false,1,100,0,{{{13,0},{12,1}}},1};s.committedByStool={20,30,0,0};s.pot=50;
    auto c=project(s);assert(!c.toCall&& !known(c.players[1].revealed[0])&&rankName(visibleRank(c,c.own).score)=="Straight");
    s.street=Street::Complete;s.showdown=true;s.boardCount=5;s.board[4]=straight[6];s.players[0].revealed=s.ownHole;s.players[0].payout=40;s.players[1].payout=10;
    c=project(s);auto a=awards(c);assert(a.size()==2&&a[0].amount==40&&!a[0].returned&&a[0].best.used==31&&a[1].returned&&a[1].amount==10);
    s.players[1].stool=-1;c=project(s);a=awards(c);assert(a.size()==2&&a[0].best.score&&a[1].net);
    s.players[1].handStool=-1;c=project(s);a=awards(c);assert(a.size()==2&&!a[0].best.score&&!a[1].net);
    s.players[1].stool=1;s.players[1].handStool=1;s.showdown=false;s.players[0].payout=50;s.players[1].payout=0;s.players[1].folded=true;c=project(s);a=awards(c);assert(a.size()==1&&!a[0].best.score&&a[0].uncontested);
    // Shared-board tie with an odd chip goes to first winner after dealer.
    Context tie;tie.street=Street::Complete;tie.showdown=true;tie.boardCount=5;tie.board={{{5,1},{6,0},{7,1},{8,2},{9,3}}};tie.pot=45;tie.dealer=0;
    tie.players[0]={0,true,true,false,15,22,{{{13,0},{2,1}}}};
    tie.players[1]={1,true,true,false,15,23,{{{12,1},{3,3}}}};
    tie.players[2]={2,true,true,true,15,0,{}};
    auto split=awards(tie);assert(split.size()==2);
    for(const auto& r:split){assert(r.best.used==124&&r.amount==(r.player==1?23:22));}
    Phase2::HostTable host;host.sync({true,true,true,true},{2,0,3,1});assert(host.start(0,777));
    auto snapshot=host.snapshot(0);Phase2::Snapshot wire;auto bytes=Phase2::encodeSnapshot(snapshot);
    assert(bytes.size()==118 && Phase2::decodeSnapshot(bytes,wire));
    for(unsigned i=0;i<4;++i)assert(wire.players[i].handStool==snapshot.players[i].handStool);
    auto old=bytes;old[3]=char(0x2C);assert(!Phase2::decodeSnapshot(old,wire));old[3]=char(0x2A);assert(!Phase2::decodeSnapshot(old,wire));
    bytes.pop_back();assert(!Phase2::decodeSnapshot(bytes,wire));
    std::cout<<"Poker result UI verified visible rank, selected five, privacy, side-pot refund and ambiguous fallback\n";
}
