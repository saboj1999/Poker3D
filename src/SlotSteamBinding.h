#pragma once
#include "PokerSteam.h"
#include "SlotWallet.h"
#include <functional>
namespace Poker3D::Slots {
// Inert until the owning app creates this binding with actual slot placements,
// accepted physical pose and exclusive role gate. Never infer eligibility from
// a packet's machine/seat fields. Destroy before SteamRoom/ledger replacement.
class SteamBinding {
    Net::SteamRoom& transport_;
    Host authority_;
    SharedWallet wallet_;
    Replica replica_;
    std::function<bool(unsigned,unsigned)> permit_;
    std::function<void()> sync_;
    std::function<bool(unsigned)> spinAllowed_;
    std::function<Time()> clock_;
    std::mt19937 rng_{std::random_device{}()};
    std::array<std::array<Serial,machineCount>,peers> sent_{};
    void enroll(unsigned p){if(transport_.peerReady(p)&&!authority_.generation(p))authority_.connect(p);}
    Result consume(unsigned peer,const Intent& i){
        if(!transport_.isHost()||!transport_.peerReady(peer))return Result::Denied;
        sync_();enroll(peer);return authority_.consume(peer,i,clock_(),permit_,
            [&](unsigned p,Serial g){return !spinAllowed_ || spinAllowed_(p)?wallet_.read(p,g):std::nullopt;},
            [&](unsigned p,Serial g,int before,int next){return wallet_.commit(p,g,before,next);},[&]{return draw(rng_);});
    }
public:
    using Permit=std::function<bool(unsigned,unsigned)>;
    using SyncLedger=std::function<void()>;
    using Clock=std::function<Time()>;
    SteamBinding(Net::SteamRoom& r,Phase2::RoomPokerTables& ledger,Permit permit,SyncLedger sync,Clock clock,std::function<bool(unsigned)> spinAllowed={}):transport_(r),wallet_(ledger,authority_),permit_(std::move(permit)),sync_(std::move(sync)),spinAllowed_(std::move(spinAllowed)),clock_(std::move(clock)){
        transport_.setSlotHandlers([this](unsigned peer,const Intent& i){consume(peer,i);},[this](const State& s){replica_.accept(transport_.slot(),s);});
    }
    SteamBinding(const SteamBinding&)=delete;
    SteamBinding& operator=(const SteamBinding&)=delete;
    ~SteamBinding(){transport_.setSlotHandlers({},{});}
    void depart(unsigned p){if(p>=peers||!transport_.isHost())return;const auto g=authority_.generation(p);if(g)authority_.depart(p,g);sent_[p]={};}
    void forceStand(unsigned p){if(p<peers && transport_.isHost())authority_.stand(p);}
    std::optional<unsigned> seat(unsigned p)const{return transport_.isHost()?authority_.seat(p):std::nullopt;}
    std::optional<unsigned> ownSeat()const{
        const auto p=transport_.slot();if(p>=peers)return {};
        if(transport_.isHost())return authority_.seat(p);
        for(unsigned i=0;i<machineCount;++i)if(const auto& s=replica_.view(i);s&&s->occupant==p&&s->ownToken)return i;
        return {};
    }
    const std::optional<State>& view(unsigned machine)const{return replica_.view(machine);}
    bool request(unsigned machine,Action a,unsigned stake=0){if(transport_.slot()>=peers)return false;const auto x=replica_.intent(machine,a,stake);if(!x)return false;return transport_.isHost()?consume(transport_.slot(),*x)==Result::Applied:transport_.sendSlotIntent(*x);}
    // Tick even when menus closed. Walking away, scene transition, or another
    // accepted role automatically releases cabinet, never a committed payout.
    void update(){if(!transport_.isHost())return;sync_();const auto now=clock_();
        for(unsigned p=0;p<peers;++p){if(!transport_.peerReady(p)){depart(p);continue;}enroll(p);if(const auto m=authority_.seat(p);m&&!permit_(p,*m))authority_.stand(p);}
        authority_.update(now);
        for(unsigned p=0;p<peers;++p)if(transport_.peerReady(p))for(unsigned m=0;m<machineCount;++m){
            const auto s=authority_.snapshot(p,m,now);if(!s||sent_[p][m]==s->revision)continue;
            const auto okay=p==0?replica_.accept(p,*s):transport_.sendSlotState(p,*s);
            if(okay)sent_[p][m]=s->revision;
        }
    }
};
}
