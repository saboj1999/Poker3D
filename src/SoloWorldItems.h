#pragma once
#include "InteractionBounds.h"
#include <functional>
#include "SoloDuckImpact.h"
#include "PrizeSession.h"
#include <Caldera/Engine/Engine.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace Poker3D {
// The room owns each thrown instance and its SDK dynamic body. The Engine
// updates the attached cube's render transform; never overwrite it per frame.
class SoloWorldItems {
public:
    static constexpr float half=.073f;
    static constexpr std::size_t capacity=20;
    struct Item {
        PrizeSession::WorldTransfer transfer;
        Caldera::Engine::CalderaObject visual;
        uint32_t body;
        SoloDuckImpact impact;
    };
    enum class Pickup { Missing, BackpackFull, Applied };
private:
    Caldera::Engine::Engine& engine_;
    std::array<std::optional<Item>,capacity> items_{};
    std::function<uint32_t(std::string_view)> loadModel_;

    static bool finite(glm::vec3 v) {
        return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
    }

    void erase(std::optional<Item>& entry) {
        if(!entry) return;
        // destroy() detaches borrowed body but does not own its removeBody().
        entry->visual.destroy();
        engine_.removeBody(entry->body);
        entry.reset();
    }
public:
    explicit SoloWorldItems(Caldera::Engine::Engine& engine) : engine_(engine) {}
    SoloWorldItems(const SoloWorldItems&) = delete;
    SoloWorldItems& operator=(const SoloWorldItems&) = delete;

    const auto& items() const { return items_; }
    void setModelLookup(std::function<uint32_t(std::string_view)> lookup) {loadModel_=std::move(lookup);}
    void clear() {
        for(auto& entry:items_) erase(entry);
    }

    bool throwHeld(PrizeSession& inventory,PrizeSession::PlayerId player,
                   glm::vec3 hand,glm::vec3 forward,float width,float depth,uint32_t mesh) {
        if(mesh==INVALID_ID || !inventory.held(player) || !finite(hand) ||
           !finite(forward) || glm::dot(forward,forward)<.01f || width<=half || depth<=half)
            return false;
        auto free=std::find_if(items_.begin(),items_.end(),[](const auto& entry){return !entry;});
        if(free==items_.end()) return false;
        forward=glm::normalize(forward);
        hand+=forward*.24f;
        hand.x=std::clamp(hand.x,-width+half,width-half);
        hand.z=std::clamp(hand.z,-depth+half,depth-half);
        hand.y=std::clamp(hand.y,half,2.9f);

        // Create first so failed capacity or visual/body attachment cannot
        // remove the owned item or its shortcut.
        const auto model=loadModel_ ? loadModel_(inventory.held(player)->sku) : INVALID_ID;
        auto visual=model==INVALID_ID?engine_.addObject(mesh):engine_.addModel(model,hand);
        if(!visual.isRenderable()) {
            visual.destroy();visual=engine_.addObject(mesh);
            if(!visual.isRenderable()) {visual.destroy();return false;}
        }
        const auto body=engine_.addBody(hand);
        if(body==INVALID_ID) { visual.destroy(); return false; }
        try {
            visual.setPosition(hand);
            visual.setPhysicsBody(body);
            if(visual.getPhysicsId()!=body && model!=INVALID_ID) {
                visual.destroy();visual=engine_.addObject(mesh);
                if(visual.isRenderable()) {visual.setPosition(hand);visual.setPhysicsBody(body);}
            }
            if(visual.getPhysicsId()!=body) {
                visual.destroy(); engine_.removeBody(body); return false;
            }
            visual.setMass(.16f);
            const auto behavior=PrizeCatalog::toss(PrizeCatalog::kind(inventory.held(player)->sku));
            visual.setColliderHalfExtents(glm::vec3(half));
            if(behavior.radius>0.f && !engine_.setBodySphereCollider(body,behavior.radius)) {
                visual.destroy();engine_.removeBody(body);return false;
            }
            visual.setRestitution(behavior.elasticity);
            visual.setFriction(.55f);
            visual.setDamping(behavior.damping);
            visual.setAngularDamping(.32f);
            visual.setVelocity(forward*behavior.speed+glm::vec3(0.f,behavior.lift,0.f));
            visual.setAngularVelocity({2.7f,3.9f,1.7f});
            const auto transfer=inventory.releaseHeld(player);
            if(!transfer) { visual.destroy(); engine_.removeBody(body); return false; }
            free->emplace(Item{*transfer,std::move(visual),body,SoloDuckImpact{hand}});
            return true;
        } catch(...) {
            visual.destroy();
            engine_.removeBody(body);
            throw;
        }
    }

    template<class OnStrike>
    void stepSoloDuckImpacts(const std::array<SoloDuckImpact::AvatarTarget,4>& targets, OnStrike&& onStrike) {
        for(auto& entry:items_) {
            if(!entry || entry->transfer.sku!="rubber-duck") continue;
            const auto center=engine_.getBodyPosition(entry->body);
            if(center && finite(*center)) entry->impact.step(*center,half,targets,onStrike);
        }
    }

    std::optional<InteractionBounds> bounds(std::size_t index) const {
        if(index>=items_.size() || !items_[index]) return {};
        const auto pos=engine_.getBodyPosition(items_[index]->body);
        if(!pos || !finite(*pos)) return {};
        return InteractionBounds{*pos,looseItemHalf};
    }

    std::optional<glm::vec3> grenadePosition(PrizeSession::InstanceId id) const {
        for(std::size_t i=0;i<items_.size();++i)
            if(items_[i] && items_[i]->transfer.id==id && items_[i]->transfer.sku=="grenade")
                if(const auto at=bounds(i)) return at->center;
        return {};
    }
    void removeGrenade(PrizeSession::InstanceId id) {
        for(auto& e:items_) if(e && e->transfer.id==id && e->transfer.sku=="grenade") {
            erase(e);return;
        }
    }
    void purgeUntrackedGrenade(const auto& keep) {
        for(auto& e:items_) if(e && e->transfer.sku=="grenade" && !keep(e->transfer.id)) erase(e);
    }

    std::optional<std::size_t> aim(glm::vec3 eye,glm::vec3 forward,glm::vec3 player) const {
        if(!finite(eye)||!finite(forward)||!finite(player)||glm::dot(forward,forward)<.01f) return {};
        forward=glm::normalize(forward);
        std::optional<std::size_t> closest;
        float front=4.5f;
        for(std::size_t i=0;i<items_.size();++i) if(const auto volume=bounds(i)) {
            if(items_[i]->transfer.sku=="grenade" || glm::distance(volume->center,player)>1.90f) continue;
            if(const auto hit=volume->hit(eye,forward,front); hit && *hit<front) {
                closest=i; front=*hit;
            }
        }
        return closest;
    }

    Pickup pickup(std::size_t index,PrizeSession& inventory,PrizeSession::PlayerId player) {
        if(index>=items_.size()||!items_[index]||items_[index]->transfer.sku=="grenade") return Pickup::Missing;
        if(!inventory.receiveWorld(player,items_[index]->transfer)) return Pickup::BackpackFull;
        erase(items_[index]);
        return Pickup::Applied;
    }
};
}
