#include "BaccaratRules.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::Baccarat;
struct Fixture {
    std::array<Card,6> input;
    unsigned offset=0;
    Deal play() {return deal([&]{assert(offset<input.size());return input[offset++];});}
};
int main() {
    assert(points({1,0})==1&&points({13,0})==0&&points({10,0})==0);
    for(unsigned b=0;b<=7;++b)for(int t=0;t<=9;++t){
        constexpr unsigned bitsets[]={1023,1023,1023,767,252,240,192,0};
        assert(bankerDraws(b,t)==bool(bitsets[b]&(1u<<t)));
    }
    Fixture natural{{{{4,0},{5,1},{5,0},{1,1},{2,0},{9,1}}}}; auto d=natural.play();
    assert(natural.offset==4 && d.winner==Choice::Player && d.player.total()==9);
    Fixture both{{{{1,0},{2,1},{2,0},{3,1},{6,0},{4,1}}}}; d=both.play();
    assert(both.offset==6 && d.winner==Choice::Tie && d.player.total()==9 && d.banker.total()==9);
    Fixture noBankDraw{{{{1,0},{1,1},{2,0},{2,1},{8,0},{4,1}}}}; d=noBankDraw.play();
    assert(noBankDraw.offset==5 && d.banker.size==2);
    Fixture standDraw{{{{3,0},{3,1},{3,0},{2,1},{4,1},{4,1}}}};d=standDraw.play();
    assert(standDraw.offset==5 && d.player.size==2 && d.banker.size==3);
    assert(credit({20,20,40},Choice::Player)==40);
    assert(credit({20,20,40},Choice::Banker)==78);
    assert(credit({20,20,40},Choice::Tie)==240);
    int balance=100, deals=0; bool creditAllowed=true;
    auto wallet=[&](std::int64_t delta){
        if(balance+delta<0 || balance+delta>1000 || (delta>0&&!creditAllowed)) return false;
        balance+=int(delta);return true;
    };
    auto next=[&]{++deals;auto x=d;x.winner=Choice::Banker;return x;};
    Table table;
    table.advance(90000,wallet,next);assert(deals==0);
    assert(!table.bet(Choice::Player,1,0,wallet));
    assert(!table.bet(Choice::Player,120,0,wallet));
    assert(table.bet(Choice::Player,20,0,wallet)); assert(balance==80 && table.seconds(1)==15);
    assert(table.clear(1,wallet)&&balance==100);
    table.advance(15000,wallet,next);assert(deals==0);
    assert(table.bet(Choice::Banker,20,15001,wallet));
    assert(!table.bet(Choice::Banker,20,30001,wallet) && !table.clear(30001,wallet));
    creditAllowed=false;table.advance(30001,wallet,next);table.advance(30002,wallet,next);
    assert(deals==1&&!table.paid()&&balance==80);
    creditAllowed=true;table.advance(30003,wallet,next);table.advance(30004,wallet,next);
    assert(deals==1&&table.paid()&&balance==119);
    table.advance(30003+Rules{}.resultMs,wallet,next);assert(table.stage()==Stage::Waiting);
    assert(table.bet(Choice::Tie,20,30004+Rules{}.resultMs,wallet));
    table.advance(45004+Rules{}.resultMs,wallet,next); assert(deals==2&&balance==99&&table.paid());
    Shoe shoe(917);for(int i=0;i<400;++i){
        auto r=shoe.next();assert(r.player.size>=2&&r.player.size<=3&&r.banker.size>=2&&r.banker.size<=3);
    }
    std::cout<<"Baccarat rules PASS: 80 draw-grid cells, natural, push/commission, refund, late wagers, exactly-once delayed settlement, 2 rounds, shoe replenishment.\n";
}
