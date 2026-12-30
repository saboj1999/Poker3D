#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <random>

namespace Poker3D {
struct Card {
    unsigned rank{}, suit{};  // 2..14, 0..3; rank 0 is undealt.
    bool operator==(const Card&) const = default;
};
enum class Street { Idle, Preflop, Flop, Turn, River, Complete };
enum class Action { Check, Call, Fold, Raise };

class Holdem {
public:
    static constexpr int seatCount = 4, smallBlind = 5, bigBlind = 10;
    struct Player {
        int stack=1000, bet=0, committed=0;
        bool folded=true;
        std::array<Card,2> hole{};
    };

    std::array<Player,seatCount> players{};
    std::array<Card,5> board{};
    std::array<int,seatCount> payouts{};
    unsigned boardCount=0;
    int dealer=-1, actor=-1;
    Street street=Street::Idle;
    bool showdown=false;

    int pot() const {
        if (!inHand()) return 0;
        int total=0;
        for (const auto& p : players) total+=p.committed;
        return total;
    }
    bool inHand() const { return street>=Street::Preflop && street<=Street::River; }
    int toCall() const {
        return actor<0 ? 0 : std::min(players[actor].stack,level-players[actor].bet);
    }
    int minRaiseTo() const { return inHand() ? level+raiseSize : 0; }
    bool canRaise() const {
        if (actor<0) return false;
        const auto& p=players[actor];
        return p.stack+p.bet>level &&
               (acted[actor]<0 || level-acted[actor]>=raiseSize) &&
               std::any_of(players.begin(),players.end(),[&](const Player& q) {
                   return &p!=&q && !q.folded && q.stack>0;
               });
    }

    bool startHand() { return startHand(std::random_device{}()); }
    bool startHand(std::uint32_t seed) { return startHand(seed,{true,true,true,true}); }
    bool startHand(std::uint32_t seed,const std::array<bool,seatCount>& eligible) {
        if (inHand()) return false;
        const auto funded=[&](int i){return eligible[i] && players[i].stack>0;};
        int count=0;
        for(int i=0;i<seatCount;++i) count+=funded(i);
        if (count<2) return false;
        dealer=after(dealer,funded);
        board={}; payouts={}; boardCount=0; showdown=false;
        for (int i=0;i<seatCount;++i) {
            auto& p=players[i];
            p.bet=p.committed=0; p.folded=!funded(i); p.hole={};
        }
        for (unsigned i=0;i<deck.size();++i) deck[i] = {i%13+2,i/13};
        std::mt19937 rng(seed);
        // Explicit unbiased Fisher-Yates so the same seed is portable across STL builds.
        for (unsigned i=static_cast<unsigned>(deck.size())-1;i>0;--i) {
            const std::uint64_t width=std::uint64_t(i)+1;
            constexpr std::uint64_t range=std::uint64_t(std::mt19937::max())+1;
            const std::uint64_t limit=range-range%width;
            std::uint64_t n;
            do { n=rng(); } while(n>=limit);
            std::swap(deck[i],deck[static_cast<std::size_t>(n%width)]);
        }
        nextCard=0;
        for (unsigned round=0;round<2;++round)
            for (int offset=1;offset<=seatCount;++offset) {
                auto& p=players[(dealer+offset)%seatCount];
                if(!p.folded) p.hole[round]=draw();
            }
        const auto live=[&](int i){return !players[i].folded;};
        const int sb=count==2 ? dealer : after(dealer,live);
        const int bb=after(sb,live);
        commit(sb,smallBlind); commit(bb,bigBlind);
        level=count==2 ? std::max(players[sb].bet,players[bb].bet) : bigBlind;
        raiseSize=bigBlind; acted.fill(-1); street=Street::Preflop;
        chooseAfter(bb);
        return true;
    }

