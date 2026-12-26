#pragma once
#include "Blackjack.h"
#include "NeutralHud.h"

namespace Poker3D {
class BlackjackTableUi {
public:
    enum class Input { Raise, Lower, Deal, Hit, Stand, Double, Split, Count };
    using Round=BlackjackRound;
    bool seated=false;
    int seat=1, wager=10;
    Round round;
    template<class Key>
    void poll(Key key) {
        constexpr int codes[]{GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_N,GLFW_KEY_H,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_P};
        for(unsigned i=0;i<static_cast<unsigned>(Input::Count);++i) {
            const bool down=key(codes[i]);
            rising_[i]=down&&!held_[i];held_[i]=down;
        }
    }
    bool act(int& chips,const Round::Deck* testDeck=nullptr) {
        const auto edge=[&](Input k){return rising_[static_cast<unsigned>(k)];};
        if(round.phase()!=Round::Phase::Playing) {
            const int cap=std::min(chips,Round::maxBet)/2*2;
            if(cap>=Round::minBet) wager=std::clamp(wager,Round::minBet,cap);
            if(edge(Input::Raise) && wager+2<=cap) wager+=2;
            else if(edge(Input::Lower) && wager>Round::minBet) wager-=2;
            else if(edge(Input::Deal)) return round.start(wager,chips,testDeck?*testDeck:Round::shuffled(std::random_device{}()));
        } else {
            const bool actions[]{edge(Input::Hit),edge(Input::Stand),edge(Input::Double),edge(Input::Split)};
            constexpr Round::Move moves[]{Round::Move::Hit,Round::Move::Stand,Round::Move::Double,Round::Move::Split};
            for(unsigned i=0;i<4;++i) if(actions[i]) return round.act(moves[i],chips);
        }
        return false;
    }
    void hud(NeutralHud& h,bool prompt,int chips,bool engaged=false) const {
        constexpr auto top=HudAnchor::TopLeft;
        constexpr auto bottom=HudAnchor::BottomLeft;
        h.set("blackjack.prompt",prompt?"E: Blackjack":"",HudAnchor::Center,0.f,55.f);
        for(int i=0;i<7;++i) if(!seated)h.remove("blackjack."+std::to_string(i));
        if(!seated)return;
        h.set("blackjack.0","Blackjack",top,24.f,84.f,NeutralHud::Tone::Emphasis);
        std::string dealer="Dealer";
        for(int i=0;i<round.dealerCardCount();++i) dealer+=" "+label(round.dealerCard(i));
        if(round.phase()==Round::Phase::Playing) dealer+=" ?";
        else if(round.phase()==Round::Phase::Result) dealer+=" / "+std::to_string(round.dealerTotal());
        h.set("blackjack.1",round.dealerCardCount()?dealer:"",top,24.f,122.f);
        for(int i=0;i<2;++i) {
            std::string line;
            if(i<round.handCount()) {
                const auto& hand=round.hand(i);
                line="Hand "+std::to_string(i+1);
                for(int c=0;c<hand.size;++c) line+=" "+label(hand.cards[c]);
                line+=" / "+std::to_string(hand.score().value);
                if(round.phase()==Round::Phase::Result) {
                    constexpr const char* names[]{""," LOST"," PUSH"," WON"," BLACKJACK"};
                    line+=names[static_cast<unsigned>(hand.outcome)];
                }
            }
            h.set("blackjack."+std::to_string(2+i),line,top,24.f,160.f+38.f*i,
                round.phase()==Round::Phase::Playing && i==round.active()?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Normal);
        }
        if(round.phase()==Round::Phase::Playing) {
            std::string legal="H: Hit  S: Stand";
            if(round.legal(Round::Move::Double,chips)) legal+="  D: Double";
            if(round.legal(Round::Move::Split,chips)) legal+="  P: Split";
            h.set("blackjack.4",engaged?legal:"Your turn | B: Play",bottom,24.f,-170.f);
            h.remove("blackjack.5");
        } else {
            h.set("blackjack.4",!engaged?"":chips>=Round::minBet?"N: Deal  Bet "+std::to_string(wager)+"  Up/Down":"Not enough Chips",
                  bottom,24.f,-170.f);
            h.set("blackjack.5",round.phase()==Round::Phase::Result?
                  (round.net()==0?"Round even":(round.net()>0?"Won ":"Lost ")+std::to_string(std::abs(round.net()))+" Chips"):"",
                  bottom,24.f,-208.f,NeutralHud::Tone::Emphasis);
        }
        h.remove("blackjack.6");
    }
private:
    std::array<bool,static_cast<unsigned>(Input::Count)> rising_{},held_{};
    static std::string label(Card c) {
        constexpr const char* ranks[]{"?","?","2","3","4","5","6","7","8","9","10","J","Q","K","A"};
        constexpr char suits[]{'C','D','H','S'};
        return std::string(ranks[c.rank])+suits[c.suit];
    }
};
}
