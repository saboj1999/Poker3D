#pragma once
#include "CasinoTableRoom.h"
#include "PokerSteam.h"
#include <functional>
#include <random>

namespace Poker3D::CasinoRoom {
// Instantiated only when an actual admitted room has its production seat/prompt
// hooks. No dedicated peer wallet, silent identity reuse, rolled-back settlement,
// or callbacks into a detached/lifetime-expired SteamRoom.
class SteamBinding {
public:
    using Permit=std::function<bool(unsigned,CG::Key,unsigned)>;
    using SceneReady=std::function<bool(unsigned)>;
    using SyncLedger=std::function<void()>;
    using Clock=std::function<Time()>;
    using BlackjackDeck=std::function<BlackjackRound::Deck()>;
private:
    Net::SteamRoom& transport_;
    Host first_,second_;
    std::array<Host*,2> authorities_{&first_,&second_};
    Replica replica_;
    Permit allowed_;
    SceneReady inScene_;
    SyncLedger sync_;
    Clock now_;
    BlackjackDeck fixtureDeck_;
    std::array<std::array<Serial,CG::roomCapacity>,allKeys.size()> sent_{};
    Baccarat::Shoe bacShoe_;
    Baccarat::NpcOwner patron_{102,1};
    static constexpr int patronInitialChips=1000;
    Serial patronSequence_{},patronWagerRound_{};
    bool patronEnabled_{};
    std::mt19937 bjRandom_{std::random_device{}()};
    void enroll(unsigned peer) {
        if(!transport_.peerReady(peer))return;
        for(auto* table:authorities_) if(!table->generation(peer)) table->connect(peer);
    }
    void fromGuest(unsigned peer,const CW::Intent& x) {
        if(!transport_.isHost() || !transport_.peerReady(peer))return;
        sync_();enroll(peer);
        const auto now=now_();
        if(x.action!=CW::Action::Leave && !inScene_(peer))return;
        if(!x.stamp.key.valid() || (x.action==CW::Action::Claim && seat(peer))) return;
        authorities_[x.stamp.key.table]->consume(peer,x,now,allowed_,
            x.action==CW::Action::Bet && cardBetBlockedByBlackjack(authorities_,peer,x.stamp.key),
            baccaratGrossAcross(authorities_,peer,x.stamp.key.table));
    }
public:
    SteamBinding(Net::SteamRoom& transport,Phase2::RoomPokerTables& ledger,Permit permit,
        SceneReady inScene,SyncLedger sync,Clock clock,BlackjackDeck fixtureDeck={},std::function<bool(unsigned)> debitAllowed={}):
        transport_(transport),first_(ledger,0),second_(ledger,1),allowed_(std::move(permit)),inScene_(std::move(inScene)),
        sync_(std::move(sync)),now_(std::move(clock)),fixtureDeck_(std::move(fixtureDeck)) {
        for(auto* table:authorities_) table->setDebitAllowed(debitAllowed);
        transport_.setCasinoTableHandlers(
            [this](unsigned slot,const CW::Intent& x){fromGuest(slot,x);},
            [this](const CW::State& s){replica_.accept(transport_.slot(),s);});
    }
    // Fixed seated trial. Explicit mixed capability is the only activation path.
    bool enableBaccaratPatron() {
        if(!transport_.isHost()||!transport_.mixedEnabled()||patronEnabled_)return false;
        if(!second_.configureSharedBaccaratPatron(patron_,patronInitialChips)||!second_.claimBaccaratPatron(patron_,CW::npcBaccaratChair,now_(),true))return false;
        patronEnabled_=true;return true;
    }
    // One migrating actor, no physical claim on configuration. The venue
    // coordinator executes the actual claim only at validated arrival.
    bool prepareMigratingBaccarat(MixedPoker::Identity who){
        if(!transport_.isHost()||!transport_.mixedEnabled()||who.kind!=MixedPoker::Kind::Npc||!who)return false;
        const Baccarat::NpcOwner owner{who.id,who.generation};
        if(!second_.registeredBaccaratBalance(owner))return false;
        if(!second_.seatedBaccaratPatron()){patron_=owner;patronSequence_=patronWagerRound_=0;}
        patronEnabled_=true;return true;
    }
    bool suspendMigratingBaccarat(MixedPoker::Identity who){
        if(!transport_.isHost())return false;
        const Baccarat::NpcOwner owner{who.id,who.generation};
        if(second_.baccaratPatronChair(owner)||second_.baccaratPatronBusy(owner))return second_.suspendSharedBaccaratPatron(owner);
        return bool(second_.registeredBaccaratBalance(owner));
    }
    Time npcClock()const{return now_();}
    Host* migratingBaccaratAuthority(){return transport_.isHost()&&transport_.mixedEnabled()?&second_:nullptr;}
    bool enableBlackjackPatron(){return transport_.isHost()&&transport_.mixedEnabled()&&second_.enableBlackjackPatron();}
    int blackjackPatronBalance()const{return second_.blackjackPatronBalance();}
    unsigned blackjackPatronActions()const{return second_.blackjackPatronActions();}
    bool baccaratPatronEnabled()const{return patronEnabled_;}
    int baccaratPatronBalance()const{return second_.registeredBaccaratBalance(patron_).value_or(0);}
    Baccarat::Stakes baccaratPatronStakes()const{return second_.baccaratPatronStakes(patron_);}
    // The owning app must detach (or destroy binding) before replacing room.
    ~SteamBinding() {transport_.setCasinoTableHandlers({},{});}
    SteamBinding(const SteamBinding&)=delete;
    SteamBinding& operator=(const SteamBinding&)=delete;
    void forceStand(unsigned peer) {
        if(transport_.isHost()) if(const auto occupied=seat(peer))
            authorities_[occupied->key.table]->stand(peer,now_());
    }
    void depart(unsigned peer) {
        if(!transport_.isHost() || peer>=CG::roomCapacity)return;
        for(auto* table:authorities_) if(const auto g=table->generation(peer)) table->depart(peer,g,now_());
        for(auto& table:sent_)table[peer]=0;
    }
    std::optional<Seat> seat(unsigned p) const {
        if(p>=CG::roomCapacity)return {};
        // Only host callers may use occupancy to grant physics/pose admission.
        if(transport_.isHost()) for(auto* table:authorities_) if(const auto occupied=table->occupancy(p)) return occupied;
        return {};
    }
    // Only authority may grant a reciprocal slot-role claim; retained card
    // escrow is independent of physical seat and is never trusted from guest UI.
    bool walletBusy(unsigned peer) const {
        if(!transport_.isHost()||peer>=CG::roomCapacity)return false;
        return std::any_of(authorities_.begin(),authorities_.end(),[&](const auto* a){return a->walletBusy(peer);});
    }
    bool blackjackWalletBusy(unsigned peer) const {
        if(!transport_.isHost()||peer>=CG::roomCapacity)return false;
        return std::any_of(authorities_.begin(),authorities_.end(),[&](const auto* a){return a->blackjackWalletBusy(peer);});
    }
    bool baccaratCashierAllows(unsigned peer,CashierRequest request) const {
        if(!transport_.isHost() || peer>=CG::roomCapacity)return false;
        return first_.baccaratCashierAllows(peer,request,baccaratGrossAcross(authorities_,peer));
    }
    bool ownBlackjackWalletBusy() const {
        const auto p=transport_.slot();if(p>=CG::roomCapacity)return false;
        if(transport_.isHost())return blackjackWalletBusy(p);
        for(const auto key:allKeys) if(key.game==CG::Game::Blackjack)
            if(const auto& s=replica_.view(key);s && s->phase!=CW::Phase::Resolved &&
                std::any_of(s->ownStakes.begin(),s->ownStakes.end(),[](auto n){return n>0;}))return true;
        return false;
    }
    bool ownCardBetBlocked(CG::Key target) const {
        const auto p=transport_.slot();if(p>=CG::roomCapacity)return true;
        if(transport_.isHost())return cardBetBlockedByBlackjack(authorities_,p,target);
        return target.game==CG::Game::Blackjack?ownWalletBusy():ownBlackjackWalletBusy();
    }
    bool ownWalletBusy() const {
        const auto p=transport_.slot();
        if(p>=CG::roomCapacity) return false;
        if(transport_.isHost()) return walletBusy(p);
        for(const auto key:allKeys) if(const auto& s=replica_.view(key);s && s->phase!=CW::Phase::Resolved &&
            std::any_of(s->ownStakes.begin(),s->ownStakes.end(),[](auto n){return n>0;})) return true;
        return false;
    }
    bool seated(unsigned peer)const {
        if(transport_.isHost())return bool(seat(peer));
        for(const auto key:allKeys)if(const auto& state=replica_.view(key);state && CW::chairFor(*state,peer))return true;
        return false;
    }
    const std::optional<CW::State>& view(CG::Key key)const{return replica_.view(key);}
    bool request(CG::Key key,CW::Action move,unsigned choiceOrChair=0,unsigned chips=0) {
        const auto slot=transport_.slot();
        if(slot>=CG::roomCapacity)return false;
        const auto x=replica_.intent(key,move,choiceOrChair,chips);
        if(!x)return false;
        if(!transport_.isHost())return transport_.sendCasinoTableIntent(*x);
        sync_();
        if(move!=CW::Action::Leave && !inScene_(slot))return false;
        if(move==CW::Action::Claim && seat(slot))return false;
        return key.valid() && authorities_[key.table]->consume(slot,*x,now_(),allowed_,
            move==CW::Action::Bet && cardBetBlockedByBlackjack(authorities_,slot,key),
            baccaratGrossAcross(authorities_,slot,key.table))==CG::Result::Accepted;
    }
    // Call unconditionally while admitted, even if player is away, seated at
    // another game, HUD is closed, or simulation is presenting an exterior.
    void update() {
        if(!transport_.isHost())return;
        sync_(); const auto now=now_();
        for(unsigned p=0;p<CG::roomCapacity;++p) {
            if(!transport_.peerReady(p)){depart(p);continue;}
            enroll(p);
            if(!inScene_(p)) if(const auto occupied=seat(p)) authorities_[occupied->key.table]->stand(p,now);
        }
        // One independent patron stake per human-funded shared round. The
        // policy uses round parity, never unrevealed shoe/card information.
        if(const auto active=second_.seatedBaccaratPatron();active){patronEnabled_=true;if(*active!=patron_){patron_=*active;patronSequence_=patronWagerRound_=0;}}
        if(patronEnabled_&&second_.baccaratPatronChair(patron_)&&second_.baccaratHumanWagered()&&baccaratPatronBalance()>=20&&
           second_.baccaratRound()!=patronWagerRound_) {
            const auto r=second_.baccaratRound();
            if(second_.betBaccaratPatron(patron_,r,++patronSequence_,
                r%2?Baccarat::Choice::Banker:Baccarat::Choice::Player,20,now))patronWagerRound_=r;
        }
        for(auto* station:authorities_) station->update(now,[this]{return bacShoe_.next();},
            [this]{return fixtureDeck_ ? fixtureDeck_() : BlackjackRound::shuffled(static_cast<std::uint32_t>(bjRandom_()));});
        for(unsigned i=0;i<allKeys.size();++i)for(unsigned p=0;p<CG::roomCapacity;++p) {
            if(!transport_.peerReady(p))continue;
            const auto s=authorities_[allKeys[i].table]->snapshot(p,allKeys[i],now);
            if(!s || sent_[i][p]==s->revision)continue;
            const bool done=p==0?replica_.accept(p,*s):transport_.sendCasinoTableState(p,*s);
            if(done)sent_[i][p]=s->revision;
        }
    }
};
}
