#pragma once
#include "LocalWallet.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace Poker3D::RouletteRound {
using ClockMs=std::uint64_t;
inline constexpr ClockMs BettingMs=15'000;
inline constexpr std::size_t SeatCount=4, MaxActions=128;
inline constexpr std::array<unsigned,9> chipAmounts{1,5,10,25,50,100,500,1000,5000};
inline constexpr bool validAmount(unsigned amount) {return std::find(chipAmounts.begin(),chipAmounts.end(),amount)!=chipAmounts.end();}
constexpr unsigned stackBytes(unsigned layers) {return (4u*layers+7u)/8u;}
struct ChipStack {
    std::array<std::uint8_t,stackBytes(MaxActions)> packed{};
    std::uint8_t size{};
    constexpr bool operator==(const ChipStack&) const = default;
    constexpr bool push(unsigned code) {
        if(size>=MaxActions || !code || code>chipAmounts.size()) return false;
        const auto byte=(4u*size)/8u, shift=(4u*size)%8u;
        packed[byte]|=static_cast<std::uint8_t>(code<<shift);

        ++size;
        return true;
    }
};
inline constexpr unsigned chipAt(const ChipStack& s,unsigned i) {
    if(i>=s.size || i>=MaxActions) return 0;
    const auto byte=(4u*i)/8u, shift=(4u*i)%8u;
    auto bits=unsigned(s.packed[byte])>>shift;

    return bits&15u;
}
inline constexpr unsigned chipLayers(const ChipStack& s) {return s.size;}
inline constexpr bool validChipStack(const ChipStack& s) {
    if(s.size>MaxActions) return false;
    for(unsigned i=0;i<s.size;++i) {
        const auto code=chipAt(s,i);
        if(!code || code>chipAmounts.size()) return false;
    }
    const auto bytes=stackBytes(s.size), tail=(4u*s.size)%8u;
    if(tail && (s.packed[bytes-1]>>tail)) return false;
    for(unsigned i=bytes;i<s.packed.size();++i) if(s.packed[i]) return false;
    return true;
}
template<class History>
inline constexpr ChipStack shownStack(const History& history,std::size_t used,std::size_t zone) {
    ChipStack result;
    for(std::size_t i=0;i<used;++i) {
        const auto& [betZone,amount]=history[i];
        if(betZone!=zone) continue;
        const auto code=static_cast<unsigned>(std::find(chipAmounts.begin(),chipAmounts.end(),amount)-chipAmounts.begin())+1u;
        result.push(code);
    }
    return result;
}

enum class Phase : std::uint8_t { Idle,Betting,Spinning,Result,Waiting };

inline constexpr std::uint8_t noPocket=0xff;
inline std::uint8_t pocketIndex(std::string_view s) noexcept {
    if(s=="00") return 37;
    if(s=="0") return 0;
    if(s.empty() || s.size()>2 || s.front()<'1' || s.front()>'9') return noPocket;
    unsigned n=0;
    for(char c:s) {
        if(c<'0' || c>'9') return noPocket;
        n=n*10+static_cast<unsigned>(c-'0');
    }
    return n<=36?static_cast<std::uint8_t>(n):noPocket;
}
struct ZoneRule { std::uint64_t coverage; std::uint8_t netOdds; };
#include "RouletteV022Rules.inl"

struct Wallet { std::uint32_t chips{}, tickets{}; };
struct Reward { std::uint32_t participation{1}, winBonus{2}; };
struct Award { std::uint32_t chips{},tickets{}; };
// Reserve the sum of gross returns (not merely the largest winning pocket).
// Removing any bet releases at least its stake, so undo can always refund;
// independent tables can settle/cancel in any order. Conservative by design.
struct Exposure {
    std::uint64_t chips{},tickets{};
    Exposure& operator+=(Exposure x) { chips+=x.chips;tickets+=x.tickets;return *this; }
};
inline constexpr std::uint32_t chipLimit=sharedChipLimit;
inline constexpr std::uint32_t ticketLimit=(std::numeric_limits<int>::max)();
inline bool fits(Wallet wallet,Exposure existing,std::size_t zone,unsigned amount,
                 std::uint64_t newTickets=0) noexcept {
    return zone<rules.size() && validAmount(amount) && wallet.chips>=amount &&
        std::uint64_t(wallet.chips-amount)+existing.chips+
            std::uint64_t(amount)*(unsigned(rules[zone].netOdds)+1u)<=chipLimit &&
        std::uint64_t(wallet.tickets)+existing.tickets+newTickets<=ticketLimit;
}
struct Snapshot {
    Phase phase{Phase::Idle};
    std::uint64_t roundId{},revision{};
    ClockMs remainingMs{};
    std::uint8_t pocket{noPocket};
    std::array<std::uint32_t,SeatCount> staked{};
    std::array<Award,SeatCount> awards{};
};

