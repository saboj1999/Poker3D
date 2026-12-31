#pragma once
#include "Holdem.h"
#include "CashierWire.h"
#include "PokerWire.h"
#include "PokerAudioEvent.h"
#include "PokerNextHand.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <limits>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Poker3D::Phase2 {
constexpr int capacity=Holdem::seatCount, noPeer=-1, initialStack=1000, maxChips=sharedChipLimit;
inline constexpr unsigned startDelaySeconds=15, fullRoomDelaySeconds=5;
constexpr auto actionMsg=static_cast<Net::Msg>(6), snapshotMsg=static_cast<Net::Msg>(7);
struct ActionRequest { std::uint32_t revision{}; Action action{}; int raiseTo{}; };
struct PublicPlayer {
    bool connected{},inHand{},folded{};
    int stool=-1,stack{},payout{};
    std::array<Card,2> revealed{};
    // Public hand identity; differs from current stool when a player stands/reseats.
    int handStool=-1;
};
struct Snapshot {
    std::uint32_t revision{};
    std::uint32_t handId{}, soundRevision{};
    unsigned countdownSeconds{};
    TableSound sound{};
    // Public cumulative contributions, indexed by physical stool for the entire hand.
    std::array<int,capacity> committedByStool{};
    Street street{};
    int recipient=-1,actor=-1,dealer=-1,smallBlind=-1,bigBlind=-1;
    int pot{},toCall{},minRaiseTo{},raiseToMax{},boardCount{};
    bool canRaise{},showdown{};
    std::array<Card,5> board{};
    std::array<PublicPlayer,capacity> players{};
    std::array<Card,2> ownHole{};
};
inline std::string countdownNotice(const Snapshot& s) {
    if(!s.countdownSeconds || (s.street!=Street::Idle && s.street!=Street::Complete) ||
       s.recipient<0 || s.recipient>=capacity || !s.players[s.recipient].connected) return {};
    return "Poker starts in "+std::to_string(s.countdownSeconds)+(s.countdownSeconds==1?" second":" seconds");
}
// Cosmetic accumulator shared by the host view, guest view, and transport test.
struct TossUpdate {
    bool clear{};
    std::array<int,capacity> amount{};
    bool operator==(const TossUpdate&) const = default;
};
class TossReplay {
    bool seen_{};
    std::uint32_t revision_{}, handId_{};
    std::array<int,capacity> prior_{};
public:
    TossUpdate observe(const Snapshot& s) {
        if(seen_ && (s.revision<=revision_ || s.handId<handId_)) return {};
        const bool newHand=s.handId!=handId_;
        TossUpdate out;
        out.clear=newHand;
        if(newHand) prior_={};
        // A guest's first view of an active hand should not replay old bets.
        for(int i=0;i<capacity;++i) {
            if(seen_ && s.committedByStool[i]>prior_[i])
                out.amount[i]=s.committedByStool[i]-prior_[i];
            prior_[i]=std::max(prior_[i],s.committedByStool[i]);
        }
        seen_=true;
        handId_=s.handId;
        revision_=s.revision;
        return out;
    }
};

inline bool validPeer(int peer) { return peer>=0 && peer<capacity; }
inline bool validAction(const ActionRequest& a) {
    return a.revision && a.action>=Action::Check && a.action<=Action::Raise &&
        (a.action==Action::Raise ? a.raiseTo>0 && a.raiseTo<=maxChips : a.raiseTo==0);
}
struct RoomBankroll {
    std::array<int,capacity> chips{};
    LocalWallet cashier{};
    std::array<CashierWire::Receipt,capacity> receipts{};
    void resetPeer(unsigned p,int stack) {
        chips[p]=stack; cashier.resetSeat(p); receipts[p]={};
    }
};
class HostTable {
public:
    using Clock=std::chrono::steady_clock;
    HostTable()=default;
    explicit HostTable(RoomBankroll& shared) : shared_(&shared) {}
    // Optional authority-owned participant chip port. Indices are table-local,
    // never transport peer IDs. The mixed adapter binds actual room wallets
    // or separate NPC balances; cashier operations remain on the room router.
    using ChipPort=std::function<int&(int)>;
    explicit HostTable(ChipPort port):chipPort_(std::move(port)) {}
    bool participates(int peer) const {return validPeer(peer) && active() && handConnection_[peer];}
    bool active() const { return game_.inHand(); }
    void suspendAutoStart() { if(!active()) cancelCountdown(); }
    const Holdem& completedGame() const { return game_; }

