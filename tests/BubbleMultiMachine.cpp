#include "BubbleMultiMachineWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace M=BubbleMultiMachine;namespace W=BubbleMultiMachineWire;
using M::Id;using BA=M::Action;using M::Bet;using M::Status;using M::Phase;
int main(){
    Phase2::RoomPokerTables wallet(2);
    std::array<bool,4> connected{true,true,true,true};
    wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    M::HostBank bank(wallet);
    for(unsigned p=0;p<4;++p){assert(bank.connect(p));assert(!bank.connect(p));}
    assert(!bank.connect(4));
    std::array<std::array<bool,4>,3> near{};for(auto& n:near)n.fill(true);
    const auto permit=[&](Id id,unsigned p,unsigned seat){return near[M::index(id)][p]&&seat<M::seatCount(id);};
    const auto other=[](unsigned){return 0ull;};
    std::array<unsigned,3> draws{};
    std::array<CrapsRound::Dice,3> results{{{3,3},{2,3},{3,4}}};
    auto draw=[&](Id id){++draws[M::index(id)];return results[M::index(id)];};
    std::array<std::array<M::Serial,4>,3> seq{};
    auto read=[&](Id id,unsigned p){
        auto state=bank.own(id,p);assert(state);
        auto packet=W::encodeState(*state);assert(!packet.empty()&&packet.size()<=BubbleRoomWire::transportLimit);
        auto readback=W::decodeStateFor(packet,id,p,bank.generation(id,p));assert(readback);
        assert(!W::decodeStateFor(packet,id,(p+1)%4,bank.generation(id,p)));
        assert(!W::decodeStateFor(packet,Id((M::index(id)+1)%3),p,bank.generation(id,p)));
        assert(!W::decodeStateFor(packet,id,p,bank.generation(id,p)+1));
        assert(!W::decodeStateFor(packet+char(0),id,p,bank.generation(id,p)));
        assert(!W::decodeStateFor(packet.substr(0,packet.size()-1),id,p,bank.generation(id,p)));
        return readback->state;
    };
    auto intent=[&](Id id,unsigned p,BA a,unsigned stand,Bet bet=Bet::Pass,unsigned amount=0){
        auto s=read(id,p);
        return M::RoutedIntent{id,{s.version,++seq[M::index(id)][p],s.token,a,stand,bet,amount}};
    };
    auto send=[&](Id id,unsigned p,BA a,unsigned stand,M::Tick t,Bet bet=Bet::Pass,unsigned amount=0){
        auto q=intent(id,p,a,stand,bet,amount);auto bytes=W::encodeIntent(q);
        assert(!bytes.empty());auto val=W::decodeIntent(bytes);assert(val);
        assert(!W::decodeIntent(bytes+char(0))&&!W::decodeIntent(bytes.substr(0,bytes.size()-1)));
        auto bad=bytes;bad[0]=char(3);assert(!W::decodeIntent(bad));
        bad[0]=char((M::index(id)+1)%3);assert(!W::decodeIntent(bad)); // reject cross-machine token, even claim
        return bank.consume(p,*val,t,permit,other);
    };
    for(auto id:M::ids)for(unsigned p=0;p<4;++p){
        auto s=read(id,p);assert(M::belongs(id,s.token.peerGeneration));assert(s.display.phase==Phase::Waiting&&s.stand==M::noStand);
        for(auto j:M::ids)if(j!=id)assert(!M::belongs(j,s.token.peerGeneration));
    }
    assert(bank.tick(1000,permit,other,draw));
    assert(send(Id::Existing,0,BA::Claim,1,1000)==Status::Applied);
    assert(send(Id::Crown,1,BA::Claim,2,1000)==Status::Applied);
    assert(send(Id::Crown,3,BA::Claim,0,1000)==Status::Applied);
    assert(send(Id::Personal,2,BA::Claim,0,1000)==Status::Applied);
    assert(bank.seatedMachine(0)==Id::Existing&&bank.seatedMachine(2)==Id::Personal);
    assert(send(Id::Crown,0,BA::Claim,3,1000)==Status::Unavailable);
    assert(send(Id::Personal,1,BA::Claim,0,1000)==Status::Unavailable);
    auto illegal=intent(Id::Personal,2,BA::Claim,1);assert(W::encodeIntent(illegal).empty()&&bank.consume(2,illegal,1000,permit,other)==Status::Invalid);
    assert(send(Id::Existing,0,BA::Place,1,1001,Bet::Pass,25)==Status::Applied);
    assert(send(Id::Crown,1,BA::Place,2,1001,Bet::Pass,10)==Status::Applied);
    assert(send(Id::Crown,3,BA::Place,0,1001,Bet::Field,5)==Status::Applied);
    assert(send(Id::Personal,2,BA::Place,0,1001,Bet::Pass,50)==Status::Applied);
    assert(read(Id::Existing,0).balance==975&&read(Id::Crown,1).balance==990&&read(Id::Personal,2).balance==950);
    assert(read(Id::Crown,3).balance==995);
    assert(read(Id::Existing,0).ownBets[0]==25&&!read(Id::Crown,0).ownBets[0]);
    assert(read(Id::Crown,1).ownBets[0]==10&&!read(Id::Existing,1).ownBets[0]);
    assert(read(Id::Personal,2).ownBets[0]==50&&!read(Id::Crown,2).ownBets[0]);
    auto replay=intent(Id::Existing,0,BA::Place,1,Bet::Pass,5);
    assert(bank.consume(0,replay,1002,permit,other)==Status::Applied);
    assert(bank.consume(0,replay,1002,permit,other)==Status::Stale);
    auto crossover=replay;crossover.machine=Id::Crown;
    assert(bank.consume(0,crossover,1002,permit,other)==Status::Invalid);
    assert(bank.tick(16001,permit,other,draw));
    assert(read(Id::Existing,0).display.shooter==1);
    assert(read(Id::Crown,1).display.shooter==2);
    assert(read(Id::Personal,2).display.shooter==0);
    assert(send(Id::Existing,0,BA::Shoot,1,16002)==Status::Applied);
    assert(send(Id::Crown,1,BA::Shoot,2,16003)==Status::Applied);
    assert(send(Id::Personal,2,BA::Shoot,0,16004)==Status::Applied);
    assert(send(Id::Existing,0,BA::Leave,1,16005)==Status::Applied);
    assert(bank.reservedMachine(0)==Id::Existing&&bank.busy(0)&&!bank.seatedMachine(0));
    auto rejected=intent(Id::Crown,0,BA::Claim,3);
    assert(bank.consume(0,rejected,16006,permit,other)==Status::Unavailable);
    assert(bank.tick(16901,permit,other,draw));assert((draws==std::array<unsigned,3>{0,0,0}));
    assert(bank.tick(16902,permit,other,draw));assert((draws==std::array<unsigned,3>{1,0,0}));
    assert(!read(Id::Crown,1).display.settledDice&&!read(Id::Personal,2).display.settledDice);
    assert(bank.tick(16903,permit,other,draw));assert((draws==std::array<unsigned,3>{1,1,0}));
    assert(bank.tick(16904,permit,other,draw));assert((draws==std::array<unsigned,3>{1,1,1}));
    assert(read(Id::Existing,0).display.point==6&&read(Id::Crown,1).display.point==5&&read(Id::Personal,2).display.point==0);
    assert(read(Id::Personal,2).ownLast->net==50&&read(Id::Personal,2).balance==1050);
    assert(read(Id::Crown,3).ownLast->net==-5&&read(Id::Crown,3).balance==995);
    assert(read(Id::Existing,0).balance==970&&bank.reservedMachine(0)==Id::Existing);
    assert(send(Id::Crown,0,BA::Claim,3,16905)==Status::Unavailable);
    assert(bank.consume(0,rejected,16905,permit,other)==Status::Stale);
    // Rejoin the same machine with pending point escrow, not another.
    assert(send(Id::Existing,0,BA::Claim,1,16905)==Status::Applied);
    assert(bank.tick(19404,permit,other,draw));
    assert(send(Id::Personal,2,BA::Leave,0,19405)==Status::Applied&&!bank.busy(2));
    assert(send(Id::Crown,2,BA::Claim,3,19405)==Status::Applied);
    assert(read(Id::Crown,2).display.point==5&&!read(Id::Crown,2).ownLast);
    assert(read(Id::Personal,2).ownLast->net==50); // away receipt stays on originating machine
    assert(!bank.reservedGross(2));
    auto old=read(Id::Crown,2).token;
    auto gen=bank.generation(Id::Existing,2);
    assert(!bank.departResetSession(2,gen+1));
    assert(bank.departResetSession(2,gen));wallet.peerDisconnected(2);
    connected[2]=false;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    connected[2]=true;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    assert(bank.connect(2)&&bank.generation(Id::Existing,2)!=gen);
    auto stale=M::RoutedIntent{Id::Crown,{read(Id::Crown,2).version,999,old,BA::Place,3,Bet::Pass,5}};
    assert(bank.consume(2,stale,19406,permit,other)==Status::Invalid);
    assert(read(Id::Crown,2).balance==1000&&!read(Id::Crown,2).ownLast);
    std::cout<<"Bubble multi-machine PASS: 3 independent clocks/points/draws, personal one-seat guard, disjoint sessions/tokens, exact shared-wallet balances, no cross-claim while escrow, same-machine return, private away receipts, cross-ID malformed wire/replay, true disconnect/reconnect\n";
}
