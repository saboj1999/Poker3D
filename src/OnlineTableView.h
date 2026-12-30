#pragma once
#include "PokerTableHud.h"

#include "HoldemTable.h"
#include "BetChips.h"
#include "TurnCue.h"
#include "PokerPhase2.h"
#include "PokerRunoutStage.h"
#include "SeatTriggers.h"
#include <GLFW/glfw3.h>
#ifdef POKER3D_SCREEN_HUD
#include <Caldera/Engine/ScreenHud.h>
#endif
#include <array>
#include <functional>
#include <optional>
#include <string>

namespace Poker3D {
namespace OnlineVisual {
constexpr bool stool(int i) { return i>=0 && i<4; }
constexpr bool card(Card c) { return c.rank>=2 && c.rank<=14 && c.suit<4; }
inline bool pair(const std::array<Card,2>& cards) { return card(cards[0]) && card(cards[1]); }

// This is a view model in physical table order, never a source of game rules.
struct Player {
    int stack{};
    bool dealt{},folded{};
    std::array<Card,2> cards{};
    bool operator==(const Player&) const = default;
};
struct Table {
    Street street=Street::Idle;
    int dealer=-1,smallBlind=-1,bigBlind=-1;
    unsigned boardCount=0;
    std::array<Card,5> board{};
    std::array<Player,4> players{};
    bool operator==(const Table&) const = default;
};
inline Table project(const Phase2::Snapshot& s) {
    const auto seat=[&](int p) { return stool(p) ? s.players[p].stool : -1; };
    Table v{};
    v.street=s.street;
    v.dealer=seat(s.dealer);
    v.smallBlind=seat(s.smallBlind);
    v.bigBlind=seat(s.bigBlind);
    v.boardCount=std::clamp(static_cast<int>(s.boardCount),0,5);
    for(unsigned i=0;i<v.boardCount;++i) v.board[i]=s.board[i];
    for(int i=0;i<4;++i) {
        const auto& p=s.players[i];
        if(!stool(p.stool)) continue;
        auto& out=v.players[p.stool];
        out.stack=p.stack;
        out.dealt=p.inHand;
        out.folded=p.folded;
        if(out.dealt && !out.folded) {
            if(i==s.recipient && pair(s.ownHole)) out.cards=s.ownHole;
            else if(s.street==Street::Complete && s.showdown && pair(p.revealed))
                out.cards=p.revealed;
        }
    }
    return v;
}
inline bool acting(const Phase2::Snapshot& s) {
    return s.street>=Street::Preflop && s.street<=Street::River &&
           stool(s.recipient) && s.actor==s.recipient;
}
inline const char* streetName(Street street) {
    switch(street) {
    case Street::Preflop: return "Pre-flop";
    case Street::Flop: return "Flop";
    case Street::Turn: return "Turn";
    case Street::River: return "River";
    case Street::Complete: return "Hand complete";
    default: return "";
    }
}
}

class OnlineTableView {
public:
    using CueSink=void(*)(std::string_view);
private:
    using Snapshot=Phase2::Snapshot;
    Caldera::Engine::Engine& engine_;
    const TableVisualAnchor layout_;
    HoldemTable table_;
    std::array<glm::vec3,4> anchors_{};
    NeutralHud& hud_;
    std::optional<Snapshot> snapshot_,confirmedCards_;
    PokerPresentation::RunoutStage runout_;
    std::array<ChipLook,4> peerLooks_=ChipLooks::houseLooks;
    std::array<std::string,4> participantNames_{"Player 1","Player 2","Player 3","Player 4"};
    std::optional<NextHand::Status> nextHand_;
    std::optional<OnlineVisual::Table> drawn_;
    int raiseTo_=0;
    std::array<bool,6> keys_{};
    LocalTurnNotice turnNotice_;
    bool controlsEnabled_=false;
    bool tableSeated_=false;
    TableSoundEdge tableCue_;
    Phase2::TossReplay tossReplay_;
    PokerPresentation::PayoutEdge payoutEdge_;
    std::optional<BetChips> chips_;
    std::array<ChipLook,4> chipLooks_{};
    bool presentationFocused_;
    CueSink cueSink_;
    static void defaultCue(std::string_view cue) { playEffect(cue); }
    void emit(std::string_view cue) const {
        if(presentationFocused_ && cueSink_ && !cue.empty()) cueSink_(cue);
    }
    void clearHud() {
#ifdef POKER3D_SCREEN_HUD
        clearPokerTableHud(hud_,"online");
#endif
    }