    // Each slot is authenticated by the transport. Call peerDisconnected before
    // reuse if a leave/join in the same slot is not observable in sync().
    bool sync(const std::array<bool,capacity>& connected, const std::array<int,capacity>& stools) {
        std::array<bool,capacity> departures{};
        for(int i=0;i<capacity;++i) departures[i]=connected_[i]&&!connected[i];
        bool changed=disconnect(departures);
        std::array<int,capacity> nextStools; nextStools.fill(-1);
        std::array<bool,capacity> claimed{};
        for(int i=0;i<capacity;++i) {
            if(!connected[i]) continue;
            if(!connected_[i]) {
                connected_[i]=true;
                if(!shared_&&!chipPort_) ledger().resetPeer(i,initialStack);
                changed=true;
            }
            const int s=stools[i];
            if(validPeer(s)&&!claimed[s]) { nextStools[i]=s; claimed[s]=true; }
        }
        if(physicalStools_!=nextStools) {physicalStools_=nextStools; changed=true;}
        if(!active() && stools_!=nextStools) { stools_=nextStools; changed=true; }
        refreshVoteRoster();
        if(changed) bump();
        if(!canStart(0) && !fullRoomCountdown_) return cancelCountdown() || changed;
        return changed;
    }
    bool peerDisconnected(int peer) {
        if(!validPeer(peer)) return false;
        std::array<bool,capacity> departures{}; departures[peer]=true;
        if(!disconnect(departures)) return false;
        physicalStools_[peer]=-1;
        refreshVoteRoster();
        bump();
        if(!canStart(0) && !fullRoomCountdown_) cancelCountdown();
        return true;
    }
    // A new whole-room cooldown may be captured before queued seat releases
    // are committed; this operation can never deal or advance the hand.
    void armFullRoomCooldown(Clock::time_point now) {
        if(!fullRoomCountdown_ && canStart(0)) {
            deadline_=now+std::chrono::seconds(game_.street==Street::Complete?resultDelay():fullRoomDelaySeconds);
            fullRoomCountdown_=true;
        }
    }
    // Host steady clock only; clients receive whole remaining seconds.
    bool updateAutoStart(Clock::time_point now,std::optional<std::uint32_t> seed={},bool everyoneSeated=false) {
        if(!fullRoomCountdown_) {
            if(!canStart(0)) {cancelCountdown(); return false;}
            if(everyoneSeated) armFullRoomCooldown(now);
            else if(!deadline_) deadline_=now+std::chrono::seconds(game_.street==Street::Complete?resultDelay():startDelaySeconds);
        }
        // Keep the short deadline even if someone leaves. At zero, deal only
        // if there are still enough eligible players in their seats.
        refreshVoteRoster();
        if(game_.street==Street::Complete && !completionObserved_) completionObserved_=now;
        voteOpen_=completionObserved_ && now>=*completionObserved_+std::chrono::seconds(CasualTiming::pokerVoteSeconds(game_.showdown,completionBoardCount_)) &&
                  canStart(0) && voteCount()>=2 && voteEpoch_!=(std::numeric_limits<std::uint32_t>::max)();
        const bool unanimous=voteOpen_ && readyCount()==voteCount();
        if(now>=*deadline_ || unanimous) {
            const bool dealt=seed ? start(0,*seed) : start(0);
            if(!dealt) cancelCountdown();
            return dealt;
        }
        setCountdown(static_cast<unsigned>(std::chrono::ceil<std::chrono::seconds>(*deadline_-now).count()));
        return false;
    }
    bool start(int peer=0) { return canStart(peer) && start(peer,std::random_device{}()); }
    bool start(int peer,std::uint32_t seed) {
        if(!canStart(peer)) return false;
        handPeers_.fill(-1); handSeat_.fill(-1); handConnection_.fill(false);
        recordedStacks_.fill(0);
        for(int s=0;s<capacity;++s) game_.players[s].stack=0;
        for(int p=0;p<capacity;++p) {
            if(!eligible(p)) continue;
            const int s=stools_[p];
            recordedStacks_[p]=game_.players[s].stack=chips(p);
            handPeers_[s]=p; handSeat_[p]=s; handConnection_[p]=true;
        }
        if(!game_.startHand(seed)) return false;
        deadline_.reset(); fullRoomCountdown_=false; countdownSeconds_=0;
        completionObserved_.reset(); completionBoardCount_=0; invalidateVote(); voteRoster_.fill(-1);
        ++handId_;
        sound_=TableSound::None; soundRevision_=0;
        const int dealer=game_.dealer;
        const auto next=[&](int stool){
            for(int j=1;j<=capacity;++j) {
                const int s=(stool+j)%capacity;
                if(validPeer(handPeers_[s])) return s;
            }
            return noPeer;
        };
        const auto playerCount=std::count_if(handPeers_.begin(),handPeers_.end(),validPeer);
        sb_=playerCount==2 ? dealer : next(dealer);
        bb_=next(sb_);
        recordBalances(); bump(); return true;
    }
    // Vote changes readiness only; the normal host clock performs the deal
    // after queued leaves and wallet reservations have been resolved.
    bool submitReady(int peer,NextHand::Request request) {
        refreshVoteRoster();
        if(!NextHand::valid(request) || !validPeer(peer) || !voteOpen_ ||
           game_.street!=Street::Complete || !canStart(0) || request.hand!=handId_ ||
           request.epoch!=voteEpoch_ || voteRoster_[peer]<0 || ready_[peer]) return false;
        ready_[peer]=true;
        return true;
    }
    NextHand::Status nextHandStatus(int peer,unsigned table) const {
        NextHand::Status s; s.table=table;s.recipient=static_cast<unsigned>(peer);
        if(game_.street!=Street::Complete || !validPeer(peer))return s;
        s.hand=handId_;s.epoch=voteEpoch_;
        if(!canStart(0) || voteRoster_[peer]<0 || voteCount()<2)return s;
        s.localEligible=true;s.eligible=voteCount();s.ready=readyCount();
        s.open=voteOpen_;s.voted=ready_[peer];return s;
    }
    // The dealt stool stays reserved even while its participant is walking.
    bool permitsSeatClaim(int peer,int stool) const {
        if(!validPeer(peer) || !validPeer(stool)) return false;
        if(!active()) return true;
        if(handConnection_[peer] && handSeat_[peer]!=stool) return false;
        const int owner=handPeers_[stool];
        return !validPeer(owner) || !handConnection_[owner] || owner==peer;
    }
    bool submit(int authenticatedPeer,const ActionRequest& a) {
        if(!active() || !validPeer(authenticatedPeer) || !connected_[authenticatedPeer] ||
           !handConnection_[authenticatedPeer] || game_.actor!=handSeat_[authenticatedPeer] ||
            physicalStools_[authenticatedPeer]!=handSeat_[authenticatedPeer] ||
           a.revision!=revision_ || revision_==maxRevision || !validAction(a)) return false;
        const bool facingBet=std::any_of(game_.players.begin(),game_.players.end(),
                                         [](const auto& p){return p.bet>0;});
        const auto priorBoard=game_.boardCount;
        if(!game_.act(handSeat_[authenticatedPeer],a.action,a.raiseTo)) return false;
        if(game_.street==Street::Complete)completionBoardCount_=priorBoard;
        recordBalances(); bump();
        sound_=tableSound(a.action,facingBet); soundRevision_=revision_;
        return true;
    }
    // Return a reward only for a connected participant in this completed hand;
    // per-player room inventory separately deduplicates hand IDs.
    std::optional<bool> prizeWin(int peer) const {
        if(!validPeer(peer) || game_.street!=Street::Complete || !connected_[peer] || !handConnection_[peer]) return {};
        const int s=handSeat_[peer];
        if(!validPeer(s)) return {};
        return game_.payouts[s]>game_.players[s].committed;
    }
    // Update how much a dealt player can still put into this hand. The room
    // books the actual wallet delta separately after this check succeeds.
    bool canApplyExternalStackChange(int peer,int chips) const {
        if(!participates(peer)) return true;
        const auto& player=game_.players[handSeat_[peer]];
        return chips>0 || chips==this->chips(peer) || player.folded || !player.stack;
    }
    bool applyExternalStackChange(int peer,int chips) {
        if(!canApplyExternalStackChange(peer,chips)) return false;
        if(!participates(peer)) return true;
        auto& player=game_.players[handSeat_[peer]];
        if(player.folded || player.stack==0) return true; // never re-enter a hand or revoke an all-in
        const int delta=chips-this->chips(peer);
        if(delta<0) {
            // Any off-table excess is spendable first, but never manufacture
            // a poker all-in in the middle of a turn via a roulette bet.
            if(chips<=0) return false;
            player.stack=std::min(player.stack,chips);
        } else {
            // A hand starts with at most half the wire limit. Keep that bound
            // for the playable pot; excess credits remain spendable in the wallet.
            int activeTotal=game_.pot();
            for(const auto& p:game_.players) activeTotal+=p.stack;
            player.stack+=std::min(delta,std::max(0,maxChips/2-activeTotal));
        }
        recordedStacks_[peer]=player.stack; // already booked externally
        return true;
    }
    void externalBalanceChanged(int peer) {
        if(validPeer(peer) && (participates(peer) || validPeer(stools_[peer]))) bump();
    }
    std::optional<CashierWire::State> cashierState(int peer) const {
        if(chipPort_||!validPeer(peer)||!connected_[peer]) return {};
        return CashierWire::State{static_cast<unsigned>(peer),ledger().cashier.cash(peer),
                                  chips(peer),ledger().receipts[peer]};
    }
    ExchangeResult submitCashier(int peer,CashierRequest request,bool reachedCounter,bool reservedInRoom=false) {
        using R=ExchangeResult;
        if(chipPort_||!validPeer(peer)||!connected_[peer]||!CashierWire::valid(request)||revision_==maxRevision)
            return R::InvalidRequest;
        const bool standing=!validPeer(physicalStools_[peer]);
        const auto handStool=handSeat_[peer];
        const int committed=active()&&handConnection_[peer]&&validPeer(handStool)?
            game_.players[handStool].committed:0;
        // Wallet reservations are per player. An owner in a live hand,
        // including one at another (mixed or ordinary) table, is locked even
        // if their current pot contribution is zero. LocalWallet's existing
        // nonzero committed argument is a lock predicate, not a debit.
        const bool reserved=reservedInRoom||participates(peer);
        const auto result=ledger().cashier.exchange(peer,request,chips(peer),
                                            reachedCounter&&standing&&!reserved,std::max(committed,reserved?1:0));
        auto& receipt=ledger().receipts[peer];
        if(request.sequence>receipt.sequence) receipt={request.sequence,result};
        // Only standing players can exchange; their off-table Chips are
        // private, and cashier traffic must not alter poker revisions.
        return result;
    }
    Snapshot snapshot(int recipientPeer) const {
        Snapshot r;
        r.revision=revision_; r.recipient=validPeer(recipientPeer) ? recipientPeer : noPeer;
        r.handId=handId_; r.sound=sound_; r.soundRevision=soundRevision_; r.countdownSeconds=countdownSeconds_;
        for(int stool=0;stool<capacity;++stool)
            r.committedByStool[stool]=game_.players[stool].committed;
        r.street=game_.street; r.showdown=game_.showdown; r.board=game_.board;
        r.boardCount=static_cast<int>(game_.boardCount);
        r.dealer=peerOf(game_.dealer); r.actor=peerOf(game_.actor);
        r.smallBlind=peerOf(sb_); r.bigBlind=peerOf(bb_);
        r.pot=game_.pot(); r.toCall=game_.toCall(); r.minRaiseTo=game_.minRaiseTo();
        r.canRaise=game_.canRaise();
        if(validPeer(game_.actor)) {
            const auto& p=game_.players[game_.actor];
            r.raiseToMax=p.stack+p.bet;
        }
        for(int p=0;p<capacity;++p) {
            auto& out=r.players[p];
            out.connected=connected_[p]; out.stool=stools_[p];
            if(out.connected && (p==recipientPeer || validPeer(out.stool))) out.stack=chips(p);
            const int s=handSeat_[p];
            if(!validPeer(s)) continue;
            // A new peer using a departed peer's slot is not dealt into that hand.
            if(!handConnection_[p] && connected_[p]) continue;
            out.inHand=true; out.handStool=s; out.folded=game_.players[s].folded;
            out.payout=game_.payouts[s];
            if(r.showdown && !out.folded) out.revealed=game_.players[s].hole;
            if(out.connected && p==recipientPeer && physicalStools_[p]==s) r.ownHole=game_.players[s].hole;
        }
        return r;
    }
private:
    static constexpr std::uint32_t maxRevision=(std::numeric_limits<std::uint32_t>::max)();
    std::uint32_t revision_=1, handId_=0, soundRevision_=0;
    TableSound sound_{};
    unsigned countdownSeconds_{};
    std::optional<Clock::time_point> deadline_;
    bool fullRoomCountdown_{};
    std::optional<Clock::time_point> completionObserved_;
    unsigned completionBoardCount_{};
    unsigned resultDelay()const{return CasualTiming::pokerResultSeconds(game_.showdown,completionBoardCount_);}
    std::array<int,capacity> voteRoster_{-1,-1,-1,-1};
    std::array<bool,capacity> ready_{};
    std::uint32_t voteEpoch_=1;
    bool voteOpen_{};
    unsigned voteCount() const {return unsigned(std::count_if(voteRoster_.begin(),voteRoster_.end(),validPeer));}
    unsigned readyCount() const {return unsigned(std::count(ready_.begin(),ready_.end(),true));}
    void invalidateVote(){
        ready_.fill(false);voteOpen_=false;
        if(voteEpoch_!=(std::numeric_limits<std::uint32_t>::max)())++voteEpoch_;
    }
    void refreshVoteRoster(){
        std::array<int,capacity> next;next.fill(-1);
        if(game_.street==Street::Complete && canStart(0))
            for(int p=0;p<capacity;++p)if(eligible(p) && physicalStools_[p]==stools_[p])next[p]=stools_[p];
        if(next!=voteRoster_){voteRoster_=next;invalidateVote();}
    }
    Holdem game_;
    RoomBankroll owned_;
    RoomBankroll* shared_{};
    ChipPort chipPort_{};
    int& chips(int participant) {return chipPort_?chipPort_(participant):ledger().chips[participant];}
    int chips(int participant) const {return chipPort_?chipPort_(participant):ledger().chips[participant];}
    RoomBankroll& ledger() {return shared_ ? *shared_ : owned_;}
    const RoomBankroll& ledger() const {return shared_ ? *shared_ : owned_;}
    std::array<bool,capacity> connected_{},handConnection_{};
    std::array<int,capacity> stools_{-1,-1,-1,-1},handPeers_{-1,-1,-1,-1},handSeat_{-1,-1,-1,-1};
    std::array<int,capacity> physicalStools_{-1,-1,-1,-1};
    std::array<int,capacity> recordedStacks_{};
    int sb_=-1,bb_=-1;

