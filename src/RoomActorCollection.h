#pragma once
#include "ActorWorldRegistry.h"
#include "PokerWire.h"

namespace Poker3D::RoomActors {
// Generic room state catalog plus existing virtual pose. A legacy peer
// slot is an optional presentation/compatibility mapping, not identity.
// The collection never chooses recipients or calculates item outcomes.
struct Entry {
    ActorWorld::Snapshot actor;
    Net::Pose pose;
    std::optional<unsigned> legacyPeer;
};
class Collection {
    ActorWorld::Registry registry_;
    std::array<std::optional<Entry>,16> entries_{};
public:
    bool add(Entry e){
        using namespace ActorHealth;
        if(!valid({e.actor.address,1,100.f})||
           (e.actor.address.domain!=Domain::RoomHuman&&e.actor.address.domain!=Domain::RoomPatron)||
           (e.pose.active&&!Net::valid(e.pose))||
           !std::isfinite(e.pose.x)||!std::isfinite(e.pose.y)||!std::isfinite(e.pose.z)||
           glm::distance(e.actor.feet,glm::vec3(e.pose.x,e.pose.y,e.pose.z))>.001f||
           (e.actor.alive&&!e.pose.active)||
           (e.legacyPeer&&(e.actor.address.domain!=Domain::RoomHuman||*e.legacyPeer>=Net::capacity)))return false;
        if(e.legacyPeer&&legacy(*e.legacyPeer))return false;
        if(!registry_.add(e.actor))return false;
        for(auto& cell:entries_)if(!cell){cell=std::move(e);return true;}
        return false;
    }
    const auto& entries()const{return entries_;}
    const Entry* legacy(unsigned slot)const{
        for(const auto& e:entries_)if(e&&e->legacyPeer==slot)return &*e;
        return nullptr;
    }
    const Entry* find(ActorHealth::Address address)const{
        for(const auto& e:entries_)if(e&&e->actor.address.domain==address.domain&&
            e->actor.address.id==address.id&&e->actor.address.generation==address.generation)return &*e;
        return nullptr;
    }
    template<class Receive> ActorHealth::Result route(const ActorHealth::Event& event,Receive&& receive){
        return registry_.route(event,[&](const ActorHealth::Event& accepted){
            const auto result=receive(accepted);
            for(auto& e:entries_)if(e&&e->actor.address.domain==accepted.actor.domain&&
                e->actor.address.id==accepted.actor.id&&e->actor.address.generation==accepted.actor.generation){
                if(result!=ActorHealth::Result::Rejected)e->actor.lastHealthRevision=accepted.revision;
                if(result==ActorHealth::Result::Died){e->actor.alive=false;e->actor.collider.reset();}
                break;
            }
            return result;
        });
    }
};
}
