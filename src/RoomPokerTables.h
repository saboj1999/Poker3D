#pragma once
#include "PokerPhase2.h"

namespace Poker3D::Phase2 {
// A room owns one play-chip ledger. Tables keep separate games, seats, clocks
// and snapshots; leaving a stool never releases an active-hand reservation.
class RoomPokerTables {
public:
    using Clock=HostTable::Clock;
    static constexpr unsigned tableLimit=2;
    struct Seat {unsigned table; int stool;};
    using SeatMap=std::array<std::optional<Seat>,capacity>;
private:
    RoomBankroll bankroll_;
    std::array<HostTable,tableLimit> tables_{{HostTable(bankroll_),HostTable(bankroll_)}};
    std::array<bool,capacity> connected_{};
    SeatMap physical_{};
    unsigned count_;
    bool valid(unsigned table) const {return table<count_;}
    bool everyoneSeated(unsigned i) const {
        for(int p=0;p<capacity;++p)
            if(connected_[p] && (!physical_[p] || physical_[p]->table!=i)) return false;
        return true;
    }
public:
    explicit RoomPokerTables(unsigned count=1) : count_(std::clamp(count,1u,tableLimit)) {}
    RoomPokerTables(const RoomPokerTables&)=delete;
    RoomPokerTables& operator=(const RoomPokerTables&)=delete;
    void reset() {
        bankroll_={}; connected_={}; physical_={};
        for(auto& table:tables_) table=HostTable(bankroll_);
    }
    std::optional<unsigned> activeTable(int peer) const {
        for(unsigned i=0;i<count_;++i) if(tables_[i].participates(peer)) return i;
        return {};
    }
    bool permitsSeatClaim(int peer,Seat seat) const {
        if(!validPeer(peer) || !valid(seat.table) || !validPeer(seat.stool)) return false;
        const auto reserved=activeTable(peer);
        return (!reserved || *reserved==seat.table) && tables_[seat.table].permitsSeatClaim(peer,seat.stool);
    }
    bool permitsSeatClaim(int peer,int stool) const {return permitsSeatClaim(peer,{0,stool});}
    void sync(const std::array<bool,capacity>& connected,const SeatMap& claims) {
        for(int p=0;p<capacity;++p) if(connected[p]&&!connected_[p]) bankroll_.resetPeer(p,initialStack);
        SeatMap next{};
        for(unsigned i=0;i<count_;++i) {
            std::array<int,capacity> stools; stools.fill(-1);
            std::array<bool,capacity> used{};
            for(int p=0;p<capacity;++p) if(connected[p] && claims[p] && claims[p]->table==i &&
                    permitsSeatClaim(p,*claims[p]) && !used[claims[p]->stool]) {
                const auto s=claims[p]->stool;
                stools[p]=s; used[s]=true; next[p]=claims[p];
            }
            tables_[i].sync(connected,stools);
        }
        for(int p=0;p<capacity;++p) if(!connected[p]&&connected_[p]) bankroll_.resetPeer(p,0);
        connected_=connected; physical_=next;
    }
    void sync(const std::array<bool,capacity>& connected,const std::array<int,capacity>& stools) {
        SeatMap seats{};
        for(int i=0;i<capacity;++i) if(validPeer(stools[i])) seats[i]=Seat{0,stools[i]};
        sync(connected,seats);
    }
    void peerDisconnected(int peer) {
        if(!validPeer(peer)) return;
        for(unsigned i=0;i<count_;++i) tables_[i].peerDisconnected(peer);
        connected_[peer]=false; physical_[peer].reset(); bankroll_.resetPeer(peer,0);
    }
    void armFullRoomCooldowns(Clock::time_point now) {
        for(unsigned i=0;i<count_;++i)
            if(everyoneSeated(i)) tables_[i].armFullRoomCooldown(now);
    }
    bool updateAutoStart(Clock::time_point now,std::optional<std::uint32_t> seed={},
                         const std::array<bool,capacity>& pendingRoulette={}) {
        bool dealt=false;
        for(unsigned i=0;i<count_;++i) {
            bool pending=false;
            for(unsigned p=0;p<capacity;++p)
                pending |= pendingRoulette[p] && physical_[p] && physical_[p]->table==i;
            // Returning to a dealt seat is allowed, but a new hand needs its own
            // wallet reservation after the previous roulette escrow has cleared.
            if(pending) tables_[i].suspendAutoStart();
            else dealt=tables_[i].updateAutoStart(now,seed,everyoneSeated(i))||dealt;
        }
        return dealt;
    }
    bool active(unsigned table=0) const {return valid(table)&&tables_[table].active();}
    Snapshot snapshot(int peer,unsigned table=0) const {
        if(!valid(table)) return {};
        auto state=tables_[table].snapshot(peer);
        const auto reserved=activeTable(peer);
        if(reserved && *reserved!=table) state.countdownSeconds=0;
        return state;
    }
    bool submit(int peer,const ActionRequest& action,unsigned table=0) {
        return validPeer(peer) && valid(table) && activeTable(peer)==table &&
               physical_[peer] && physical_[peer]->table==table && tables_[table].submit(peer,action);
    }
    bool submitReady(int peer,NextHand::Request request) {
        const auto table=request.table;
        return validPeer(peer) && valid(table) && !activeTable(peer) &&
               physical_[peer] && physical_[peer]->table==table && tables_[table].submitReady(peer,request);
    }
    NextHand::Status nextHandStatus(int peer,unsigned table) const {
        return valid(table) ? tables_[table].nextHandStatus(peer,table) : NextHand::Status{};
    }
    const Holdem& completedGame() const {return tables_[0].completedGame();}
    std::optional<bool> prizeWin(int peer,unsigned table=0) const {return valid(table)?tables_[table].prizeWin(peer):std::nullopt;}
    std::optional<CashierWire::State> cashierState(int peer) const {return tables_[0].cashierState(peer);}
    bool setRouletteChips(unsigned peer,int chips) {
        if(peer>=capacity || !connected_[peer] || chips<0) return false;
        const int prior=bankroll_.chips[peer];
        if(chips==prior) return true;
        // Standing does not release the dealt seat. A wager may reduce only
        // spendable chips, but a pending win or refund must pay even reseated.
        if(chips<prior && physical_[peer]) return false;
        if(const auto table=activeTable(peer); table && !tables_[*table].applyExternalStackChange(peer,chips))
            return false;
        bankroll_.chips[peer]=chips;
        for(unsigned i=0;i<count_;++i) tables_[i].externalBalanceChanged(peer);
        return true;
    }
    bool rouletteDebitAllowed(unsigned p,int next) const {
        if(p>=capacity || !connected_[p] || next<0 || physical_[p]) return false;
        const auto table=activeTable(p);
        return !table || tables_[*table].canApplyExternalStackChange(p,next);
    }
    // HostTable bounds total live playable chips (pot + stacks) to half
    // the shared cap, including subsequent external credits from any peer.
    unsigned pendingPokerChipCeiling(unsigned p) const {
        return activeTable(p)?maxChips/2:0;
    }
    bool commitRouletteBalances(const std::array<std::optional<int>,capacity>& next) {
        for(unsigned p=0;p<capacity;++p) if(next[p] &&
            (!connected_[p] || *next[p]<0 || *next[p]>sharedChipLimit ||
             (*next[p]<bankroll_.chips[p] && physical_[p]))) return false;
        for(unsigned p=0;p<capacity;++p) if(next[p]) {
            const auto table=activeTable(p);
            if(table && !tables_[*table].canApplyExternalStackChange(p,*next[p])) return false;
        }
        // All peers/dealt-stack changes are preflighted before any mutation.
        for(unsigned p=0;p<capacity;++p) if(next[p]) {
            if(const auto table=activeTable(p)) (void)tables_[*table].applyExternalStackChange(p,*next[p]);
            bankroll_.chips[p]=*next[p];
            for(unsigned i=0;i<count_;++i) tables_[i].externalBalanceChanged(p);
        }
        return true;
    }
    bool recoveryStanding(unsigned peer)const {return peer<capacity&&connected_[peer]&&!physical_[peer]&&!activeTable(int(peer));}
    bool creditRecovery(unsigned peer,int amount) {
        // Caller verifies current station, other-game escrow and authoritative quiz score.
        return recoveryStanding(peer)&&bankroll_.cashier.creditRecovery(peer,amount);
    }
#if defined(POKER3D_RECOVERY_V006_HOST_DATA) || defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
    bool creditRecoveryChips(unsigned peer,int amount,bool impossible=false) {
        if(!recoveryStanding(peer)||(impossible?amount!=5000:(amount<=0||amount>1000)))return false;
        const int current=bankroll_.chips[peer];
        if(current<0||std::int64_t(current)+amount>sharedChipLimit)return false;
        std::array<std::optional<int>,capacity> next{};next[peer]=current+amount;
        return commitRouletteBalances(next);
    }
#else
#endif // isolated Recovery V006
    ExchangeResult submitCashier(int peer,CashierRequest request,bool reachedCounter) {
        if(!validPeer(peer)) return ExchangeResult::InvalidRequest;
        bool anyActive=false;
        for(unsigned i=0;i<count_;++i) anyActive=anyActive || tables_[i].active();
        return tables_[0].submitCashier(peer,request,reachedCounter && !physical_[peer] && !anyActive);
    }
};
}