    void bump() { if(revision_!=maxRevision) ++revision_; }
    bool setCountdown(unsigned seconds) {
        if(countdownSeconds_==seconds) return false;
        countdownSeconds_=seconds;
        bump();
        return true;
    }
    bool cancelCountdown() {
        if(voteOpen_ || readyCount()) invalidateVote();
        deadline_.reset();
        fullRoomCountdown_=false;
        return setCountdown(0);
    }
    bool eligible(int p) const { return connected_[p] && validPeer(stools_[p]) && chips(p)>0; }
    bool canStart(int peer) const {
        if(peer!=0 || !connected_[0] || active() || revision_==maxRevision) return false;
        int eligibleCount=0,total=0;
        for(int p=0;p<capacity;++p) if(eligible(p)) { ++eligibleCount; total+=chips(p); }
        return eligibleCount>=2 && total<=maxChips/2;
    }
    int peerOf(int stool) const { return validPeer(stool) ? handPeers_[stool] : noPeer; }
    void recordBalances() {
        for(int p=0;p<capacity;++p) if(handConnection_[p]) {
            const int stack=game_.players[handSeat_[p]].stack;
            // Posting blinds, calling, raising or paying out changes only
            // the poker stack; never overwrite off-table chips (e.g. a
            // roulette win credited after this player went all-in).
            chips(p)+=stack-recordedStacks_[p];
            recordedStacks_[p]=stack;
        }
    }
    bool disconnect(const std::array<bool,capacity>& departed) {
        bool changed=false;
        std::array<bool,capacity> folds{};
        for(int p=0;p<capacity;++p) {
            if(!departed[p]||!connected_[p]) continue;
            changed=true;
            if(handConnection_[p] && active()) folds[handSeat_[p]]=true;
            connected_[p]=false; handConnection_[p]=false;
            stools_[p]=-1;
            if(!shared_&&!chipPort_) ledger().resetPeer(static_cast<unsigned>(p),0);
        }
        const auto priorBoard=game_.boardCount;
        const bool wasActive=active();
        if(changed && game_.forceFold(folds)) {
            if(wasActive&&game_.street==Street::Complete)completionBoardCount_=priorBoard;
            recordBalances();
        }
        return changed;
    }
};