    bool act(int seat, Action action, int raiseTo=0) {
        if (!inHand() || seat<0 || seat!=actor) return false;
        auto& p=players[seat];
        switch(action) {
        case Action::Check:
            if (p.bet!=level) return false;
            break;
        case Action::Call:
            if (p.bet>=level) return false;
            commit(seat,level-p.bet);
            break;
        case Action::Fold:
            p.folded=true;
            break;
        case Action::Raise: {
            const int allIn=p.stack+p.bet;
            if (!canRaise() || raiseTo<=level || raiseTo>allIn ||
                (raiseTo<minRaiseTo() && raiseTo!=allIn)) return false;
            const int increase=raiseTo-level;
            commit(seat,raiseTo-p.bet);
            level=raiseTo;
            if (increase>=raiseSize) raiseSize=increase;
            break;
        }
        default: return false;
        }
        acted[seat]=level;
        chooseAfter(seat);
        return true;
    }

    // A transport departure folds even an off-turn or all-in player.
    bool forceFold(const std::array<bool,seatCount>& leaving) {
        if(!inHand()) return false;
        int live=0;
        bool changed=false;
        for(int i=0;i<seatCount;++i) {
            auto& p=players[i];
            if(leaving[i]&&!p.folded) { p.folded=true; changed=true; }
            if(!p.folded) ++live;
        }
        if(!changed) return false;
        if(!live) {
            for(int i=0;i<seatCount;++i) payouts[i]=players[i].committed;
            finish();
        } else {
            // Reconsider the original actor first if still able to act.
            chooseAfter((actor+seatCount-1)%seatCount);
        }
        return true;
    }


    // Larger rank wins. Packs category then up to five tie-break ranks.
    struct RankedCards {
        std::uint32_t score{};
        std::uint8_t used{};
    };
    // Same scorer as settlement; stable first maximizing subset. Requires five
    // to seven distinct visible cards. Never evaluate an undealt/hidden card.
    static RankedCards rankVisible(const std::array<Card,7>& cards,unsigned count) {
        if(count<5 || count>7) return {};
        for(unsigned i=0;i<count;++i) {
            if(cards[i].rank<2 || cards[i].rank>14 || cards[i].suit>=4) return {};
            for(unsigned j=0;j<i;++j) if(cards[i]==cards[j]) return {};
        }
        RankedCards best{};
        for(unsigned mask=0;mask<(1u<<count);++mask) {
            std::array<Card,5> five{};unsigned n=0;
            for(unsigned i=0;i<count;++i)if(mask&(1u<<i)) {
                if(n<5) five[n]=cards[i];
                ++n;
            }
            if(n!=5) continue;
            const auto score=rankFive(five);
            if(score>best.score){best={score,static_cast<std::uint8_t>(mask)};}
        }
        return best;
    }
    static std::uint32_t rankSeven(const std::array<Card,7>& cards) {
        return rankVisible(cards,7).score;
    }
private:
    std::array<Card,52> deck{};
    std::array<int,seatCount> acted{};
    unsigned nextCard=0;
    int level=0, raiseSize=bigBlind;

