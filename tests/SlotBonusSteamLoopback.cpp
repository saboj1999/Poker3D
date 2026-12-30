#include "../src/SlotBonusSteamBinding.h"
#include <cassert>
#include <iostream>
#include <thread>
using namespace Poker3D;
namespace S=Slots;namespace B=S::Bonus;
int main(){
 assert(Net::decodeHello(Net::hello(true,false,true),true,false,true)&&!Net::decodeHello(Net::hello(true,false,false),true,false,true));
 assert(MixedPoker::Wire::decodeHello(MixedPoker::Wire::hello(true,false,true),true,false,true)&&!MixedPoker::Wire::decodeHello(MixedPoker::Wire::hello(true,false,false),true,false,true));
 HSteamNetConnection pair{};auto host=Net::SteamRoom::hiddenCardHost(pair);assert(host);
 auto guest=Net::SteamRoom::hiddenCardClient(pair);assert(guest);
 Phase2::RoomPokerTables ledger(2),unused;Phase2::RoomPokerTables::SeatMap seats{};S::Time now=0;
 auto sync=[&]{std::array<bool,4> connected{};for(unsigned p=0;p<4;++p)connected[p]=host->peerReady(p);ledger.sync(connected,seats);};
 auto identity=[](unsigned p){return B::Identity(1000+p);};
 auto allow=[](unsigned,unsigned){return true;};
 auto h=std::make_unique<B::SteamBinding>(*host,ledger,allow,sync,[&]{return now;},[](unsigned){return true;},identity,[]{return B::spec(5).trigger[0];});
 auto g=std::make_unique<B::SteamBinding>(*guest,unused,allow,[]{},[&]{return now;});
 auto pump=[&](auto predicate){for(unsigned i=0;i<500;++i){host->tick(.02f,{});if(guest)guest->tick(.02f,{});h->update();if(predicate())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;};
 assert(pump([&]{return g->bonusView(5).has_value();}));
 assert(g->request(5,S::Action::Claim)&&pump([&]{return g->ownSeat()==5;}));
 assert(g->request(5,S::Action::Spin,10)&&pump([&]{return g->bonusView(5)->phase==B::Phase::Spinning;}));
 assert(ledger.cashierState(1)->chips==990);
 now=S::spinMs;assert(pump([&]{return g->bonusView(5)->phase==B::Phase::Preview;}));assert(g->bonusView(5)->visible[0]>=0&&h->bonusView(5)->visible[0]==-1);
 now+=B::previewMs;assert(pump([&]{return g->bonusView(5)->phase==B::Phase::Choosing;}));
 assert(g->choose(5,0)&&pump([&]{return g->bonusView(5)->matchedSteps==1;}));
 assert(g->choose(5,0)&&pump([&]{return g->bonusView(5)->phase==B::Phase::Result;}));
 const auto gross=g->bonusView(5)->gross;assert(ledger.cashierState(1)->chips==990+int(gross));
 now+=S::resultMs;assert(pump([&]{return g->bonusView(5)->phase==B::Phase::Idle;}));
 assert(g->request(5,S::Action::Spin,10)&&pump([&]{return g->bonusView(5)->phase==B::Phase::Spinning;}));
 const auto debit=ledger.cashierState(1)->chips;int settled=-1;
 host->setPeerDeparture([&](unsigned p){settled=ledger.cashierState(p)->chips;ledger.peerDisconnected(p);});
 // Force an interrupted settlement by deliberately bypassing the ordinary
 // exclusive gate in this fixture. Closed socket must remain quarantined.
 seats[1]=Phase2::RoomPokerTables::Seat{0,1};sync();
 g.reset();guest.reset();
 assert(pump([&]{return host->hiddenClosedPeer(1);}));
 assert(host->peerReady(1)&&settled==-1&&ledger.cashierState(1)->chips==debit);
 seats[1].reset();sync();
 assert(pump([&]{return !host->peerReady(1);}));
 assert(settled>=debit+10&&settled<=debit+40&&!h->seat(1));
 std::cout<<"Live slot bonus Steam socket PASS: private preview, guest revision choices, exact shared ledger and quarantined disconnect retry and default outcome before peer reset\n";
}
