#include "CasinoTableRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace CR=CasinoRoom;namespace CW=CasinoTableWire;namespace B=Baccarat;
struct Fixture {
    Phase2::RoomPokerTables ledger{2};
    CR::Host first{ledger,0},second{ledger,1};
    std::array<CR::Host*,2> tables{&first,&second};
    std::array<CR::Replica,2> replicas;
    CR::Time now=10;
    unsigned assertions{};
    Fixture(){ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});for(auto*t:tables)for(unsigned i=0;i<2;++i)check(t->connect(i));}
    void check(bool b){assert(b);++assertions;}
    int balance(unsigned p=0)const{return ledger.cashierState(p)->chips;}
    void set(int n,unsigned p=0){check(ledger.setRouletteChips(p,n));}
    CW::Result cmd(unsigned p,unsigned table,CW::Action act,unsigned value=0,unsigned amount=0){
        const CW::Key key{CW::Game::Baccarat,static_cast<std::uint16_t>(table)};
        auto s=tables[table]->snapshot(p,key,now);check(bool(s));replicas[p].accept(p,*s);
        auto intent=replicas[p].intent(key,act,value,amount);check(bool(intent));
        auto decoded=CW::decodeIntent(CW::encodeIntent(*intent));check(bool(decoded));
        return tables[table]->consume(p,*decoded,now,[](auto...){return true;},
            act==CW::Action::Bet&&CR::cardBetBlockedByBlackjack(tables,p,key),CR::baccaratGrossAcross(tables,p,table));
    }
    ExchangeResult exchange(unsigned p,std::uint64_t seq,ExchangeDirection dir,int amount){
        CashierRequest r{seq,dir,amount};
        bool ok=first.baccaratCashierAllows(p,r,CR::baccaratGrossAcross(tables,p)) &&
            !first.blackjackWalletBusy(p)&&!second.blackjackWalletBusy(p);
        return ledger.submitCashier(p,r,ok);
    }
    void state(unsigned p=0){auto w=ledger.cashierState(p);check(w&&CashierWire::decodeState(CashierWire::encodeState(*w))==w);}
    void settle(B::Choice winner=B::Choice::Tie){
        now+=B::Rules{}.bettingMs;
        for(auto* t:tables)t->update(now,[&]{B::Deal d;d.player.add({8,0});d.player.add({10,0});
            d.banker.add({winner==B::Choice::Player?7u:8u,1});d.banker.add({10,1});d.winner=winner;return d;},
            []{return CR::BJ::Rules::shuffled(9);});
        state(0);state(1);
    }
};
int main(){
    unsigned cases=0,total=0;auto yes=CW::Result::Accepted;
    {Fixture f;f.set(999999);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Bet,2,20)!=yes);
        f.check(f.balance()==999999&&f.first.baccaratReservedGross(0)==0);f.state();
        CasinoTable::PeerSessions sessions;const auto gen=sessions.begin(0);CR::SharedWallet bridge(f.ledger,sessions);
        f.check(bridge.adjust(0,gen,2)==B::WalletResult::Retry);f.check(f.balance()==999999);++cases;total+=f.assertions;}
    {Fixture f;f.set(999840);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Bet,2,20)==yes);
        f.check(f.balance()==999820&&f.first.baccaratReservedGross(0)==180);
        f.check(f.cmd(0,0,CW::Action::Leave)==yes);f.settle();
        f.check(f.balance()==1000000&&!f.first.walletBusy(0)&&CR::baccaratGrossAcross(f.tables,0)==0);
        f.settle();f.check(f.balance()==1000000);++cases;total+=f.assertions;}
    {Fixture f;f.set(999800);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Bet,2,20)==yes);
        f.check(f.cmd(0,0,CW::Action::Leave)==yes);
        f.check(f.exchange(0,1,ExchangeDirection::BuyChips,200)==ExchangeResult::Unavailable);
        f.check(f.balance()==999780&&f.ledger.cashierState(0)->money==5000);
        f.check(f.exchange(0,2,ExchangeDirection::BuyChips,41)==ExchangeResult::Unavailable);
        f.check(f.exchange(0,3,ExchangeDirection::SellChips,20)==ExchangeResult::Applied);
        f.check(f.exchange(0,4,ExchangeDirection::BuyChips,60)==ExchangeResult::Applied);
        f.check(f.exchange(0,4,ExchangeDirection::BuyChips,60)==ExchangeResult::AlreadyApplied);
        f.check(f.exchange(1,1,ExchangeDirection::BuyChips,100)==ExchangeResult::Applied);
        f.check(f.balance(1)==1100);
        f.check(f.balance()==999820&&f.ledger.cashierState(0)->money==4960);
        f.settle();f.check(f.balance()==1000000&&f.balance(1)==1100);++cases;total+=f.assertions;}
    {Fixture f;f.set(999650);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Bet,2,20)==yes);f.check(f.cmd(0,0,CW::Action::Leave)==yes);
        f.check(f.cmd(0,1,CW::Action::Claim)==yes);f.check(f.cmd(0,1,CW::Action::Bet,2,20)==yes);
        f.check(CR::baccaratGrossAcross(f.tables,0)==360&&f.balance()==999610);
        f.check(f.cmd(0,1,CW::Action::Bet,2,20)!=yes);f.check(f.balance()==999610);
        f.check(f.cmd(0,1,CW::Action::Leave)==yes);
        f.check(f.exchange(0,1,ExchangeDirection::BuyChips,31)==ExchangeResult::Unavailable);
        f.check(f.exchange(0,2,ExchangeDirection::BuyChips,30)==ExchangeResult::Applied);
        f.settle();f.check(f.balance()==1000000&&!f.first.walletBusy(0)&&!f.second.walletBusy(0));
        f.settle();f.check(f.balance()==1000000);++cases;total+=f.assertions;}
    {Fixture f;f.set(999900);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Bet,0,20)==yes);f.check(f.cmd(0,0,CW::Action::Bet,1,20)==yes);
        f.check(f.first.baccaratReservedGross(0)==40&&f.balance()==999860);
        f.check(f.cmd(0,0,CW::Action::Bet,2,20)!=yes);
        f.check(f.cmd(0,0,CW::Action::Clear)==yes&&f.balance()==999900&&f.first.baccaratReservedGross(0)==0);
        f.check(f.cmd(0,0,CW::Action::Bet,0,20)==yes);
        f.settle(B::Choice::Player);f.check(f.balance()==999920);++cases;total+=f.assertions;}
    {Fixture f;f.set(999650);f.check(f.cmd(0,0,CW::Action::Claim)==yes);f.check(f.cmd(0,0,CW::Action::Bet,2,20)==yes);
        f.check(f.cmd(0,0,CW::Action::Leave)==yes);f.check(f.cmd(0,1,CW::Action::Claim)==yes);
        f.check(f.cmd(0,1,CW::Action::Bet,2,20)==yes);f.check(CR::baccaratGrossAcross(f.tables,0)==360);
        f.check(f.cmd(0,1,CW::Action::Clear)==yes);f.check(f.balance()==999630&&CR::baccaratGrossAcross(f.tables,0)==180);
        f.check(f.cmd(0,1,CW::Action::Leave)==yes);f.check(f.cmd(0,0,CW::Action::Claim)==yes);
        f.check(f.cmd(0,0,CW::Action::Clear)==yes);f.check(f.balance()==999650&&CR::baccaratGrossAcross(f.tables,0)==0);
        f.check(f.cmd(0,0,CW::Action::Leave)==yes);f.check(f.exchange(0,1,ExchangeDirection::BuyChips,350)==ExchangeResult::Applied);
        f.check(f.balance()==1000000);f.settle();f.check(f.balance()==1000000);++cases;total+=f.assertions;}
    {Fixture f;f.set(999650);f.check(f.cmd(0,0,CW::Action::Claim)==yes);f.check(f.cmd(0,0,CW::Action::Bet,2,20)==yes);
        f.check(f.cmd(0,0,CW::Action::Leave)==yes);f.check(f.cmd(0,1,CW::Action::Claim)==yes);
        f.check(f.cmd(0,1,CW::Action::Bet,2,20)==yes);f.check(CR::baccaratGrossAcross(f.tables,0)==360);
        const auto g0=f.first.generation(0),g1=f.second.generation(0);
        f.check(f.first.depart(0,g0,f.now)&&f.second.depart(0,g1,f.now));
        f.ledger.peerDisconnected(0);f.ledger.sync({false,true,false,false},Phase2::RoomPokerTables::SeatMap{});
        f.ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
        f.check(f.first.connect(0)!=g0&&f.second.connect(0)!=g1);
        f.check(f.balance()==1000&&CR::baccaratGrossAcross(f.tables,0)==0);
        f.settle();f.check(f.balance()==1000&&f.balance(1)==1000);++cases;total+=f.assertions;}
    // Real HostRound retry path retains exact result liability until receipt.
    {B::HostRound h;int wallet=1000;bool fail=false;auto adjust=[&](B::WalletOwner,std::int64_t d){if(fail&&d>0)return B::WalletResult::Retry;wallet+=int(d);return B::WalletResult::Applied;};
        B::WalletOwner owner{0,1};assert(h.bet(0,{1,1},B::Choice::Player,20,10,adjust));assert(h.reservedGross(owner)==40);
        fail=true;auto tie=[]{B::Deal d;d.winner=B::Choice::Tie;return d;};
        h.advance(10+B::Rules{}.bettingMs,adjust,tie);assert(h.reservedGross(owner)==20&&wallet==980&&h.walletBusy(owner));
        fail=false;h.advance(11+B::Rules{}.bettingMs,adjust,tie);assert(h.reservedGross(owner)==0&&wallet==1000&&!h.walletBusy(owner));++cases;total+=5;}
    std::cout<<"PASS "<<cases<<" actual Baccarat headroom cases, "<<total<<" assertions, exact one/two-table payout, safe away buy/sell/replay, no wire overflow or stranded result.\n";
}
