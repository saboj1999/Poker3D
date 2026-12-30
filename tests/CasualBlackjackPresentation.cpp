#include "CardMotion.h"
#include "CasinoTableRoom.h"
#include "BlackjackPresentationGate.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
 namespace M=CardMotion;using S=M::Surface;
 M::Track<108,M::CasualTiming> cards;
 M::Track<108> ordinary;
 std::array<M::Target,108> next{};
 for(unsigned i=0;i<108;++i)next[i]={i==97?S::Back:S::Face,static_cast<uint8_t>(i==97?0:1+i%52),{float(i)*.01f,0,0,0},i%17};
 cards.observe({1,1},{},{},{});ordinary.observe({1,1},{},{},{});
 cards.observe({1,2},next,{},{});ordinary.observe({1,2},next,{},{});
 assert(!cards.settled());assert(!ordinary.settled());
 for(unsigned i=0;i<6;++i){cards.tick(.25f);ordinary.tick(.25f);}
 assert(ordinary.settled() && !cards.settled());
 for(unsigned i=6;i<12;++i)cards.tick(.25f);
 assert(cards.settled() && CasinoRoom::blackjackRevealLeadMs==3000);
 for(unsigned i=0;i<108;++i){auto sample=cards.sample(i).card;assert(sample.surface==next[i].surface && sample.face==next[i].face);}
 // Dealer hidden card has no face until the authorized result reveal.
 assert(cards.sample(97).card.surface==S::Back && !cards.sample(97).card.face);
 next[97]={S::Face,52,next[97].pose,16};
 cards.observe({1,3},next,{},{});assert(!cards.settled());
 cards.tick(.20f);assert(cards.sample(97).card.surface==S::Back && !cards.sample(97).card.face);
 cards.tick(.25f);assert(cards.sample(97).card.surface==S::Face);
 cards.tick(.25f);assert(cards.settled());
 // Duplicate snapshots cannot restart animation.
 assert(!cards.observe({1,3},next,{},{}));
 namespace CW=CasinoTableWire;namespace P=BlackjackPresentation;
 CW::State settled{};settled.key={CW::Game::Blackjack,0};settled.round=1;settled.revision=3;settled.recipient=0;
 settled.ownSeat={1,1};settled.occupant[0]=0;settled.phase=CW::Phase::Resolved;settled.ms=8000;
 settled.ownStakes[0]=10;settled.ownReturns[0]=25;settled.dealerUp=5;settled.revealedDealerTail.size=1;settled.revealedDealerTail.value[0]=12;
 settled.blackjack[0][0].size=2;settled.blackjack[0][0].value[0]=4;settled.blackjack[0][0].value[1]=13;
 assert(CW::valid(settled));auto display=P::display(settled,false);assert(CW::valid(display));
 assert(display.phase==CW::Phase::Playing && !display.ms && !display.dealerUp && !display.ownReturns[0] && !display.blackjack[0][0].size);
 assert(display.ownStakes[0]==10 && P::display(settled,true)==settled);
 auto changed=settled;++changed.revision;--changed.ms;assert(P::sameCards(settled,changed));
 ++changed.round;assert(!P::sameCards(settled,changed));
 auto grant=settled;grant.phase=CW::Phase::Playing;grant.revealedDealerTail={};grant.ownReturns={};grant.turnSlot=0;grant.turn=4;grant.legalMask=3;grant.activeHand=0;grant.ms=45000;
 assert(CW::valid(grant));P::TurnCue cue;assert(!cue.observe(P::display(grant,false),true));
 assert(cue.observe(grant,true));++grant.revision;assert(!cue.observe(grant,true));assert(!cue.observe(grant,false));assert(!cue.observe(grant,true));
 ++grant.turn;assert(cue.observe(grant,true));
 P::DeferredReceipt queue;assert(!queue.poll(settled,true));auto duplicate=settled;++duplicate.revision;
 assert(!queue.poll(duplicate,true));assert(!queue.poll(settled,true));assert(queue.poll(duplicate,false)==duplicate);
 assert(!queue.poll(duplicate,false));
 assert(!queue.poll(settled,true));auto later=settled;++later.round;later.phase=CW::Phase::Waiting;
 assert(queue.poll(later,false)==settled);assert(!queue.poll(later,false));
 assert(!queue.poll(settled,true));auto replacement=settled;++replacement.ownSeat.peerGeneration;
 assert(!queue.poll(replacement,false)); // retired generation must not emit old result
 assert(!queue.poll(settled,true));auto away=settled;away.ownSeat.seatGeneration=0;
 assert(queue.poll(away,false)==settled); // leaving gets confirmed receipt immediately

 std::cout<<"Blackjack casual reveal PASS: all 108 maximum stagger slots settled within host 3s lead; default track unchanged; dealer face hidden through flip midpoint.\n";
}
