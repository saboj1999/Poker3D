#pragma once
#include "CasinoTableSteamRoom.h"
namespace Poker3D::CasinoRoom {
// Additional stage of existing --steam-check. Handles are in-process socket
// pairs only, with existing authenticated host receive and reliable state send.
inline bool checkCardTableLoopback(Net::SteamRoom& room, ISteamNetworkingSockets& sockets,
    const std::array<HSteamNetConnection,Net::capacity>& links) {
    Phase2::RoomPokerTables ledger(2);
    Phase2::RoomPokerTables::SeatMap seats{};
    ledger.sync({true,true,true,true},seats);
    Host host(ledger);
    std::array<Replica,Net::capacity> clients{};
    std::optional<CG::Result> result;
    Time time=5;
    const auto admit=[](unsigned p,CG::Key,unsigned c){return p>0 && p<Net::capacity && c<4;};
    room.setCasinoTableHandlers([&](unsigned slot,const CW::Intent& i) {
        result=host.consume(slot,i,time,admit);
    },{});
    struct Detach {Net::SteamRoom& room; ~Detach(){room.setCasinoTableHandlers({},{});}} detach{room};
    for(unsigned p=1;p<Net::capacity;++p) if(!host.connect(p)) return false;
    const auto pump=[&]{room.tick(.05f,{0,0,2,0,0,0,true});};
    const auto mirror=[&](unsigned p,CG::Key key) {
        const auto expected=host.snapshot(p,key,time);
        if(!expected || !room.sendCasinoTableState(p,*expected)) return false;
        for(unsigned n=0;n<60;++n) {
            pump();
            SteamNetworkingMessage_t* entries[16]{};
            const int count=sockets.ReceiveMessagesOnConnection(links[p],entries,16);
            bool matched=false;
            for(int k=0;k<count;++k) {
                auto* msg=entries[k];
                const auto view=CW::decodeState({static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize)});
                if(view && view==expected) {
                    clients[p].accept(p,*view);
                    matched=true;
                }
                msg->Release();
            }
            if(matched) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    };
    const auto send=[&](unsigned p,CG::Key key,CW::Action a,unsigned choice=0,unsigned chips=0) {
        if(!mirror(p,key)) return false;
        const auto i=clients[p].intent(key,a,choice,chips);
        if(!i) return false;
        const auto wire=CW::encodeIntent(*i);
        result.reset();
        if(sockets.SendMessageToConnection(links[p],wire.data(),static_cast<uint32_t>(wire.size()),
            k_nSteamNetworkingSend_ReliableNoNagle,nullptr)!=k_EResultOK) return false;
        for(unsigned n=0;n<60 && !result;++n) {
            pump();
            if(!result) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return result==CG::Result::Accepted;
    };
    const auto chips=[&](unsigned s){return ledger.cashierState(static_cast<int>(s))->chips;};
    const auto baccarat=[] {
        Baccarat::Deal d{};
        d.player.add({8,0});d.player.add({10,0});d.banker.add({7,0});d.banker.add({10,1});
        d.winner=Baccarat::Choice::Player;return d;
    };
    auto deck=BJ::Rules::shuffled(31);
    auto out=deck.begin();
    for(Card card:std::array<Card,6>{{{8,0},{10,0},{8,1},{7,0},{13,0},{9,0}}}) {
        const auto hit=std::find(out,deck.end(),card);
        if(hit==deck.end()) return false;
        std::iter_swap(out++,hit);
    }
    const auto blackjack=[&]{return deck;};
    if(!send(1,baccaratKey,CW::Action::Claim,1) || !send(1,baccaratKey,CW::Action::Bet,0,20) ||
       chips(1)!=Phase2::initialStack-20 || !send(1,baccaratKey,CW::Action::Leave) || host.occupancy(1) ||
       !send(2,blackjackKey,CW::Action::Claim,0) || !send(2,blackjackKey,CW::Action::Bet,0,10)) return false;
    time+=15001; host.update(time,baccarat,blackjack);
    time+=blackjackRevealLeadMs;host.update(time,baccarat,blackjack);
    if(chips(1)!=Phase2::initialStack+20 || !mirror(1,baccaratKey) ||
       clients[1].view(baccaratKey)->ownReturns[0]!=40 ||
       !send(2,blackjackKey,CW::Action::Split) || !mirror(2,blackjackKey) ||
       clients[2].view(blackjackKey)->turn ||
       clients[2].view(blackjackKey)->revealedDealerTail.size || !mirror(3,blackjackKey) ||
       clients[3].view(blackjackKey)->activeHand!=CW::noActiveHand) return false;
    time+=blackjackRevealLeadMs;host.update(time,baccarat,blackjack);
    if(!mirror(2,blackjackKey) || clients[2].view(blackjackKey)->activeHand!=0 ||
       !send(2,blackjackKey,CW::Action::StandHand)) return false;
    time+=blackjackRevealLeadMs;host.update(time,baccarat,blackjack);
    if(!mirror(2,blackjackKey) || clients[2].view(blackjackKey)->activeHand!=1 ||
       !send(2,blackjackKey,CW::Action::StandHand) || !mirror(2,blackjackKey) ||
       clients[2].view(blackjackKey)->phase!=CW::Phase::Resolved ||
       !clients[2].view(blackjackKey)->revealedDealerTail.size) return false;
    return chips(1)==Phase2::initialStack+20;
}
}
