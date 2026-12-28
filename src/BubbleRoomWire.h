#pragma once
#include "BubbleRoomHost.h"
#include "CasinoTableWire.h"

namespace Poker3D::BubbleRoomWire {
using BubbleRoom::Intent;
using BubbleRoom::OwnState;
using BubbleRoom::Action;
using BubbleRoom::Bet;
using BubbleRoom::Status;
using BubbleRoom::Phase;
using BubbleRoom::Report;
using BubbleRoom::noStand;
using CasinoTableWire::Detail::put;
using CasinoTableWire::Detail::take;
inline constexpr auto intentMsg=static_cast<Net::Msg>(40),stateMsg=static_cast<Net::Msg>(41);
inline constexpr auto transportLimit=CasinoTableWire::transportLimit;
inline bool intentFamily(std::string_view bytes){return Net::type(bytes,intentMsg);}
inline bool stateFamily(std::string_view bytes){return Net::type(bytes,stateMsg);}
inline std::string encodeIntent(const Intent& x){
    if(!BubbleRoom::validIntent(x))return {};
    auto w=Net::begin(intentMsg);
    put(w,x.version.round);put(w,x.version.revision);put(w,x.sequence);
    put(w,x.token.peerGeneration);put(w,x.token.seatGeneration);put(w,std::uint8_t(x.action));
    put(w,std::uint8_t(x.stand));put(w,std::uint8_t(x.bet));put(w,x.amount);
    return w;
}
inline std::optional<Intent> decodeIntent(std::string_view w){
    Intent x;std::uint8_t a{},stand{},bet{};
    if(!Net::type(w,intentMsg)||!take(w,x.version.round)||!take(w,x.version.revision)||!take(w,x.sequence)||
       !take(w,x.token.peerGeneration)||!take(w,x.token.seatGeneration)||!take(w,a)||
       !take(w,stand)||!take(w,bet)||!take(w,x.amount)||!w.empty())return {};
    x.action=Action(a);x.stand=stand;x.bet=Bet(bet);
    return BubbleRoom::validIntent(x)?std::optional<Intent>(x):std::nullopt;
}
inline bool valid(const OwnState& s){
    const auto& v=s.display;
    using Line=BubbleSolo::LineEvent;
    if(s.recipient>=Net::capacity||s.stand>noStand||!s.token.peerGeneration||
       (s.stand!=noStand)!=bool(s.token.seatGeneration)||!s.version.round||!s.version.revision||
       s.version.revision!=v.revision||s.receipt>Status::GenerationMismatch||
       v.phase>Phase::Fault||!CrapsRound::validPoint(v.point)||v.seconds>15||v.line>Line::PointRetained||
       (v.phase==Phase::Result)!=v.settledDice.has_value()||bool(v.settledDice)!=(v.line!=Line::None)||
       (v.settledDice&&!v.settledDice->valid())||s.lastResultRound>=s.version.round||
       bool(s.ownLast)!=bool(s.lastResultRound)||(s.balance&&*s.balance>CrapsRound::chipLimit))return false;
    if(s.ownLast&&(s.ownLast->returned>CrapsRound::chipLimit||s.ownLast->resolvedStake>CrapsRound::chipLimit||
       s.ownLast->profit>CrapsRound::chipLimit||s.ownLast->net!=static_cast<std::int64_t>(s.ownLast->returned)-static_cast<std::int64_t>(s.ownLast->resolvedStake)||
       s.ownLast->cancelled||s.ownLast->profit!=std::uint64_t(std::max<std::int64_t>(0,s.ownLast->net))))return false;
    if(v.shooter&&(v.phase!=Phase::Shooter||*v.shooter>=noStand||s.occupants[*v.shooter]==noStand))return false;
    std::array<bool,Net::capacity> seen{};unsigned ownStand=noStand;
    for(unsigned i=0;i<noStand;++i){
        const auto p=s.occupants[i];if(p==noStand)continue;
        if(p>=Net::capacity||seen[p])return false;seen[p]=true;
        if(p==s.recipient)ownStand=i;
    }
    if(ownStand!=s.stand)return false;
    std::uint64_t total=0;for(const auto stake:s.ownBets)total+=stake;for(const auto stake:s.ownTravel)total+=stake;
    return total<=CrapsRound::chipLimit;
}
inline std::string encodeState(const OwnState& s){
    if(!valid(s))return {};
    auto w=Net::begin(stateMsg);
    put(w,s.version.round);put(w,s.version.revision);put(w,s.acknowledged);
    put(w,s.token.peerGeneration);put(w,s.token.seatGeneration);put(w,std::uint8_t(s.recipient));
    put(w,std::uint8_t(s.stand));put(w,std::uint8_t(s.receipt));put(w,std::uint8_t(s.display.phase));
    put(w,std::uint8_t(s.display.point));put(w,std::uint8_t(s.display.seconds));
    put(w,std::uint8_t(s.display.shooter.value_or(noStand)));put(w,std::uint8_t(s.display.line));
    put(w,s.display.settledDice.value_or(CrapsRound::Dice{}).first);
    put(w,s.display.settledDice.value_or(CrapsRound::Dice{}).second);
    for(auto p:s.occupants)put(w,std::uint8_t(p));
    for(auto n:s.ownBets)put(w,n);for(auto n:s.ownTravel)put(w,n);
    put(w,s.balance.value_or(UINT32_MAX));put(w,s.lastResultRound);
    if(const auto& r=s.ownLast){
        put(w,r->returned);put(w,r->resolvedStake);put(w,r->profit);put(w,std::bit_cast<std::uint64_t>(r->net));
        put(w,std::uint8_t(r->autoRemoved));
    }
    return w;
}
inline std::optional<OwnState> decodeState(std::string_view w){
    if(w.size()>transportLimit||!Net::type(w,stateMsg))return {};
    OwnState s;
    std::uint8_t recipient{},stand{},receipt{},phase{},point{},clock{},shooter{},line{},a{},b{};
    if(!take(w,s.version.round)||!take(w,s.version.revision)||!take(w,s.acknowledged)||
       !take(w,s.token.peerGeneration)||!take(w,s.token.seatGeneration)||!take(w,recipient)||
       !take(w,stand)||!take(w,receipt)||!take(w,phase)||!take(w,point)||!take(w,clock)||
       !take(w,shooter)||!take(w,line)||!take(w,a)||!take(w,b))return {};
    s.recipient=recipient;s.stand=stand;s.receipt=Status(receipt);
    s.display={Phase(phase),point,shooter==noStand?std::nullopt:std::optional<unsigned>(shooter),
        clock,a||b?std::optional<CrapsRound::Dice>{{a,b}}:std::nullopt,BubbleSolo::LineEvent(line),s.version.revision};
    for(auto& p:s.occupants){std::uint8_t v{};if(!take(w,v))return {};p=v;}
    for(auto& n:s.ownBets)if(!take(w,n))return {};
    for(auto& n:s.ownTravel)if(!take(w,n))return {};
    std::uint32_t balance{};
    if(!take(w,balance)||!take(w,s.lastResultRound))return {};
    if(balance!=UINT32_MAX)s.balance=balance;
    if(s.lastResultRound){
        Report r{};std::uint64_t signedBits{};std::uint8_t autoRemoved{};
        if(!take(w,r.returned)||!take(w,r.resolvedStake)||!take(w,r.profit)||!take(w,signedBits)||
           !take(w,autoRemoved)||autoRemoved>1)return {};
        r.net=std::bit_cast<std::int64_t>(signedBits);r.autoRemoved=autoRemoved!=0;s.ownLast=r;
    }
    if(!w.empty()||!valid(s))return {};
    return s;
}
inline std::optional<OwnState> decodeStateFor(std::string_view w,unsigned recipient, std::uint64_t generation=0){
    auto s=decodeState(w);
    if(!s||s->recipient!=recipient||(generation&&s->token.peerGeneration!=generation))return {};
    return s;
}
}
