#pragma once
#include "Blackjack.h"
#include <limits>
#include <utility>

namespace Poker3D {
// Pure, table-local host state. The caller derives Key from authenticated transport
// and checks scene/seating proximity before seating, never from client-sent identity.
// adjust(Key, signed Chips) is a synchronous, atomic shared-session wallet operation:
// true means committed exactly once, false means NO change. Keep the old generation's
// wallet reachable until its round settles; never resolve it via slot alone.
class BlackjackHostTable {
public:
    using Rules=BlackjackRound;
    using Hand=Rules::Hand;
    using Move=Rules::Move;
    using Outcome=Rules::Outcome;
    using Deck=Rules::Deck;
    static constexpr unsigned capacity=4, noSeat=capacity;
    struct Key {
        unsigned slot{};
        std::uint64_t peerGeneration{},seatGeneration{};
        bool npc{}; // independent actor ID, not a transport slot
        bool operator==(const Key&) const=default;
        explicit operator bool() const {return (npc?slot>0:slot<capacity) && peerGeneration!=0 && seatGeneration!=0;}
    };
    enum class Phase { Betting, Playing, Settling, Result };
    enum class Reject { None, Table, Round, Phase, Seat, Turn, Action, Funds, Shoe };
    struct SeatView {
        bool occupied{},departed{};
        int stake{},activeHand{},handCount{},net{};
        std::array<Hand,2> hands{};
    };
    struct View {
        unsigned table{};
        std::uint64_t round{},turn{};
        unsigned actor=noSeat;
        Phase phase{};
        std::array<SeatView,capacity> seats{};
        Hand dealer{};
    };

    explicit BlackjackHostTable(unsigned table):table_(table) {}
    unsigned table() const {return table_;}
    std::uint64_t round() const {return round_;}
    std::uint64_t turn() const {return turn_;}
    Phase phase() const {return phase_;}
    unsigned actor() const {return actor_;} // physical chair
    unsigned actorSlot() const {return actor_<capacity&&!chairs_[actor_].key.npc?chairs_[actor_].key.slot:noSeat;}
    bool actorNpc()const{return actor_<capacity&&chairs_[actor_].key.npc;}
    unsigned freeChair(unsigned preferred)const{
        if(preferred<capacity&&!chairs_[preferred].key)return preferred;
        for(unsigned i=0;i<capacity;++i)if(!chairs_[i].key)return i;
        return noSeat;
    }
    unsigned chairFor(Key who) const {return seatOf(who);}
    // Current generation's stake/hand is reserved until its settlement commits,
    // even when a physical chair was released.
    bool walletBusy(Key who) const {
        const auto seat=seatOf(who);if(seat>=capacity)return false;
        const auto& c=chairs_[seat];return !c.paid&&(c.stake>0||c.count>0);
    }

