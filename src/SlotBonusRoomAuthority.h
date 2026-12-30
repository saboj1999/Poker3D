#pragma once
#include "SlotBonusHost.h"
#include "RoomPokerTables.h"

namespace Poker3D::Slots::Bonus {
// Optional authority bridge to the real shared room chip ledger. The caller
// must reserve all other wallet consumers while held() and defer teardown
// until depart() returns true. No game or network route activates this yet.
class RoomAuthority {
    struct Peer {Session session{};std::optional<unsigned> machine;bool departing{};};
    struct Liability {Identity owner{};Serial tx{};int reserve{};};
    Phase2::RoomPokerTables& room_;
    std::array<Peer,peers> peers_{};
    std::map<Identity,Liability> pending_;
    std::map<Identity,std::pair<Serial,int>> completed_;
    std::function<bool(unsigned,unsigned)> permit_;
    Time clock_{};
    bool time(Time now){if(now<clock_)return false;clock_=now;return true;}
    Host host_;
    std::optional<unsigned> find(Identity owner)const {
        for(unsigned p=0;p<peers;++p)if(peers_[p].session.authenticated&&peers_[p].session.identity==owner)return p;
        return {};
    }
    std::optional<int> read(Identity id)const {
        auto p=find(id);if(!p||peers_[*p].departing||!room_.recoveryStanding(*p))return {};
        auto state=room_.cashierState(*p);return state?std::optional<int>(state->chips):std::nullopt;
    }
    bool begin(Identity id,Serial tx,int expected,int stake,int gross,int reserve,bool pending){
        auto p=find(id);if(!p||!tx||stake<=0||gross<0||reserve<0||read(id)!=expected||pending_.contains(id)||
           (completed_.contains(id)&&completed_.at(id).first>=tx)||pending!=(reserve>0)||(pending&&gross)||expected<stake)return false;
        const auto next=std::int64_t(expected)-stake+gross;
        if(next<0||next+reserve>cap||!room_.setRouletteChips(*p,int(next)))return false;
        if(pending)pending_.emplace(id,Liability{id,tx,reserve});else completed_[id]={tx,gross};
        return true;
    }
    bool finish(Identity id,Serial tx,int gross){
        if(auto done=completed_.find(id);done!=completed_.end()&&done->second.first==tx)return done->second.second==gross;
        auto p=find(id);auto it=pending_.find(id);
        if(!p||it==pending_.end()||it->second.tx!=tx||gross<0||gross>it->second.reserve)return false;
        const auto state=room_.cashierState(*p);
        if(!state||!room_.recoveryStanding(*p)||std::int64_t(state->chips)+gross>cap||
           !room_.setRouletteChips(*p,state->chips+gross))return false;
        completed_[id]={tx,gross};pending_.erase(it);return true;
    }
    void reconcile(Time now){
        for(auto& p:peers_)if(p.session.authenticated&&p.machine&&!p.departing){
            auto current=host_.snapshot(p.session,*p.machine,now);
            if(!current||!current->own)p.machine.reset();
        }
    }
public:
    RoomAuthority(Phase2::RoomPokerTables& room,std::function<bool(unsigned,unsigned)> permit,std::uint32_t seed=std::random_device{}())
        :room_(room),permit_(std::move(permit)),host_({
            [this](Identity id){return read(id);},
            [this](Identity id,Serial tx,int before,int stake,int gross,int reserve,bool pending){return begin(id,tx,before,stake,gross,reserve,pending);},
            [this](Identity id,Serial tx,int gross){return finish(id,tx,gross);}},
            [this](Session s,unsigned m){auto p=find(s.identity);return p&&peers_[*p].session==s&&!peers_[*p].departing&&permit_(*p,m);},seed){}
    bool attach(unsigned p,Identity id,Serial generation){
        if(p>=peers||!id||!generation||peers_[p].session.authenticated||find(id)||pending_.contains(id)||!room_.recoveryStanding(p))return false;
        Session s{id,generation,true};if(!host_.connect(s))return false;peers_[p]={s,{}};return true;
    }
    Serial generation(unsigned p)const{return p<peers?peers_[p].session.generation:0;}
    std::optional<unsigned> seat(unsigned p)const{return p<peers?peers_[p].machine:std::nullopt;}
    bool held(unsigned p)const{return p<peers&&peers_[p].session.authenticated&&(peers_[p].machine||pending_.contains(peers_[p].session.identity));}
    bool pending(unsigned p)const{return p<peers&&pending_.contains(peers_[p].session.identity);}
    bool depart(unsigned p,Serial generation,Time now){
        if(p>=peers||!peers_[p].session.authenticated||generation!=peers_[p].session.generation||!time(now))return false;
        auto& x=peers_[p];if(!x.departing){host_.disconnect(x.session,now);x.departing=true;}
        host_.update(now);
        if(pending_.contains(x.session.identity))return false;
        x={};return true;
    }
    bool stand(unsigned p,Time now){if(p>=peers||!peers_[p].session.authenticated||peers_[p].departing||!time(now))return false;
        const bool ok=host_.stand(peers_[p].session,now);reconcile(now);return ok;}
    template<class Draw> Status consume(unsigned p,Serial generation,Intent i,Time now,Draw&& draw){
        if(p>=peers||!peers_[p].session.authenticated||peers_[p].departing||generation!=peers_[p].session.generation||!time(now))return Status::Denied;
        auto& state=peers_[p];const auto result=host_.consume(state.session,i,now,std::forward<Draw>(draw));
        if(i.action==Action::Claim&&result==Status::Applied)state.machine=i.machine;
        reconcile(now);return result;
    }
    void update(Time now){if(time(now)){host_.update(now);reconcile(now);}}
    std::optional<View> view(unsigned p,unsigned machine,Time now){
        if(p>=peers||!peers_[p].session.authenticated||peers_[p].departing||!time(now))return {};
        return host_.snapshot(peers_[p].session,machine,now);
    }
};
}
