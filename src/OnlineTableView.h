#pragma once
#include "PokerTableHud.h"

#include "HoldemTable.h"
#include "BetChips.h"
#include "TurnCue.h"
#include "PokerPhase2.h"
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
    std::optional<Snapshot> snapshot_;
    std::optional<OnlineVisual::Table> drawn_;
    int raiseTo_=0;
    std::array<bool,6> keys_{};
    LocalTurnNotice turnNotice_;
    bool controlsEnabled_=false;
    bool tableSeated_=false;
    TableSoundEdge tableCue_;
    Phase2::TossReplay tossReplay_;
    std::optional<BetChips> chips_;
    bool presentationFocused_;
    CueSink cueSink_;
    static void defaultCue(std::string_view cue) { playEffect(cue); }
    void emit(std::string_view cue) const {
        if(presentationFocused_ && cueSink_ && !cue.empty()) cueSink_(cue);
    }
    void clearHud() {
#ifdef POKER3D_SCREEN_HUD
        for(const char* id : {"online.pot","online.turn","online.actions","online.views"})
            hud_.remove(id);
#endif
    }

    void refreshHud() {
#ifdef POKER3D_SCREEN_HUD
        if(!presentationFocused_ || !snapshot_) return;
        const auto& s=*snapshot_;
        using Caldera::Engine::HudAnchor;
        const bool complete=s.street==Street::Complete;
        int paid=0;
        for(const auto& p:s.players) paid+=p.payout;
        std::string turn=OnlineVisual::streetName(s.street);
        if(complete) {
            for(int i=0;i<4;++i) if(s.players[i].payout>0) {
                turn+="  P"+std::to_string(i+1)+" +"+std::to_string(s.players[i].payout);
            }
        } else if(OnlineVisual::stool(s.actor)) {
            turn+="  Turn P"+std::to_string(s.actor+1);
            if(s.actor==s.recipient) turn+=" (you)";
        }
        setPokerTableStatus(hud_,"online",tableSeated_,complete,complete ? paid : s.pot,std::move(turn),
                            !complete && OnlineVisual::stool(s.actor),
                            std::to_string(s.handId)+"/"+std::to_string(controlsEnabled_));
        std::string actions;
        if(controlsEnabled_ && OnlineVisual::acting(s)) {
            actions=s.toCall ? "C Call "+std::to_string(s.toCall) : "C Check";
            actions+="   F Fold";
            if(s.canRaise) {
                actions+="   R Bet/Raise "+std::to_string(raiseTo_);
                actions+="\nUp/Down: Amount   A All-in";
            }
        }
        hud_.set("online.actions",actions,HudAnchor::BottomLeft,24.f,-72.f);
        std::string views;
        if(controlsEnabled_ && hasOwnCards()) views="Hold H: Hand";
        if(controlsEnabled_ && hasBoardCards()) {
            if(!views.empty()) views+="   ";
            views+="Hold K: Board";
        }
        hud_.set("online.views",views,HudAnchor::BottomRight,-24.f,-24.f,NeutralHud::Tone::Muted);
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
        if(chips_) chips_->clear();
        snapshot_.reset();
        drawn_.reset();
        raiseTo_=0;
        keys_={};
        if(presentationFocused_) clearHud();
    }

    void apply(const Snapshot& s) {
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
            chips_->launch(anchors_[stool],toss.amount[stool]);
        }
        if(turnNotice_.observe(OnlineVisual::acting(s),static_cast<int>(s.street))) emit("turn");
        const auto projection=OnlineVisual::project(s);
        if(!drawn_ || projection!=*drawn_ || (snapshot_ && s.handId>snapshot_->handId)) {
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
                                              bool controlsEnabled,bool tableSeated) {
        controlsEnabled=controlsEnabled && presentationFocused_;
        tableSeated=tableSeated && presentationFocused_;
        if(controlsEnabled_!=controlsEnabled || tableSeated_!=tableSeated) {
            controlsEnabled_=controlsEnabled;
            tableSeated_=tableSeated;
            refreshHud();
        }
        table_.tick(dt);
        if(chips_) chips_->update(dt);
        // Track edges even when paused or out of turn; held keys won't bet on resume.
        const auto edge=[&](unsigned i,int k) {
            const bool now=key(k)!=0.f;
            const bool fresh=now && !keys_[i];
            keys_[i]=now;
            return fresh;
        };
        const bool check=edge(0,GLFW_KEY_C),fold=edge(1,GLFW_KEY_F),raise=edge(2,GLFW_KEY_R);
        const bool all=edge(3,GLFW_KEY_A),up=edge(4,GLFW_KEY_UP),down=edge(5,GLFW_KEY_DOWN);
        if(!controlsEnabled || !snapshot_ || !OnlineVisual::acting(*snapshot_)) return {};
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

    bool isLocalTurn() const { return snapshot_ && OnlineVisual::acting(*snapshot_); }
    bool showTurnNotice() const { return presentationFocused_ && turnNotice_.visible(); }
    std::optional<int> localStack() const {
        if(!snapshot_ || !OnlineVisual::stool(snapshot_->recipient)) return {};
        return snapshot_->players[snapshot_->recipient].stack;
    }
    bool hasOwnCards() const {
        if(!snapshot_ || !OnlineVisual::stool(snapshot_->recipient)) return false;
        const auto& p=snapshot_->players[snapshot_->recipient];
        return OnlineVisual::stool(p.stool) && p.inHand && !p.folded && OnlineVisual::pair(snapshot_->ownHole);
    }
    bool hasBoardCards() const { return snapshot_ && snapshot_->boardCount>0; }
    glm::vec3 ownCardsPoint() const {
        if(snapshot_ && OnlineVisual::stool(snapshot_->recipient)) {
            const int stool=snapshot_->players[snapshot_->recipient].stool;
            if(OnlineVisual::stool(stool)) return cardAnchor(static_cast<unsigned>(stool));
        }
        return cardAnchor(0);
    }
};
} // namespace Poker3D
