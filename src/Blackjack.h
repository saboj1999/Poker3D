#pragma once
#include "Holdem.h"
#include "LocalWallet.h"
#include <climits>

namespace Poker3D {
class BlackjackRound {
public:
    enum class Move { Hit, Stand, Double, Split };
    enum class Phase { Ready, Playing, Result };
    enum class Outcome { None, Lost, Push, Won, Natural };
    struct Hand {
        std::array<Card,12> cards{};
        int size=0,stake=0,returned=0;
        Outcome outcome=Outcome::None;
        bool split=false;
        void add(Card card) { if(size<static_cast<int>(cards.size())) cards[size++]=card; }
        struct Score {int value;bool soft;};
        Score score() const {
            int sum=0,aces=0;
            for(int i=0;i<size;++i) {
                const auto r=cards[i].rank;
                if(r==14){++aces;++sum;} else sum+=static_cast<int>(std::min(r,10u));
            }
            const bool soft=aces>0 && sum<=11;
            return {sum+(soft?10:0),soft};
        }
        bool natural() const { return !split && size==2 && score().value==21; }
    };
    using Deck=std::array<Card,52>;
    static Deck shuffled(unsigned seed) {
        Deck out{};
        for(unsigned i=0;i<out.size();++i) out[i]={2+i%13,i/13};
        std::mt19937 random(seed);
        std::shuffle(out.begin(),out.end(),random);
        return out;
    }
    Phase phase() const {return phase_;}
    int handCount() const {return handCount_;}
    int active() const {return active_;}
    const Hand& hand(int i) const {return player_[i];}
    int dealerCardCount() const {return phase_==Phase::Playing?1:dealer_.size;}
    Card dealerCard(int i) const {return i>=0 && i<dealerCardCount()?dealer_.cards[i]:Card{};}
    int dealerTotal() const {return phase_==Phase::Result?dealer_.score().value:0;}
    int net() const {return net_;}
    static constexpr int minBet=2, maxBet=1000;
    // Preserve whole chip payouts by checking the highest currently legal
    // return before spending. Do not use the hidden shoe to decide admission.
    static constexpr int maxInitialStake(int wallet) {
        if(wallet<0 || wallet>sharedChipLimit)return 0;
        return std::min({maxBet,(wallet/2)*2,((sharedChipLimit-wallet)/3)*2});
    }
    static constexpr bool canFundInitial(int wallet,int stake) {
        return stake>=minBet && !(stake&1) && stake<=maxInitialStake(wallet);
    }
    static int maxGross(const Hand& h) {
        if(h.score().value>21)return 0;
        return h.natural()?h.stake*5/2:h.stake*2;
    }
    // Current committed hands include stood and busted hands. Only an
    // actually possible win contributes, including a prior split hand.
    static bool canFundExtra(int wallet,const std::array<Hand,2>& hands,
                             unsigned count,unsigned active,Move move) {
        if(wallet<0 || wallet>sharedChipLimit || count>hands.size() || active>=count)return false;
        const auto& h=hands[active];
        if(h.size!=2 || h.score().value>=21 || h.stake<=0 || wallet<h.stake)return false;
        if(move==Move::Split && (count!=1 || h.cards[0].rank!=h.cards[1].rank))return false;
        if(move!=Move::Double && move!=Move::Split)return false;
        // Double: one hand can return 4x its original stake. Split: two
        // non-natural hands can each return 2x the original stake.
        std::int64_t maximum=std::int64_t(h.stake)*4;
        for(unsigned i=0;i<count;++i)if(i!=active)maximum+=maxGross(hands[i]);
        return std::int64_t(wallet)-h.stake+maximum<=sharedChipLimit;
    }
    bool start(int stake,int& wallet,const Deck& deck) {
        if(phase_==Phase::Playing || !canFundInitial(wallet,stake))
            return false;
        // Deterministic fixtures can inject a valid single deck; reject duplicate, undealt, or invalid cards.
        std::array<bool,52> seen{};
        for(const auto c:deck) {
            if(c.rank<2 || c.rank>14 || c.suit>=4) return false;
            const auto index=c.suit*13+c.rank-2;
            if(seen[index]) return false;
            seen[index]=true;
        }
        *this=BlackjackRound{};
        deck_=deck;
        handCount_=1;
        phase_=Phase::Playing;
        wallet-=stake;
        player_[0].stake=stake;
        player_[0].add(draw()); dealer_.add(draw()); player_[0].add(draw()); dealer_.add(draw());
        if(player_[0].natural() || dealer_.natural()) settle(wallet,false);
        return true;
    }
    bool legal(Move m,int wallet) const {
        if(phase_!=Phase::Playing) return false;
        const auto& h=player_[active_];
        switch(m) {
        case Move::Stand: return true;
        case Move::Hit: return h.score().value<21;
        case Move::Double: case Move::Split: return canFundExtra(wallet,player_,handCount_,active_,m);
        }
        return false;
    }
    bool act(Move m,int& wallet) {
        if(!legal(m,wallet)) return false;
        auto& h=player_[active_];
        switch(m) {
        case Move::Stand: advance(wallet);break;
        case Move::Hit: h.add(draw());if(h.score().value>=21)advance(wallet);break;
        case Move::Double: wallet-=h.stake;h.stake*=2;h.add(draw());advance(wallet);break;
        case Move::Split: {
            const Card second=h.cards[1];
            h.size=1; h.split=true;
            auto& next=player_[1];
            next.split=true;next.stake=h.stake;wallet-=h.stake;next.add(second);
            h.add(draw());next.add(draw());handCount_=2;
            if(second.rank==14) settle(wallet);
            else if(h.score().value>=21) advance(wallet);
            break;
        }
        }
        return true;
    }
    // Leaving the table resolves escrow through the same Stand action, never silently discards a wager.
    void standAndFinish(int& wallet) {while(phase_==Phase::Playing) act(Move::Stand,wallet);}
private:
    Deck deck_{};
    unsigned next_=0;
    std::array<Hand,2> player_{};
    Hand dealer_{};
    Phase phase_=Phase::Ready;
    int active_=0,handCount_=0,net_=0;
    Card draw() {return deck_[next_++];}
    void advance(int& wallet) {
        ++active_;
        if(active_<handCount_ && player_[active_].score().value>=21) ++active_;
        if(active_==handCount_) settle(wallet);
    }
    void settle(int& wallet,bool playDealer=true) {
        if(playDealer && std::any_of(player_.begin(),player_.begin()+handCount_,
                                     [](const Hand& h){return h.score().value<=21;})) {
            // House practice rules: dealer stands on all 17s, including soft 17.
            while(dealer_.score().value<17) dealer_.add(draw());
        }
        for(int i=0;i<handCount_;++i) {
            auto& p=player_[i];const int pv=p.score().value,dv=dealer_.score().value;
            p.outcome=Outcome::Lost;
            if(pv<=21) {
                if(p.natural() && dealer_.natural()) p.outcome=Outcome::Push;
                else if(p.natural()) p.outcome=Outcome::Natural;
                else if(dealer_.natural()) p.outcome=Outcome::Lost;
                else if(dv>21 || pv>dv) p.outcome=Outcome::Won;
                else if(pv==dv) p.outcome=Outcome::Push;
            }
            p.returned=p.outcome==Outcome::Natural?p.stake*5/2:p.outcome==Outcome::Won?p.stake*2:
                       p.outcome==Outcome::Push?p.stake:0;
            net_+=p.returned-p.stake;
            wallet+=p.returned;
        }
        phase_=Phase::Result;
    }
};
}
