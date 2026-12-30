#pragma once
#include "ActorHealth.h"
#include "PlayerColliderDebug.h"
#include <array>
#include <optional>

namespace Poker3D::ActorWorld {
// A frame-local registry of fictional game actor state. The existing walk
// controller still owns collision and the life authority owns state changes.
// No ray targeting, physics impulse or item-specific calculations belong here.
enum class Authority { LocalRoom, ReadOnlyReplica };
enum class Scene { Practice, Interior, Exterior };
struct Snapshot {
    ActorHealth::Address address{};
    std::uint64_t inventoryOwner{},lastHealthRevision{};
    Authority authority{Authority::LocalRoom};
    Scene scene{Scene::Practice};
    glm::vec3 feet{};
    std::optional<PlayerColliderDebug::Bounds> collider;
    bool alive{};
};
class Registry {
    std::array<std::optional<Snapshot>,16> actors_{};
public:
    void clear(){actors_={};}
    const auto& snapshots()const{return actors_;}
    bool add(Snapshot actor){
        if(!actor.address.id||!actor.address.generation||!actor.inventoryOwner||
           !std::isfinite(actor.feet.x)||!std::isfinite(actor.feet.y)||!std::isfinite(actor.feet.z))return false;
        for(const auto& current:actors_)if(current && current->address.domain==actor.address.domain &&
                                            current->address.id==actor.address.id)return false;
        if(!actor.alive)actor.collider.reset();
        for(auto& cell:actors_)if(!cell){cell=std::move(actor);return true;}
        return false;
    }
    const Snapshot* find(ActorHealth::Address address)const {
        for(const auto& actor:actors_)if(actor && actor->address.domain==address.domain &&
            actor->address.id==address.id && actor->address.generation==address.generation)return &*actor;
        return nullptr;
    }
    template<class Receive>
    ActorHealth::Result route(const ActorHealth::Event& event,Receive&& receive) {
        using namespace ActorHealth;
        if(!valid(event))return Result::Rejected;
        for(auto& actor:actors_)if(actor && actor->address.domain==event.actor.domain &&
            actor->address.id==event.actor.id && actor->address.generation==event.actor.generation) {
            if(actor->authority!=Authority::LocalRoom || !actor->alive ||
               event.revision<=actor->lastHealthRevision)return Result::Rejected;
            const auto result=receive(event);
            if(result!=Result::Rejected)actor->lastHealthRevision=event.revision;
            if(result==Result::Died){actor->alive=false;actor->collider.reset();}
            return result;
        }
        return Result::Rejected;
    }
};
}