    void refreshHud() {
#ifdef POKER3D_SCREEN_HUD
        if(!presentationFocused_ || !snapshot_) return;
        const auto& s=*snapshot_;
        const bool complete=s.street==Street::Complete;
        const bool ownTurn=OnlineVisual::acting(s) && table_.cardsReady() && !runout_.running();
        int paid=0;
        std::string winners;
        for(unsigned i=0;i<s.players.size();++i)if(s.players[i].payout>0){
            paid+=s.players[i].payout;
            if(!winners.empty())winners+=" / ";
            winners+=participantNames_[i]+" paid "+std::to_string(s.players[i].payout);
        }
        const std::string turn=(!table_.cardsReady() || runout_.running())?"Revealing cards":ownTurn?"Action: You":OnlineVisual::stool(s.actor)?"Action: "+participantNames_[s.actor]:s.countdownSeconds?"Starts in "+std::to_string(s.countdownSeconds)+"s":"Waiting for players";
        setPokerTableStatus(hud_,"online",tableSeated_,complete,OnlineVisual::streetName(s.street),complete?paid:s.pot,
                            turn,ownTurn,std::move(winners));
        std::vector<PokerHudItem> actions;
        if(tableSeated_ && controlsEnabled_ && ownTurn) {
            actions.push_back({PokerPresentation::callLabel(s.toCall,s.players[s.actor].stack),"C",NeutralHud::Tone::Emphasis});
            actions.push_back({"Fold","F"});
            if(s.canRaise){
                const bool facingBet=s.toCall>0 || s.raiseToMax>s.players[s.actor].stack;
                actions.push_back({PokerPresentation::betLabel(facingBet,raiseTo_),"R"});
                const bool up=raiseTo_<s.raiseToMax,down=raiseTo_>s.minRaiseTo;
                if(up || down) actions.push_back({"Size",up&&down?"Up/Dn":up?"Up":"Down",NeutralHud::Tone::Muted});
                actions.push_back({"All-in","A"});
            }
        }
        const bool views=tableSeated_ && controlsEnabled_;
        if(views && complete && nextHand_ && nextHand_->hand==s.handId &&
           nextHand_->recipient==static_cast<unsigned>(s.recipient))
            actions=nextHandControls(*nextHand_,s.countdownSeconds);
        setPokerTableControls(hud_,"online",std::move(actions),views&&hasOwnCards(),views&&hasBoardCards(),views,s.countdownSeconds?(std::string(complete?"Next hand in ":"Poker starts in ")+std::to_string(s.countdownSeconds)+"s"):complete?"Hand complete":turn);
#endif
    }

public:
    bool chipNear(glm::vec3 point) const { return chips_ && chips_->landingNear(point,.34f); }
    // Seats use the original table-local template; an unfocused view still
    // displays cards and chips in world but is silent and leaves shared HUD alone.
    OnlineTableView(Caldera::Engine::Engine& engine,const std::array<SeatTrigger,4>& seats,NeutralHud& hud,
                    TableVisualAnchor layout={},bool presentationFocused=true,CueSink cueSink=defaultCue)
        : engine_(engine),layout_(layout),table_(engine,layout),hud_(hud),
          presentationFocused_(presentationFocused),cueSink_(cueSink) {
        for(unsigned i=0;i<anchors_.size();++i) anchors_[i]=seats[i].anchor;
    }
    OnlineTableView(const OnlineTableView&)=delete;
    OnlineTableView& operator=(const OnlineTableView&)=delete;

    // Disable the previous view before enabling the new owner of shared HUD/cues.
    void setParticipantNames(const std::array<std::string,4>& names){
        if(names==participantNames_)return;participantNames_=names;refreshHud();
    }
    void setPresentationFocused(bool focused) {
        if(focused==presentationFocused_) return;
        if(!focused) clearHud();
        presentationFocused_=focused;
        controlsEnabled_=tableSeated_=false;
        if(focused) refreshHud();
    }
    glm::vec3 boardCardsPoint() const { return table_.boardCardsPoint(); }
    glm::vec3 cardAnchor(unsigned stool) const { return table_.cardAnchor(stool); }

    // No implicit graphics access during teardown. Call clear() before leaving a room.
    void clear() {
        if(drawn_) {
            table_.refresh(Holdem{},-1,-1,anchors_);
            table_.clearCardMotion();
        }
        turnNotice_.reset();
        tableCue_.reset();
        tossReplay_={};
        payoutEdge_={};
        if(chips_) chips_->clear();
        snapshot_.reset();confirmedCards_.reset();runout_.clear();participantNames_={"Player 1","Player 2","Player 3","Player 4"};
        nextHand_.reset();
        drawn_.reset();
        raiseTo_=0;
        keys_={};
        if(presentationFocused_) clearHud();
    }

