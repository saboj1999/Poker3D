#pragma once
#include "CasualTimingPolicy.h"
#include "BaccaratHostRound.h"
#include "BlackjackHostTable.h"
#include "CasinoTableWire.h"
#include "RoomPokerTables.h"
#include <optional>
#include <functional>

namespace Poker3D::CasinoRoom {
namespace CG=CasinoTable;
namespace CW=CasinoTableWire;
using CG::Serial;
using Baccarat::WalletResult;
using Time=std::int64_t;
using BJ=BlackjackHostTable;
inline constexpr CG::Key baccaratKey{CG::Game::Baccarat,0},blackjackKey{CG::Game::Blackjack,0};
inline constexpr unsigned chairs=4;
inline constexpr Time cardBettingMs=CasualTiming::cardBettingMs,blackjackTurnMs=CasualTiming::blackjackTurnMs,
    blackjackAwayMs=CasualTiming::blackjackAwayMs,resultMs=CasualTiming::blackjackResultMs;
inline constexpr Time blackjackRevealLeadMs=CasualTiming::blackjackRevealLeadMs; // room grant follows bounded card presentation
inline constexpr unsigned gameIndex(CG::Key k) {return k.game==CG::Game::Baccarat?0u:k.game==CG::Game::Blackjack?1u:2u;}
inline constexpr unsigned replicaIndex(CG::Key k) {return k.valid()?2u*k.table+gameIndex(k):4u;}
inline constexpr std::array<CG::Key,2> keys{baccaratKey,blackjackKey};
inline constexpr std::array<CG::Key,4> allKeys{baccaratKey,blackjackKey,
    CG::Key{CG::Game::Baccarat,1},CG::Key{CG::Game::Blackjack,1}};
struct Seat {
    CG::Key key{};
    unsigned chair{};
    CG::SeatToken token{};
};

// This is a view/bridge of the existing room ledger. No balance copy or second wallet.
// The only numerical write calls the room's existing checked external-stack method,
// which refreshes Hold'em tables and the recipient cashier/wallet stream.
class SharedWallet {
    Phase2::RoomPokerTables& room_;
    const CG::PeerSessions& peers_;
    std::function<bool(unsigned)> debitAllowed_;
public:
    SharedWallet(Phase2::RoomPokerTables& room,const CG::PeerSessions& peers):room_(room),peers_(peers){}
    void setDebitAllowed(std::function<bool(unsigned)> fn) {debitAllowed_=std::move(fn);}
    std::optional<int> read(unsigned peer,Serial g) const {
        if(!peers_.active(peer,g))return {};
        const auto state=room_.cashierState(static_cast<int>(peer));
        return state ? std::optional{state->chips}:std::nullopt;
    }
    const CashierRules& cashierRules()const{return room_.cashierRules();}
    WalletResult adjust(unsigned peer,Serial g,std::int64_t delta) {
        // A disconnected room-session wallet is retired by RoomPokerTables.
        if(!peers_.active(peer,g))return WalletResult::Retired;
        const auto before=read(peer,g);
        if(!before || delta < -std::int64_t(*before) ||
           delta > std::int64_t(sharedChipLimit)-*before) return WalletResult::Retry;
        if(!delta)return WalletResult::Applied;
        if(delta<0 && debitAllowed_ && !debitAllowed_(peer))return WalletResult::Retry;
        return room_.setRouletteChips(peer,static_cast<int>(*before+delta)) ?
            WalletResult::Applied : WalletResult::Retry;
    }
    WalletResult baccarat(Baccarat::WalletOwner owner,std::int64_t delta) {
        return adjust(owner.slot,owner.peerGeneration,delta);
    }
    bool blackjack(BJ::Key owner,int delta) {
        const auto r=adjust(owner.slot,owner.peerGeneration,delta);
        // Retired credits can never touch a replacement slot. Clearing the
        // old escrow mirrors the already-retired room-session wallet.
        return r==WalletResult::Applied || (r==WalletResult::Retired && delta>=0);
    }
};

// Single threaded. Call begin/depart from actual connection lifecycle; a slot
// index or matching Steam ID by itself is never reused as a generation.
class Host {
    struct Peer {
        std::optional<Seat> seat{};
        Serial lastSequence{};
        std::array<std::optional<CW::State>,2> sent{};
        std::optional<BJ::Key> blackjackAccount{};
        std::optional<Time> awaySince{};
    };
    CG::PeerSessions peers_;
    SharedWallet wallet_;
    std::array<Peer,CG::roomCapacity> rows_{};
    CG::Key baccaratKey_,blackjackKey_;
    std::array<CG::IntentGate,2> gates_;
    Baccarat::HostRound bac_{}; // Baccarat uses its own 15s betting / 12s result; Blackjack unchanged.
    struct Patron {
        Baccarat::NpcOwner owner{};
        std::optional<unsigned> chair;
        Serial lastSequence{};
    } patron_;
    std::function<WalletResult(Baccarat::NpcOwner,std::int64_t)> patronWallet_;
    NpcWallet::Registry& npcAccounts_;
    bool sharedPatronWallet_{};
    std::optional<NpcWallet::Lease> patronLease_;
    static NpcWallet::Key patronKey(Baccarat::NpcOwner owner){
        if(owner.generation>UINT32_MAX)return {};
        return {owner.id,static_cast<std::uint32_t>(owner.generation)};
    }
    BJ blackjack_;
    BJ::Key bjPatron_{};
    std::optional<NpcWallet::Lease> bjPatronLease_;
    static NpcWallet::Key bjPatronKey(BJ::Key key) {
        return key.npc&&key.peerGeneration<=UINT32_MAX?NpcWallet::Key{key.slot,static_cast<std::uint32_t>(key.peerGeneration)}:NpcWallet::Key{};
    }
    Serial bjPatronRound_{};
    unsigned bjPatronActions_{};
    static constexpr Time bjPatronDelay=650;
    Time blackjackDeadline_{};
    std::optional<Time> blackjackGrantAt_;
    Serial blackjackTimerTurn_{};
    static constexpr BJ::Key bjKey(unsigned peer,CG::SeatToken t) {
        return {peer,t.peerGeneration,t.seatGeneration};
    }
    static constexpr Time after(Time now,Time delta) {
        return now>(std::numeric_limits<Time>::max)()-delta ?
            (std::numeric_limits<Time>::max)():now+delta;
    }
    static constexpr std::uint16_t remaining(Time now,Time until) {
        if(now<0 || until<=now) return 0;
        // Broadcast second granularity, not 60 private snapshots per second.
        const auto ms=std::min<Time>(65000,until-now);
        return static_cast<std::uint16_t>((ms+999)/1000*1000);
    }
    static constexpr CW::CardCode card(unsigned rank,unsigned suit) {
        if(rank<2 || rank>14 || suit>=4) return 0;
        return static_cast<CW::CardCode>(1+suit*13+rank-2);
    }
    static CW::Cards baccaratHand(const Baccarat::Hand& hand) {
        CW::Cards out{};
        out.size=static_cast<std::uint8_t>(hand.size);
        for(unsigned i=0;i<out.size;++i) {
            const auto c=hand.cards[i];out.value[i]=card(c.rank==1?14:c.rank,c.suit);
        }
        return out;
    }
    static CW::Cards blackjackHand(const BJ::Hand& hand,unsigned from=0) {
        CW::Cards out{};
        for(unsigned i=from;i<static_cast<unsigned>(hand.size);++i)
            out.value[out.size++]=card(hand.cards[i].rank,hand.cards[i].suit);
        return out;
    }
    static constexpr Baccarat::Choice choice(unsigned wire) {
        return wire==0 ? Baccarat::Choice::Player : wire==1 ? Baccarat::Choice::Banker : Baccarat::Choice::Tie;
    }
    auto bjAdjust() {return [this](BJ::Key owner,int d){if(owner.npc){
            if(owner!=bjPatron_||!bjPatronLease_||bjPatronLease_->actor!=bjPatronKey(owner))return false;
            return npcAccounts_.adjust(*bjPatronLease_,d);
        }
        return wallet_.blackjack(owner,d);};}
    auto bacAdjust() {return [this](Baccarat::WalletOwner owner,std::int64_t d){return wallet_.baccarat(owner,d);};}
    bool removeSeat(unsigned slot,Time now) {
        auto& row=rows_[slot];
        if(!row.seat)return true;
        auto s=*row.seat;
        const bool released=gates_[gameIndex(s.key)].release(slot,s.token);
        if(released) {
            row.seat.reset();
            if(s.key==blackjackKey_) {
                if(blackjack_.phase()==BJ::Phase::Playing && blackjack_.actorSlot()==slot &&
                   blackjackDeadline_ && now>=blackjackDeadline_)
                    blackjack_.timeout(blackjackKey_.table,blackjack_.round(),blackjack_.turn(),bjAdjust());
                row.awaySince=now;
            }
        }
        return released;
    }
    Serial round(CG::Key k) const {return k==baccaratKey_?bac_.round():blackjack_.round();}
    bool humanBetsAtBlackjack()const {
        const auto snapshot=blackjack_.snapshot();
        const auto patronChair=blackjack_.chairFor(bjPatron_);
        for(unsigned i=0;i<snapshot.seats.size();++i)
            if(i!=patronChair&&snapshot.seats[i].stake)return true;
        return false;
    }
    bool betsAtBlackjack() const {
        for(const auto& seat:blackjack_.snapshot().seats)if(seat.stake)return true;
        return false;
    }
    void updateBlackjackClock(BJ::Phase prior,Time now) {
        const auto next=blackjack_.phase();
        if(next==BJ::Phase::Betting) {
            if(!blackjackDeadline_ && betsAtBlackjack())blackjackDeadline_=after(now,cardBettingMs);
        } else if(next==BJ::Phase::Playing && (prior!=next || blackjackTimerTurn_!=blackjack_.turn())) {
            blackjackTimerTurn_=blackjack_.turn();
            if(blackjack_.actorNpc()){blackjackGrantAt_.reset();blackjackDeadline_=after(now,bjPatronDelay);}
            else {blackjackGrantAt_=after(now,blackjackRevealLeadMs);blackjackDeadline_=0;}
        } else if(next==BJ::Phase::Result && prior!=next) { blackjackGrantAt_.reset();blackjackDeadline_=after(now,resultMs); }
        else if(next==BJ::Phase::Settling){blackjackGrantAt_.reset();blackjackDeadline_=0;}
    }
    bool anyPhysicalSeat(CG::Key key) const {
        return (key==baccaratKey_ && patron_.chair.has_value()) || std::any_of(rows_.begin(),rows_.end(),[&](const auto& row){return row.seat && row.seat->key==key;});
    }
    std::optional<Time> awayDeadline() const {
        const auto actor=blackjack_.actorSlot();
        if(actor>=rows_.size() || !rows_[actor].awaySince) return {};
        return after(*rows_[actor].awaySince,blackjackAwayMs);
    }
    bool chairFree(CG::Key key,unsigned chair)const {
        if(key==baccaratKey_ && patron_.chair==chair)return false;
        if(key==blackjackKey_ && bjPatron_ && chair==CW::npcBlackjackChair)return false;
        for(const auto& row:rows_)if(row.seat && row.seat->key==key && row.seat->chair==chair)return false;
        return true;
    }
public:
    explicit Host(Phase2::RoomPokerTables& ledger,std::uint16_t table=0):wallet_(ledger,peers_),
        baccaratKey_{CG::Game::Baccarat,table},blackjackKey_{CG::Game::Blackjack,table},
        gates_{CG::IntentGate(baccaratKey_),CG::IntentGate(blackjackKey_)},npcAccounts_(ledger.npcWallets()),blackjack_(table) {}
    void setDebitAllowed(std::function<bool(unsigned)> fn) {wallet_.setDebitAllowed(std::move(fn));}
    // Server-only adapter: callers use independent actor registry and ledger.
    // Not wired to human packet admission. Wire occupant mapping must be extended
    // before enabling in a live room.
    bool configureBaccaratPatron(Baccarat::NpcOwner owner,
            std::function<WalletResult(Baccarat::NpcOwner,std::int64_t)> wallet) {
        if(!owner || !wallet || patron_.chair || patronLease_ || bac_.npcBusy(patron_.owner) ||
           (patron_.owner && (patron_.owner.id!=owner.id || owner.generation<=patron_.owner.generation)))return false;
        patron_={owner,{},0};patronWallet_=std::move(wallet);sharedPatronWallet_=false;patronLease_.reset();return true;
    }
    // Shared actor account adapter. Existing round still owns actual escrow,
    // debit/refund/settlement and replay checks. Missing/expired lease returns
    // Retry, never a silent retired payout into a different actor.
    bool configureSharedBaccaratPatron(Baccarat::NpcOwner owner,int initialChips){
        const auto key=patronKey(owner);
        if(baccaratKey_.table!=1||!key||patron_.chair||bac_.npcBusy(patron_.owner)||patronLease_||
           (patron_.owner&&(patron_.owner.id!=owner.id||owner.generation<=patron_.owner.generation)))return false;
        if(!npcAccounts_.ensure(key,initialChips))return false;
        if(!configureBaccaratPatron(owner,[this](Baccarat::NpcOwner who,std::int64_t delta){
            if(who!=patron_.owner||!patronLease_||patronLease_->actor!=patronKey(who)||
               !npcAccounts_.adjust(*patronLease_,delta))return WalletResult::Retry;
            return WalletResult::Applied;
        }))return false;
        sharedPatronWallet_=true;return true;
    }
    std::optional<int> sharedBaccaratPatronBalance(Baccarat::NpcOwner owner)const{
        return sharedPatronWallet_&&owner==patron_.owner?npcAccounts_.balance(patronKey(owner)):std::nullopt;
    }
    // Registered actor selection is only possible when the previous physical
    // patron and all its old escrow have released the exclusive venue lease.
    std::optional<int> registeredBaccaratBalance(Baccarat::NpcOwner owner)const{return npcAccounts_.balance(patronKey(owner));}
    std::optional<Baccarat::NpcOwner> seatedBaccaratPatron()const{return patron_.chair?std::optional{patron_.owner}:std::nullopt;}
    bool canClaimRegisteredBaccarat(Baccarat::NpcOwner owner,unsigned chair)const{
        return baccaratKey_.table==1&&owner&&chair<chairs&&!patron_.chair&&!patronLease_&&!bac_.npcBusy(patron_.owner)&&
            npcAccounts_.available(patronKey(owner))&&chairFree(baccaratKey_,chair);
    }
    bool claimRegisteredBaccarat(Baccarat::NpcOwner owner,unsigned chair,Time now,bool permitted){
        if(now<0||!permitted||!canClaimRegisteredBaccarat(owner,chair))return false;
        if(owner!=patron_.owner||!sharedPatronWallet_){
            patron_={owner,{},0};sharedPatronWallet_=true;
            patronWallet_=[this](Baccarat::NpcOwner who,std::int64_t delta){
                if(who!=patron_.owner||!patronLease_||patronLease_->actor!=patronKey(who)||!npcAccounts_.adjust(*patronLease_,delta))return WalletResult::Retry;
                return WalletResult::Applied;
            };
        }
        return claimBaccaratPatron(owner,chair,now,true);
    }
    bool canClaimBaccaratPatron(Baccarat::NpcOwner owner,unsigned chair) const {
        return owner && owner==patron_.owner && patronWallet_ && !patron_.chair &&
               chair<chairs && chairFree(baccaratKey_,chair) && (!sharedPatronWallet_||npcAccounts_.available(patronKey(owner)));
    }
    bool claimBaccaratPatron(Baccarat::NpcOwner owner,unsigned chair,Time now,bool permitted) {
        if(now<0||!permitted||!canClaimBaccaratPatron(owner,chair))return false;
        if(sharedPatronWallet_){patronLease_=npcAccounts_.acquire(patronKey(owner),NpcWallet::Venue::Baccarat2);if(!patronLease_)return false;}
        if(!anyPhysicalSeat(baccaratKey_))bac_.openEmpty(now);
        patron_.chair=chair;return true;
    }
    bool standBaccaratPatron(Baccarat::NpcOwner owner) {
        if(!owner||owner!=patron_.owner||!patron_.chair)return false;
        if(sharedPatronWallet_){
            if(bac_.npcBusy(owner)||!patronLease_||!npcAccounts_.release(*patronLease_))return false;
            patronLease_.reset();
        }
        patron_.chair.reset();return true;
    }
    // Neutral life suspension releases the physical stool immediately but
    // retains unpaid escrow and its exclusive actor wallet lease.
    bool suspendSharedBaccaratPatron(Baccarat::NpcOwner owner){
        if(!sharedPatronWallet_||owner!=patron_.owner)return false;
        patron_.chair.reset();
        if(patronLease_&&!bac_.npcBusy(owner)){
            if(!npcAccounts_.release(*patronLease_))return false;
            patronLease_.reset();
        }
        return true;
    }
    bool betBaccaratPatron(Baccarat::NpcOwner owner,Serial round,Serial sequence,
                           Baccarat::Choice choice,int amount,Time now) {
        if(!owner||owner!=patron_.owner||!patron_.chair||!patronWallet_||now<0||
           round!=bac_.round()||sequence<=patron_.lastSequence)return false;
        patron_.lastSequence=sequence;
        return bac_.npcBet(owner,choice,amount,now,patronWallet_);
    }
    bool clearBaccaratPatron(Baccarat::NpcOwner owner,Serial round,Serial sequence,Time now) {
        if(!owner||owner!=patron_.owner||!patron_.chair||!patronWallet_||now<0||
           round!=bac_.round()||sequence<=patron_.lastSequence)return false;
        patron_.lastSequence=sequence;return bac_.npcClear(owner,now,patronWallet_);
    }
    std::optional<unsigned> baccaratPatronChair(Baccarat::NpcOwner owner)const {
        return owner&&owner==patron_.owner?patron_.chair:std::nullopt;
    }
    bool baccaratHumanWagered()const {
        for(unsigned p=0;p<rows_.size();++p) {
            if(bac_.walletBusy({p,peers_.generation(p)}))return true;
        }
        return false;
    }
    Serial baccaratRound()const{return bac_.round();}
    bool baccaratPatronBusy(Baccarat::NpcOwner owner)const{return bac_.npcBusy(owner);}
    Baccarat::Stakes baccaratPatronStakes(Baccarat::NpcOwner owner)const{return bac_.npcStakes(owner);}
    std::array<std::int64_t,3> baccaratPatronReturns(Baccarat::NpcOwner owner)const{return bac_.npcConfirmedReturns(owner);}
    bool enableBlackjackPatron() {
        if(blackjackKey_!=CW::npcBlackjackKey||bjPatron_||!chairFree(blackjackKey_,CW::npcBlackjackChair))return false;
        const BJ::Key actor{103,1,1,true};
        if(!npcAccounts_.ensure(bjPatronKey(actor),1000))return false;
        const auto lease=npcAccounts_.acquire(bjPatronKey(actor),NpcWallet::Venue::Blackjack2);
        if(!lease)return false;
        if(blackjack_.sit(blackjackKey_.table,actor,blackjack_.freeChair(CW::npcBlackjackChair))!=BJ::Reject::None){
            npcAccounts_.release(*lease);return false;
        }
        bjPatronLease_=lease;
        bjPatron_=actor;return true;
    }
    int blackjackPatronBalance()const{return npcAccounts_.balance(bjPatronKey(bjPatron_)).value_or(0);}
    bool standBlackjackPatron() {
        if(!bjPatron_||!bjPatronLease_||!npcAccounts_.owns(*bjPatronLease_)||blackjack_.walletBusy(bjPatron_))return false;
        if(blackjack_.leave(blackjackKey_.table,bjPatron_,bjAdjust())!=BJ::Reject::None)return false;
        if(!npcAccounts_.release(*bjPatronLease_))return false;
        bjPatronLease_.reset();bjPatron_={};bjPatronRound_=0;return true;
    }
    unsigned blackjackPatronActions()const{return bjPatronActions_;}
    Host(const Host&)=delete;
    Host& operator=(const Host&)=delete;
    Serial connect(unsigned p) {
        const auto generation=peers_.begin(p);
        if(generation)rows_[p]={};
        return generation;
    }
    Serial generation(unsigned p)const{return peers_.generation(p);}
    std::optional<Seat> occupancy(unsigned peer) const {return peer<rows_.size()?rows_[peer].seat:std::nullopt;}
    bool blackjackWalletBusy(unsigned p) const {
        if(p>=rows_.size())return false;const auto g=peers_.generation(p);if(!g)return false;
        const auto own=rows_[p].blackjackAccount;
        return own&&own->peerGeneration==g&&blackjack_.walletBusy(*own);
    }
    bool walletBusy(unsigned p) const {
        if(p>=rows_.size())return false;const auto g=peers_.generation(p);if(!g)return false;
        return bac_.walletBusy({p,g}) || blackjackWalletBusy(p);
    }
    std::int64_t baccaratReservedGross(unsigned p)const {
        return p<rows_.size()?bac_.reservedGross({p,peers_.generation(p)}):0;
    }
    // Check only incremental chip purchases when Baccarat has unresolved
    // gross liability. Selling chips only frees headroom. Other cashier
    // eligibility and replay/receipt validation remain in the existing path.
    bool baccaratCashierAllows(unsigned p,CashierRequest request,std::int64_t totalGross)const {
        if(!totalGross || request.direction!=ExchangeDirection::BuyChips || !CashierWire::valid(request))return true;
        if(totalGross<0 || totalGross>sharedChipLimit || p>=rows_.size())return false;
        const auto before=wallet_.read(p,peers_.generation(p));
        const auto& rules=wallet_.cashierRules();
        return before && *before>=0 && rules.chipsPerLot>0 &&
            std::int64_t(*before)+std::int64_t(request.lots)*rules.chipsPerLot+totalGross<=rules.maxBalance;
    }
    bool blocksNewCardBetForBlackjack(unsigned p,CG::Key target) const {
        return target.game==CG::Game::Blackjack ? walletBusy(p):blackjackWalletBusy(p);
    }
    bool stand(unsigned p,Time now) {
        if(p>=rows_.size())return false;
        const auto old=blackjack_.phase();
        const bool removed=removeSeat(p,now);
        if(removed)updateBlackjackClock(old,now);
        return removed;
    }
    bool depart(unsigned p,Serial generation,Time now) {
        if(!peers_.depart(p,generation))return false;
        // Retire the generation before finalizing its seat; pending results
        // never post to a subsequently recycled transport slot.
        const auto account=rows_[p].blackjackAccount;
        const bool safe=stand(p,now);
        if(account) {
            const auto prior=blackjack_.phase();
            blackjack_.leave(blackjackKey_.table,*account,bjAdjust());
            updateBlackjackClock(prior,now);
        }
        rows_[p]={};
        return safe;
    }
    // Eligibility is app authority: accepted interior pose within the authored
    // seat trigger, no held Hold'em/roulette physical seat, open room state.
    template<class Permit>
    CG::Result consume(unsigned authenticatedSlot,const CW::Intent& x,Time now,Permit&& eligible,
                       bool otherCardEscrow=false,std::int64_t otherBaccaratGross=0) {
        using Result=CG::Result;
        const auto& st=x.stamp;
        if(st.key!=baccaratKey_ && st.key!=blackjackKey_) return CG::Result::WrongTable;
        const auto game=gameIndex(st.key);
        if(game>=gates_.size())return Result::WrongTable;
        if(!CW::valid(x) || now<0 || !peers_.active(authenticatedSlot,st.seat.peerGeneration))
            return Result::NoSeat;
        if(st.round!=round(st.key))return Result::WrongRound;
        auto& peer=rows_[authenticatedSlot];
        // One monotonic client serial per connection across BOTH tables.
        if(st.sequence<=peer.lastSequence)return Result::Replay;
        peer.lastSequence=st.sequence;
        if(x.action==CW::Action::Claim) {
            if(peer.seat || x.choiceOrChair>=chairs || !chairFree(st.key,x.choiceOrChair) ||
               !eligible(authenticatedSlot,st.key,x.choiceOrChair))
                return Result::RuleRejected;
            const auto token=gates_[game].claim(authenticatedSlot,peers_);
            if(!token)return Result::NoSeat;
            const bool firstPhysical=!anyPhysicalSeat(st.key);
            if(st.key==blackjackKey_) {
                if(!peer.blackjackAccount) {
                    const auto account=bjKey(authenticatedSlot,token);
                    // A recycled slot can sit as an observer while a
                    // retired generation's record is being cleared.
                    if(blackjack_.sit(st.key.table,account,bjPatron_?blackjack_.freeChair(authenticatedSlot):authenticatedSlot)==BJ::Reject::None)
                        peer.blackjackAccount=account;
                    else if(blackjack_.phase()==BJ::Phase::Betting) {
                        gates_[game].release(authenticatedSlot,token);return Result::RuleRejected;
                    }
                }
                if(blackjack_.phase()==BJ::Phase::Playing && blackjack_.actorSlot()==authenticatedSlot && peer.awaySince) {
                    if(now>=after(*peer.awaySince,blackjackAwayMs)) {
                        const auto prior=blackjack_.phase();
                        blackjack_.timeoutHand(st.key.table,st.round,blackjack_.turn(),bjAdjust());
                        updateBlackjackClock(prior,now);
                    }
                    if(blackjack_.phase()==BJ::Phase::Playing && blackjack_.actorSlot()==authenticatedSlot) {
                        blackjackGrantAt_=after(now,blackjackRevealLeadMs);blackjackDeadline_=0;
                    }
                }
                peer.awaySince.reset();
                if(firstPhysical && blackjack_.phase()==BJ::Phase::Betting && !blackjackDeadline_ && !betsAtBlackjack())
                    blackjackDeadline_=after(now,cardBettingMs);
            } else if(firstPhysical) bac_.openEmpty(now);
            peer.seat=Seat{st.key,x.choiceOrChair,token};
            return Result::Accepted;
        }
        if(!peer.seat || peer.seat->key!=st.key || peer.seat->token!=st.seat)return Result::NoSeat;
        const auto old=blackjack_.phase();
        const auto verdict=gates_[game].apply(authenticatedSlot,peers_,st,round(st.key),[&] {
            if(x.action==CW::Action::Leave)return removeSeat(authenticatedSlot,now);
            // An unresolved Blackjack stake owns its maximum-credit headroom.
            // Do not accept a different card wager that may later credit it
            // above the limit. Existing Hit/Stand/Double/Split and settlement
            // remain on their own authority path; rejected new bets still
            // consume their authenticated sequence.
            if(x.action==CW::Action::Bet && (otherCardEscrow ||
               blocksNewCardBetForBlackjack(authenticatedSlot,st.key)))return false;
            if(st.key==baccaratKey_) {
                if(x.action==CW::Action::Clear)return bac_.clear(authenticatedSlot,st.seat,now,bacAdjust());
                if(x.action!=CW::Action::Bet)return false;
                const auto before=wallet_.read(authenticatedSlot,st.seat.peerGeneration);
                const auto proposed=bac_.proposedGross({authenticatedSlot,st.seat.peerGeneration},choice(x.choiceOrChair),x.chips);
                if(!before || *before<x.chips || !proposed || otherBaccaratGross<0 ||
                   otherBaccaratGross>sharedChipLimit || std::int64_t(*before)-x.chips+*proposed+otherBaccaratGross>sharedChipLimit)
                    return false;
                return bac_.bet(authenticatedSlot,st.seat,choice(x.choiceOrChair),x.chips,now,bacAdjust());
            }
            if(x.action==CW::Action::Bet) {
                if(!peer.blackjackAccount) {
                    if(blackjack_.phase()!=BJ::Phase::Betting) return false;
                    const auto account=bjKey(authenticatedSlot,st.seat);
                    if(blackjack_.sit(st.key.table,account,bjPatron_?blackjack_.freeChair(authenticatedSlot):authenticatedSlot)!=BJ::Reject::None) return false;
                    peer.blackjackAccount=account;
                }
                if(blackjack_.phase()==BJ::Phase::Betting && blackjackDeadline_ &&
                   now>=blackjackDeadline_ && !betsAtBlackjack()) blackjackDeadline_=0;
                if(blackjackDeadline_ && now>=blackjackDeadline_)return false;
                return blackjack_.wager(st.key.table,st.round,*peer.blackjackAccount,x.chips,
                    wallet_.read(authenticatedSlot,st.seat.peerGeneration).value_or(-1),bjAdjust())==BJ::Reject::None;
            }
            if(!peer.blackjackAccount || blackjackGrantAt_ || !blackjackDeadline_ || now>=blackjackDeadline_)return false;
            const auto who=*peer.blackjackAccount;
            BJ::Move move{};
            switch(x.action) {
            case CW::Action::Hit:move=BJ::Move::Hit;break;
            case CW::Action::StandHand:move=BJ::Move::Stand;break;
            case CW::Action::Double:move=BJ::Move::Double;break;
            case CW::Action::Split:move=BJ::Move::Split;break;
            default:return false;
            }
            return blackjack_.act(st.key.table,st.round,x.turn,who,move,
                wallet_.read(authenticatedSlot,st.seat.peerGeneration).value_or(-1),bjAdjust())==BJ::Reject::None;
        });
        if(st.key==blackjackKey_)updateBlackjackClock(old,now);
        return verdict;
    }
    template<class BacDeal,class BlackjackDeck>
    void update(Time now,BacDeal&& deal,BlackjackDeck&& deck) {
        if(now<0)return;
        bac_.advance(now,bacAdjust(),std::forward<BacDeal>(deal),[&](auto owner,auto delta) {
            return patronWallet_?patronWallet_(owner,delta):WalletResult::Retry;
        });
        if(sharedPatronWallet_&&!patron_.chair&&patronLease_&&!bac_.npcBusy(patron_.owner))
            if(npcAccounts_.release(*patronLease_))patronLease_.reset();
        const auto old=blackjack_.phase();
        // A disconnect can refund the last human wager before the deal.
        // Return the patron's escrow through the same core leave/refund path
        // rather than running a patron-only hand.
        if(bjPatron_&&old==BJ::Phase::Betting&&!humanBetsAtBlackjack()&&blackjack_.walletBusy(bjPatron_)) {
            const auto chair=blackjack_.chairFor(bjPatron_);
            if(blackjack_.leave(blackjackKey_.table,bjPatron_,bjAdjust())!=BJ::Reject::None)return;
            if(blackjack_.sit(blackjackKey_.table,bjPatron_,chair)!=BJ::Reject::None)return;
            bjPatronRound_=0;
        }
        if(bjPatron_&&old==BJ::Phase::Betting&&humanBetsAtBlackjack()&&
           bjPatronRound_!=blackjack_.round()&&now<blackjackDeadline_&&
           blackjack_.wager(blackjackKey_.table,blackjack_.round(),bjPatron_,20,blackjackPatronBalance(),bjAdjust())==BJ::Reject::None)
            bjPatronRound_=blackjack_.round();
        if(old==BJ::Phase::Betting && blackjackDeadline_ && now>=blackjackDeadline_) {
            if(betsAtBlackjack()) blackjack_.closeBetting(blackjackKey_.table,blackjack_.round(),deck(),bjAdjust());
            else blackjackDeadline_=0;
        } else if(old==BJ::Phase::Playing) {
            if(blackjack_.actorNpc()) {
                if(blackjackDeadline_&&now>=blackjackDeadline_) {
                    const auto view=blackjack_.snapshot();
                    const auto& seat=view.seats[view.actor];
                    const auto& hand=seat.hands[seat.activeHand];
                    const auto legal=blackjack_.legalMask(bjPatron_,blackjackPatronBalance());
                    const auto value=hand.score().value;
                    const auto move=(legal&8)&&hand.cards[0].rank==8?BJ::Move::Split:
                        (legal&4)&&value>=9&&value<=11?BJ::Move::Double:
                        value<17?BJ::Move::Hit:BJ::Move::Stand;
                    if(blackjack_.act(blackjackKey_.table,blackjack_.round(),blackjack_.turn(),bjPatron_,move,blackjackPatronBalance(),bjAdjust())==BJ::Reject::None)
                        ++bjPatronActions_;
                }
            } else if(const auto due=awayDeadline()) {
                if(now>=*due) blackjack_.timeoutHand(blackjackKey_.table,blackjack_.round(),blackjack_.turn(),bjAdjust());
            } else if(blackjackGrantAt_) {
                if(now>=*blackjackGrantAt_) {
                    blackjackGrantAt_.reset();
                    // A late host tick still gives the entire decision window.
                    blackjackDeadline_=after(now,blackjackTurnMs);
                }
            } else if(blackjackDeadline_ && now>=blackjackDeadline_) {
                blackjack_.timeout(blackjackKey_.table,blackjack_.round(),blackjack_.turn(),bjAdjust());
            }
        } else if(old==BJ::Phase::Settling) {
            blackjack_.retrySettlement(bjAdjust());
        } else if(old==BJ::Phase::Result && now>=blackjackDeadline_) {
            blackjackDeadline_=0;
            if(blackjack_.openNext()) for(auto& row:rows_) if(row.blackjackAccount &&
                (!row.seat || row.seat->key!=blackjackKey_)) {
                blackjack_.leave(blackjackKey_.table,*row.blackjackAccount,bjAdjust());
                row.blackjackAccount.reset();row.awaySince.reset();
            }
        }
        updateBlackjackClock(old,now);
    }
    std::optional<CW::State> snapshot(unsigned to,CG::Key key,Time now) {
        const auto generation=peers_.generation(to);
        if(key!=baccaratKey_ && key!=blackjackKey_) return {};
        const auto game=gameIndex(key);
        if(!generation || game>=gates_.size())return {};
        CW::State s{};s.key=key;s.round=round(key);s.recipient=static_cast<std::uint8_t>(to);
        s.ownSeat.peerGeneration=generation;
        if(const auto& seat=rows_[to].seat;seat && seat->key==key)s.ownSeat=seat->token;
        for(unsigned p=0;p<rows_.size();++p)if(const auto& seat=rows_[p].seat;seat && seat->key==key)
            s.occupant[seat->chair]=static_cast<std::uint8_t>(p);
        if(key==baccaratKey_) {
            if(key==CW::npcBaccaratKey&&patron_.chair==CW::npcBaccaratChair)
                s.occupant[CW::npcBaccaratChair]=CW::npcOccupant;
            const auto phase=bac_.stage();
            s.phase=phase==Baccarat::Stage::Result?CW::Phase::Resolved:
                phase==Baccarat::Stage::Betting?CW::Phase::Betting:CW::Phase::Waiting;
            if(phase==Baccarat::Stage::Result)
                s.baccarat={baccaratHand(bac_.result().player),baccaratHand(bac_.result().banker)};
            s.ms=remaining(now,bac_.deadline());
            const Baccarat::WalletOwner owner{to,generation};
            const auto stakes=bac_.stakes(owner);
            const auto returns=bac_.confirmedReturns(owner);
            for(unsigned i=0;i<3;++i){s.ownStakes[i]=static_cast<std::uint32_t>(stakes[Baccarat::idx(choice(i))]);
                s.ownReturns[i]=static_cast<std::uint32_t>(returns[Baccarat::idx(choice(i))]);}
        } else {
            const auto v=blackjack_.snapshot();
            const bool resolved=v.phase==BJ::Phase::Result,playing=v.phase==BJ::Phase::Playing;
            s.phase=resolved?CW::Phase::Resolved:v.phase==BJ::Phase::Betting ?
                (blackjackDeadline_?CW::Phase::Betting:CW::Phase::Waiting):CW::Phase::Playing;
            s.ms=remaining(now,playing?awayDeadline().value_or(blackjackDeadline_):blackjackDeadline_);
            if(v.dealer.size)s.dealerUp=card(v.dealer.cards[0].rank,v.dealer.cards[0].suit);
            if(resolved && v.dealer.size)s.revealedDealerTail=blackjackHand(v.dealer,1);
            unsigned ownChair=BJ::noSeat;
            if(const auto own=rows_[to].blackjackAccount;own && own->peerGeneration==generation)
                ownChair=blackjack_.chairFor(*own);
            for(unsigned chair=0;chair<chairs;++chair) {
                const auto& a=v.seats[chair];
                if(bjPatron_&&blackjack_.chairFor(bjPatron_)==chair) {
                    s.occupant[CW::npcBlackjackChair]=CW::npcOccupant;
                    for(int i=0;i<a.handCount;++i)s.blackjack[CW::npcBlackjackChair][i]=blackjackHand(a.hands[static_cast<unsigned>(i)]);
                }
                for(const auto& peer:rows_) {
                if(peer.blackjackAccount && peer.seat && peer.seat->key==blackjackKey_ &&
                   blackjack_.chairFor(*peer.blackjackAccount)==chair)
                    for(int i=0;i<a.handCount;++i)
                        s.blackjack[peer.seat->chair][i]=blackjackHand(a.hands[static_cast<unsigned>(i)]);
                }
                if(chair!=ownChair)continue;
                if(!a.handCount)s.ownStakes[0]=static_cast<std::uint32_t>(a.stake);
                for(int i=0;i<a.handCount;++i) {
                    const auto& h=a.hands[static_cast<unsigned>(i)];
                    s.ownStakes[static_cast<unsigned>(i)]=static_cast<std::uint32_t>(h.stake);
                    if(resolved)s.ownReturns[static_cast<unsigned>(i)]=static_cast<std::uint32_t>(h.returned);
                }
            }
            const auto actor=blackjack_.actorSlot();
            // A room player can still own a hand while physically away.
            // Never associate that turn with a new occupant of their old stool.
            s.turnSlot=playing && !blackjackGrantAt_ && blackjackDeadline_ && actor<rows_.size() && rows_[actor].seat &&
                rows_[actor].seat->key==blackjackKey_ ? static_cast<std::uint8_t>(actor):CW::noTurn;
            if(playing&&blackjack_.actorNpc())s.turnSlot=CW::npcOccupant;
            if(playing && s.turnSlot==to && ownChair<chairs && s.ownSeat) {
                s.turn=v.turn;s.activeHand=static_cast<std::uint8_t>(v.seats[ownChair].activeHand);
                s.legalMask=static_cast<std::uint8_t>(blackjack_.legalMask(*rows_[to].blackjackAccount,
                    wallet_.read(to,generation).value_or(-1)));
            }
        }
        auto& previous=rows_[to].sent[game];
        s.revision=previous?previous->revision:1;
        if(previous && s!=*previous) {
            if(s.revision==(std::numeric_limits<Serial>::max)())return {};
            ++s.revision;
        }
        if(!CW::valid(s))return {};
        previous=s;
        return s;
    }
};

template<class Authorities>
std::int64_t baccaratGrossAcross(const Authorities& authorities,unsigned peer,unsigned skip=~0u){
    std::int64_t gross=0;
    for(unsigned table=0;table<authorities.size();++table)
        if(table!=skip && authorities[table])gross+=authorities[table]->baccaratReservedGross(peer);
    return gross;
}

template<class Authorities>
bool cardBetBlockedByBlackjack(const Authorities& authorities,unsigned peer,CG::Key target){
    return std::any_of(authorities.begin(),authorities.end(),[&](const auto* a){
        return a && a->blocksNewCardBetForBlackjack(peer,target);
    });
}

class Replica {
    std::array<std::optional<CW::State>,allKeys.size()> views_{};
    Serial sequence_{};
    Serial generation_{};
public:
    bool accept(unsigned local,const CW::State& state) {
        const auto index=replicaIndex(state.key);
        if(index>=views_.size() || state.recipient!=local || !CW::valid(state))return false;
        if(generation_ && state.ownSeat.peerGeneration!=generation_)return false;
        auto& old=views_[index];
        if(old && (state.round<old->round || state.revision<=old->revision))return false;
        generation_=state.ownSeat.peerGeneration;
        old=state;return true;
    }
    const std::optional<CW::State>& view(CG::Key key) const {
        static const std::optional<CW::State> empty;
        const auto i=replicaIndex(key);return i<views_.size()?views_[i]:empty;
    }
    std::optional<CW::Intent> intent(CG::Key key,CW::Action action,unsigned choiceOrChair=0,unsigned chips=0) {
        const auto& s=view(key);
        if(!s || sequence_==(std::numeric_limits<Serial>::max)() || choiceOrChair>255 || chips>65535)return {};
        CW::Intent x{{key,s->round,s->ownSeat,++sequence_},action,CW::isMove(action)?s->turn:0,
            static_cast<std::uint8_t>(choiceOrChair),static_cast<std::uint16_t>(chips)};
        return CW::valid(x)?std::optional{x}:std::nullopt;
    }
};
}
