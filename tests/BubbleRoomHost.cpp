#include "BubbleRoomWire.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace Poker3D;
    namespace B=BubbleRoom;namespace W=BubbleRoomWire;
    using B::Action;using B::Bet;using B::Status;
    Phase2::RoomPokerTables wallet(2);
    std::array<bool,4> connected{true,true,true,false};
    wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    B::Host host(wallet);
    for(unsigned i=0;i<3;++i)assert(host.connect(i));
    std::array<bool,4> near{true,true,true,true};
    const auto permit=[&](unsigned p,unsigned seat){return near[p]&&seat<4;};
    const auto other=[](unsigned){return 0ull;};
    unsigned randomCalls=0;
    CrapsRound::Dice next{3,3};
    const auto dice=[&]{++randomCalls;return next;};
    std::array<std::uint64_t,4> seq{};
    auto send=[&](unsigned p,Action a,unsigned stand,B::Tick t,Bet bet=Bet::Pass,unsigned amount=0){
        const auto view=host.own(p);assert(view);
        auto i=B::Intent{view->version,++seq[p],view->token,a,stand,bet,amount};
        const auto bytes=W::encodeIntent(i);
        assert(!bytes.empty()&&W::intentFamily(bytes)&&!W::stateFamily(bytes));
        assert(!W::decodeIntent(bytes+char(0))&&!W::decodeIntent(bytes.substr(0,5))&&W::intentFamily(bytes.substr(0,5)));
        const auto accepted=W::decodeIntent(bytes);assert(accepted);
        return host.consume(p,*accepted,t,permit,other);
    };
    const auto read=[&](unsigned p){
        const auto original=host.own(p);assert(original);
        const auto bytes=W::encodeState(*original);
        assert(!bytes.empty()&&bytes.size()<=W::transportLimit&&W::stateFamily(bytes)&&!W::intentFamily(bytes));
        assert(!W::decodeState(bytes.substr(0,bytes.size()-1))&&!W::decodeState(bytes+char(0)));
        assert(!W::decodeStateFor(bytes,(p+1)%4));
        assert(!W::decodeStateFor(bytes,p,host.generation(p)+1));
        auto result=W::decodeStateFor(bytes,p,host.generation(p));assert(result);return *result;
    };
    assert(read(2).display.phase==B::Phase::Waiting&&!read(2).ownLast);
    assert(host.tick(4000,permit,other,dice)&&!randomCalls);
    assert(send(0,Action::Claim,1,4000)==Status::Applied);
    assert(send(1,Action::Claim,1,4000)==Status::Unavailable);
    near[1]=false;assert(send(1,Action::Claim,0,4000)==Status::Unavailable);near[1]=true;
    assert(send(1,Action::Claim,0,4000)==Status::Applied);
    assert(send(2,Action::Claim,3,4000)==Status::Applied);
    assert(send(0,Action::Place,1,4001,Bet::Pass,25)==Status::Applied);
    assert(send(1,Action::Place,0,4001,Bet::DontPass,10)==Status::Applied);
    assert(send(2,Action::Place,3,4001,Bet::Field,5)==Status::Applied);
    const auto p0=read(0),p1=read(1),p2=read(2);
    assert(p0.ownBets[0]==25&&!p0.ownBets[1]&&!p0.ownBets[3]&&p1.ownBets[1]==10&&p2.ownBets[3]==5);
    assert(p0.display.seconds==15&&p0.display.phase==B::Phase::Betting);
    const auto replay=B::Intent{p0.version,seq[0],p0.token,Action::Place,1,Bet::Pass,25};
    assert(host.consume(0,replay,4002,permit,other)==Status::Stale&&read(0).balance==975u);
    assert(host.tick(19001,permit,other,dice)&&!randomCalls);
    assert(read(0).display.shooter==0u);
    assert(send(0,Action::Shoot,1,19002)==Status::Locked);
    assert(send(0,Action::Place,1,19002,Bet::Field,5)==Status::Locked);
    assert(send(1,Action::Shoot,0,19002)==Status::Applied&&!read(0).display.settledDice);
    assert(host.tick(19901,permit,other,dice)&&!randomCalls);
    assert(host.tick(19902,permit,other,dice)&&randomCalls==1);
    assert(read(0).display.point==6&&read(0).display.settledDice->total()==6);
    assert(read(2).ownLast->net==-5&&read(2).balance==995u);
    assert(host.tick(24902,permit,other,dice));
    assert(send(0,Action::Place,1,24903,Bet::PassOdds,5)==Status::Applied);
    assert(host.reservedGross(0)>50u);
    assert(send(0,Action::Leave,1,24903)==Status::Applied&&host.busy(0)&&!host.stand(0));
    assert(host.tick(39902,permit,other,dice)&&read(1).display.shooter==0u);
    assert(host.tick(49902,permit,other,dice)&&randomCalls==1&&read(1).display.phase==B::Phase::Rolling);
    assert(host.tick(50802,permit,other,dice)&&randomCalls==2);
    const auto away=read(0),loser=read(1),observer=read(2);
    assert(away.ownLast->net==55&&away.balance==1055u&&away.stand==B::noStand&&!host.busy(0));
    assert(loser.ownLast->net==-10&&loser.balance==990u&&observer.ownLast->net==-5);
    assert(away.display.point==0&&away.display.settledDice->total()==6);
    const auto token=loser.token;
    assert(host.departResetSession(1,token.peerGeneration));wallet.peerDisconnected(1);
    connected[1]=false;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});connected[1]=true;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    assert(host.connect(1)!=token.peerGeneration);
    const auto stale=B::Intent{host.version(),100,token,Action::Place,0,Bet::Pass,25};
    assert(host.consume(1,stale,50803,permit,other)==Status::Invalid);
    assert(read(1).balance==1000u&&!read(1).ownLast);
    assert(host.tick(55802,permit,other,dice));
    seq[1]=0;
    assert(send(1,Action::Claim,0,55803)==Status::Applied);
    assert(send(1,Action::Place,0,55804,Bet::Pass,25)==Status::Applied);
    assert(host.departResetSession(1,host.generation(1)));wallet.peerDisconnected(1);
    assert(host.tick(70804,permit,other,dice)&&randomCalls==2&&read(0).display.phase==B::Phase::Waiting);
    std::cout<<"Bubble Room PASS: three local recipients, exact isolated wagers/results, 15s + 10s + 900ms, private payout after leave, read-only observer before bet, away escrow, strict wire/recipient and stale generation rejection.\n";
}
