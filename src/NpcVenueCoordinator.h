#pragma once
#include "CasinoTableRoom.h"
#include "NpcActivities.h"

namespace Poker3D::NpcVenue {
// Host-local activity adapter; does not encode poses, escrow, player wire
// requests or decide game actions. One actor can plan any registered venue,
// but actual authority admission obtains the single account lease.
class Coordinator {
    Phase2::RoomPokerTables& room_;
    CasinoRoom::Host& baccarat_;
    MixedPoker::Identity who_;
    Baccarat::NpcOwner bacOwner_{};
    NpcActivities::Actor actor_{};
    NpcActivities::Registry activities_;
    std::optional<NpcActivities::Ticket> current_;
public:
    static constexpr NpcActivities::ActivityId poker=1,baccarat=2;
    using Clear=std::function<bool(glm::vec3)>;
    using CardAdmission=std::function<bool(glm::vec3,unsigned)>;
    Coordinator(Phase2::RoomPokerTables& room,CasinoRoom::Host& bac,MixedPoker::Identity who)
        :room_(room),baccarat_(bac),who_(who),bacOwner_{who.id,who.generation},
         actor_{NpcActivities::ActorKind::Patron,(std::uint64_t(who.id)<<32)|who.generation}{}
    bool configure(PokerTableLayout layout,unsigned pokerStool,glm::vec3 pokerApproach,
                   unsigned bacChair,glm::vec3 bacApproach,Clear clear,
                   CardAdmission bacAdmission,std::function<CasinoRoom::Time()> clock){
        if(!room_.mixedNpcLive(who_)||!clear||!bacAdmission||!clock||pokerStool>=4||bacChair>=4||
           !clear(pokerApproach)||!clear(bacApproach)||!layout.acceptsClaim(pokerStool,pokerApproach)||
           !bacAdmission(bacApproach,bacChair)||!baccarat_.registeredBaccaratBalance(bacOwner_))return false;
        const auto eligible=[this](auto actor){return actor==actor_&&room_.mixedNpcLive(who_);};
        auto pOffer=[this,pokerStool,pokerApproach,clear](auto)->std::optional<NpcActivities::Offer>{
            if(!clear(pokerApproach)||room_.npcWallets().balance({who_.id,who_.generation}).value_or(0)<20||!room_.permitsMixedNpcSeat(who_,int(pokerStool)))return {};
            return NpcActivities::Offer{pokerApproach};
        };
        auto pArrival=[layout,pokerStool,clear](auto,glm::vec3 feet){
            return clear(feet)&&layout.acceptsClaim(pokerStool,feet);
        };
        if(!activities_.add({poker,true,pOffer,eligible,pArrival,
            [this,pokerStool,pArrival](auto actor,glm::vec3 feet){
                return pArrival(actor,feet)&&room_.claimMixedNpc(who_,int(pokerStool),feet);}, {}}))return false;
        auto bOffer=[this,bacChair,bacApproach,clear](auto)->std::optional<NpcActivities::Offer>{
            if(!clear(bacApproach)||baccarat_.registeredBaccaratBalance(bacOwner_).value_or(0)<20||!baccarat_.canClaimRegisteredBaccarat(bacOwner_,bacChair))return {};
            return NpcActivities::Offer{bacApproach};
        };
        auto bArrival=[bacChair,clear,bacAdmission](auto,glm::vec3 feet){
            return clear(feet)&&bacAdmission(feet,bacChair);
        };
        return activities_.add({baccarat,true,bOffer,eligible,bArrival,
            [this,bacChair,bArrival,clock](auto actor,glm::vec3 feet){
                return baccarat_.claimRegisteredBaccarat(bacOwner_,bacChair,clock(),bArrival(actor,feet));}, {}});
    }
    std::optional<NpcActivities::Start> begin(std::span<const NpcActivities::ActivityId> venues,
            std::size_t preference,glm::vec3 feet,const NpcActivities::Navigate& nav){
        if(current_&&activities_.contains(*current_))return {};
        auto started=activities_.select(actor_,venues,preference,feet,nav);
        if(started)current_=started->ticket;
        return started;
    }
    NpcActivities::Result arrive(NpcActivities::Ticket ticket,glm::vec3 actualFeet){
        if(!current_||*current_!=ticket)return NpcActivities::Result::Stale;
        return activities_.arrive(ticket,actor_,actualFeet);
    }
    // Do not discard a domain lease when a patron's action changes its
    // schedule. Before arrival cancellation is cheap; after admission only
    // successful actual stand (including settlement checks) concludes it.
    bool finish(NpcActivities::Ticket ticket){
        if(!current_||*current_!=ticket||!activities_.committed(ticket))return false;
        const bool released=ticket.activity==poker?room_.standMixedNpc(who_):
                            ticket.activity==baccarat&&baccarat_.standBaccaratPatron(bacOwner_);
        if(!released)return false;
        if(!activities_.complete(ticket,actor_))return false;
        current_.reset();return true;
    }
    bool interrupt(NpcActivities::Ticket ticket){
        if(!current_||*current_!=ticket)return false;
        if(activities_.committed(ticket))return finish(ticket);
        if(!activities_.cancel(ticket,actor_))return false;
        current_.reset();return true;
    }
    void tick(float dt){activities_.tick(dt);if(current_&&!activities_.contains(*current_))current_.reset();}
};
}
