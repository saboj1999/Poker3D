#include "CasinoTableRoom.h"
#include "RouletteWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace CR=CasinoRoom;
namespace CW=CasinoTableWire;
using A=CW::Action;
using Phase=CW::Phase;
static_assert(Baccarat::Rules{}.bettingMs==15000 && Baccarat::Rules{}.resultMs==9000);
static_assert(CR::cardBettingMs==15000 && CR::blackjackTurnMs==45000 && CR::resultMs==8000 && CR::blackjackRevealLeadMs==3000);
int main(){
    Phase2::RoomPokerTables ledger(2);Phase2::RoomPokerTables::SeatMap seats{};
    ledger.sync({true,true,true,true},seats);
    CR::Host first(ledger),second(ledger,1);
    for(unsigned i=0;i<4;++i){assert(first.connect(i));assert(second.connect(i));}
    std::array<CR::Replica,Net::capacity> clients{};
    CR::Time t=7;
    const auto copy=[&](CR::Host& h,unsigned peer,CW::Key key){
        const auto s=h.snapshot(peer,key,t);assert(s);
        const auto decoded=CW::decodeState(CW::encodeState(*s));
        assert(decoded==s);
        clients[peer].accept(peer,*decoded);
        return *decoded;
    };
    const auto request=[&](CR::Host& h,unsigned peer,CW::Key key,A a,unsigned target=0,unsigned amount=0){
        copy(h,peer,key);
        auto i=clients[peer].intent(key,a,target,amount);assert(i);
        auto checked=CW::decodeIntent(CW::encodeIntent(*i));assert(checked);
        return *checked;
    };
    const auto allow=[](unsigned,CW::Key,unsigned chair){return chair<4;};
    const auto send=[&](CR::Host& h,unsigned peer,CW::Key key,A action,unsigned target=0,unsigned amount=0){
        const auto i=request(h,peer,key,action,target,amount);
        assert(h.consume(peer,i,t,allow)==CW::Result::Accepted);
        return i;
    };
    const auto balance=[&](unsigned peer){return ledger.cashierState(static_cast<int>(peer))->chips;};
    auto bac=[]{
        Baccarat::Deal d;d.player.add({8,0});d.player.add({10,0});d.banker.add({7,0});d.banker.add({10,1});
        d.winner=Baccarat::Choice::Player;return d;
    };
    auto cards=CR::BJ::Rules::shuffled(31);
    auto it=cards.begin();
    for(Card c:std::array<Card,5>{{{5,0},{10,0},{6,0},{6,1},{10,1}}}) {
        const auto f=std::find(it,cards.end(),c);assert(f!=cards.end());std::iter_swap(it++,f);
    }
    const auto bj=[&]{return cards;};
    constexpr CW::Key b0{CW::Game::Baccarat,0},b1{CW::Game::Baccarat,1},k1{CW::Game::Blackjack,1};
    send(first,1,b0,A::Claim,0);
    assert(copy(first,1,b0).ms==Baccarat::Rules{}.bettingMs && copy(second,1,b1).phase==Phase::Waiting);
    t+=Baccarat::Rules{}.bettingMs;first.update(t,bac,bj);
    assert(copy(first,1,b0).phase==Phase::Waiting); // No empty card deal.
    const auto base=balance(1);
    t+=100;
    const auto firstWager=send(first,1,b0,A::Bet,0,20);
    assert(first.consume(1,firstWager,t,allow)!=CW::Result::Accepted);
    assert(second.consume(1,firstWager,t,allow)!=CW::Result::Accepted);
    send(first,1,b0,A::Bet,1,20);send(first,1,b0,A::Bet,2,20);
    assert(copy(first,1,b0).ownStakes[0]==20 && balance(1)==base-60);
    assert(copy(first,2,b0).ownStakes[0]==0 && copy(second,1,b1).ownStakes[0]==0);
    send(first,1,b0,A::Leave);
    send(first,2,b0,A::Claim,0); // Old chair replaced; escrow stays with original recipient.
    t+=Baccarat::Rules{}.bettingMs;first.update(t,bac,bj);
    assert(balance(1)==base-20 && balance(2)==Phase2::initialStack);
    assert(copy(first,1,b0).ownReturns[0]==40 && copy(first,2,b0).ownReturns[0]==0);
    first.update(t+1,bac,bj);assert(balance(1)==base-20);
    send(second,3,k1,A::Claim,1);send(second,3,k1,A::Bet,0,10);
    assert(copy(second,3,k1).ms==15000 && balance(3)==Phase2::initialStack-10);
    t+=15000;second.update(t,bac,bj);
    auto lead=copy(second,3,k1);
    assert(lead.phase==Phase::Playing && lead.ms==0 && lead.turnSlot==CW::noTurn && !lead.turn && !lead.legalMask && lead.dealerUp && !lead.revealedDealerTail.size);
    // A correctly authenticated but guessed initial token must not bypass presentation.
    auto fabricated=request(second,3,k1,A::Leave);fabricated.action=A::Hit;fabricated.turn=1;
    assert(CW::valid(fabricated));assert(second.consume(3,fabricated,t,allow)!=CW::Result::Accepted);
    assert(balance(3)==Phase2::initialStack-10 && !copy(second,3,k1).turn);
    t+=CR::blackjackRevealLeadMs-1;second.update(t,bac,bj);
    assert(copy(second,3,k1).ms==0);
    ++t;second.update(t,bac,bj);
    auto dealt=copy(second,3,k1);
    assert(dealt.turnSlot==3 && dealt.legalMask&4 && dealt.dealerUp && !dealt.revealedDealerTail.size);
    assert(!copy(second,1,k1).revealedDealerTail.size);
    const auto& view=clients[3].view(k1);assert(view && view->phase==Phase::Playing);
    send(second,3,k1,A::Leave);const auto leftAt=t;
    send(second,2,k1,A::Claim,1);
    t=leftAt+29999;second.update(t,bac,bj);
    assert(copy(second,3,k1).phase==Phase::Playing && balance(3)==Phase2::initialStack-10);
    t=leftAt+30000;second.update(t,bac,bj);
    auto paid=copy(second,3,k1);assert(paid.phase==Phase::Resolved && paid.revealedDealerTail.size);
    const int settled=balance(3);
    assert(settled==Phase2::initialStack-10+int(paid.ownReturns[0]) && balance(2)==Phase2::initialStack);
    second.update(t+1,bac,bj);assert(balance(3)==settled);
    // Current seated decision has the full forty-five-second host deadline.
    assert(paid.ms==8000);
    t+=7999;second.update(t,bac,bj);assert(copy(second,2,k1).phase==Phase::Resolved&&copy(second,2,k1).ms==1000);
    ++t;second.update(t,bac,bj);assert(copy(second,2,k1).phase==Phase::Waiting);
    send(second,2,k1,A::Bet,0,10);
    t+=14999;second.update(t,bac,bj);assert(copy(second,2,k1).phase==Phase::Betting&&copy(second,2,k1).ms==1000);
    ++t;second.update(t,bac,bj);
    assert(copy(second,2,k1).phase==Phase::Playing&&copy(second,2,k1).ms==0);
    t+=CR::blackjackRevealLeadMs+500;second.update(t,bac,bj); // late tick still grants full clock
    assert(copy(second,2,k1).phase==Phase::Playing&&copy(second,2,k1).ms==45000);
    t+=44999;second.update(t,bac,bj);assert(copy(second,2,k1).phase==Phase::Playing&&copy(second,2,k1).ms==1000);
    ++t;second.update(t,bac,bj);assert(copy(second,2,k1).phase==Phase::Resolved&&copy(second,2,k1).ms==8000);

    namespace R=RouletteRound; namespace W=RouletteWire;
    R::Table wheel; W::HostGate chair;
    auto wallet=R::Wallet{static_cast<unsigned>(balance(0)),0};
    const auto prior=balance(0);
    const auto debit=[&](unsigned p){
        return p!=0 || chair.pokerAllowed(p,wheel.snapshot(t));
    };
    first.setDebitAllowed(debit); second.setDebitAllowed(debit);
    assert(chair.apply(0,W::command(1,0,W::Action::Sit,0),{true,true,true,false},t,wheel,wallet)==W::Result::Accepted);
    assert(wheel.open(t));
    assert(chair.apply(0,W::command(2,1,W::Action::Place,W::noSeat,0,1),{true,true,true,false},t,wheel,wallet)==W::Result::Accepted);
    assert(ledger.setRouletteChips(0,static_cast<int>(wallet.chips)) && balance(0)==prior-5);
    assert(chair.apply(0,W::command(3,0,W::Action::Stand),{true,true,true,false},t,wheel,wallet)==W::Result::Accepted);
    constexpr CW::Key k0{CW::Game::Blackjack,0};
    send(first,0,b0,A::Claim,3);
    auto blocked=request(first,0,b0,A::Bet,0,20);
    assert(first.consume(0,blocked,t,allow)!=CW::Result::Accepted);
    assert(first.occupancy(0) && balance(0)==prior-5 && !copy(first,0,b0).ownStakes[0]);
    send(first,0,b0,A::Leave);
    send(first,0,k0,A::Claim,3);
    blocked=request(first,0,k0,A::Bet,0,10);
    assert(first.consume(0,blocked,t,allow)!=CW::Result::Accepted);
    assert(first.occupancy(0) && balance(0)==prior-5 && !copy(first,0,k0).ownStakes[0]);
    t+=R::BettingMs;
    assert(wheel.tick(t));
    std::array<R::Wallet,R::SeatCount> balances{wallet};
    assert(wheel.settle("00",balances) && balances[0].tickets==3);
    assert(ledger.setRouletteChips(0,static_cast<int>(balances[0].chips)) && balance(0)==prior+175);
    assert(first.consume(0,blocked,t,allow)!=CW::Result::Accepted && balance(0)==prior+175);
    send(first,0,k0,A::Bet,0,10);
    assert(first.occupancy(0) && copy(first,0,k0).ownStakes[0]==10 && balance(0)==prior+165);
    std::cout<<"Seat vs spend PASS: authoritative Baccarat and Blackjack claim during roulette escrow; no second debit/replay; real 00 payout; fresh Blackjack bet unlocks in same chair.\n";
    std::cout<<"Casino card room receipt PASS: Baccarat 15s wager / 9s result, Blackjack 15s wager / 3s reveal / 45s turn / 8s result, private ledger and 30s away settlement.\n";
}
