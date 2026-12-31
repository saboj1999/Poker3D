#pragma once
#include "PokerPhase2.h"
#include "MixedPokerAuthority.h"
#include <memory>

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
    NpcWallet::Registry npcWallets_;
    std::unique_ptr<MixedPoker::Authority> mixed_;
    std::array<std::uint32_t,capacity> generation_{};
    std::optional<Clock::time_point> npcActionAt_;
    static constexpr unsigned mixedTable=1;
    bool mixedAt(unsigned table)const{return mixed_&&table==mixedTable;}
    bool canExternal(unsigned table,unsigned peer,int chips)const{
        return mixedAt(table)?mixed_->canExternalChips(peer,generation_[peer],chips):
                              tables_[table].canApplyExternalStackChange(peer,chips);
    }
    bool applyExternal(unsigned table,unsigned peer,int chips){
        return mixedAt(table)?mixed_->applyExternalDelta(peer,generation_[peer],chips):
                              tables_[table].applyExternalStackChange(peer,chips);
    }
    void notifyExternal(unsigned peer){
        for(unsigned i=0;i<count_;++i) {
            if(mixedAt(i))mixed_->externalBalanceChanged(peer,generation_[peer]);
            else tables_[i].externalBalanceChanged(peer);
        }
    }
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
        mixed_.reset();npcWallets_.reset();generation_={};npcActionAt_.reset();
        bankroll_={}; connected_={}; physical_={};
        for(auto& table:tables_) table=HostTable(bankroll_);
    }
    // Reserved, controlled second-table trial only. One authority owns the
    // actual room ledger; the original second HostTable is never advanced.
    bool enableMixed(PokerTableLayout layout){
        if(mixed_||layout.id!=mixedTable||count_<=mixedTable||active()||active(mixedTable)||
           std::any_of(connected_.begin(),connected_.end(),[](bool v){return v;}))return false;
        auto trial=std::make_unique<MixedPoker::Authority>(bankroll_,layout,&npcWallets_);
        const auto npc=MixedPoker::Identity::npc(101,1);
        if(!trial->enrollNpc(npc,initialStack))return false;
        mixed_=std::move(trial);return true;
    }
    NpcWallet::Registry& npcWallets(){return npcWallets_;}
    const NpcWallet::Registry& npcWallets()const{return npcWallets_;}
    MixedPoker::Authority* mixedAuthority(){return mixed_.get();}
    bool mixedEnabled(unsigned table)const{return mixedAt(table);}
    bool mixedHumanPresent()const{return mixed_&&mixed_->npcHumanPresent();}
    bool mixedNpcLive(MixedPoker::Identity npc)const{return mixed_&&mixed_->npcLive(npc);}
    int mixedNpcStool(MixedPoker::Identity npc)const{return mixed_?mixed_->npcPhysicalStool(npc):-1;}
    bool permitsMixedNpcSeat(MixedPoker::Identity npc,int stool)const{return mixed_&&mixed_->permitsNpcSeat(npc,stool);}
    bool claimMixedNpc(MixedPoker::Identity npc,int stool,glm::vec3 feet){return mixed_&&mixed_->claimNpc(npc,stool,feet);}
    bool standMixedNpc(MixedPoker::Identity npc){return mixed_&&mixed_->standNpc(npc);}
    void markResultPublished(unsigned table,std::uint32_t hand){if(mixedAt(table))mixed_->markResultPublished(hand);}
    std::optional<MixedPoker::View> mixedView(unsigned peer)const{
        if(!mixed_||peer>=capacity)return {};
        auto view=mixed_->snapshotHuman(peer,generation_[peer]);
        if(view){const auto reserved=activeTable(peer);if(reserved&&*reserved!=mixedTable)view->poker.countdownSeconds=0;}
        return view;
    }
    std::optional<unsigned> activeTable(int peer) const {
        if(!validPeer(peer))return {};
        for(unsigned i=0;i<count_;++i) if(mixedAt(i)?mixed_->participatesHuman(peer,generation_[peer]):tables_[i].participates(peer)) return i;
        return {};
    }
    bool permitsSeatClaim(int peer,Seat seat) const {
        if(!validPeer(peer) || !valid(seat.table) || !validPeer(seat.stool)) return false;
        const auto reserved=activeTable(peer);
        return (!reserved || *reserved==seat.table) && (mixedAt(seat.table)?
            mixed_->permitsHumanSeat(peer,generation_[peer],seat.stool):tables_[seat.table].permitsSeatClaim(peer,seat.stool));
    }
    bool permitsSeatClaim(int peer,int stool) const {return permitsSeatClaim(peer,{0,stool});}
    void sync(const std::array<bool,capacity>& connected,const SeatMap& claims,
              const std::array<std::uint32_t,capacity>& transportGeneration={}) {
        // Disconnect the old generation before its bankroll slot can be reset
        // or reused. Ordinary tables continue to see the same human roster.
        if(mixed_)for(int p=0;p<capacity;++p)if(generation_[p]&&
            (!connected[p]||transportGeneration[p]!=generation_[p])){
            mixed_->disconnectHuman(p,generation_[p]);generation_[p]=0;
            if(connected[p]){
                for(unsigned i=0;i<count_;++i)if(!mixedAt(i))tables_[i].peerDisconnected(p);
                connected_[p]=false;physical_[p].reset();
            }
        }
        for(int p=0;p<capacity;++p) if(connected[p]&&!connected_[p]) bankroll_.resetPeer(p,initialStack);
        if(mixed_)for(int p=0;p<capacity;++p)if(connected[p]&&!generation_[p]&&transportGeneration[p]&&
            mixed_->connectHuman(p,transportGeneration[p]))generation_[p]=transportGeneration[p];

        // Release any old physical mixed stool before moving claims elsewhere.
        if(mixed_)for(int p=0;p<capacity;++p)if(generation_[p]){
            const int old=mixed_->physicalHumanStool(p,generation_[p]);
            if(old>=0&&(!claims[p]||claims[p]->table!=mixedTable||claims[p]->stool!=old))
                mixed_->standHuman(p,generation_[p]);
        }
        SeatMap next{};
        for(unsigned i=0;i<count_;++i) {
            std::array<int,capacity> stools; stools.fill(-1);
            std::array<bool,capacity> used{};
            for(int p=0;p<capacity;++p) if(connected[p] && claims[p] && claims[p]->table==i &&
                    permitsSeatClaim(p,*claims[p]) && !used[claims[p]->stool]) {
                const auto s=claims[p]->stool;
                if(mixedAt(i)&&mixed_->physicalHumanStool(p,generation_[p])!=s&&
                   !mixed_->claimHuman(p,generation_[p],s))continue;
                stools[p]=s; used[s]=true; next[p]=claims[p];
            }
            if(!mixedAt(i))tables_[i].sync(connected,stools);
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
        if(mixed_&&generation_[peer]){mixed_->disconnectHuman(peer,generation_[peer]);generation_[peer]=0;}
        for(unsigned i=0;i<count_;++i) if(!mixedAt(i))tables_[i].peerDisconnected(peer);
        connected_[peer]=false; physical_[peer].reset(); bankroll_.resetPeer(peer,0);
    }
    void armFullRoomCooldowns(Clock::time_point now) {
        for(unsigned i=0;i<count_;++i)
            if(everyoneSeated(i)) {if(mixedAt(i))mixed_->armFullRoomCooldown(now);else tables_[i].armFullRoomCooldown(now);}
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
            if(mixedAt(i)){
                if(pending)mixed_->suspendAutoStart();
                else {const bool started=mixed_->update(now,seed,everyoneSeated(i));dealt=started||dealt;
                    if(started)npcActionAt_=now+std::chrono::milliseconds(650);mixed_->npcReady(i);}
                if(!npcActionAt_||now>=*npcActionAt_)if(mixed_->tickNpc(unsigned((now.time_since_epoch().count()/1000000)%100)))
                    npcActionAt_=now+std::chrono::milliseconds(650);
            } else if(pending) tables_[i].suspendAutoStart();
            else dealt=tables_[i].updateAutoStart(now,seed,everyoneSeated(i))||dealt;
        }
        return dealt;
    }
    bool active(unsigned table=0) const {return valid(table)&&(mixedAt(table)?mixed_->active():tables_[table].active());}
    Snapshot snapshot(int peer,unsigned table=0) const {
        if(!valid(table)) return {};
        Snapshot state;
        if(mixedAt(table)) {if(const auto view=mixedView(peer))state=view->poker;else return {};}
        else state=tables_[table].snapshot(peer);
        const auto reserved=activeTable(peer);
        if(reserved && *reserved!=table) state.countdownSeconds=0;
        return state;
    }
    bool submit(int peer,const ActionRequest& action,unsigned table=0) {
        return validPeer(peer) && valid(table) && activeTable(peer)==table &&
               physical_[peer] && physical_[peer]->table==table && (mixedAt(table)?
               mixed_->submitHuman(peer,generation_[peer],action):tables_[table].submit(peer,action));
    }
    bool submitReady(int peer,NextHand::Request request) {
        const auto table=request.table;
        return validPeer(peer) && valid(table) && !activeTable(peer) &&
               physical_[peer] && physical_[peer]->table==table && (mixedAt(table)?
               mixed_->submitReady(peer,generation_[peer],request):tables_[table].submitReady(peer,request));
    }
    NextHand::Status nextHandStatus(int peer,unsigned table) const {
        return valid(table)&&validPeer(peer) ? (mixedAt(table)?mixed_->nextHandStatus(peer,generation_[peer],table):tables_[table].nextHandStatus(peer,table)) : NextHand::Status{};
    }
    const Holdem& completedGame() const {return tables_[0].completedGame();}
    std::optional<bool> prizeWin(int peer,unsigned table=0) const {return valid(table)&&validPeer(peer)?(mixedAt(table)?mixed_->prizeWin(peer,generation_[peer]):tables_[table].prizeWin(peer)):std::nullopt;}
    std::optional<CashierWire::State> cashierState(int peer) const {return tables_[0].cashierState(peer);}
    bool setRouletteChips(unsigned peer,int chips) {
        if(peer>=capacity || !connected_[peer] || chips<0) return false;
        const int prior=bankroll_.chips[peer];
        if(chips==prior) return true;
        // Standing does not release the dealt seat. A wager may reduce only
        // spendable chips, but a pending win or refund must pay even reseated.
        if(chips<prior && physical_[peer]) return false;
        if(const auto table=activeTable(peer); table && !applyExternal(*table,peer,chips))
            return false;
        bankroll_.chips[peer]=chips;
        notifyExternal(peer);
        return true;
    }
    bool rouletteDebitAllowed(unsigned p,int next) const {
        if(p>=capacity || !connected_[p] || next<0 || physical_[p]) return false;
        const auto table=activeTable(p);
        return !table || canExternal(*table,p,next);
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
            if(table && !canExternal(*table,p,*next[p])) return false;
        }
        // All peers/dealt-stack changes are preflighted before any mutation.
        for(unsigned p=0;p<capacity;++p) if(next[p]) {
            if(const auto table=activeTable(p)) (void)applyExternal(*table,p,*next[p]);
            bankroll_.chips[p]=*next[p];
            notifyExternal(p);
        }
        return true;
    }
    bool recoveryStanding(unsigned peer)const {return peer<capacity&&connected_[peer]&&!physical_[peer]&&!activeTable(int(peer));}
    bool creditRecovery(unsigned peer,int amount) {
        // Caller verifies current station, other-game escrow and authoritative quiz score.
        return recoveryStanding(peer)&&bankroll_.cashier.creditRecovery(peer,amount);
    }
    bool creditRecoveryChips(unsigned peer,int amount,bool impossible=false) {
        if(!recoveryStanding(peer)||(impossible?amount!=5000:(amount<=0||amount>1000)))return false;
        const int current=bankroll_.chips[peer];
        if(current<0||std::int64_t(current)+amount>sharedChipLimit)return false;
        std::array<std::optional<int>,capacity> next{};next[peer]=current+amount;
        return commitRouletteBalances(next);
    }
    ExchangeResult submitCashier(int peer,CashierRequest request,bool reachedCounter) {
        if(!validPeer(peer)) return ExchangeResult::InvalidRequest;
        // A different table's hand cannot reserve this standing player's
        // wallet. Own physical seats and unsettled own hands (including a
        // mixed-table participant who has stood up) still deny exchanges.
        return tables_[0].submitCashier(peer,request,reachedCounter && !physical_[peer],activeTable(peer).has_value());
    }
};
}
