#pragma once
#include "BubbleSolo.h"
#include "CasinoTableIntentGate.h"
#include "RoomPokerTables.h"
#include <utility>

namespace Poker3D::BubbleRoom {
using CasinoTable::Serial;
using CasinoTable::SeatToken;
using CrapsRound::Status;
using CrapsRound::Version;
using CrapsRound::Dice;
using CrapsSolo::Bet;
using CrapsSolo::Report;
using BubbleSolo::Phase;
using BubbleSolo::Tick;
inline constexpr unsigned seats=CrapsRound::seats,noStand=seats;
enum class Action:std::uint8_t { Claim=1,Leave,Place,Undo,Remove,Shoot };
struct Intent {
    Version version{};
    Serial sequence{};
    SeatToken token{};
    Action action{};
    unsigned stand=noStand;
    Bet bet=Bet::Pass;
    std::uint32_t amount{};
};
inline constexpr bool validIntent(const Intent& x){
    if(!x.version.round||!x.version.revision||!x.sequence||!x.token.peerGeneration||x.stand>=seats)return false;
    if(x.action==Action::Claim)return !x.token.seatGeneration&&!x.amount&&x.bet==Bet::Pass;
    if(!x.token)return false;
    if(x.action==Action::Place)return CrapsSolo::valid(x.bet)&&CrapsRound::validAmount(x.amount);
    if(x.action==Action::Remove)return CrapsSolo::valid(x.bet)&&!x.amount;
    return !x.amount&&x.bet==Bet::Pass&&(x.action==Action::Leave||x.action==Action::Undo||x.action==Action::Shoot);
}
struct OwnState {
    unsigned recipient{},stand=noStand;
    SeatToken token{};
    Serial acknowledged{};
    Status receipt=Status::Unavailable;
    Version version{};
    BubbleSolo::PublicView display{};
    std::array<unsigned,seats> occupants{noStand,noStand,noStand,noStand};
    std::array<std::uint32_t,CrapsSolo::betCount> ownBets{};
    std::array<std::uint32_t,6> ownTravel{};
    std::optional<Report> ownLast;
    std::optional<std::uint32_t> balance;
    Serial lastResultRound{};
};
class Host {
    struct Peer {
        SeatToken token{};unsigned stand=noStand;Serial ack{};
        Status receipt=Status::Unavailable;
        CrapsSolo::Rules rules;std::optional<Report> last;Serial lastRound{};
    };
    Phase2::RoomPokerTables& wallet_;
    CasinoTable::PeerSessions sessions_;
    std::array<Peer,seats> peers_{};
    Serial nextSeat_{};
    Serial seatCeiling_=UINT64_MAX;
    Version version_{};
    Phase phase_=Phase::Waiting;
    Tick now_{},until_{};
    unsigned point_{};
    std::optional<unsigned> shooterSlot_;
    std::optional<Dice> settled_;
    BubbleSolo::LineEvent line_{};
    bool freePoint_{};
    bool set(Phase phase,Tick duration=0){
        if(version_.revision==UINT64_MAX||duration>UINT64_MAX-now_)return false;
        ++version_.revision;phase_=phase;until_=now_+duration;return true;
    }
    bool any()const{return std::any_of(peers_.begin(),peers_.end(),[](const Peer& p){return p.rules.hasWagers();});}
    bool present()const{return std::any_of(peers_.begin(),peers_.end(),[](const Peer& p){return p.stand!=noStand;});}
    bool qualifying(unsigned p)const{return peers_[p].rules.amount(Bet::Pass)||peers_[p].rules.amount(Bet::DontPass);}
    void release(unsigned p){peers_[p].stand=noStand;peers_[p].token={};++version_.revision;}
    void rollStart(){
        shooterSlot_.reset();settled_.reset();line_={};
        set(Phase::Rolling,BubbleSolo::rollingMs);
    }
    template<class Other>
    std::optional<CrapsRound::Ledger> snapshot(unsigned p,bool eligible,Other&& other)const {
        const auto w=wallet_.cashierState(static_cast<int>(p));
        if(!w||w->chips<0)return {};
        CrapsRound::Ledger result{};
        result[0]={1,static_cast<std::uint32_t>(w->chips),other(p),eligible};return result;
    }
    bool commit(unsigned p,std::uint32_t previous,std::uint32_t desired){
        if(desired>CrapsRound::chipLimit)return false;
        const auto cash=wallet_.cashierState(static_cast<int>(p));
        if(!cash||cash->chips!=static_cast<int>(previous))return false;
        std::array<std::optional<int>,seats> updates{};if(desired!=previous)updates[p]=static_cast<int>(desired);
        return wallet_.commitRouletteBalances(updates);
    }
public:
    explicit Host(Phase2::RoomPokerTables& wallet,Serial namespaceSeed=0,Serial namespaceCeiling=UINT64_MAX)
      :wallet_(wallet),sessions_(namespaceSeed,namespaceCeiling),nextSeat_(namespaceSeed),seatCeiling_(namespaceCeiling){}
    Serial connect(unsigned p){
        if(sessions_.generation(p))return 0;
        const auto g=sessions_.begin(p);
        if(g){peers_[p]={};peers_[p].rules=CrapsSolo::Rules::joinSharedPoint(point_);}
        return g;
    }
    Serial generation(unsigned p)const{return sessions_.generation(p);}
    Version version()const{return version_;}
    std::optional<unsigned> stand(unsigned p)const{if(p>=seats||peers_[p].stand==noStand)return {};return peers_[p].stand;}
    std::uint64_t reservedGross(unsigned p)const{return p<seats?peers_[p].rules.reservedGross(0):0;}
    bool busy(unsigned p)const{return p<seats&&(peers_[p].stand!=noStand||reservedGross(p));}
    void forceLeave(unsigned p){if(p<seats&&peers_[p].stand!=noStand)release(p);}
    // Call only immediately before the genuine disconnect discards its wallet.
    bool departResetSession(unsigned p,Serial generation){
        if(!sessions_.active(p,generation))return false;
        forceLeave(p);peers_[p]={};peers_[p].rules=CrapsSolo::Rules::joinSharedPoint(point_);
        return sessions_.depart(p,generation);
    }
    template<class Permit,class Other>
    Status consume(unsigned p,const Intent& x,Tick now,Permit&& permit,Other&& other){
        if(!validIntent(x)||!sessions_.active(p,x.token.peerGeneration))return Status::Invalid;
        auto& peer=peers_[p];
        if(x.sequence<=peer.ack)return Status::Stale;
        peer.ack=x.sequence;
        const auto apply=[&]()->Status{
            if(now<now_||x.version.round!=version_.round||x.version.revision>version_.revision)return Status::Stale;
            // Leave is always permitted even after the physical approach has become invalid.
            if(x.action==Action::Leave){
                if(peer.stand!=x.stand||peer.token!=x.token)return Status::Invalid;
                release(p);return Status::Applied;
            }
            if(!permit(p,x.stand)||wallet_.activeTable(p))return Status::Unavailable;
            if(x.action==Action::Claim){
                if(peer.stand!=noStand||std::any_of(peers_.begin(),peers_.end(),[&](const Peer& q){return q.stand==x.stand;})
                   ||nextSeat_>=seatCeiling_||!wallet_.cashierState(static_cast<int>(p)))return Status::Unavailable;
                peer.stand=x.stand;peer.token={x.token.peerGeneration,++nextSeat_};++version_.revision;
                return Status::Applied;
            }
            if(peer.stand!=x.stand||peer.token!=x.token)return Status::Invalid;
            if(x.action==Action::Shoot&&phase_==Phase::Shooter&&shooterSlot_==p&&now<until_){
                now_=now;rollStart();return Status::Applied;
            }
            if(phase_!=Phase::Waiting&&(phase_!=Phase::Betting||now>=until_))return Status::Locked;
            if(x.action==Action::Shoot){
                if(phase_!=Phase::Waiting||!point_||any())return Status::Unavailable;
                now_=now;freePoint_=true;settled_.reset();line_={};set(Phase::Betting,BubbleSolo::bettingMs);return Status::Applied;
            }
            auto ledger=snapshot(p,true,other);if(!ledger)return Status::Unavailable;
            const auto balance=(*ledger)[0].chips;
            auto next=peer.rules;const auto v=next.version();
            Status result=Status::Invalid;
            if(x.action==Action::Place)result=next.placeBet(v,0,1,x.bet,x.amount,*ledger);
            else if(x.action==Action::Undo)result=next.undo(v,0,1,*ledger);
            else if(x.action==Action::Remove)result=next.takeDown(v,x.bet,*ledger);
            if(result!=Status::Applied)return result;
            if(!commit(p,balance,(*ledger)[0].chips))return Status::Unavailable;
            peer.rules=std::move(next);++version_.revision;
            now_=now;
            if(phase_==Phase::Waiting&&any()){settled_.reset();line_={};set(Phase::Betting,BubbleSolo::bettingMs);}
            else if(phase_==Phase::Betting&&!any()&&!freePoint_)set(Phase::Waiting);
            return Status::Applied;
        };
        return peer.receipt=apply();
    }
    template<class Permit,class Other,class HostDraw>
    bool tick(Tick now,Permit&& permit,Other&& other,HostDraw&& draw){
        if(now<now_||now>UINT64_MAX-BubbleSolo::bettingMs)return false;
        now_=now;
        for(unsigned p=0;p<seats;++p)
            if(peers_[p].stand!=noStand&&(!permit(p,peers_[p].stand)||wallet_.activeTable(p)))release(p);
        if(phase_==Phase::Waiting&&any()&&present()){set(Phase::Betting,BubbleSolo::bettingMs);return true;}
        if(phase_==Phase::Shooter&&(!shooterSlot_||peers_[*shooterSlot_].stand==noStand)){rollStart();return true;}
        if(now_<until_)return true;
        if(phase_==Phase::Betting){
            if(!any()&&!freePoint_){set(Phase::Waiting);return true;}
            unsigned minStand=noStand;
            for(unsigned p=0;p<seats;++p)
                if(peers_[p].stand<minStand&&qualifying(p)){minStand=peers_[p].stand;shooterSlot_=p;}
            if(shooterSlot_)set(Phase::Shooter,BubbleSolo::shooterMs);else rollStart();
        }else if(phase_==Phase::Shooter)rollStart();
        else if(phase_==Phase::Rolling){
            const auto dice=draw();
            const auto decision=CrapsRound::decide(point_,dice);
            if(!decision||version_.round==UINT64_MAX){set(Phase::Fault);return false;}
            auto pending=peers_;
            std::array<std::optional<int>,seats> updates{};
            for(unsigned p=0;p<seats;++p){
                if(!generation(p))continue;
                auto ledger=snapshot(p,false,other);
                if(!ledger){set(Phase::Fault);return false;}
                const auto initial=(*ledger)[0].chips;
                if(pending[p].rules.hostSharedRoll(pending[p].rules.version(),dice,*ledger)!=Status::Applied){
                    set(Phase::Fault);return false;
                }
                if(initial!=(*ledger)[0].chips)updates[p]=static_cast<int>((*ledger)[0].chips);
                if(peers_[p].rules.hasWagers()){
                    pending[p].last=pending[p].rules.report();
                    pending[p].lastRound=version_.round;
                }
            }
            if(!wallet_.commitRouletteBalances(updates)){set(Phase::Fault);return false;}
            peers_=std::move(pending);settled_=dice;line_=BubbleSolo::lineEvent(point_,dice);
            point_=decision->point;freePoint_=false;++version_.round;set(Phase::Result,BubbleSolo::resultMs);
        }else if(phase_==Phase::Result){
            settled_.reset();line_={};
            if(any()&&present())set(Phase::Betting,BubbleSolo::bettingMs);else set(Phase::Waiting);
        }
        return phase_!=Phase::Fault;
    }
    std::optional<OwnState> own(unsigned p)const{
        const auto gen=generation(p);if(!gen)return {};
        const auto& peer=peers_[p];OwnState result{};
        result.recipient=p;result.stand=peer.stand;result.token={gen,peer.token.seatGeneration};
        result.acknowledged=peer.ack;result.receipt=peer.receipt;result.version=version_;
        result.display={phase_,point_,shooterSlot_?std::optional<unsigned>(peers_[*shooterSlot_].stand):std::nullopt,
            until_>now_?static_cast<unsigned>((until_-now_+999)/1000):0,settled_,line_,version_.revision};
        if(result.display.shooter==noStand)result.display.shooter.reset();
        for(unsigned i=0;i<seats;++i)if(peers_[i].stand<seats)result.occupants[peers_[i].stand]=i;
        for(unsigned i=0;i<result.ownBets.size();++i)result.ownBets[i]=peer.rules.amount(static_cast<Bet>(i));
        for(unsigned i=0;i<result.ownTravel.size();++i)result.ownTravel[i]=peer.rules.come(CrapsSolo::numbers[i]);
        result.ownLast=peer.last;result.lastResultRound=peer.lastRound;
        if(const auto cash=wallet_.cashierState(static_cast<int>(p));cash&&cash->chips>=0)
            result.balance=static_cast<std::uint32_t>(cash->chips);
        return result;
    }
};
}
