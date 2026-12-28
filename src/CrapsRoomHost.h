#pragma once
#include "CrapsRound.h"
#include "CasinoTableIntentGate.h"
#include "RoomPokerTables.h"
#include <random>

namespace Poker3D::CrapsRoom {
using namespace CrapsRound;
using CasinoTable::Serial;
using CasinoTable::SeatToken;
inline constexpr unsigned noStand=seats;
enum class Action : std::uint8_t { Claim=1,Leave,Place,Undo,Roll };
struct Intent {
    Version version{};
    Serial sequence{};
    SeatToken token{};
    Action action{};
    unsigned stand=noStand;
    Side side=Side::Pass;
    std::uint32_t amount{};
};
inline constexpr bool validIntent(const Intent& i){
    if(!i.version.round||!i.version.revision||!i.sequence||!i.token.peerGeneration||i.stand>=seats)return false;
    if(i.action==Action::Claim)return !i.token.seatGeneration&&!i.amount&&i.side==Side::Pass;
    if(!i.token)return false;
    if(i.action==Action::Place)return validSide(i.side)&&validAmount(i.amount);
    return (i.action==Action::Leave||i.action==Action::Undo||i.action==Action::Roll)&&!i.amount&&i.side==Side::Pass;
}
// Actual app must calculate these using accepted room pose, current ground
// floor approach and mutually exclusive poker/card/chess/roulette/slot role.
// Roll is authorized only for the host-selected shooter, not the client.
struct Admission { bool eligible{},shooter{}; };
struct OwnState {
    unsigned recipient{},stand=noStand;
    SeatToken token{};
    Serial acknowledged{};
    Status receipt{Status::Unavailable};
    Version version{};
    unsigned point{},claimedCount{};
    Dice dice{};
    Stake own{};
    std::optional<Payout> ownLast{};
    std::optional<std::uint32_t> balance{};
    std::uint64_t lastResultRound{};
    bool lastCancelled{};
};
inline Dice draw(std::mt19937& hostRandom){
    std::uniform_int_distribution<unsigned> d(1,6);
    return {static_cast<std::uint8_t>(d(hostRandom)),static_cast<std::uint8_t>(d(hostRandom))};
}
class Host {
    struct Peer {SeatToken token{};unsigned stand=noStand;Serial ack{};Status receipt{Status::Unavailable};};
    Phase2::RoomPokerTables& ledger_;
    CasinoTable::PeerSessions sessions_;
    std::array<Peer,seats> peers_{};
    Round round_;
    Serial nextStand_{};
    bool occupied(unsigned stand)const{
        return std::any_of(peers_.begin(),peers_.end(),[&](const Peer& p){return p.stand==stand;});
    }
    void release(unsigned p){peers_[p].stand=noStand;peers_[p].token={};}
    template<class OtherGross>
    Ledger read(unsigned actor,bool actorEligible,OtherGross&& other)const{
        Ledger snapshot{};
        for(unsigned p=0;p<seats;++p){
            const auto generation=sessions_.generation(p);
            const auto cash=ledger_.cashierState(static_cast<int>(p));
            if(!generation||!cash||cash->chips<0)continue;
            snapshot[p]={generation,static_cast<std::uint32_t>(cash->chips),other(p),
                         p==actor&&actorEligible&&!ledger_.activeTable(p)};
        }
        return snapshot;
    }
    bool commit(Round&& candidate,const Ledger& before,const Ledger& after){
        std::array<std::optional<int>,seats> updates{};
        for(unsigned p=0;p<seats;++p)if(before[p].chips!=after[p].chips){
            const auto cash=ledger_.cashierState(static_cast<int>(p));
            if(!cash||cash->chips<0||static_cast<unsigned>(cash->chips)!=before[p].chips||
               !sessions_.active(p,before[p].generation)||after[p].generation!=before[p].generation||
               after[p].chips>chipLimit)return false;
            updates[p]=static_cast<int>(after[p].chips);
        }
        if(!ledger_.commitRouletteBalances(updates))return false;
        round_=std::move(candidate);return true;
    }
public:
    explicit Host(Phase2::RoomPokerTables& ledger):ledger_(ledger){}
    Host(const Host&)=delete;Host& operator=(const Host&)=delete;
    Serial connect(unsigned p){
        const auto generation=sessions_.begin(p);
        if(generation)peers_[p]={};
        return generation;
    }
    Serial generation(unsigned p)const{return sessions_.generation(p);}
    bool busy(unsigned p)const{return p<seats&&(peers_[p].stand!=noStand||round_.reservedGross(p)!=0);}
    std::uint64_t reservedGross(unsigned p)const{return round_.reservedGross(p);}
    Version version()const{return round_.version();}
    void forceLeave(unsigned p){if(p<seats)release(p);} // preserve escrow
    // Call within verified transport departure callback BEFORE slot reset.
    // Existing RoomPokerTables then discards the whole disconnected session
    // wallet. Never call on a walking, temporarily absent, or seated player.
    bool departResetSession(unsigned p,Serial generation){
        if(!sessions_.active(p,generation))return false;
        if(round_.hostRetireResetSession(round_.version(),p,generation)!=Status::Applied)return false;
        peers_[p]={};return sessions_.depart(p,generation);
    }
    template<class Permit,class OtherGross,class Draw>
    Status consume(unsigned actor,const Intent& i,Permit&& permit,OtherGross&& other,Draw&& hostDraw){
        if(!validIntent(i)||!sessions_.active(actor,i.token.peerGeneration))return Status::Invalid;
        auto& p=peers_[actor];
        if(i.sequence<=p.ack)return Status::Stale;
        p.ack=i.sequence; // acknowledged even when valid command denied
        const auto apply=[&]()->Status{
            if(i.version!=round_.version())return Status::Stale;
            if(i.action==Action::Claim){
                if(p.stand!=noStand||occupied(i.stand)||nextStand_==std::numeric_limits<Serial>::max()||
                   ledger_.activeTable(actor)||!permit(actor,i.stand).eligible)return Status::Unavailable;
                if(!ledger_.cashierState(static_cast<int>(actor)))return Status::Unavailable;
                p.stand=i.stand;p.token={i.token.peerGeneration,++nextStand_};return Status::Applied;
            }
            if(p.stand!=i.stand||p.token!=i.token)return Status::Invalid;
            if(i.action==Action::Leave){release(actor);return Status::Applied;}
            const auto gate=permit(actor,i.stand);
            if(!gate.eligible||ledger_.activeTable(actor))return Status::Unavailable;
            const auto before=read(actor,true,other);
            const auto& w=before[actor];
            if(w.generation!=i.token.peerGeneration)return Status::Unavailable;
            auto after=before;auto candidate=round_;
            Status result=Status::Invalid;
            switch(i.action){
                case Action::Place:result=candidate.place(i.version,actor,w.generation,i.side,i.amount,after);break;
                case Action::Undo:result=candidate.undo(i.version,actor,w.generation,after);break;
                case Action::Roll:
                    if(!gate.shooter)return Status::Unavailable;
                    if(!candidate.hasWagers())return Status::Empty;
                    result=candidate.hostRoll(i.version,hostDraw(),after);break;
                default:return Status::Invalid;
            }
            if(result!=Status::Applied)return result;
            return commit(std::move(candidate),before,after)?Status::Applied:Status::Unavailable;
        };
        return p.receipt=apply();
    }
    template<class OtherGross>
    Status cancel(OtherGross&& other){
        const auto before=read(seats,false,other);
        auto after=before;auto candidate=round_;
        const auto status=candidate.hostCancel(candidate.version(),after);
        if(status!=Status::Applied)return status;
        return commit(std::move(candidate),before,after)?Status::Applied:Status::Unavailable;
    }
    std::optional<OwnState> own(unsigned p)const{
        const auto g=sessions_.generation(p);if(!g)return {};
        const auto& peer=peers_[p];const auto& last=round_.lastResult();
        OwnState state{p,peer.stand,{g,peer.token.seatGeneration},peer.ack,peer.receipt,round_.version(),round_.point(),
            static_cast<unsigned>(std::count_if(peers_.begin(),peers_.end(),[](const Peer& x){return x.stand!=noStand;})),
            round_.lastDice(),*round_.stake(p),{},{},last.round,last.cancelled};
        if(last.payouts[p].generation==g)state.ownLast=last.payouts[p];
        if(const auto cash=ledger_.cashierState(static_cast<int>(p));cash&&cash->chips>=0)state.balance=static_cast<std::uint32_t>(cash->chips);
        return state;
    }
};
}