    Reject sit(unsigned table,Key who,unsigned seat) {
        if(table!=table_) return Reject::Table;
        // Joining while Playing/Settling registers an empty room-player
        // position. Only Betting can accept a wager, so no hand is added.
        if(!who || seat>=capacity || chairs_[seat].key || seatOf(who)!=noSeat) return Reject::Seat;
        // Old connections cannot share a transport slot with another generation.
        for(const auto& chair:chairs_) if(chair.key && chair.key.npc==who.npc && chair.key.slot==who.slot) return Reject::Seat;
        chairs_[seat]=Chair{};
        chairs_[seat].key=who;
        return Reject::None;
    }
    template<class Wallet>
    Reject wager(unsigned table,std::uint64_t round,Key who,int chips,int available,Wallet&& wallet) {
        if(const auto reason=check(table,round);reason!=Reject::None) return reason;
        if(phase_!=Phase::Betting) return Reject::Phase;
        const auto seat=seatOf(who);
        if(seat>=capacity || chairs_[seat].departed) return Reject::Seat;
        auto& c=chairs_[seat];
        if(c.stake || chips<Rules::minBet || chips>Rules::maxBet || chips%2) return Reject::Action;
        if(!Rules::canFundInitial(available,chips))return Reject::Funds;
        if(!wallet(c.key,-chips)) return Reject::Funds;
        c.stake=chips;
        return Reject::None;
    }
    // Server-only, after the host's betting timer. No client can supply the shoe.
    template<class Wallet>
    Reject closeBetting(unsigned table,std::uint64_t round,const Deck& deck,Wallet&& wallet) {
        if(const auto reason=check(table,round);reason!=Reject::None) return reason;
        if(phase_!=Phase::Betting) return Reject::Phase;
        if(std::none_of(chairs_.begin(),chairs_.end(),[](const Chair& c){return c.stake>0;}))
            return Reject::Action;
        std::array<bool,52> seen{};
        for(const auto c:deck) {
            if(c.rank<2||c.rank>14||c.suit>=4) return Reject::Shoe;
            const auto i=c.suit*13+c.rank-2;if(seen[i]) return Reject::Shoe;seen[i]=true;
        }
        deck_=deck;next_=0;phase_=Phase::Playing;actor_=0;
        for(int pass=0;pass<2;++pass) {
            for(auto& c:chairs_) if(c.stake) {
                c.hands[0].add(draw());c.hands[0].stake=c.stake;c.count=1;
            }
            dealer_.add(draw());
        }
        if(dealer_.natural()) finish(wallet,false);
        else chooseNext(wallet);
        return Reject::None;
    }
    template<class Wallet>
    Reject act(unsigned table,std::uint64_t round,std::uint64_t turn,Key who,Move move,int available,Wallet&& wallet) {
        if(const auto reason=check(table,round);reason!=Reject::None) return reason;
        if(phase_!=Phase::Playing) return Reject::Phase;
        const auto seat=seatOf(who);
        if(seat>=capacity || chairs_[seat].departed) return Reject::Seat;
        if(seat!=actor_ || turn!=turn_) return Reject::Turn;
        auto& c=chairs_[seat];auto& h=c.hands[c.active];
        switch(move) {
        case Move::Hit:
            h.add(draw());if(h.score().value>=21)++c.active;break;
        case Move::Stand:
            ++c.active;break;
        case Move::Double:
            if(h.size!=2) return Reject::Action;
            if(!Rules::canFundExtra(available,c.hands,c.count,c.active,move))return Reject::Funds;
            if(!wallet(c.key,-h.stake)) return Reject::Funds;
            h.stake*=2;h.add(draw());++c.active;break;
        case Move::Split: {
            if(c.count!=1 || h.size!=2 || h.cards[0].rank!=h.cards[1].rank) return Reject::Action;
            if(!Rules::canFundExtra(available,c.hands,c.count,c.active,move))return Reject::Funds;
            if(!wallet(c.key,-h.stake)) return Reject::Funds;
            auto& second=c.hands[1];second.add(h.cards[1]);h.cards[1]={};h.size=1;
            h.split=second.split=true;second.stake=h.stake;c.count=2;
            h.add(draw());second.add(draw());
            if(h.cards[0].rank==14)c.active=2; // One card each for split aces.
            break;
        }
        default: return Reject::Action;
        }
        chooseNext(wallet); // Also issues new token on a hit that stays on the same hand.
        return Reject::None;
    }
    // The exact same authority predicate drives the recipient's action mask.
    unsigned legalMask(Key who,int available) const {
        const auto seat=seatOf(who);
        if(phase_!=Phase::Playing || seat>=capacity || seat!=actor_ || chairs_[seat].departed)return 0;
        const auto& c=chairs_[seat];
        unsigned mask=3;
        if(Rules::canFundExtra(available,c.hands,c.count,c.active,Move::Double))mask|=4;
        if(Rules::canFundExtra(available,c.hands,c.count,c.active,Move::Split))mask|=8;
        return mask;
    }
    template<class Wallet>
    Reject leave(unsigned table,Key who,Wallet&& wallet) {
        if(table!=table_) return Reject::Table;
        const auto seat=seatOf(who);
        if(seat>=capacity || chairs_[seat].departed) return Reject::Seat;
        auto& c=chairs_[seat];
        if(phase_==Phase::Betting) {
            if(c.stake && !wallet(c.key,c.stake)) return Reject::Funds;
            c=Chair{};
        } else if(phase_==Phase::Playing || phase_==Phase::Settling) {
            c.departed=true;
            if(phase_==Phase::Playing && actor_==seat) chooseNext(wallet);
        } else {
            // Keep the public results until openNext, but don't retain a live seat.
            c.departed=true;
        }
        return Reject::None;
    }
    // Server-only. Timeout advances exactly one current seat's unfinished hands.
    template<class Wallet>
    Reject timeout(unsigned table,std::uint64_t round,std::uint64_t turn,Wallet&& wallet) {
        if(const auto reason=check(table,round);reason!=Reject::None) return reason;
        if(phase_!=Phase::Playing) return Reject::Phase;
        if(turn!=turn_ || actor_>=capacity) return Reject::Turn;
        auto& c=chairs_[actor_];c.active=c.count;chooseNext(wallet);
        return Reject::None;
    }
    // Server-only: at the away grace boundary stand only the current hand.
    template<class Wallet>
    Reject timeoutHand(unsigned table,std::uint64_t round,std::uint64_t turn,Wallet&& wallet) {
        if(const auto reason=check(table,round);reason!=Reject::None) return reason;
        if(phase_!=Phase::Playing) return Reject::Phase;
        if(turn!=turn_ || actor_>=capacity) return Reject::Turn;
        ++chairs_[actor_].active;
        chooseNext(wallet);
        return Reject::None;
    }
    template<class Wallet>
    bool retrySettlement(Wallet&& wallet) {
        if(phase_!=Phase::Settling) return false;
        bool all=true;
        for(auto& c:chairs_) {
            if(c.paid || !c.count) continue;
            if(c.credit && !wallet(c.key,c.credit)) {all=false;continue;}
            c.paid=true;
        }
        if(all) phase_=Phase::Result;
        return all;
    }
    bool openNext() {
        if(phase_!=Phase::Result || round_==std::numeric_limits<std::uint64_t>::max()) return false;
        for(auto& c:chairs_) {const auto k=c.departed?Key{}:c.key;c=Chair{};c.key=k;}
        ++round_;turn_=0;actor_=noSeat;dealer_=Hand{};phase_=Phase::Betting;
        return true;
    }
    View snapshot() const {
        View v{};v.table=table_;v.round=round_;v.turn=turn_;v.actor=actor_;v.phase=phase_;
        const bool reveal=phase_==Phase::Settling || phase_==Phase::Result;
        // Assign rather than just change size: unused public slots must not leak hidden cards.
        if(reveal) v.dealer=dealer_;
        else if(phase_==Phase::Playing) v.dealer.add(dealer_.cards[0]);
        for(unsigned i=0;i<capacity;++i) {
            const auto& c=chairs_[i];
            auto& o=v.seats[i];
            o.occupied=bool(c.key) && !c.departed;o.departed=c.departed;
            o.stake=c.stake;o.activeHand=c.active;o.handCount=c.count;o.hands=c.hands;
            o.net=reveal?c.net:0;
        }
        return v;
    }
private:
    struct Chair {
        Key key{};
        bool departed{},paid{};
        int stake{},count{},active{},credit{},net{};
        std::array<Hand,2> hands{};
    };
    unsigned table_{};
    std::uint64_t round_=1,turn_=0;
    Phase phase_=Phase::Betting;
    unsigned actor_=noSeat,next_=0;
    std::array<Chair,capacity> chairs_{};
    Hand dealer_{};
    Deck deck_{};
    Card draw() {return deck_.at(next_++);}
    unsigned seatOf(Key who) const {
        if(!who) return noSeat;
        for(unsigned i=0;i<capacity;++i) if(chairs_[i].key==who)return i;
        return noSeat;
    }
    Reject check(unsigned table,std::uint64_t round) const {
        if(table!=table_)return Reject::Table;
        if(round!=round_)return Reject::Round;
        return Reject::None;
    }
    template<class Wallet>
    void chooseNext(Wallet& wallet) {
        while(actor_<capacity) {
            auto& c=chairs_[actor_];
            if(c.departed)c.active=c.count;
            while(c.active<c.count && c.hands[c.active].score().value>=21)++c.active;
            if(c.active<c.count) {++turn_;return;}
            ++actor_;
        }
        finish(wallet);
    }
    template<class Wallet>
    void finish(Wallet& wallet,bool drawDealer=true) {
        actor_=noSeat;
        bool needsDealer=false;
        for(const auto& c:chairs_) for(int i=0;i<c.count;++i) {
            const auto& h=c.hands[i];
            needsDealer|=!h.natural()&&h.score().value<=21;
        }
        if(drawDealer&&needsDealer) while(dealer_.score().value<17)dealer_.add(draw());
        const auto dv=dealer_.score().value;
        for(auto& c:chairs_) for(int i=0;i<c.count;++i) {
            auto& h=c.hands[i];const auto pv=h.score().value;
            h.outcome=Outcome::Lost;
            if(pv<=21){
                if(h.natural()&&dealer_.natural())h.outcome=Outcome::Push;
                else if(h.natural())h.outcome=Outcome::Natural;
                else if(!dealer_.natural()&&(dv>21||pv>dv))h.outcome=Outcome::Won;
                else if(!dealer_.natural()&&pv==dv)h.outcome=Outcome::Push;
            }
            h.returned=h.outcome==Outcome::Natural?h.stake*5/2:h.outcome==Outcome::Won?h.stake*2:
                h.outcome==Outcome::Push?h.stake:0;
            c.credit+=h.returned;c.net+=h.returned-h.stake;
        }
        phase_=Phase::Settling;
        retrySettlement(wallet);
    }
};
}