class Table {
    struct Bet { std::uint8_t zone{};std::uint32_t amount{}; };
    struct Seat {
        std::array<Bet,MaxActions> history{};
        std::array<std::uint32_t,rules.size()> byZone{};
        std::array<std::uint8_t,rules.size()> counts{};
        std::size_t used{};
        std::uint32_t total{};
    };
    std::array<Seat,SeatCount> seats_{};
    std::array<Award,SeatCount> awards_{};
    Reward reward_{};
    Phase phase_{Phase::Idle};
    ClockMs opened_{}, observed_{};
    std::uint64_t round_{},revision_{};
    std::uint8_t pocket_{noPocket};

    static constexpr std::uint32_t cap=chipLimit;
    bool allowed(ClockMs now) const noexcept {
        return phase_==Phase::Betting && now>=observed_ && now>=opened_ && now-opened_<BettingMs;
    }
    void clearRound() noexcept { seats_={};awards_={};pocket_=noPocket; }
public:
    explicit Table(Reward reward={}):reward_(reward) {}
    bool open(ClockMs now) noexcept {
        if(phase_!=Phase::Idle || now<observed_ || round_==std::numeric_limits<std::uint64_t>::max())
            return false;
        clearRound();
        phase_=Phase::Waiting;observed_=now;++round_;++revision_;
        return true;
    }
    Exposure exposure(std::size_t seat) const noexcept {
        if(seat>=SeatCount || (phase_!=Phase::Betting && phase_!=Phase::Spinning)) return {};
        const auto& s=seats_[seat];
        Exposure e{};
        for(std::size_t z=0;z<rules.size();++z)
            e.chips+=std::uint64_t(s.byZone[z])*(unsigned(rules[z].netOdds)+1u);
        if(s.total) e.tickets=std::uint64_t(reward_.participation)+reward_.winBonus;
        return e;
    }
    bool fitsBalance(std::size_t seat,std::size_t zone,unsigned amount,Wallet wallet,Exposure other={}) const noexcept {
        if(seat>=SeatCount) return false;
        auto own=exposure(seat);other+=own;
        return fits(wallet,other,zone,amount,seats_[seat].total?0:
                    std::uint64_t(reward_.participation)+reward_.winBonus);
    }
    bool place(ClockMs now,std::size_t seat,std::size_t zone,std::uint32_t amount, Wallet& wallet,
               Exposure other={}) noexcept {
        const bool first=phase_==Phase::Waiting && now>=observed_;
        if((!first && !allowed(now)) || seat>=SeatCount || zone>=rules.size() || !fitsBalance(seat,zone,amount,wallet,other))
            return false;
        auto& s=seats_[seat];
        if(s.used==MaxActions || amount>cap-s.total) return false;
        wallet.chips-=amount;
        s.total+=amount;s.byZone[zone]+=amount;++s.counts[zone];
        s.history[s.used++]={static_cast<std::uint8_t>(zone),amount};
        if(first) {phase_=Phase::Betting;opened_=now;}
        observed_=now;++revision_;return true;
    }
    bool undo(ClockMs now,std::size_t seat,Wallet& wallet) noexcept {
        if(!allowed(now) || seat>=SeatCount || !seats_[seat].used) return false;
        auto& s=seats_[seat];const auto bet=s.history[s.used-1];
        if(wallet.chips>cap || bet.amount>cap-wallet.chips) return false;
        --s.used;s.total-=bet.amount;s.byZone[bet.zone]-=bet.amount;--s.counts[bet.zone];wallet.chips+=bet.amount;
        if(!s.total) {
            bool any=false;
            for(const auto& seat:seats_) if(seat.total) {any=true;break;}
            if(!any) {phase_=Phase::Waiting;opened_=0;}
        }
        observed_=now;++revision_;return true;
    }
    bool tick(ClockMs now) noexcept {
        if(phase_==Phase::Waiting) {
            if(now>=observed_) observed_=now;
            return false;
        }
        if(phase_!=Phase::Betting || now<observed_ || now<opened_) return false;
        observed_=now;
        if(now-opened_<BettingMs) return false;
        for(const auto& s:seats_) {
            if(s.total) {phase_=Phase::Spinning;++revision_;return true;}
        }
        phase_=Phase::Waiting;opened_=0;++revision_;
        return false;
    }
    bool settle(std::string_view result,std::array<Wallet,SeatCount>& wallets) noexcept {
        const auto pocket=pocketIndex(result);
        if(phase_!=Phase::Spinning || pocket==noPocket) return false;
        const std::uint64_t bit=std::uint64_t{1}<<pocket;
        std::array<Award,SeatCount> next{};
        for(std::size_t i=0;i<SeatCount;++i) {
            const auto& s=seats_[i];
            if(!s.total) continue;
            std::uint64_t payout=0;
            for(std::size_t zone=0;zone<rules.size();++zone) {
                if(rules[zone].coverage & bit)
                    payout+=std::uint64_t{s.byZone[zone]}*(static_cast<unsigned>(rules[zone].netOdds)+1u);
            }
            const auto tickets=std::uint64_t{reward_.participation}+(payout?reward_.winBonus:0u);
            if(wallets[i].chips>cap || wallets[i].tickets>ticketLimit || payout>cap-wallets[i].chips || tickets>ticketLimit-wallets[i].tickets) return false;
            next[i]={static_cast<std::uint32_t>(payout),static_cast<std::uint32_t>(tickets)};
        }
        for(std::size_t i=0;i<SeatCount;++i) {
            wallets[i].chips+=next[i].chips;wallets[i].tickets+=next[i].tickets;
        }
        awards_=next;pocket_=pocket;phase_=Phase::Result;++revision_;return true;
    }
    bool cancel(std::array<Wallet,SeatCount>& wallets) noexcept {
        if(phase_!=Phase::Waiting && phase_!=Phase::Betting && phase_!=Phase::Spinning) return false;
        for(std::size_t i=0;i<SeatCount;++i) if(seats_[i].total && (wallets[i].chips>cap || seats_[i].total>cap-wallets[i].chips)) return false;
        for(std::size_t i=0;i<SeatCount;++i) wallets[i].chips+=seats_[i].total;
        clearRound();phase_=Phase::Idle;++revision_;return true;
    }
    bool resetResult() noexcept {
        if(phase_!=Phase::Result) return false;
        clearRound();phase_=Phase::Idle;++revision_;return true;
    }
    std::uint32_t zoneStaked(std::size_t seat,std::size_t zone) const noexcept {
        return seat<SeatCount && zone<rules.size()?seats_[seat].byZone[zone]:0;
    }
    unsigned zoneChipCount(std::size_t seat,std::size_t zone) const noexcept {
        return seat<SeatCount && zone<rules.size()?seats_[seat].counts[zone]:0;
    }
    ChipStack zoneChipStack(std::size_t seat,std::size_t zone) const noexcept {
        return seat<SeatCount && zone<rules.size()?shownStack(seats_[seat].history,seats_[seat].used,zone):ChipStack{};
    }
    Snapshot snapshot(ClockMs now) const noexcept {
        Snapshot s{phase_,round_,revision_,0,pocket_,{},awards_};
        if(phase_==Phase::Betting) {
            const ClockMs effective=now<observed_?observed_:now;
            const ClockMs elapsed=effective>=opened_?effective-opened_:0;
            s.remainingMs=elapsed<BettingMs?BettingMs-elapsed:0;
        }
        for(std::size_t i=0;i<SeatCount;++i) s.staked[i]=seats_[i].total;
        return s;
    }
};
}