    Card draw() { return deck[nextCard++]; }
    template<class Filter> static int after(int index, Filter filter) {
        for (int n=1;n<=seatCount;++n) {
            const int i=(index+n)%seatCount;
            if(filter(i)) return i;
        }
        return -1;
    }
    void commit(int seat,int wanted) {
        auto& p=players[seat];
        const int chips=std::min(wanted,p.stack);
        p.stack-=chips; p.bet+=chips; p.committed+=chips;
    }
    void chooseAfter(int previous) {
        for (;;) {
            int liveCount=0, last=-1, funded=0, highestLiveBet=0;
            for(int i=0;i<seatCount;++i) if(!players[i].folded) {
                ++liveCount; last=i; funded+=(players[i].stack>0);
                highestLiveBet=std::max(highestLiveBet,players[i].bet);
            }
            if(liveCount<=1) {
                for(const auto& p : players) payouts[last]+=p.committed;
                finish(); return;
            }
            // A sole remaining funded player can respond to an existing
            // wager, but never bet into an empty side pot.
            actor=after(previous,[&](int i) {
                const auto& p=players[i];
                return !p.folded && p.stack>0 &&
                       (funded>=2 ? acted[i]<0 || p.bet<level : p.bet<highestLiveBet);
            });
            if(actor>=0) {
                if(funded<2) level=highestLiveBet;
                return;
            }
            if(street==Street::River) { evaluatePots(); finish(); return; }

            for(auto& p : players) p.bet=0;
            acted.fill(-1); level=0; raiseSize=bigBlind;
            (void)draw();  // burn before every community-card street
            const unsigned n=street==Street::Preflop ? 3 : 1;
            for(unsigned i=0;i<n;++i) board[boardCount++]=draw();
            street=static_cast<Street>(static_cast<int>(street)+1);
            previous=dealer;
        }
    }
    void finish() {
        for(int i=0;i<seatCount;++i) players[i].stack+=payouts[i];
        actor=-1; street=Street::Complete;
    }
    void evaluatePots() {
        showdown=true;
        std::array<std::uint32_t,seatCount> ranks{};
        std::array<int,seatCount> caps{};
        for(int i=0;i<seatCount;++i) {
            const auto& p=players[i];
            caps[i]=p.committed;
            if(!p.folded) ranks[i]=rankSeven({p.hole[0],p.hole[1],board[0],board[1],board[2],board[3],board[4]});
        }
        std::sort(caps.begin(),caps.end());
        int previous=0;
        for(const int cap : caps) {
            if(cap<=previous) continue;
            int amount=0, n=0;
            std::uint32_t best=0;
            std::array<bool,seatCount> winners{};
            for(int i=0;i<seatCount;++i) {
                if(players[i].committed<cap) continue;
                amount+=cap-previous;
                if(players[i].folded) continue;
                if(ranks[i]>best) { best=ranks[i]; winners.fill(false); n=0; }
                if(ranks[i]==best) { winners[i]=true; ++n; }
            }
            if(n) {
                const int share=amount/n;
                int odd=amount%n;
                for(int offset=1;offset<=seatCount;++offset) {
                    const int i=(dealer+offset)%seatCount;
                    if (winners[i]) {
                        payouts[i]+=share+(odd>0 ? 1 : 0);
                        if (odd>0) --odd;
                    }
                }
            } else {
                // Defensive return of a layer with no eligible seat.
                for(int i=0;i<seatCount;++i) if(players[i].committed>=cap) payouts[i]+=cap-previous;
            }
            previous=cap;
        }
    }

    static std::uint32_t encode(unsigned category, std::array<unsigned,5> ranks) {
        std::uint32_t score=category;
        for(unsigned rank : ranks) score=(score<<4)|rank;
        return score;
    }
    static std::uint32_t rankFive(const std::array<Card,5>& cards) {
        std::array<unsigned,15> counts{};
        std::array<unsigned,5> high{}, groups{};
        bool flush=true;
        for(const auto c : cards) { ++counts[c.rank]; flush=flush && c.suit==cards[0].suit; }
        unsigned straight=0;
        for(unsigned r=14;r>=6;--r)
            if(counts[r] && counts[r-1] && counts[r-2] && counts[r-3] && counts[r-4]) {
                straight=r; break;
            }
        if(!straight && counts[14] && counts[5] && counts[4] && counts[3] && counts[2]) straight=5;
        if(flush && straight) return encode(8,{straight});
        unsigned n=0;
        for(unsigned r=14;r>=2;--r) if(counts[r]) high[n++]=r;
        n=0;
        for(unsigned count=4;count>=1;--count)
            for(unsigned r=14;r>=2;--r) if(counts[r]==count) groups[n++]=r;
        if(counts[groups[0]]==4) return encode(7,groups);
        if(counts[groups[0]]==3 && counts[groups[1]]==2) return encode(6,groups);
        if(flush) return encode(5,high);
        if(straight) return encode(4,{straight});
        if(counts[groups[0]]==3) return encode(3,groups);
        if(counts[groups[0]]==2) return encode(counts[groups[1]]==2 ? 2 : 1,groups);
        return encode(0,high);
    }
};
} // namespace Poker3D
