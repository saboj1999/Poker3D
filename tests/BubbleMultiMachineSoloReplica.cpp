#include "BubbleMultiMachineSolo.h"
#include "BubbleMultiReplica.h"
#include "BubbleMultiPlacement.h"
#include "CasinoArrival.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace M=BubbleMultiMachine;namespace W=BubbleMultiMachineWire;namespace P=BubbleMultiPlacement;
using M::Id;using BA=M::Action;using M::Bet;using M::Status;using M::Phase;
struct Wallet{int chips=1000;struct P{int tickets(){return 17;}} p;
 int localStack()const{return chips;}bool handActive()const{return false;}P& soloPrizes(){return p;}
 bool applyRouletteBalance(int n,int t){assert(t==17);chips=n;return true;}};
int main(){
 Wallet w;M::SoloBank solo(w);
 std::array<unsigned,3> draws{};
 std::array<CrapsRound::Dice,3> dice{{{3,3},{2,3},{3,4}}};
 auto draw=[&](Id i){++draws[M::index(i)];return dice[M::index(i)];};
 assert(!solo.enter(Id::Personal,1,100,true));
 assert(solo.enter(Id::Existing,2,100,true));
 assert(!solo.enter(Id::Crown,0,100,true));
 assert(solo.add(Id::Existing,101,solo.state(Id::Existing)->version(),Bet::Pass,25)==Status::Applied&&w.chips==975);
 solo.tick(15101,draw);assert(solo.shoot(Id::Existing,2,15102));solo.leave(Id::Existing,15103);
 assert(!solo.enter(Id::Personal,0,15104,true)&&solo.busy(Id::Existing));
 solo.tick(16002,draw);assert(solo.view(Id::Existing)->point==6&&draws[0]==1);
 assert(!solo.enter(Id::Crown,0,16003,true));solo.tick(18502,draw);
 assert(solo.enter(Id::Existing,1,18503,true));
 solo.tick(33503,draw);assert(solo.shoot(Id::Existing,1,33504));solo.leave(Id::Existing,33505);
 solo.tick(34404,draw);assert(!solo.busy()&&w.chips==1025&&draws[0]==2);
 assert(solo.enter(Id::Personal,0,34405,true));assert(solo.add(Id::Personal,34406,solo.state(Id::Personal)->version(),Bet::Pass,50)==Status::Applied);
 solo.tick(49406,draw);assert(solo.shoot(Id::Personal,0,49407));solo.tick(50307,draw);
 assert(solo.view(Id::Personal)->settledDice->total()==7&&w.chips==1075&&draws[2]==1&&draws[1]==0);
 solo.leave(Id::Personal,50308);assert(solo.enter(Id::Crown,3,50309,true));
 assert(solo.view(Id::Crown)->point==0&&!solo.view(Id::Crown)->settledDice&&solo.state(Id::Crown)->total()==0&&w.p.tickets()==17);
 // Real authenticated source replica routing, no cross-machine/state replay.
 Phase2::RoomPokerTables net(2);net.sync(std::array<bool,4>{true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
 M::HostBank h(net);assert(h.connect(0)&&h.connect(1));
 M::ReplicaBank r;std::array<M::Serial,3> gens{h.generation(Id::Existing,0),h.generation(Id::Crown,0),h.generation(Id::Personal,0)};
 assert(r.begin(0,gens));assert(!r.coherentForNewClaim());
 auto packet=[&](Id i){return W::encodeState(*h.own(i,0));};
 auto original=packet(Id::Crown);
 assert(!r.accept(Id::Personal,original));
 for(auto i:M::ids)assert(r.accept(i,packet(i)));assert(r.coherentForNewClaim());
 // Authenticated same-revision wire is not permission to mutate semantic
 // point/own wagers, or to rewrite an unchanged acknowledgement receipt.
 auto mutate=*h.own(Id::Crown,0);
 mutate.state.display.point=6;
 mutate.state.ownBets[0]=999;
 auto forged=W::encodeState(mutate);assert(!forged.empty()&&!r.accept(Id::Crown,forged));
 mutate=*h.own(Id::Crown,0);mutate.state.receipt=Status::Applied;
 forged=W::encodeState(mutate);assert(!forged.empty()&&!r.accept(Id::Crown,forged));
 mutate=*h.own(Id::Crown,0);mutate.state.balance=900;
 forged=W::encodeState(mutate);assert(!forged.empty()&&r.accept(Id::Crown,forged));
 assert(r.accept(Id::Crown,packet(Id::Crown))); // shared balance can refresh both ways

 auto claim=[&](Id i,unsigned p,unsigned s,M::Serial seq){
   auto x=h.own(i,p)->state;return M::RoutedIntent{i,{x.version,seq,x.token,BA::Claim,s,Bet::Pass,0}};
 };
 auto yes=[](Id,unsigned,unsigned){return true;};auto other=[](unsigned){return 0ull;};
 assert(h.consume(0,claim(Id::Crown,0,0,1),100,yes,other)==Status::Applied);
 assert(r.accept(Id::Crown,packet(Id::Crown))&&r.activeMachine()==Id::Crown&&!r.coherentForNewClaim());
 assert(!r.accept(Id::Crown,original)); // old state cannot restore pre-claim
 auto cr=h.own(Id::Crown,0)->state;M::RoutedIntent leave{Id::Crown,{cr.version,2,cr.token,BA::Leave,0,Bet::Pass,0}};
 assert(h.consume(0,leave,101,yes,other)==Status::Applied);
 assert(h.consume(0,claim(Id::Personal,0,0,1),102,yes,other)==Status::Applied);
 // Personal packet arrives before Crown release. Neither may accept input.
 assert(r.accept(Id::Personal,packet(Id::Personal)));assert(!r.activeMachine()&&!r.coherentForNewClaim());
 assert(r.accept(Id::Crown,packet(Id::Crown)));assert(r.activeMachine()==Id::Personal);
 auto ps=h.own(Id::Personal,0)->state;
 M::RoutedIntent wager{Id::Personal,{ps.version,2,ps.token,BA::Place,0,Bet::Pass,25}};
 assert(h.consume(0,wager,103,yes,other)==Status::Applied);
 const auto betting=packet(Id::Personal);assert(r.accept(Id::Personal,betting));
 assert(h.tick(1103,yes,other,[](Id){return CrapsRound::Dice{3,4};}));
 const auto live=packet(Id::Personal);assert(r.accept(Id::Personal,live));assert(!r.accept(Id::Personal,betting)); // countdown cannot rewind
 // Rejected duplicate claim updates only sequence/receipt, not revision.
 ps=h.own(Id::Personal,0)->state;
 M::RoutedIntent wrong{Id::Personal,{ps.version,3,{ps.token.peerGeneration,0},BA::Claim,0,Bet::Pass,0}};
 assert(h.consume(0,wrong,1104,yes,other)==Status::Unavailable);
 assert(r.accept(Id::Personal,packet(Id::Personal)));
 assert(!r.accept(Id::Personal,live));
 // Round rollover increases version and must accept the real semantic result.
 auto drawHost=[](Id){return CrapsRound::Dice{3,4};};
 assert(h.tick(15103,yes,other,drawHost));assert(h.tick(20103,yes,other,drawHost));assert(h.tick(21003,yes,other,drawHost));
 assert(r.accept(Id::Personal,packet(Id::Personal))&&r.state(Id::Personal)->display.settledDice->total()==7);
 assert(!r.accept(Id::Personal,live));
 // Exact authored proposal stand source local and host floor, wrong machine and camera obstruction.
 Slots::Cabinet::enabled=true;
 unsigned approaches=0,denials=0;
 for(auto id:{Id::Crown,Id::Personal})for(unsigned seat=0;seat<M::seatCount(id);++seat){
    auto feet=P::stand(id,seat),face=P::facing(id,seat);assert(P::near(id,true,seat,feet)&&P::aimed(id,true,seat,feet,face));
    assert(!P::aimed(id,true,seat,feet,-face)&&!P::near(id,false,seat,feet));
    auto e=feet+glm::vec3(0,CasinoInteriorStairs::eyeHeight,0);
    assert(CasinoInteriorStairs::support(e,e)&&CasinoInteriorStairs::advertisedGround(feet,0,0));
    for(auto otherid:M::ids)if(otherid!=id)for(unsigned s=0;s<M::seatCount(otherid);++s)assert(!P::near(otherid,true,s,feet));
    ++approaches;
 }
 for(auto id:{Id::Crown,Id::Personal})for(auto& b:P::body(id)){
    auto f=b.center;f.y=0;assert(P::blocksFeet(id,true,f)&&P::blocksCamera(id,true,b.center,.02f));
    assert(!P::blocksFeet(id,false,f));++denials;
 }
 std::cout<<"Solo independent rounds/away escrow/tickets, replica recipient/generation/order and incoherent seat fail-closed, "<<approaches<<" measured source approaches and "<<denials<<" body/camera denials PASS\n";
}