    void apply(const Snapshot& s,const std::array<ChipLook,4>& peerLooks=ChipLooks::houseLooks) {
        peerLooks_=peerLooks;
        if(!runout_.accept(s))return;
        applyPresented(*runout_.hud(),*runout_.visual(),peerLooks_);
    }
    void applyPresented(const Snapshot& s,const Snapshot& visual,const std::array<ChipLook,4>& peerLooks) {
        std::array<ChipLook,4> newLooks=ChipLooks::houseLooks;
        for(unsigned peer=0;peer<peerLooks.size();++peer)
            if(OnlineVisual::stool(s.players[peer].stool)) newLooks[s.players[peer].stool]=ChipLooks::atTable(peerLooks[peer],layout_.chipZone);
        const bool changedLooks=newLooks!=chipLooks_;
        chipLooks_=newLooks;table_.setChipLooks(chipLooks_);
        const auto tableSound=tableCue_.observe(s.soundRevision,s.sound);
        emit(clipName(tableSound));
        if(snapshot_ && (s.handId>snapshot_->handId || s.boardCount>snapshot_->boardCount))
            emit("deal");
        if(snapshot_ && s.street==Street::Complete &&
           (snapshot_->street!=Street::Complete || snapshot_->handId!=s.handId) &&
           OnlineVisual::stool(s.recipient)) {
            const auto& p=s.players[s.recipient];
            if(OnlineVisual::stool(p.stool) && p.payout>s.committedByStool[p.stool])
                emit("win");
        }
        const auto toss=tossReplay_.observe(s);
        if(toss.clear && chips_) chips_->clear();
        for(unsigned stool=0;stool<anchors_.size();++stool) {
            if(toss.amount[stool]<=0) continue;
            if(!chips_) chips_.emplace(engine_,layout_);
            chips_->launch(anchors_[stool],toss.amount[stool],chipLooks_[stool]);
        }
        if(payoutEdge_.observe(s.handId,s.street>=Street::Preflop && s.street<=Street::River,
                               s.street==Street::Complete)) {
            std::array<int,4> amounts{};
            for(const auto& p:s.players) if(OnlineVisual::stool(p.stool)) amounts[p.stool]=p.payout;
            if(!chips_ && std::any_of(amounts.begin(),amounts.end(),[](int n){return n>0;}))
                chips_.emplace(engine_,layout_);
            if(chips_) chips_->award(anchors_,amounts,s.showdown,chipLooks_);
        }
        const auto projection=OnlineVisual::project(visual);
        if(changedLooks || !drawn_ || projection!=*drawn_ || (snapshot_ && s.handId>snapshot_->handId)) {
            if(snapshot_ && s.handId>snapshot_->handId) table_.beginVisualHand();
            Holdem scene;
            scene.street=projection.street;
            scene.dealer=projection.dealer;
            scene.boardCount=projection.boardCount;
            scene.board=projection.board;
            HoldemTable::CardVisibility policy{};
            for(unsigned i=0;i<4;++i) {
                const auto& p=projection.players[i];
                scene.players[i].stack=p.stack;
                scene.players[i].folded=p.folded;
                scene.players[i].hole=p.cards;
                policy.dealt[i]=p.dealt;
                policy.faceUp[i]=OnlineVisual::pair(p.cards);
            }
            table_.refresh(scene,projection.smallBlind,projection.bigBlind,anchors_,&policy);
            drawn_=projection;
        }
        const int low=std::clamp(s.minRaiseTo,0,std::max(0,s.raiseToMax));
        const int high=std::max(low,s.raiseToMax);
        if(!snapshot_ || snapshot_->revision!=s.revision || !OnlineVisual::acting(s))
            raiseTo_=low;
        else
            raiseTo_=std::clamp(raiseTo_,low,high);
        snapshot_=s;
        refreshHud();
    }

