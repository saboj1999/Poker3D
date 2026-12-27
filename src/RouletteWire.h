#pragma once
#include "PokerWire.h"
#include "RouletteRound.h"
#include "RouletteHistory.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

namespace Poker3D::RouletteWire {
namespace Rules=RouletteRound;
inline constexpr auto intent=static_cast<Net::Msg>(23), state=Net::Msg::RouletteState;
inline constexpr std::uint8_t tableTag=1;
inline constexpr unsigned tableCount=2;
inline constexpr std::uint8_t noSeat=0xff;
inline constexpr unsigned seats=static_cast<unsigned>(Rules::SeatCount), zones=static_cast<unsigned>(Rules::rules.size());
inline constexpr auto denominations=Rules::chipAmounts;
enum class Action:std::uint8_t { Sit,Stand,Place,Undo };
struct Command {
    std::uint32_t seq{};
    std::uint64_t round{};
    Action action{};
    std::uint8_t seat=noSeat, zone=noSeat, chip{}, table{};
};
inline Command command(std::uint32_t sequence,std::uint64_t activeRound,Action action,
                       unsigned seat=noSeat,unsigned zone=noSeat,unsigned chip=0,unsigned table=0) {
    const bool betting=action==Action::Place || action==Action::Undo;
    return {sequence,betting?activeRound:0,action,static_cast<std::uint8_t>(seat<=255?seat:254),
            static_cast<std::uint8_t>(zone<=255?zone:254),static_cast<std::uint8_t>(chip<denominations.size()?chip:denominations.size()),static_cast<std::uint8_t>(table<tableCount?table:tableCount)};
}
// Client selection is a convenience only. The host checks occupancy and range again.
inline std::uint8_t nearestAvailable(const std::array<float,seats>& squaredDistances,
                                    const std::array<std::uint8_t,Net::capacity>& occupied,float radius=.90f) {
    float best=radius*radius;
    auto result=noSeat;
    for(unsigned seat=0;seat<seats;++seat) {
        const auto found=std::find(occupied.begin(),occupied.end(),seat);
        if(found==occupied.end() && squaredDistances[seat]<best) {
            best=squaredDistances[seat];result=static_cast<std::uint8_t>(seat);
        }
    }
    return result;
}
inline void put(std::string& s,std::uint64_t n,unsigned bytes){
    for(unsigned i=0;i<bytes;++i)s.push_back(static_cast<char>(n>>(8*i)));
}
inline std::uint64_t take(std::string_view& s,unsigned n){
    std::uint64_t x=0;for(unsigned i=0;i<n;++i)x|=std::uint64_t(static_cast<std::uint8_t>(s[i]))<<(8*i);
    s.remove_prefix(n);return x;
}
inline bool valid(Command x){
    if(!x.seq || x.table>=tableCount)return false;
    switch(x.action){
    case Action::Sit:return !x.round&&x.seat<seats&&x.zone==noSeat&&!x.chip;
    case Action::Stand:return !x.round&&x.seat==noSeat&&x.zone==noSeat&&!x.chip;
    case Action::Place:return x.round&&x.seat==noSeat&&x.zone<zones&&x.chip<denominations.size();
    case Action::Undo:return x.round&&x.seat==noSeat&&x.zone==noSeat&&!x.chip;
    }
    return false;
}
inline std::string encode(Command x){
    if(!valid(x))return {};
    auto s=Net::begin(intent);
    put(s,tableTag+x.table,1);put(s,x.seq,4);put(s,x.round,8);put(s,static_cast<std::uint8_t>(x.action),1);
    put(s,x.seat,1);put(s,x.zone,1);put(s,x.chip,1);return s;
}
inline std::optional<Command> decodeCommand(std::string_view s){
    if(!Net::type(s,intent)||s.size()!=17)return {};
    const auto tag=take(s,1);
    if(tag<tableTag||tag>=tableTag+tableCount)return {};
    Command x;x.table=static_cast<std::uint8_t>(tag-tableTag);
    x.seq=static_cast<std::uint32_t>(take(s,4));x.round=take(s,8);x.action=static_cast<Action>(take(s,1));
    x.seat=static_cast<std::uint8_t>(take(s,1));x.zone=static_cast<std::uint8_t>(take(s,1));
    x.chip=static_cast<std::uint8_t>(take(s,1));
    if(!valid(x))return {};return x;
}
using Seats=std::array<std::uint8_t,Net::capacity>;
inline constexpr Seats noSeats{noSeat,noSeat,noSeat,noSeat};
struct WheelFrame { float x{},y{},z{},yaw{}; };
struct State {
    RouletteHistory::Pockets history=RouletteHistory::empty;
    RouletteOutcome::Last outcome{};
    std::uint64_t serial{},round{},revision{};
    std::uint32_t acknowledged{};
    std::uint16_t ms{};
    Rules::Phase phase=Rules::Phase::Idle;
    std::uint8_t recipient{},pocket=Rules::noPocket;
    Seats seat=noSeats;
    WheelFrame wheel{};
    Rules::Wallet wallet{};
    Rules::Award award{};
    std::array<std::uint32_t,zones> own{};
    std::array<std::array<Rules::ChipStack,Net::capacity>,zones> pile{};
    std::uint8_t table{};
    Rules::ChipStack shownStack(unsigned zone,unsigned peer) const {
        return zone<zones && peer<Net::capacity ? pile[zone][peer] : Rules::ChipStack{};
    }
    unsigned shownChips(unsigned zone,unsigned peer) const { return Rules::chipLayers(shownStack(zone,peer)); }
};
inline constexpr unsigned statePayload=1+8*3+4+2+3+Net::capacity+4*4+4*4+4*zones+RouletteHistory::limit+8+8*Net::capacity+1;
static_assert(zones*Net::capacity<=255);
// Two header bytes and at most one padding byte per occupied stack,
// plus four bits per accepted action across all players.
static_assert(statePayload+3*zones*Net::capacity+Rules::stackBytes(Rules::MaxActions*Net::capacity)+5<=Net::maxRouletteStatePacket);
inline constexpr unsigned maxStatePacket=Net::maxRouletteStatePacket;
inline bool valid(const State& x){
    if(x.table>=tableCount || !x.serial || x.recipient>=Net::capacity || x.ms>Rules::BettingMs ||
       x.wheel.x < -1.f || x.wheel.x > 1.f ||
       x.wheel.z < -1.f || x.wheel.z > 1.f ||
       x.wheel.y < -.5f || x.wheel.y > 1.f ||
       !std::isfinite(x.wheel.x)||!std::isfinite(x.wheel.y)||!std::isfinite(x.wheel.z)||
       !std::isfinite(x.wheel.yaw)||std::abs(x.wheel.yaw)>6.29f)return false;
    if(!RouletteHistory::valid(x.history) || !RouletteOutcome::valid(x.outcome) ||
       (x.outcome.round && (x.outcome.round>x.round || x.outcome.pocket!=x.history[0] ||
           (x.phase==Rules::Phase::Result && (x.outcome.round!=x.round || x.outcome.pocket!=x.pocket)) ||
           ((x.phase==Rules::Phase::Waiting || x.phase==Rules::Phase::Betting || x.phase==Rules::Phase::Spinning) &&
               x.outcome.round>=x.round))))return false;
    if(x.phase>Rules::Phase::Waiting || (x.phase!=Rules::Phase::Idle && (!x.round || !x.revision)) ||
       (x.phase!=Rules::Phase::Betting && x.ms) ||
       (x.phase==Rules::Phase::Result ? x.pocket>37 : x.pocket!=Rules::noPocket) ||
       (x.phase!=Rules::Phase::Result && (x.award.chips||x.award.tickets)))return false;
    std::array<bool,seats> used{};
    for(auto index:x.seat){
        if(index==noSeat)continue;
        if(index>=seats||used[index])return false;
        used[index]=true;
    }
    std::array<unsigned,Net::capacity> layers{};
    for(const auto& zone:x.pile) for(unsigned peer=0;peer<Net::capacity;++peer) {
        if(!Rules::validChipStack(zone[peer])) return false;
        layers[peer]+=Rules::chipLayers(zone[peer]);
        if(layers[peer]>Rules::MaxActions) return false;
    }
    for(unsigned p=0;p<x.outcome.players.size();++p)
        if(p!=x.recipient && x.outcome.players[p].stake && x.outcome.players[p].net()<=0)return false;
    std::uint64_t sum=0;for(auto n:x.own)sum+=n;
    // Observe an inherited signed-int wallet without silently dropping its
    // authoritative seat/intent acknowledgement. New wagers and awards are
    // still strictly bounded by the shared 1M chip representation domain.
    return x.wallet.chips<=static_cast<std::uint32_t>((std::numeric_limits<int>::max)()) &&
        x.award.chips<=Rules::chipLimit &&
        x.wallet.tickets<=Rules::ticketLimit && x.award.tickets<=Rules::ticketLimit &&
        sum<=Rules::chipLimit;
}
inline std::string encode(const State& x){
    if(!valid(x))return {};
    auto s=Net::begin(state);
    put(s,tableTag+x.table,1);put(s,x.serial,8);put(s,x.round,8);put(s,x.revision,8);put(s,x.acknowledged,4);
    put(s,x.ms,2);put(s,static_cast<std::uint8_t>(x.phase),1);put(s,x.recipient,1);put(s,x.pocket,1);
    for(auto seat:x.seat)put(s,seat,1);
    for(float f:{x.wheel.x,x.wheel.y,x.wheel.z,x.wheel.yaw})Net::putFloat(s,f);
    for(auto n:{x.wallet.chips,x.wallet.tickets,x.award.chips,x.award.tickets})put(s,n,4);
    for(auto n:x.own)put(s,n,4);
    for(auto n:x.history)put(s,n,1);
    put(s,x.outcome.round,8);
    for(const auto& p:x.outcome.players){put(s,p.stake,4);put(s,p.gross,4);}
    unsigned count=0;
    for(const auto& zone:x.pile)for(const auto& stack:zone)if(stack.size)++count;
    put(s,count,1);
    for(unsigned zone=0;zone<zones;++zone)for(unsigned peer=0;peer<Net::capacity;++peer) {
        const auto& stack=x.pile[zone][peer];
        if(!stack.size) continue;
        put(s,zone*Net::capacity+peer,1);put(s,stack.size,1);
        for(unsigned b=0;b<Rules::stackBytes(stack.size);++b) put(s,stack.packed[b],1);
    }
    return s;
}
inline std::optional<State> decodeState(std::string_view s){
    if(!Net::type(s,state)||s.size()<statePayload||s.size()+5>Net::maxRouletteStatePacket)return {};
    const auto tag=take(s,1);
    if(tag<tableTag||tag>=tableTag+tableCount)return {};
    State x;x.table=static_cast<std::uint8_t>(tag-tableTag);
    x.serial=take(s,8);x.round=take(s,8);x.revision=take(s,8);x.acknowledged=static_cast<std::uint32_t>(take(s,4));
    x.ms=static_cast<std::uint16_t>(take(s,2));x.phase=static_cast<Rules::Phase>(take(s,1));
    x.recipient=static_cast<std::uint8_t>(take(s,1));x.pocket=static_cast<std::uint8_t>(take(s,1));
    for(auto& seat:x.seat)seat=static_cast<std::uint8_t>(take(s,1));
    x.wheel={Net::nextFloat(s),Net::nextFloat(s),Net::nextFloat(s),Net::nextFloat(s)};
    x.wallet={static_cast<std::uint32_t>(take(s,4)),static_cast<std::uint32_t>(take(s,4))};
    x.award={static_cast<std::uint32_t>(take(s,4)),static_cast<std::uint32_t>(take(s,4))};
    for(auto& n:x.own)n=static_cast<std::uint32_t>(take(s,4));
    for(auto& n:x.history)n=static_cast<std::uint8_t>(take(s,1));
    x.outcome.round=take(s,8);
    if(x.outcome.round)x.outcome.pocket=x.history[0];
    for(auto& p:x.outcome.players){p.stake=static_cast<std::uint32_t>(take(s,4));p.gross=static_cast<std::uint32_t>(take(s,4));}
    const auto count=take(s,1);
    if(count>zones*Net::capacity)return {};
    for(unsigned i=0;i<count;++i) {
        if(s.size()<2)return {};
        const auto key=take(s,1), layers=take(s,1);
        if(key>=zones*Net::capacity || !layers || layers>Rules::MaxActions)return {};
        auto& slot=x.pile[key/Net::capacity][key%Net::capacity];
        const auto bytes=Rules::stackBytes(static_cast<unsigned>(layers));
        if(slot.size || s.size()<bytes)return {};
        slot.size=static_cast<std::uint8_t>(layers);
        for(unsigned b=0;b<bytes;++b) slot.packed[b]=static_cast<std::uint8_t>(take(s,1));
    }
    if(!s.empty() || !valid(x))return {};return x;
}
struct Admission {
    // Populate from the authenticated peer slot's host pose, never from the command.
    bool connected{},interior{},atRequestedSeat{},pokerSeatOrHand{};
};
enum class Result { Ignored, Denied, Accepted };
// Round ownership remains with the host. Rules indices are transport peers;
// the physical stool index is separate. No caller should use a guest replica to debit.
class HostGate {
    Seats occupied_=noSeats;
    std::array<std::uint32_t,Net::capacity> seq_{};
    std::array<bool,Net::capacity> retired_{};
    std::uint64_t trackedRound_{};
public:
    const Seats& occupied()const{return occupied_;}
    std::uint32_t acknowledged(unsigned peer)const{return peer<Net::capacity?seq_[peer]:0;}
    bool pokerAllowed(unsigned peer,const Rules::Snapshot& round)const{
        return peer<Net::capacity&&occupied_[peer]==noSeat&&
            ((round.phase!=Rules::Phase::Betting&&round.phase!=Rules::Phase::Spinning)||!round.staked[peer]);
    }
    bool seated(unsigned peer)const{return peer<Net::capacity&&occupied_[peer]!=noSeat;}
    bool forceStand(unsigned peer) {
        if(!seated(peer)) return false;
        occupied_[peer]=noSeat; // Keep the wager and prospective payout alive.
        return true;
    }
    bool creditAllowed(unsigned peer)const{return peer<Net::capacity&&!retired_[peer];}
    void advance(const Rules::Snapshot& round){
        if(round.roundId!=trackedRound_){trackedRound_=round.roundId;retired_.fill(false);}
    }
    void disconnect(unsigned peer,const Rules::Snapshot& round){
        if(peer>=Net::capacity)return;
        advance(round);
        if((round.phase==Rules::Phase::Betting||round.phase==Rules::Phase::Spinning||round.phase==Rules::Phase::Result)&&round.staked[peer])
            retired_[peer]=true;
        occupied_[peer]=noSeat;seq_[peer]=0;
    }
    Result apply(unsigned peer,Command cmd,Admission a,Rules::ClockMs now,Rules::Table& table,Rules::Wallet& wallet,Rules::Exposure other={}){
        if(peer>=Net::capacity||!a.connected||!valid(cmd)||cmd.seq<=seq_[peer]||
           cmd.seq-seq_[peer]!=1)return Result::Ignored;
        seq_[peer]=cmd.seq;const auto round=table.snapshot(now);advance(round);
        if(cmd.action==Action::Stand){
            if(!seated(peer))return Result::Denied;
            occupied_[peer]=noSeat;return Result::Accepted;
        }
        if(!a.interior||a.pokerSeatOrHand||retired_[peer])return Result::Denied;
        if(cmd.action==Action::Sit){
            if(!a.atRequestedSeat||seated(peer)||
               std::find(occupied_.begin(),occupied_.end(),cmd.seat)!=occupied_.end())return Result::Denied;
            occupied_[peer]=cmd.seat;return Result::Accepted;
        }
        if(!seated(peer)||!a.atRequestedSeat||round.roundId!=cmd.round||(round.phase!=Rules::Phase::Betting && !(cmd.action==Action::Place && round.phase==Rules::Phase::Waiting)))
            return Result::Denied;
        const bool done=cmd.action==Action::Place? table.place(now,peer,cmd.zone,denominations[cmd.chip],wallet,other)
            : table.undo(now,peer,wallet);
        return done?Result::Accepted:Result::Denied;
    }
};
// Roulette wagers follow the player and table, not the chair. A player may
// move between roulette tables with outstanding bets, but only occupy one chair.
template<class Stations>
bool canSitAtRoulette(const Stations& stations,unsigned peer,unsigned target) {
    if(peer>=Net::capacity || target>=stations.size()) return false;
    for(unsigned t=0;t<stations.size();++t)
        if(t!=target && stations[t].gate.seated(peer)) return false;
    return true;
}
template<class Stations>
Rules::Exposure otherExposure(const Stations& stations,unsigned peer,unsigned target) {
    Rules::Exposure e{};
    for(unsigned t=0;t<stations.size();++t)
        if(t!=target && stations[t].gate.creditAllowed(peer)) e+=stations[t].round.exposure(peer);
    return e;
}
inline Rules::Exposure exposure(const State& state) {
    Rules::Exposure e{};
    if(state.phase!=Rules::Phase::Betting && state.phase!=Rules::Phase::Spinning) return e;
    for(unsigned z=0;z<zones;++z)
        e.chips+=std::uint64_t(state.own[z])*(unsigned(Rules::rules[z].netOdds)+1u);
    if(e.chips) e.tickets=3;
    return e;
}
// Existing poker/cashier admission remains separate from roulette chair claims.
template<class Stations>
bool availableForOtherGame(const Stations& stations,unsigned peer,Rules::ClockMs now,unsigned skip=tableCount) {
    for(unsigned table=0;table<stations.size();++table) if(table!=skip &&
        !stations[table].gate.pokerAllowed(peer,stations[table].round.snapshot(now))) return false;
    return peer<Net::capacity;
}
inline State makeState(std::uint64_t serial,unsigned peer,Rules::Snapshot snapshot,const Rules::Table& table,
                       const HostGate& gate,Rules::Wallet wallet,WheelFrame wheel,
                       RouletteHistory::Pockets history=RouletteHistory::empty,unsigned tableId=0,
                       RouletteOutcome::Last outcome={}) {
    State x;x.table=static_cast<std::uint8_t>(tableId<tableCount?tableId:tableCount);
    x.serial=serial;x.round=snapshot.roundId;x.revision=snapshot.revision;x.phase=snapshot.phase;
    x.ms=static_cast<std::uint16_t>(snapshot.remainingMs);x.pocket=snapshot.pocket;
    x.recipient=static_cast<std::uint8_t>(peer);x.acknowledged=gate.acknowledged(peer);
    x.seat=gate.occupied();x.wheel=wheel;x.wallet=wallet;x.history=history;x.outcome=outcome;
    // Only positive-net winners are public. Losing, break-even and mixed
    // paying-but-negative outcomes belong solely to their owner; no wallet.
    for(unsigned p=0;p<x.outcome.players.size();++p)
        if(p!=peer && x.outcome.players[p].net()<=0)x.outcome.players[p]={};
    if(peer>=Net::capacity) return x;
    if(gate.creditAllowed(peer)) x.award=snapshot.awards[peer];
    for(unsigned zone=0;zone<zones;++zone) {
        if(gate.creditAllowed(peer)) x.own[zone]=table.zoneStaked(peer,zone);
        for(unsigned other=0;other<Net::capacity;++other) if(gate.creditAllowed(other))
            x.pile[zone][other]=table.zoneChipStack(other,zone);
    }
    return x;
}
class Replica {
    std::optional<State> current_, prior_;
public:
    bool accept(std::string_view bytes,unsigned self){
        const auto x=decodeState(bytes);
        return x && accept(*x,self);
    }
    bool accept(const State& snapshot,unsigned self){
        const auto* x=&snapshot;
        if(x->recipient!=self||(current_&&(x->table!=current_->table||x->serial<=current_->serial||x->round<current_->round ||
            x->revision<current_->revision||x->acknowledged<current_->acknowledged)))return false;
        prior_=current_;current_=*x;return true;
    }
    const std::optional<State>& current()const{return current_;}
    unsigned remainingMs(unsigned elapsed)const {
        return current_ && elapsed<current_->ms ? current_->ms-elapsed : 0;
    }
    WheelFrame sample(float t)const{
        if(!current_)return {};
        const auto b=current_->wheel;
        if(!prior_||prior_->round!=current_->round||!std::isfinite(t))return b;
        const auto a=prior_->wheel;t=std::clamp(t,0.f,1.f);
        constexpr float tau=6.28318530718f;
        return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.z,b.z,t),
                std::remainder(a.yaw+std::remainder(b.yaw-a.yaw,tau)*t,tau)};
    }
};
}
