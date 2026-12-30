#pragma once
#include "PokerSteam.h"
#include "SlotBonusRoomAuthority.h"
namespace Poker3D::Slots::Bonus {
// Production adapter for the matching successor executable. Legacy slots
// remain available in offline mode and their 32/33 codec is unchanged.
class SteamBinding {
    Net::SteamRoom& room_;
    std::function<bool(unsigned,unsigned)> permit_;
    std::function<void()> sync_;
    std::function<Time()> clock_;
    std::function<bool(unsigned)> allowed_;
    std::function<Identity(unsigned)> identity_;
    RoomAuthority authority_;
    Serial nextGeneration_{},generation_{},sequence_{};
    std::mt19937 rng_{std::random_device{}()};
    std::function<Reels()> testDraw_;
    std::array<std::array<Serial,machineCount>,peers> sent_{};
    std::array<std::optional<View>,machineCount> details_{};
    std::array<Time,machineCount> receivedAt_{};
    std::array<std::optional<Slots::State>,machineCount> views_{};
    bool enroll(unsigned p){
        if(!room_.isHost()||!room_.peerReady(p))return false;
        if(authority_.generation(p))return true;
        const auto account=identity_?identity_(p):room_.authenticatedPeer(p);
        if(!account||nextGeneration_==UINT64_MAX)return false;
        return authority_.attach(p,account,++nextGeneration_);
    }
    bool accept(const Wire::State& packet){
        if(packet.recipient!=room_.slot()||!packet.generation||(generation_&&generation_!=packet.generation))return false;
        const auto& v=packet.value;if(v.machine>=machineCount)return false;
        auto& old=details_[v.machine];if(old&&v.revision<=old->revision)return false;
        generation_=packet.generation;old=v;receivedAt_[v.machine]=clock_();
        // Projection is for the existing cabinet/modal only, not a legacy wire
        // State. Bonus choices are separate private details. No fake result.
        Slots::State s;s.machine=std::uint16_t(v.machine);s.round=v.round;s.revision=v.revision;s.recipient=std::uint8_t(packet.recipient);
        s.occupant=std::uint8_t(v.own?packet.recipient:v.occupied?(packet.recipient==0?1:0):noPeer);
        s.ownToken={packet.generation,v.own?v.seat:0};
        s.phase=v.phase==Phase::Idle?Slots::Phase::Idle:v.phase==Phase::Spinning?Slots::Phase::Spinning:Slots::Phase::Result;
        s.ms=std::uint16_t(std::min<Time>(v.remaining,v.phase==Phase::Spinning?spinMs:resultMs));
        s.hasResult=v.phase==Phase::Result;if(v.revealed)s.reels=v.reels;
        if(s.hasResult){s.stake=std::uint16_t(v.stake);s.gross=v.gross;}
        views_[v.machine]=s;return true;
    }
    Status consume(unsigned p,const Wire::Request& request){
        if(!room_.isHost()||!room_.peerReady(p))return Status::Denied;
        sync_();if(!enroll(p)||request.generation!=authority_.generation(p))return Status::Denied;
        if(request.value.action==Action::Spin&&allowed_&&!allowed_(p))return Status::Denied;
        return authority_.consume(p,request.generation,request.value,clock_(),[&]{return testDraw_?testDraw_():draw(rng_);});
    }
    bool submit(unsigned machine,Action action,unsigned value=0){
        if(machine>=machineCount||room_.slot()>=peers||!generation_||!details_[machine]||sequence_==UINT64_MAX)return false;
        const auto& v=*details_[machine];Wire::Request request{generation_,{machine,v.round,action==Action::Claim?0:v.seat,++sequence_,action,value,action==Action::Choose?v.revision:0}};
        if(!Wire::valid(request))return false;
        return room_.isHost()?consume(room_.slot(),request)==Status::Applied:room_.sendTableIntent(Wire::encode(request));
    }
public:
    SteamBinding(Net::SteamRoom& room,Phase2::RoomPokerTables& ledger,std::function<bool(unsigned,unsigned)> permit,std::function<void()> sync,
        std::function<Time()> clock,std::function<bool(unsigned)> allowed={},std::function<Identity(unsigned)> fixtureIdentity={},std::function<Reels()> fixtureDraw={})
        :room_(room),permit_(std::move(permit)),sync_(std::move(sync)),clock_(std::move(clock)),allowed_(std::move(allowed)),
         identity_(std::move(fixtureIdentity)),authority_(ledger,[this](unsigned p,unsigned m){return permit_(p,m);}),testDraw_(std::move(fixtureDraw)){
        room_.setSlotBonusHandlers([this](unsigned p,const Wire::Request& r){(void)consume(p,r);},
            [this](std::string_view bytes){if(auto x=Wire::decodeState(bytes,room_.slot(),generation_))accept(*x);});
        room_.setBeforePeerDeparture([this](unsigned p){
            const auto g=authority_.generation(p);
            if(g&&!authority_.depart(p,g,clock_()))return false;
            sent_[p]={};return true;
        });
    }
    ~SteamBinding(){room_.setSlotBonusHandlers({},{});room_.setBeforePeerDeparture({});}
    SteamBinding(const SteamBinding&)=delete;SteamBinding& operator=(const SteamBinding&)=delete;
    void depart(unsigned p){if(p<peers&&room_.isHost()&&!authority_.generation(p))sent_[p]={};}
    void forceStand(unsigned p){if(room_.isHost())authority_.stand(p,clock_());}
    std::optional<unsigned> seat(unsigned p)const{return room_.isHost()?authority_.seat(p):std::nullopt;}
    std::optional<unsigned> ownSeat()const{
        if(room_.isHost())return authority_.seat(room_.slot());
        for(unsigned i=0;i<machineCount;++i)if(details_[i]&&details_[i]->own)return i;
        return {};
    }
    const std::optional<Slots::State>& view(unsigned machine)const{return views_.at(machine);}
    std::optional<View> bonusView(unsigned machine)const{auto v=details_.at(machine);if(v)v->remaining=std::max<Time>(0,v->remaining-std::max<Time>(0,clock_()-receivedAt_[machine]));return v;}
    bool request(unsigned m,Slots::Action a,unsigned stake=0){
        switch(a){case Slots::Action::Claim:return submit(m,Action::Claim);case Slots::Action::Spin:return submit(m,Action::Spin,stake);case Slots::Action::Leave:return submit(m,Action::Leave);}
        return false;
    }
    bool choose(unsigned m,unsigned option){return submit(m,Action::Choose,option);}
    void update(){
        if(!room_.isHost())return;sync_();const auto now=clock_();
        for(unsigned p=0;p<peers;++p)if(room_.peerReady(p)&&enroll(p)){
            if(auto m=authority_.seat(p);m&&!permit_(p,*m))authority_.stand(p,now);
        }
        authority_.update(now);
        for(unsigned p=0;p<peers;++p)if(room_.peerReady(p)&&authority_.generation(p))for(unsigned m=0;m<machineCount;++m){
            const auto v=authority_.view(p,m,now);if(!v||sent_[p][m]==v->revision)continue;
            Wire::State packet{p,authority_.generation(p),*v};
            const auto raw=Wire::encode(packet);if(raw.empty())continue;
            const bool okay=p==0?accept(packet):room_.sendTableState(p,raw);
            if(okay)sent_[p][m]=v->revision;
        }
    }
};
}