    std::optional<Phase2::ActionRequest> tick(float dt,const std::function<float(int)>& key,
                                              bool controlsEnabled,bool tableSeated,bool contactsAudible) {
        controlsEnabled=controlsEnabled && presentationFocused_;
        tableSeated=tableSeated && presentationFocused_;
        if(controlsEnabled_!=controlsEnabled || tableSeated_!=tableSeated) {
            controlsEnabled_=controlsEnabled;
            tableSeated_=tableSeated;
            refreshHud();
        }
        table_.tick(dt);
        const bool cardsReady=table_.cardsReady();
        if(cardsReady && snapshot_)confirmedCards_=snapshot_;
        if(runout_.tick(dt,cardsReady))applyPresented(*runout_.hud(),*runout_.visual(),peerLooks_);
        if(snapshot_ && turnNotice_.observe(OnlineVisual::acting(*snapshot_) && table_.cardsReady() && !runout_.running(),static_cast<int>(snapshot_->street)))emit("turn");
        refreshHud();
        if(chips_) chips_->update(dt,contactsAudible);
        // Track edges even when paused or out of turn; held keys won't bet on resume.
        const auto edge=[&](unsigned i,int k) {
            const bool now=key(k)!=0.f;
            const bool fresh=now && !keys_[i];
            keys_[i]=now;
            return fresh;
        };
        const bool check=edge(0,GLFW_KEY_C),fold=edge(1,GLFW_KEY_F),raise=edge(2,GLFW_KEY_R);
        const bool all=edge(3,GLFW_KEY_A),up=edge(4,GLFW_KEY_UP),down=edge(5,GLFW_KEY_DOWN);
        if(!controlsEnabled || !snapshot_ || !OnlineVisual::acting(*snapshot_) || !table_.cardsReady() || runout_.running()) return {};
        const auto& s=*snapshot_;
        if(s.canRaise && up!=down) {
            const int low=std::clamp(s.minRaiseTo,0,std::max(0,s.raiseToMax));
            const int high=std::max(low,s.raiseToMax);
            raiseTo_+=up ? std::min(5,high-raiseTo_) : -std::min(5,raiseTo_-low);
            refreshHud();
        }
        if(fold) return Phase2::ActionRequest{s.revision,Action::Fold,0};
        if(check) return Phase2::ActionRequest{s.revision,s.toCall>0 ? Action::Call : Action::Check,0};
        if(s.canRaise && (raise || all))
            return Phase2::ActionRequest{s.revision,Action::Raise,all ? s.raiseToMax : raiseTo_};
        return {};
    }

    void setNextHandStatus(std::optional<NextHand::Status> state) {
        if(nextHand_==state)return;
        nextHand_=state;refreshHud();
    }
    bool isLocalTurn() const { return snapshot_ && OnlineVisual::acting(*snapshot_) && table_.cardsReady() && !runout_.running(); }
    std::optional<Snapshot> takeSkippedReceipt(){return runout_.takeSkippedReceipt();}
    bool resultReady(std::uint32_t hand)const{return snapshot_ && snapshot_->handId==hand && snapshot_->street==Street::Complete && table_.cardsReady() && !runout_.running();}
    Snapshot presentationFor(const Snapshot& raw) const {
        if(snapshot_ && snapshot_->handId==raw.handId && table_.cardsReady() &&
           (snapshot_->revision==raw.revision || (raw.street==Street::Complete && runout_.raw() && runout_.raw()->street==Street::Complete)))return *snapshot_;
        // New packet or unreadable visual: never present unflipped cards or a
        // known result before this recipient has actually rendered the phase.
        Snapshot out=snapshot_ && snapshot_->handId==raw.handId ? *snapshot_ : raw;
        if(out.street==Street::Complete)out.street=Street::River;
        out.showdown=false;out.actor=-1;out.toCall=out.minRaiseTo=out.raiseToMax=0;out.canRaise=false;out.countdownSeconds=0;
        out.board={};out.boardCount=0;out.ownHole={};
        if(confirmedCards_ && confirmedCards_->handId==raw.handId){out.board=confirmedCards_->board;out.boardCount=confirmedCards_->boardCount;out.ownHole=confirmedCards_->ownHole;}
        for(auto& p:out.players){p.payout=0;p.revealed={};}
        out.pot=std::accumulate(out.committedByStool.begin(),out.committedByStool.end(),0);
        return out;
    }
    bool showTurnNotice() const { return presentationFocused_ && turnNotice_.visible(); }
    std::optional<int> localStack() const {
        if(!snapshot_ || !OnlineVisual::stool(snapshot_->recipient)) return {};
        return snapshot_->players[snapshot_->recipient].stack;
    }
    bool hasOwnCards() const {
        if(!snapshot_ || !table_.cardsReady() || !OnlineVisual::stool(snapshot_->recipient)) return false;
        const auto& p=snapshot_->players[snapshot_->recipient];
        return OnlineVisual::stool(p.stool) && p.inHand && !p.folded && OnlineVisual::pair(snapshot_->ownHole);
    }
    bool hasBoardCards() const { return snapshot_ && table_.cardsReady() && snapshot_->boardCount>0; }
    glm::vec3 ownCardsPoint() const {
        if(snapshot_ && OnlineVisual::stool(snapshot_->recipient)) {
            const int stool=snapshot_->players[snapshot_->recipient].stool;
            if(OnlineVisual::stool(stool)) return cardAnchor(static_cast<unsigned>(stool));
        }
        return cardAnchor(0);
    }
};
} // namespace Poker3D