namespace Detail {
inline void byte(std::string& out,unsigned value) { out.push_back(static_cast<char>(value)); }
inline void num(std::string& out,std::uint32_t value) {
    for(int b=0;b<4;++b) byte(out,(value>>(b*8))&255);
}
inline void index(std::string& out,int value) { byte(out,static_cast<unsigned>(value+1)); }
inline void card(std::string& out,Card c) { byte(out,c.rank ? 1+(c.rank-2)+13*c.suit : 0); }
// Fixed message lengths are checked before constructing Reader.
struct Reader {
    std::string_view s;
    bool ok=true;
    unsigned byte() { const auto v=static_cast<unsigned char>(s.front()); s.remove_prefix(1); return v; }
    std::uint32_t num() {
        std::uint32_t v=0;
        for(int b=0;b<4;++b) v|=std::uint32_t(byte())<<(b*8);
        return v;
    }
    int chips() { const auto v=num(); if(v>maxChips) { ok=false; return 0; } return static_cast<int>(v); }
    int index() {
        const unsigned v=byte();
        if(v>capacity) { ok=false; return -1; }
        return static_cast<int>(v)-1;
    }
    Card card() {
        const unsigned v=byte();
        if(!v) return {};
        if(v>52) { ok=false; return {}; }
        return {(v-1)%13+2,(v-1)/13};
    }
};
}
inline std::string encodeAction(const ActionRequest& a) {
    if(!validAction(a)) return {};
    auto out=Net::begin(actionMsg);
    Detail::num(out,a.revision); Detail::byte(out,static_cast<unsigned>(a.action));
    Detail::num(out,static_cast<unsigned>(a.raiseTo)); return out;
}
inline bool decodeAction(std::string_view packet,ActionRequest& a) {
    if(!Net::type(packet,actionMsg) || packet.size()!=9) return false;
    Detail::Reader r{packet};
    ActionRequest result; result.revision=r.num();
    result.action=static_cast<Action>(r.byte()); result.raiseTo=r.chips();
    if(!r.ok || !validAction(result)) return false;
    a=result; return true;
}
inline std::string encodeSnapshot(const Snapshot& s) {
    using namespace Detail;
    auto out=Net::begin(snapshotMsg);
    num(out,s.revision); num(out,s.handId); num(out,s.soundRevision);
    byte(out,static_cast<unsigned>(s.sound));
    for(int amount:s.committedByStool) num(out,static_cast<unsigned>(amount));
    byte(out,static_cast<unsigned>(s.street));
    for(int i:{s.recipient,s.actor,s.dealer,s.smallBlind,s.bigBlind}) index(out,i);
    for(int n:{s.pot,s.toCall,s.minRaiseTo,s.raiseToMax}) num(out,static_cast<unsigned>(n));
    byte(out,static_cast<unsigned>(s.boardCount)); byte(out,unsigned(s.canRaise)|(unsigned(s.showdown)<<1));
    for(Card c:s.board) card(out,c);
    for(const auto& p:s.players) {
        byte(out,unsigned(p.connected)|(unsigned(p.inHand)<<1)|(unsigned(p.folded)<<2));
        index(out,p.stool); num(out,static_cast<unsigned>(p.stack)); num(out,static_cast<unsigned>(p.payout));
        for(Card c:p.revealed) card(out,c);
        index(out,p.handStool);
    }
    for(Card c:s.ownHole) card(out,c);
    byte(out,s.countdownSeconds);
    return out;
}
inline bool decodeSnapshot(std::string_view packet,Snapshot& s) {
    if(!Net::type(packet,snapshotMsg) || packet.size()!=113) return false;
    Detail::Reader r{packet}; Snapshot x;
    x.revision=r.num(); x.handId=r.num(); x.soundRevision=r.num();
    const unsigned sound=r.byte();
    if(sound>static_cast<unsigned>(TableSound::Fold) || x.soundRevision>x.revision ||
       bool(sound)!=bool(x.soundRevision) || (!x.handId && sound)) return false;
    x.sound=static_cast<TableSound>(sound);
    for(auto& amount:x.committedByStool) amount=r.chips();
    x.street=static_cast<Street>(r.byte());
    if(x.handId>=x.revision || (x.street==Street::Idle)!=(x.handId==0)) return false;
    if(x.handId==0 && std::any_of(x.committedByStool.begin(),x.committedByStool.end(),
                                  [](int n){return n!=0;})) return false;
    x.recipient=r.index(); x.actor=r.index(); x.dealer=r.index(); x.smallBlind=r.index(); x.bigBlind=r.index();
    x.pot=r.chips(); x.toCall=r.chips(); x.minRaiseTo=r.chips(); x.raiseToMax=r.chips();
    x.boardCount=static_cast<int>(r.byte());
    if(x.boardCount>5 || !x.revision || x.street>Street::Complete) return false;
    const unsigned flags=r.byte(); if(flags>3) return false;
    x.canRaise=(flags&1)!=0; x.showdown=(flags&2)!=0;
    if(x.showdown && (x.street!=Street::Complete || x.boardCount!=5)) return false;
    for(int i=0;i<5;++i) { x.board[i]=r.card(); if(bool(x.board[i].rank)!=(i<x.boardCount)) return false; }
    std::array<bool,capacity> handStools{};
    for(auto& p:x.players) {
        const unsigned f=r.byte(); if(f>7) return false;
        p.connected=(f&1)!=0; p.inHand=(f&2)!=0; p.folded=(f&4)!=0;
        p.stool=r.index(); p.stack=r.chips(); p.payout=r.chips();
        for(auto& c:p.revealed) c=r.card();
        p.handStool=r.index();
        if(p.inHand!=validPeer(p.handStool)) return false;
        if(p.inHand) { if(handStools[p.handStool])return false; handStools[p.handStool]=true; }
        if(bool(p.revealed[0].rank)!=bool(p.revealed[1].rank) ||
           (p.revealed[0].rank && (!x.showdown || p.folded || !p.inHand))) return false;
    }
    for(auto& c:x.ownHole) c=r.card();
    if(bool(x.ownHole[0].rank)!=bool(x.ownHole[1].rank) ||
       (x.ownHole[0].rank && (!validPeer(x.recipient) || !x.players[x.recipient].inHand ||
                             !x.players[x.recipient].connected))) return false;
    x.countdownSeconds=r.byte();
    if(!r.ok || x.countdownSeconds>startDelaySeconds ||
       (x.countdownSeconds && x.street!=Street::Idle && x.street!=Street::Complete)) return false;
    s=x; return true;
}
} // namespace Poker3D::Phase2
