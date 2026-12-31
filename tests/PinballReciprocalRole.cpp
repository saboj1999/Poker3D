#include "PinballNativeOnline.h"
#include "CasinoTableSteamRoom.h"
#include "ChessSteamRoom.h"
#include "BubbleRoomHost.h"
#include "RouletteWire.h"
#include "SlotGame.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace P=PinballNativeOnline;namespace N=PinballNativeEvents;namespace R=PinballRoom;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;namespace BR=BubbleRoom;namespace RW=RouletteWire;namespace S=Slots;
struct Port:N::PhysicsPort {unsigned launches{};void update(N::Commands c,double dt,N::Session& sink)override{if(c.active&&dt>0&&c.launch){assert(sink.acknowledgeLaunch(c.stamp,c.launch->sequence)==N::Receipt::Applied);++launches;}}};
int main(){
 unsigned checks=0;auto ck=[&](bool b){if(!b)std::cerr<<"failed check "<<checks+1<<"\n";assert(b);++checks;};
 P::Authority pin(0);Port port;std::array<bool,2> alternateRole{false,false};auto allowed=[&](unsigned p){return p<2&&!alternateRole[p];};
 ck(pin.intent(0,{{},1,R::Action::Join,0},true,50));ck(pin.holdsRole(0)&&!pin.holdsRole(1));
 auto otherGamePermitted=[&](unsigned p){return !pin.holdsRole(p);};
 Phase2::RoomPokerTables ledger(2),unused;ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
 Net::SteamRoom ht(true,0),gt(false,1);ht.other=&gt;gt.other=&ht;CR::Time now=100;
 auto cardPermit=[&](unsigned p,CW::Key,unsigned){return otherGamePermitted(p);};
 auto scene=[](unsigned){return true;};auto sync=[]{};
 CR::SteamBinding hostCard(ht,ledger,cardPermit,scene,sync,[&]{return now;});
 CR::SteamBinding guestCard(gt,unused,cardPermit,scene,sync,[&]{return now;});
 hostCard.update();
 ck(!hostCard.request(CR::baccaratKey,CW::Action::Claim,0));
 ck(!hostCard.request(CR::blackjackKey,CW::Action::Claim,0));
 ck(guestCard.request(CR::baccaratKey,CW::Action::Claim,0));hostCard.update();ck(hostCard.seat(1).has_value());
 ck(guestCard.request(CR::baccaratKey,CW::Action::Leave));hostCard.update();ck(!hostCard.seat(1));
 chess::SteamBinding hostChess(ht,[&](unsigned p,int){return otherGamePermitted(p);},scene),guestChess(gt,[&](unsigned p,int){return otherGamePermitted(p);},scene);
 hostChess.update();ck(!hostChess.sit(0));ck(guestChess.sit(1));hostChess.update();ck(hostChess.seat(1).has_value());ck(guestChess.stand());hostChess.update();ck(!hostChess.seat(1));
 BR::Host bubble(ledger);ck(bubble.connect(0)&&bubble.connect(1));
 auto bx=bubble.own(0);ck(bool(bx));auto by=bubble.own(1);ck(bool(by));
 auto bpermit=[&](unsigned p,unsigned){return otherGamePermitted(p);};auto other=[](unsigned){return 0ull;};
 ck(bubble.consume(0,{bx->version,1,bx->token,BR::Action::Claim,0,BR::Bet::Pass,0},100,bpermit,other)==BR::Status::Unavailable);
 ck(bubble.consume(1,{by->version,1,by->token,BR::Action::Claim,1,BR::Bet::Pass,0},100,bpermit,other)==BR::Status::Applied);by=bubble.own(1);
 ck(bubble.consume(1,{by->version,2,by->token,BR::Action::Leave,1,BR::Bet::Pass,0},100,bpermit,other)==BR::Status::Applied);
 RW::HostGate rg;RouletteRound::Table rr;RouletteRound::Wallet rw{1000,0};
 ck(rg.apply(0,RW::command(1,rr.snapshot(100).roundId,RW::Action::Sit,0),{true,true,true,!otherGamePermitted(0)},100,rr,rw)==RW::Result::Denied);
 ck(rg.apply(1,RW::command(1,rr.snapshot(100).roundId,RW::Action::Sit,1),{true,true,true,!otherGamePermitted(1)},100,rr,rw)==RW::Result::Accepted);
 ck(rg.apply(1,RW::command(2,rr.snapshot(100).roundId,RW::Action::Stand),{true,true,true,!otherGamePermitted(1)},100,rr,rw)==RW::Result::Accepted);
 S::Host slots;auto g=slots.connect(0),g1=slots.connect(1);ck(g&&g1);
 auto sp=[&](unsigned p,unsigned){return otherGamePermitted(p);};auto noRead=[](auto...)->std::optional<int>{return {};};auto noWrite=[](auto...){return false;};auto draw=[](){return S::Reels{};};
 ck(slots.consume(0,{0,1,1,{g,0},S::Action::Claim,0},100,sp,noRead,noWrite,draw)==S::Result::Denied);
 ck(slots.consume(1,{0,1,1,{g1,0},S::Action::Claim,0},100,sp,noRead,noWrite,draw)==S::Result::Applied);
 ck(slots.stand(1));
 // The queued role turns into present participation, and remains exclusive.
 pin.tick(&port,.02,5100,allowed);ck(pin.holdsRole(0)&&pin.state().phase==R::Phase::Playing&&!pin.queue());
 R::Token token{pin.state().session,pin.state().turn,0};
 ck(pin.intent(0,{token,1,R::Action::Control,0},true,5110));pin.tick(&port,.02,5110,allowed);
 ck(!pin.intent(0,{token,2,R::Action::Control,1},false,5120));ck(port.launches==0);
 ck(pin.intent(0,{token,3,R::Action::Neutralize,0},false,5121));
 ck(pin.intent(0,{token,4,R::Action::Control,0},true,5124));pin.tick(&port,.02,5124,allowed);
 ck(pin.intent(0,{token,5,R::Action::Control,1},true,5125));pin.tick(&port,.1,5125,allowed);
 ck(pin.intent(0,{token,6,R::Action::Control,0},true,5130));pin.tick(&port,.02,5130,allowed);ck(port.launches==1);
 ck(pin.intent(0,{token,7,R::Action::Leave,0},false,5131));ck(!pin.holdsRole(0));
 hostCard.update();ck(hostCard.request(CR::baccaratKey,CW::Action::Claim,0));ck(hostCard.seat(0).has_value());
 // Reciprocal selection in the application gate rejects pinball while card is held.
 ck(!pin.intent(0,{{},2,R::Action::Join,0},!hostCard.seat(0),5140));
 hostCard.update();ck(hostCard.request(CR::baccaratKey,CW::Action::Leave));
 ck(pin.intent(0,{{},3,R::Action::Join,0},true,5145));ck(pin.holdsRole(0));
 ck(pin.intent(0,{{},4,R::Action::Leave,0},false,5150));ck(!pin.holdsRole(0));
 // Guest queue also prevents source binding requests, not just host-local ones.
 ck(pin.intent(1,{{},1,R::Action::Join,0},true,5151));ck(pin.holdsRole(1)&&!pin.holdsRole(0));
 hostCard.update();ck(guestCard.request(CR::baccaratKey,CW::Action::Claim,1));hostCard.update();ck(!hostCard.seat(1));
 ck(guestChess.sit(1));hostChess.update();ck(!hostChess.seat(1));
 ck(hostCard.request(CR::baccaratKey,CW::Action::Claim,0));hostCard.update();ck(hostCard.request(CR::baccaratKey,CW::Action::Leave));
 ck(pin.intent(1,{{},2,R::Action::Leave,0},false,5152));ck(!pin.holdsRole(1));
 // Actual same-frame claim and control route exercised through the two
 // production header bindings; main app gate source also audited separately.
 std::cout<<"PASS "<<checks<<" reciprocal source authority checks, queued/playing role, host/guest card/chess codec callbacks, roulette/Bubble/slots, control revoke and safe release; normal launch preserved.\n";
}
