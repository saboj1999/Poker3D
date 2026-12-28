#include "CrapsRound.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::CrapsRound;
static Ledger fresh(){
    Ledger ledger{};
    for(unsigned i=0;i<seats;++i)ledger[i]={i+1,1000,0,true};
    return ledger;
}
int main(){
    unsigned cases=0;
    for(unsigned p:{0u,4u,5u,6u,8u,9u,10u})for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
        const Dice dice{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)};
        const auto d=decide(p,dice);assert(d);const auto n=a+b;
        if(!p){
            if(n==7||n==11){assert(d->resolved()&&d->pass==Result::Win&&d->dont==Result::Lose);}
            else if(n==2||n==3){assert(d->resolved()&&d->pass==Result::Lose&&d->dont==Result::Win);}
            else if(n==12){assert(d->resolved()&&d->pass==Result::Lose&&d->dont==Result::Push);}
            else{assert(!d->resolved()&&d->point==n);}
        }else if(n==p){assert(d->resolved()&&d->pass==Result::Win&&d->dont==Result::Lose);}
        else if(n==7){assert(d->resolved()&&d->pass==Result::Lose&&d->dont==Result::Win);}
        else{assert(!d->resolved()&&d->point==p);}
        // Independently execute each outcome with actual debit/settlement.
        auto ledger=fresh();Round round;
        assert(round.place(round.version(),0,1,Side::Pass,25,ledger)==Status::Applied);
        assert(round.place(round.version(),1,2,Side::DontPass,50,ledger)==Status::Applied);
        if(p){
            Dice establish{static_cast<std::uint8_t>(p<=7?1:6),static_cast<std::uint8_t>(p<=7?p-1:p-6)};
            assert(round.hostRoll(round.version(),establish,ledger)==Status::Applied&&round.point()==p);
        }
        const auto v=round.version();assert(round.hostRoll(v,dice,ledger)==Status::Applied);
        assert(round.hostRoll(v,dice,ledger)==Status::Stale);
        if(d->resolved()){
            assert(round.point()==0&&round.version().round==v.round+1&&!round.hasWagers());
            assert(ledger[0].chips==975+gross(d->pass,25)&&ledger[1].chips==950+gross(d->dont,50));
            assert(round.lastResult().round==v.round&&round.lastResult().payouts[0].net==static_cast<std::int64_t>(gross(d->pass,25))-25);
        }else{
            assert(round.point()==d->point&&round.hasWagers());
            assert(ledger[0].chips==975&&ledger[1].chips==950);
        }
        ++cases;
    }
    assert(cases==252);
    assert(!decide(3,{1,2})&&!decide(0,{0,6})&&!decide(0,{7,1}));
    auto l=fresh();Round r;
    assert(r.hostRoll(r.version(),{3,4},l)==Status::Empty);
    assert(r.place(r.version(),4,1,Side::Pass,5,l)==Status::Invalid);
    assert(r.place(r.version(),0,1,static_cast<Side>(90),5,l)==Status::Invalid);
    for(auto amount:{0u,2u,10000u})assert(r.place(r.version(),0,1,Side::Pass,amount,l)==Status::Invalid);
    assert(r.place(r.version(),0,2,Side::Pass,5,l)==Status::GenerationMismatch);
    l[0].acceptsBet=false;assert(r.place(r.version(),0,1,Side::Pass,5,l)==Status::Unavailable);
    l[0].acceptsBet=true;assert(r.place(r.version(),0,1,Side::Pass,5000,l)==Status::Insufficient);
    l[0].chips=999000;assert(r.place(r.version(),0,1,Side::Pass,5000,l)==Status::BalanceLimit);
    assert(r.place(r.version(),0,1,Side::Pass,1000,l)==Status::Applied);
    assert(r.reservedGross(0)==2000&&l[0].chips==998000);
    const auto rejected=r.version();const auto saved=l;
    assert(r.place(rejected,0,1,Side::DontPass,1,l)==Status::BalanceLimit&&r.version()==rejected&&l==saved);
    assert(r.undo(r.version(),0,1,l)==Status::Applied&&l[0].chips==999000&&!r.hasWagers());
    l=fresh();
    assert(r.place(r.version(),0,1,Side::Pass,100,l)==Status::Applied);
    assert(r.place(r.version(),0,1,Side::DontPass,25,l)==Status::Applied);
    assert(r.undo(r.version(),0,1,l)==Status::Applied&&r.stake(0)->dont==0&&l[0].chips==900);
    assert(r.place(r.version(),1,2,Side::DontPass,100,l)==Status::Applied);
    assert(r.hostRoll(r.version(),{2,2},l)==Status::Applied&&r.point()==4);
    assert(r.place(r.version(),0,1,Side::Pass,1,l)==Status::Locked);
    assert(r.undo(r.version(),0,1,l)==Status::Locked);
    l[0].acceptsBet=false; // disconnected, same escrow generation retained
    l[1].generation=99;const auto before=r.version();const auto prior=l;
    assert(r.hostRoll(before,{2,2},l)==Status::GenerationMismatch&&r.version()==before&&l==prior);
    l[1].generation=2;
    assert(r.hostRoll(before,{2,2},l)==Status::Applied&&l[0].chips==1100&&l[1].chips==900);
    assert(r.lastResult().payouts[0].generation==1&&r.lastResult().payouts[0].net==100&&r.lastResult().payouts[1].net==-100);
    l=fresh();assert(r.place(r.version(),0,1,Side::Pass,100,l)==Status::Applied);
    l[0].otherGross=999999;const auto v=r.version();const auto w=l;
    assert(r.hostRoll(v,{3,4},l)==Status::BalanceLimit&&r.version()==v&&l==w);
    l[0].otherGross=0;assert(r.hostCancel(v,l)==Status::Applied&&l[0].chips==1000);
    assert(r.lastResult().cancelled&&r.lastResult().payouts[0].net==0&&r.hostCancel(v,l)==Status::Stale);
    l=fresh();for(unsigned i=0;i<maxActions;++i)assert(r.place(r.version(),0,1,Side::Pass,1,l)==Status::Applied);
    assert(r.place(r.version(),0,1,Side::Pass,1,l)==Status::Unavailable);
    for(unsigned i=0;i<maxActions;++i)assert(r.undo(r.version(),0,1,l)==Status::Applied);
    assert(l[0].chips==1000&&!r.hasWagers());
    l=fresh();l[0].otherGross=999000;assert(r.place(r.version(),0,1,Side::Pass,1,l)==Status::BalanceLimit);
    // All four participants, simultaneous both-side wagers, bar-12 push.
    l=fresh();Round four;
    for(unsigned i=0;i<seats;++i){
        assert(four.place(four.version(),i,i+1,Side::Pass,25,l)==Status::Applied);
        assert(four.place(four.version(),i,i+1,Side::DontPass,50,l)==Status::Applied);
        assert(four.reservedGross(i)==150&&l[i].chips==925);
    }
    assert(four.hostRoll(four.version(),{6,6},l)==Status::Applied);
    for(unsigned i=0;i<seats;++i){
        assert(l[i].chips==975&&four.lastResult().payouts[i].returned==50);
        assert(four.lastResult().payouts[i].net==-25);
    }
    // At the shared limit, an admitted even-money win lands exactly on cap.
    l=fresh();four=Round{};l[0].chips=999000;
    assert(four.place(four.version(),0,1,Side::Pass,1000,l)==Status::Applied);
    assert(four.hostRoll(four.version(),{3,4},l)==Status::Applied&&l[0].chips==chipLimit);
    std::cout<<"PASS "<<cases<<" exact ordered two-dice/point outcomes + debit, push, settlement, stale replay, atomic wallet cap/refunds, disconnected identity, locked point, invalid role/dice/amount and bounded action history\n";
}
