#pragma once
#include "Blackjack.h"
#include "BlackjackSoloClock.h"
#include "BlackjackHud.h"
#include "BlackjackButtons.h"
#include "NeutralHud.h"

namespace Poker3D {
class BlackjackTableUi {
public:
    enum class Input { Raise, Lower, Max, Deal, Hit, Stand, Double, Split, Count };
    using Round=BlackjackRound;
    bool seated=false;
    int seat=1, wager=BlackjackStake::defaultBet;
    Round round;
    BlackjackSoloClock clock;
    template<class Key>
    void poll(Key key) {
        constexpr int codes[]{GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_END,GLFW_KEY_D,GLFW_KEY_H,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_P};

        for(unsigned i=0;i<static_cast<unsigned>(Input::Count);++i) {
            const bool down=key(codes[i]);
            rising_[i]=down&&!held_[i];held_[i]=down;
        }
    }
    bool act(int& chips,std::int64_t now,bool mayWager=true,std::optional<BlackjackButtons::Action> click={},bool clickOnly=false,bool cardsReady=true) {
        if(!cardsReady && round.phase()!=Round::Phase::Ready)return false;
        constexpr std::array actions{BlackjackButtons::Action::Raise,BlackjackButtons::Action::Lower,BlackjackButtons::Action::Max,BlackjackButtons::Action::Deal,BlackjackButtons::Action::Hit,BlackjackButtons::Action::Stand,BlackjackButtons::Action::Double,BlackjackButtons::Action::Split};
        const auto edge=[&](Input k){const auto i=static_cast<unsigned>(k);return click?*click==actions[i]:!clickOnly&&rising_[i];};
        if(round.phase()!=Round::Phase::Playing) {
            if(clock.pending() || !mayWager) return false;
            wager=BlackjackStake::clamp(wager,chips);
            if(click&&BlackjackButtons::presetAmount(*click)){const int amount=BlackjackButtons::presetAmount(*click);if(BlackjackStake::canSelect(chips,amount))wager=amount;return false;}
            if(edge(Input::Max))wager=BlackjackStake::adjust(wager,chips,0,false,true);
            else if(edge(Input::Raise))wager=BlackjackStake::adjust(wager,chips,1);
            else if(edge(Input::Lower))wager=BlackjackStake::adjust(wager,chips,-1);
            else if(edge(Input::Deal) && BlackjackStake::canSelect(chips,wager) && clock.accept(now,wager,chips,round)) {
                if(round.phase()==Round::Phase::Result) round=Round{};
                return true;
            }
        } else {
            const bool actions[]{edge(Input::Hit),edge(Input::Stand),edge(Input::Double),edge(Input::Split)};
            constexpr Round::Move moves[]{Round::Move::Hit,Round::Move::Stand,Round::Move::Double,Round::Move::Split};
            for(unsigned i=0;i<4;++i) if(actions[i]) return (i<2 || mayWager) && round.act(moves[i],chips);
        }
        return false;
    }
    BlackjackButtons::State buttonState(int chips,bool mayWager=true,bool cardsReady=true)const {
        if(!cardsReady && round.phase()!=Round::Phase::Ready)return {};
        const bool playing=round.phase()==Round::Phase::Playing; unsigned legal=0;
        constexpr std::array moves{Round::Move::Hit,Round::Move::Stand,Round::Move::Double,Round::Move::Split};
        for(unsigned i=0;i<moves.size();++i)if(playing&&(i<2||mayWager)&&round.legal(moves[i],chips))legal|=1u<<i;
        return {playing,!playing&&!clock.pending()&&mayWager,legal,BlackjackStake::clamp(wager,chips),Round::maxInitialStake(chips),playing?(std::uint64_t(round.handCount())<<16)|(std::uint64_t(round.active())<<8)|unsigned(round.hand(round.active()).size):0};
    }
    void hud(NeutralHud& h,bool prompt,int chips,bool engaged=false,std::int64_t now=0,bool mayWager=true,bool buttons=false,bool cardsReady=true) const {
        h.set("blackjack.prompt",prompt?"E: Blackjack":"",HudAnchor::Center,0.f,55.f);
#ifdef POKER3D_SCREEN_HUD
        namespace Hud=BlackjackHud;
        using Tone=NeutralHud::Tone;
        if(!seated) {h.remove("blackjack.status");h.remove("blackjack.controls");h.remove("blackjack.utilities");return;}
        const bool playing=round.phase()==Round::Phase::Playing;
        const bool result=round.phase()==Round::Phase::Result;
        const bool noStake=mayWager&&!playing&&!result&&!clock.pending()&&BlackjackStake::maxPreset(chips)<BlackjackStake::defaultBet;
        std::vector<NeutralHud::PanelItem> status,controls,utilities;
        std::int64_t stake=0,returned=0;
        for(int i=0;i<round.handCount();++i){stake+=round.hand(i).stake;returned+=round.hand(i).returned;}
        status.push_back(Hud::line(!cardsReady && (playing||result)?"Revealing cards":result?Hud::settlement(stake,returned,round.handCount()>1):playing?
            (round.handCount()>1?"Your turn | Hand "+std::to_string(round.active()+1):"Your turn"):clock.pending()?"Bet "+std::to_string(clock.pending())+
            " accepted | Deal in "+std::to_string(clock.seconds(now))+"s":
            noStake?(chips>=BlackjackStake::defaultBet?"Chip balance limit":"Minimum preset 10"):
            clock.open()?"Bets close in "+std::to_string(clock.seconds(now))+"s":"Set your stake",
            {},Tone::Emphasis,1.25f));
        if(!mayWager) status.push_back(Hud::line("Earlier wager settling",{},Tone::Muted));
        if(cardsReady && round.dealerCardCount()) {
            const std::string dealer=result?Hud::dealerResult(round.dealerTotal(),round.dealerCardCount()):
                Hud::dealerUp(round.dealerCard(0));
            status.push_back(Hud::line(dealer));
            if(!result)status.push_back(Hud::line("Hole card hidden",{},Tone::Muted));
        }
        for(int i=0;cardsReady && i<round.handCount();++i) {
            const auto& hand=round.hand(i);
            const auto score=hand.score();
            auto row=(round.handCount()>1?"Hand "+std::to_string(i+1):"You")+" "+std::to_string(score.value);
            if(score.soft && !result) row+=" soft";
            const auto out=Hud::outcome(hand.stake,hand.returned,score.value,result);
            if(!out.empty()) row+=" | "+out;
            row+=" | Bet "+std::to_string(hand.stake);
            status.push_back(Hud::line(row,{},playing && i==round.active()?Tone::Emphasis:Tone::Normal));
        }
        { // Gameplay controls are available in either camera view.
            if(!cardsReady && (playing||result)) {
                controls.push_back(Hud::line("Waiting for cards",{},Tone::Muted));
            } else if(playing) {
                constexpr std::array moves{Round::Move::Hit,Round::Move::Stand,Round::Move::Double,Round::Move::Split};
                unsigned legal=0;
                for(unsigned i=0;i<moves.size();++i)if((i<2 || mayWager) && round.legal(moves[i],chips))legal|=1u<<i;
                if(!buttons)Hud::actions(controls,legal);
            } else if(clock.pending()) {
                controls.push_back(Hud::line("Waiting for deal",{},Tone::Muted));
            } else if(mayWager && BlackjackStake::maxPreset(chips)>=BlackjackStake::defaultBet) {
                const int cap=Round::maxInitialStake(chips);
                const int amount=BlackjackStake::clamp(wager,chips);
                if(!buttons)Hud::stakeControls(controls,amount,cap,"D",true);

            } else if(mayWager&&!buttons) controls.push_back(Hud::line(chips>=BlackjackStake::defaultBet?"Chip balance limit":"Minimum preset 10"));
        }
        Hud::seatControls(utilities,engaged,round.handCount()>0,round.dealerCardCount()>0);
        h.setPanel("blackjack.status",Hud::status(std::move(status)));
        h.setPanel("blackjack.controls",Hud::controls(std::move(controls)));
        h.setPanel("blackjack.utilities",Hud::utilities(std::move(utilities)));
#else
        (void)chips;(void)engaged;(void)now;(void)mayWager;(void)buttons;(void)cardsReady;
#endif
    }
private:

    std::array<bool,static_cast<unsigned>(Input::Count)> rising_{},held_{};
};
}
