#pragma once
// Adapter prototype against exact unchanged release60eabe8 pinball headers.
// Include by host/local authority code only; never a network replica handler.
#include "ArcadeHighScores.h"
#include "PinballNativeEvents.h"
#include "PinballNativeOnline.h"
#include <array>
namespace Poker3D::ArcadeHighScores {
namespace PN=Poker3D::PinballNativeEvents;
namespace PO=Poker3D::PinballNativeOnline;
namespace PR=Poker3D::PinballRoom;
inline constexpr uint16_t midnightRelease60Rules=2;
static_assert(PinballMidnight::scoreCap==999999999u && PR::maxScore==2999999997u);
static_assert(PR::cabinetCount==4 && PR::balls==3);
// One observer per actual solo Session, lifetime same as cabinet Session.
// Walking away pauses existing solo Session; never starts a new result.
// A new rules version after #61 geometry/physical scoring changes is explicit.
class SoloPinballHighScores {
    HostStore& store_;
    std::string owner_;
    uint16_t rules_;
    std::optional<uint64_t> observedReset_;
    std::string run_;
public:
    SoloPinballHighScores(HostStore& store,std::string owner,uint16_t rules=midnightRelease60Rules)
        :store_(store),owner_(std::move(owner)),rules_(rules){}
    std::optional<Receipt> observe(const PN::Session& session,uint64_t utcNow) {
        const auto& v=session.view();
        const bool fresh=v.phase==PinballMidnight::Phase::Ready&&v.ballNumber==1&&v.score==0;
        if(fresh&&session.commands().active&&(!observedReset_||*observedReset_!=v.visualReset)) {
            // Do not discard a pending successful write on a reset. UI must
            // block restart until the GameOver observation succeeds or operator
            // explicitly chooses to abandon after reporting an I/O error.
            if(!run_.empty())throw StoreError(Error::Invalid,"pending previous game must finalize before restart");
            run_=store_.begin({Variant::MidnightExpress,rules_,Mode::Solo},owner_);
            observedReset_=v.visualReset;
        }
        if(v.phase==PinballMidnight::Phase::GameOver&&v.ballNumber==PinballMidnight::ballsPerGame&&!run_.empty()) {
            auto r=store_.complete(run_,owner_,v.score,utcNow);run_.clear();return r;
        }
        return {};
    }
    void discardIncomplete(){if(!run_.empty())store_.abandon(run_,owner_);run_.clear();}
};
// One per cabinet Authority, created when the authoritative room starts, NOT
// per seat/connection. Owner strings come from the authenticated transport and
// are frozen when the first room state becomes Playing. A replacement seat
// cannot inherit a finished board or score. Finalized scores survive departure.
class OnlinePinballHighScores {
    HostStore& store_;
    uint16_t rules_;
    uint64_t session_{};
    struct Player {std::string owner,run; bool processed{};};
    std::array<Player,PR::seats> players_;
public:
    OnlinePinballHighScores(HostStore& store,uint16_t rules=midnightRelease60Rules)
        :store_(store),rules_(rules){}
    std::vector<Receipt> observe(const PO::Authority& authority,
                                const std::array<std::string,PR::seats>& authenticatedOwners,uint64_t utcNow) {
        const auto& r=authority.state();std::vector<Receipt> result;
        if(!r.session)return result;
        if(r.session!=session_) {
            // Only register actual fresh room states, never retroactively
            // register a stale Complete state after reconnect.
            if(r.phase!=PR::Phase::Playing)return result;
            for(auto& p:players_)if(!p.run.empty()) {
                throw StoreError(Error::Invalid,"previous room must finalize or explicitly abandon before reuse");
            }
            players_={};session_=r.session;
            for(unsigned i=0;i<PR::seats;++i) {
                if(PR::maskContains(r.participants,i)&&ownerId(authenticatedOwners[i])&&r.finished[i]==0)
                    players_[i].owner=authenticatedOwners[i];
            }
        }
        // Registration retries after transient disk/lock failure; owner frozen.
        for(unsigned i=0;i<PR::seats;++i) {
            auto& p=players_[i];
            if(p.owner.empty()||p.processed)continue;
            if(p.run.empty()&&r.phase==PR::Phase::Playing&&r.finished[i]==0&&
                PR::maskContains(r.present,i)&&authenticatedOwners[i]==p.owner)
                p.run=store_.begin({Variant::MidnightExpress,rules_,Mode::Host},p.owner);
            // If the room still considers this seat present but its
            // authenticated identity changed before completing all balls,
            // refuse the mixed result. A normal completed departure retains
            // eligibility; score already earned cannot be taken by the new seat.
            if(r.finished[i]<PR::balls && PR::maskContains(r.present,i) &&
                authenticatedOwners[i]!=p.owner) {
                if(!p.run.empty()){store_.abandon(p.run,p.owner);p.run.clear();}
                p.processed=true;continue;
            }
            if(r.phase==PR::Phase::Complete) {
                if(!p.run.empty()) {
                    if(r.finished[i]==PR::balls)
                        result.push_back(store_.complete(p.run,p.owner,r.scores[i],utcNow));
                    else store_.abandon(p.run,p.owner); // partial/disconnect never qualifies
                    p.run.clear();
                }
                p.processed=true;
            }
        }
        return result;
    }
    // Called only after host shutdown when no authoritative game remains.
    void discardIncomplete(){for(auto& p:players_)if(!p.run.empty()){store_.abandon(p.run,p.owner);p.run.clear();} players_={};session_=0;}
};
}
