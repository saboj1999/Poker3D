#include "RouletteWire.h"
#include <cassert>
#include <limits>
int main(){
    using namespace Poker3D;
    using namespace RouletteWire;
    Rules::Table round;
    std::array<Rules::Wallet,Net::capacity> w{{{100,0},{100,0},{100,0},{100,0}}};
    HostGate host;
    const Admission allowed{true,true,true,false}, outside{true,false,true,false}, poker{true,true,true,true};
    assert(decodeCommand(encode({1,0,Action::Sit,0})));
    assert(decodeCommand(encode({1,0,Action::Sit,3})));
    assert(!decodeCommand(encode({1,0,Action::Sit,4})));
    assert(host.apply(1,{1,0,Action::Sit,0},outside,1000,round,w[1])==Result::Denied);
    assert(host.apply(1,{2,0,Action::Sit,0},poker,1000,round,w[1])==Result::Denied);
    assert(host.apply(1,{3,0,Action::Sit,0},allowed,1000,round,w[1])==Result::Accepted);
    assert(host.apply(2,{1,0,Action::Sit,0},allowed,1000,round,w[2])==Result::Denied);
    assert(host.apply(2,{2,0,Action::Sit,1},allowed,1000,round,w[2])==Result::Accepted);
    assert(round.open(1000));
    assert(host.apply(1,{4,1,Action::Place,noSeat,0,2},allowed,1001,round,w[1])==Result::Accepted && w[1].chips==90);
    assert(host.apply(1,{4,1,Action::Place,noSeat,0,2},allowed,1001,round,w[1])==Result::Ignored && w[1].chips==90);
    assert(host.apply(1,{5,2,Action::Place,noSeat,0,2},allowed,1001,round,w[1])==Result::Denied);
    assert(host.apply(2,{3,1,Action::Place,noSeat,1,1},allowed,1001,round,w[2])==Result::Accepted);
    assert(host.apply(2,{4,1,Action::Undo},allowed,1002,round,w[2])==Result::Accepted && w[2].chips==100);
    assert(host.apply(2,{5,1,Action::Place,noSeat,1,1},allowed,1003,round,w[2])==Result::Accepted);
    assert(!round.tick(16000) && round.tick(16001));
    const auto before=round.snapshot(16001);
    host.disconnect(2,before);w[2]={100,0};
    assert(!host.creditAllowed(2));
    assert(host.apply(2,{1,0,Action::Sit,1},allowed,16001,round,w[2])==Result::Denied);
    auto stage=w;
    assert(round.settle("00",stage));
    for(unsigned i=0;i<Net::capacity;++i) if(host.creditAllowed(i))w[i]=stage[i];
    assert(w[1].chips==450 && w[1].tickets==3 && w[2].chips==100 && !w[2].tickets);
    State done;
    const auto result=round.snapshot(16010);
    done.serial=3;done.round=result.roundId;done.revision=result.revision;done.phase=result.phase;
    done.pocket=result.pocket;done.recipient=1;done.acknowledged=host.acknowledged(1);
    done.wallet=w[1];done.award=result.awards[1];done.seat=host.occupied();done.own[0]=10;
    const auto encoded=encode(done);
    assert(encoded.size()<=512 && !encoded.empty());
    Replica guest,late;
    assert(guest.accept(encoded,1) && late.accept(encoded,1) && guest.current()->wallet.chips==450);
    assert(!guest.accept(encoded,1) && !guest.accept(encoded,2) && !late.accept(encoded.substr(0,encoded.size()-1),1));
    auto bad=done;bad.serial++;bad.wheel.x=std::numeric_limits<float>::quiet_NaN();assert(encode(bad).empty());
    auto old=encoded;old[3]=0x0f;assert(!decodeState(old) && Net::otherProtocol(old));
    auto second=done;second.serial++;second.wheel.yaw=6.2f;assert(guest.accept(encode(second),1));
    second.serial++;second.wheel.yaw=.1f;assert(guest.accept(encode(second),1));
    assert(std::abs(guest.sample(.5f).yaw)<.02f);
    assert(!guest.accept(encoded,1));
}
