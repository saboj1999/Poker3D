#pragma once
#include "CasualTimingPolicy.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>

namespace Poker3D::Baccarat {
enum class Choice : unsigned { Player, Tie, Banker };
constexpr unsigned idx(Choice c) { return static_cast<unsigned>(c); }
constexpr const char* name(Choice c) {
    switch(c) {case Choice::Player:return "Player";case Choice::Banker:return "Banker";case Choice::Tie:return "Tie";}
    return "";
}
struct Card { unsigned rank{},suit{}; };
constexpr unsigned points(Card c) {return c.rank<10 ? c.rank : 0;}
struct Hand {
    std::array<Card,3> cards{};
    unsigned size{};
    constexpr void add(Card c) {cards[size++]=c;}
    constexpr unsigned total() const {
        unsigned sum=0;
        for(unsigned i=0;i<size;++i) sum+=points(cards[i]);
        return sum%10;
    }
};
struct Deal {Hand player,banker;Choice winner=Choice::Tie;};
constexpr bool bankerDraws(unsigned banker,int third=-1) {
    if (third<0) return banker<=5;
    return banker<=2 || (banker==3 && third!=8) ||
        (banker==4 && third>=2 && third<=7) ||
        (banker==5 && third>=4 && third<=7) ||
        (banker==6 && third>=6 && third<=7);
}
// Punto banco third-card tableau. Interleave cards Player, Banker, Player, Banker.
template<class Draw> constexpr Deal deal(Draw&& draw) {
    Deal d;
    for(unsigned i=0;i<2;++i) {d.player.add(draw());d.banker.add(draw());}
    if(d.player.total()<8 && d.banker.total()<8) {
        int third=-1;
        if(d.player.total()<=5){ const auto c=draw(); d.player.add(c);third=int(points(c)); }
        if(bankerDraws(d.banker.total(),third)) d.banker.add(draw());
    }
    if(d.player.total()>d.banker.total()) d.winner=Choice::Player;
    else if(d.banker.total()>d.player.total()) d.winner=Choice::Banker;
    return d;
}
class Shoe {
    static constexpr unsigned decks=6;
    std::array<Card,decks*52> cards_{};
    unsigned next_=unsigned(cards_.size());
    std::mt19937 rng_;
    void shuffle() {
        unsigned i=0;
        for(unsigned d=0;d<decks;++d)
            for(unsigned s=0;s<4;++s)
                for(unsigned r=1;r<=13;++r) cards_[i++]={r,s};
        std::shuffle(cards_.begin(),cards_.end(),rng_);
        next_=0;
    }
public:
    explicit Shoe(std::uint32_t seed=std::random_device{}()):rng_(seed){}
    Deal next() {
        if(cards_.size()-next_<6) shuffle();
        return deal([&]{return cards_[next_++];});
    }
};
struct Rules {
    int bankerCommissionPercent=5;
    int tieProfitMultiple=8;
    int chipStep=20;
    int roundLimit=100000;
    int bettingMs=static_cast<int>(CasualTiming::cardBettingMs);
    int resultMs=static_cast<int>(CasualTiming::baccaratResultMs);
};
using Stakes=std::array<int,3>;
// Returned amount INCLUDES returned stake. Banker profit floors to whole chips;
// presets are multiples of 20, making provisional five percent exact.
constexpr std::int64_t credit(Stakes s,Choice winner,Rules r={}) {
    auto stake=[&](Choice c){return std::int64_t(s[idx(c)]);};
    if(winner==Choice::Tie) return stake(Choice::Player)+stake(Choice::Banker)+
        stake(Choice::Tie)*(1LL+std::max(0,r.tieProfitMultiple));
    if(winner==Choice::Player) return 2*stake(Choice::Player);
    const auto w=stake(Choice::Banker);
    return w+w*(100-std::clamp(r.bankerCommissionPercent,0,100))/100;
}
enum class Stage {Waiting,Betting,Result};
class Table {
    Rules rules_;
    Stakes stakes_{};
    Stage phase_=Stage::Waiting;
    std::int64_t deadline_{},postedCredit_{};
    bool posted_=false,visualResultStarted_=false;
    Deal last_{};
public:
    explicit Table(Rules r={}):rules_(r){}
    bool openEmpty(std::int64_t now) {
        if(phase_!=Stage::Waiting) return false;
        phase_=Stage::Betting;deadline_=now+std::max(1,rules_.bettingMs);return true;
    }
    Stage stage() const {return phase_;}
    const Rules& rules() const {return rules_;}
    const Stakes& stakes() const {return stakes_;}
    int wagered() const {return stakes_[0]+stakes_[1]+stakes_[2];}
    int seconds(std::int64_t now) const {
        return phase_==Stage::Betting ? int((std::max<std::int64_t>(0,deadline_-now)+999)/1000) : 0;
    }
    int resultSeconds(std::int64_t now)const {
        return phase_==Stage::Result&&posted_?int((std::max<std::int64_t>(0,deadline_-now)+999)/1000):0;
    }
    const Deal& result() const {return last_;}
    std::int64_t returned() const {return postedCredit_;}
    bool paid() const {return posted_;}
    bool open() const {return phase_!=Stage::Result;}
    // Solo display may extend an already-paid result when the real renderer
    // has not finished. The host never calls this method and settlement is
    // immediate; a stalled/slow local frame does not consume readable dwell.
    void visualResult(std::int64_t now,bool ready) {
        if(phase_!=Stage::Result||!posted_||visualResultStarted_)return;
        if(ready) {
            visualResultStarted_=true;deadline_=now+CasualTiming::readableResultMs;
        } else deadline_=std::max(deadline_,now+CasualTiming::readableResultMs);
    }
    // Wallet operation takes a signed delta and must be atomic: false is no change.
    template<class Wallet> bool bet(Choice which,int amount,std::int64_t now,Wallet&& wallet) {
        if(idx(which)>=stakes_.size() || !open() || (phase_==Stage::Betting && now>=deadline_) ||
            amount<=0 || rules_.chipStep<1 || amount%rules_.chipStep ||
            rules_.roundLimit<0 || std::int64_t(wagered())+amount>rules_.roundLimit ||
            std::int64_t(wagered())+amount>std::numeric_limits<int>::max()) return false;
        if(!wallet(-amount)) return false;
        stakes_[idx(which)]+=amount;
        if(phase_==Stage::Waiting) {phase_=Stage::Betting; deadline_=now+std::max(1,rules_.bettingMs);}
        return true;
    }
    template<class Wallet> bool clear(std::int64_t now,Wallet&& wallet) {
        if(phase_!=Stage::Betting || now>=deadline_ || !wallet(wagered())) return false;
        stakes_={}; phase_=Stage::Waiting;deadline_=0;
        return true;
    }
    template<class Wallet,class Next> void advance(std::int64_t now,Wallet&& wallet,Next&& next) {
        if(phase_==Stage::Betting && now>=deadline_) {
            if(!wagered()){phase_=Stage::Waiting;deadline_=0;return;}
            last_=next(); phase_=Stage::Result; posted_=false;visualResultStarted_=false;
            postedCredit_=credit(stakes_,last_.winner,rules_);
        }
        if(phase_!=Stage::Result) return;
        if(!posted_ && (postedCredit_==0 || wallet(postedCredit_))) {
            posted_=true; deadline_=now+std::max(1,rules_.resultMs);
        } else if(posted_ && now>=deadline_) {
            // Keep last result data readable until the next one arrives.
            phase_=Stage::Waiting; stakes_={}; deadline_=0;
        }
    }
};
}
