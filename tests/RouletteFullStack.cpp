#include "../src/RouletteWire.h"
#include "../src/RouletteBettingPreview.h"
#include <cassert>
#include <iostream>

int main() {
    namespace R=Poker3D::RouletteRound;
    namespace W=Poker3D::RouletteWire;
    namespace N=Poker3D::Net;
    constexpr unsigned zone=6;
    for(unsigned id=0;id<W::tableCount;++id) {
        R::Table table;
        W::HostGate gate;
        std::array<R::Wallet,R::SeatCount> wallet;
        wallet.fill({100000,0});
        Poker3D::RoulettePreview::Bets preview;
        assert(table.open(0));
        for(unsigned peer=0;peer<R::SeatCount;++peer) {
            for(unsigned i=0;i<R::MaxActions;++i) {
                const auto it=i<9?(i+peer+id)%9:(i+peer+id)%6;
                assert(table.place(1,peer,zone,R::chipAmounts[it],wallet[peer]));
                if(peer==0) {preview.pick=static_cast<unsigned>(it);assert(preview.place(zone,100000));}
            }
            assert(!table.place(1,peer,zone,1,wallet[peer]));
        }
        assert(preview.zoneChipStack(zone)==table.zoneChipStack(0,zone));
        const auto first=W::makeState(1,1,table.snapshot(1),table,gate,wallet[1],{},Poker3D::RouletteHistory::empty,id);
        const auto packet=W::encode(first);
        assert(!packet.empty() && packet.size()<=N::maxRouletteStatePacket);
        W::Replica guest;
        assert(guest.accept(packet,1) && !guest.accept(packet,1));
        assert(guest.current()->table==id);
        for(unsigned peer=0;peer<R::SeatCount;++peer) {
            const auto stack=guest.current()->shownStack(zone,peer);
            assert(R::chipLayers(stack)==R::MaxActions);
            for(unsigned i=0;i<R::MaxActions;++i) assert(R::chipAt(stack,i)==1+(i<9?(i+peer+id)%9:(i+peer+id)%6));
        }
        assert(table.undo(2,0,wallet[0]) && preview.undo());
        const auto after=W::makeState(2,1,table.snapshot(2),table,gate,wallet[1],{},Poker3D::RouletteHistory::empty,id);
        assert(guest.accept(W::encode(after),1));
        assert(guest.current()->shownChips(zone,0)==R::MaxActions-1 && guest.current()->shownChips(zone,1)==R::MaxActions);
        assert(preview.zoneChipStack(zone)==table.zoneChipStack(0,zone));
        assert(table.cancel(wallet));
        for(const auto& b:wallet) assert(b.chips==100000);
        const auto cleared=W::makeState(3,1,table.snapshot(3),table,gate,wallet[1],{},Poker3D::RouletteHistory::empty,id);
        assert(guest.accept(W::encode(cleared),1) && guest.current()->shownChips(zone,0)==0);
        auto malformed=first;assert(malformed.pile[0][0].push(1));assert(W::encode(malformed).empty());
        auto old=packet;old[3]='\x1e';assert(N::otherProtocol(old) && !W::decodeState(old));
        for(unsigned n=1;n<=10;++n) assert(!W::decodeState(std::string_view(packet).substr(0,packet.size()-n)));
    }
    W::State scattered;scattered.serial=1;
    for(unsigned peer=0;peer<R::SeatCount;++peer)
        for(unsigned i=0;i<R::MaxActions;++i) assert(scattered.pile[i%W::zones][peer].push(i%9+1));
    const auto bytes=W::encode(scattered);
    assert(!bytes.empty() && bytes.size()<=N::maxRouletteStatePacket);
    assert(W::decodeState(bytes)->pile==scattered.pile);
    // A one-layer payload has only four used bits; unused bits must remain zero.
    W::State one;one.serial=1;assert(one.pile[0][0].push(1));
    auto pad=W::encode(one);pad.back()=static_cast<char>(0x81);assert(!W::decodeState(pad));
    std::cout<<"Full-stack wire PASS: 128 chips, both stations, ordered denominations, undo/refund, stale and invalid payloads, "
             <<bytes.size()<<" bytes with all 200 stacks populated.\n";
}
