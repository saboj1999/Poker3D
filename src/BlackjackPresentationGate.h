#pragma once
#include "CasinoTableWire.h"
namespace Poker3D::BlackjackPresentation {
namespace CW=CasinoTableWire;
// Display-only projection. Never pass this to the host or replace the ledger.
inline bool revealing(const CW::State& s,bool cardsReady) {
    return s.key.game==CW::Game::Blackjack && !cardsReady &&
        (s.phase==CW::Phase::Playing || s.phase==CW::Phase::Resolved);
}
// Shared presentation gate for wallet HUD and every inventory stats surface.
 // A wallet packet may arrive before its result state, even while a bet is
 // still the last confirmed snapshot. Do not expose credits or rewards early.
inline bool hideWallet(const CW::State& s,bool cardsReady) {
    return s.key.game==CW::Game::Blackjack && bool(s.ownSeat) &&
        (s.ownStakes[0]||s.ownStakes[1]) && (s.phase!=CW::Phase::Resolved||!cardsReady);
}
inline CW::State display(CW::State s,bool cardsReady) {
    if(revealing(s,cardsReady)) {
        s.phase=CW::Phase::Playing;s.ms=0;s.turnSlot=CW::noTurn;s.turn=0;
        s.activeHand=CW::noActiveHand;s.legalMask=0;s.ownReturns={};
        s.dealerUp=0;s.revealedDealerTail={};s.blackjack={};
    }
    return s;
}
inline bool sameCards(const CW::State& a,const CW::State& b) {
    // Timer-only revisions must not restart or mask a completed reveal.
    return a.key==b.key && a.round==b.round && a.phase==b.phase &&
        a.dealerUp==b.dealerUp && a.revealedDealerTail==b.revealedDealerTail && a.blackjack==b.blackjack;
}
// Hold only a recipient-authorized terminal receipt until its visual is readable.
 // A skipped/next round or leaving the stool flushes that receipt, never the ledger.
class DeferredReceipt {
    std::optional<CW::State> pending_;
public:
    std::optional<CW::State> poll(const CW::State& raw,bool waiting) {
        std::optional<CW::State> out;
        if(pending_ && (pending_->key!=raw.key || pending_->recipient!=raw.recipient ||
            pending_->ownSeat.peerGeneration!=raw.ownSeat.peerGeneration))pending_.reset();
        if(pending_ && (pending_->round<raw.round || (pending_->round==raw.round && !waiting))) {
            out=pending_;pending_.reset();
        }
        if(waiting && raw.phase==CW::Phase::Resolved && (raw.ownStakes[0]||raw.ownStakes[1]) &&
            (!pending_ || raw.round>pending_->round || (raw.round==pending_->round && raw.revision>pending_->revision)))
            pending_=raw;
        return out;
    }
    void clear(){pending_.reset();}
};
// Each actual authenticated round/turn is announced once. Never chime for receipt revisions.
class TurnCue {
    CW::Serial generation_{},round_{},turn_{};
public:
    bool observe(const CW::State& s,bool visible) {
        if(!visible || !s.turn || !s.legalMask || !s.ms || s.turnSlot!=s.recipient)return false;
        if(s.ownSeat.peerGeneration==generation_ && s.round==round_ && s.turn==turn_)return false;
        generation_=s.ownSeat.peerGeneration;round_=s.round;turn_=s.turn;return true;
    }
    void clear(){*this={};}
};
}
