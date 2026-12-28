#pragma once
#include "InteractionBounds.h"
#include "CushionSeats.h"
#include "GrandStations.h"
#include <functional>
#include "SoloDuckImpact.h"
#include "PrizeSession.h"
#include "PrizeModelRegistry.h"
#include "CasinoDoorTravel.h"
#include "PokerWire.h"
#include "BallItemPolicy.h"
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
    struct ExteriorMotion {
        glm::vec3 position{},velocity{},rotation{};
        float restHeight{},elasticity{},damping{},remainder{};
        bool landed{};
    };
    struct Glide {
        glm::vec3 forward{},initialRotation{},last{};
        float age{},unmoved{};
        bool active=true;
    };
    struct Item {
        PrizeSession::WorldTransfer transfer;
        Caldera::Engine::CalderaObject visual;
        uint32_t body;
        SoloDuckImpact impact;
        std::optional<ExteriorMotion> exterior{};
        BallPickup::Motion motion{};
        std::optional<Glide> glide{};
        std::optional<CushionSeats::Seat> chair{};
    };
    enum class Pickup { Missing, BackpackFull, Applied };
private:
    Caldera::Engine::Engine& engine_;
    std::array<std::optional<Item>,capacity> items_{};
    std::function<uint32_t(std::string_view)> loadModel_;
    std::span<const InteractionBounds> pickupBoxes_;
    bool secureServiceFixtures_=false;

    static bool finite(glm::vec3 v) {
        return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
    }

    static constexpr glm::vec3 colliderHalf(std::string_view sku,bool modeled) {
        if(!modeled) return glm::vec3(half);
        if(sku=="squeaky-hammer") return {.084f,.1395f,.0434f};
        if(sku=="novelty-rubber-chicken") return {.1085f,.178f,.039f};
        if(sku=="novelty-paper-airplane") return {.130f,.0131f,.089f};
        return glm::vec3(half);
    }
    static void stageGlide(Item& item,glm::vec3 rotation,glm::vec3 center,glm::vec3 aim) {
        if(item.transfer.sku!="novelty-paper-airplane" || !item.visual.hasModel()) return;
        aim.y=0.f;
        if(glm::length(aim)<.12f) return;
        item.glide=Glide{glm::normalize(aim),rotation,center};
        if(!item.exterior) item.visual.setAngularVelocity({});
    }
    static glm::vec3 glideRotation(const Glide& g) {
        const float yaw=std::atan2(-g.forward.z,g.forward.x);
        const auto target=glm::vec3(0.f,g.initialRotation.y+std::remainder(yaw-g.initialRotation.y,6.2831853f),
            glm::mix(.06f,-.20f,std::clamp((g.age-.20f)/.47f,0.f,1.f)));
        return glm::mix(g.initialRotation,target,std::clamp(g.age/.12f,0.f,1.f));
    }
    static glm::vec3 glideVelocity(const Glide& g) {
        const float amount=std::clamp(g.age/.67f,0.f,1.f);
        return g.forward*glm::mix(3.6f,2.4f,amount)+glm::vec3(0.f,glm::mix(.32f,-.65f,amount),0.f);
    }
    void erase(std::optional<Item>& entry) {
        if(!entry) return;
        // destroy() detaches borrowed body but does not own its removeBody().
        entry->visual.destroy();
        if(entry->body!=INVALID_ID) engine_.removeBody(entry->body);
        entry.reset();
    }
    template<class Acquire> bool spawn(std::string_view sku,glm::vec3 hand,glm::vec3 forward,
                                       uint32_t mesh,bool shop,Acquire acquire,const glm::mat4* socket=nullptr,bool outdoor=false) {
        if(mesh==INVALID_ID||!finite(hand)||!finite(forward)) return false;
        auto free=std::find_if(items_.begin(),items_.end(),[](const auto& entry){return !entry;});
        if(free==items_.end()) return false;
        // Create first so failed capacity or visual/body attachment cannot
        // remove the owned item or its shortcut.
        const auto model=loadModel_ ? loadModel_(sku) : INVALID_ID;
        // The held mesh anchor is the grip pose minus the authored grip offset.
        const auto* spec=PrizeModels::find(sku);
        const auto palm=hand;
        glm::vec3 rotation{};
        if(socket) {
            // Caldera rebuilds Y-up transforms as Rx * Ry * Rz (not the
            // quaternion helper's yaw/pitch/roll order).
            const auto& m=*socket;
            const float cy=std::hypot(m[0][0],m[1][0]);
            rotation.y=std::atan2(m[2][0],cy);
            if(cy>.00001f) {
                rotation.x=std::atan2(-m[2][1],m[2][2]);
                rotation.z=std::atan2(-m[1][0],m[0][0]);
            } else {
                rotation.x=std::atan2(std::copysign(1.f,m[2][0])*m[0][1],m[1][1]);
            }
        }
        auto visual=model==INVALID_ID?engine_.addObject(mesh):engine_.addModel(model,hand);
        if(!visual.isRenderable()) {
            visual.destroy();visual=engine_.addObject(mesh);
            if(!visual.isRenderable()) {visual.destroy();return false;}
        }
        if(socket && spec && visual.hasModel()) hand=glm::vec3(*socket*glm::vec4(-spec->grip,1.f));
        if(outdoor) {
            const auto behavior=PrizeCatalog::toss(PrizeCatalog::kind(sku));
            const float floor=CasinoDoorTravel::outsideGround(hand);
            if(!std::isfinite(floor) || hand.y<=floor) {visual.destroy();return false;}
            visual.setPosition(hand);visual.setRotation(rotation);
            auto transfer=acquire();
            if(!transfer){visual.destroy();return false;}
            const auto kind=PrizeCatalog::kind(sku);
            const bool fitted=kind==PrizeKind::Hammer || kind==PrizeKind::Chicken || kind==PrizeKind::Airplane;
            const float extent=visual.hasModel() ? (behavior.radius>0.f?behavior.radius:(fitted?colliderHalf(sku,true).y:.015f)) : half;
            free->emplace(Item{*transfer,std::move(visual),INVALID_ID,SoloDuckImpact{hand},
                ExteriorMotion{hand,forward*behavior.speed+glm::vec3(0.f,behavior.lift,0.f),
                    rotation,extent,behavior.elasticity,behavior.damping}});
            if(socket && !shop) stageGlide(**free,rotation,hand,forward);
            return true;
        }
        const auto body=engine_.addBody(hand);
        if(body==INVALID_ID) { visual.destroy(); return false; }
        try {
            visual.setPosition(hand);
            visual.setPhysicsBody(body);
            if(visual.getPhysicsId()!=body && model!=INVALID_ID) {
                visual.destroy();visual=engine_.addObject(mesh);
                if(visual.isRenderable()) {
                    visual.setPosition(hand);visual.setPhysicsBody(body);
                    if(socket) {hand=palm;visual.setPosition(hand);}
                }
            }
            if(visual.getPhysicsId()!=body) {
                visual.destroy(); engine_.removeBody(body); return false;
            }
            if(socket) visual.setRotation(rotation);
            const auto behavior=PrizeCatalog::toss(PrizeCatalog::kind(sku));
            visual.setMass(behavior.mass);
            visual.setColliderHalfExtents(colliderHalf(sku,visual.hasModel()));
            if(behavior.radius>0.f && !engine_.setBodySphereCollider(body,behavior.radius)) {
                visual.destroy();engine_.removeBody(body);return false;
            }
            visual.setRestitution(behavior.elasticity);
            visual.setFriction(behavior.friction);
            visual.setDamping(behavior.damping);
            visual.setAngularDamping(.32f);
            visual.setVelocity(forward*(shop?1.22f:behavior.speed)+glm::vec3(0.f,shop?.65f:behavior.lift,0.f));
            visual.setAngularVelocity({2.7f,3.9f,1.7f});
            const auto transfer=acquire();
            if(!transfer) { visual.destroy(); engine_.removeBody(body); return false; }
            free->emplace(Item{*transfer,std::move(visual),body,SoloDuckImpact{hand}});
            if(socket && !shop) stageGlide(**free,rotation,hand,forward);
            return true;
        } catch(...) {
            visual.destroy();
            engine_.removeBody(body);
            throw;
        }
    }

public:
    explicit SoloWorldItems(Caldera::Engine::Engine& engine) : engine_(engine) {}
    SoloWorldItems(const SoloWorldItems&) = delete;
    SoloWorldItems& operator=(const SoloWorldItems&) = delete;

    const auto& items() const { return items_; }
    void setModelLookup(std::function<uint32_t(std::string_view)> lookup) {loadModel_=std::move(lookup);}
    void setPickupBoxes(std::span<const InteractionBounds> boxes) {pickupBoxes_=boxes;}
    void setSecureServiceFixtures(bool enabled) {secureServiceFixtures_=enabled;}
    void clear() {
        for(auto& entry:items_) erase(entry);
    }

    bool throwHeld(PrizeSession& inventory,PrizeSession::PlayerId player,
                   glm::vec3 hand,glm::vec3 forward,float width,float depth,uint32_t mesh) {
        if(mesh==INVALID_ID || !inventory.held(player) || !finite(hand) ||
           !finite(forward) || glm::dot(forward,forward)<.01f || width<=half || depth<=half)
            return false;
        forward=glm::normalize(forward);
        hand+=forward*.24f;
        hand.x=std::clamp(hand.x,-width+half,width-half);
        hand.z=std::clamp(hand.z,-depth+half,depth-half);
        hand.y=std::clamp(hand.y,half,2.9f);
        return spawn(inventory.held(player)->sku,hand,forward,mesh,false,[&]{return inventory.releaseHeld(player);});
    }
    bool throwFromGrip(PrizeSession& inventory,PrizeSession::PlayerId player,
                       const glm::mat4& grip,glm::vec3 forward,float width,float depth,uint32_t mesh,
                       Net::PoseScene scene=Net::PoseScene::Legacy) {
        const auto hand=glm::vec3(grip[3]);
        const bool outdoor=scene==Net::PoseScene::Exterior;
        if(mesh==INVALID_ID || !inventory.held(player) || !finite(hand) ||
           !finite(forward) || glm::dot(forward,forward)<.01f ||
           (outdoor ? !PrizeCatalog::outdoorToy(PrizeCatalog::kind(inventory.held(player)->sku)) :
             std::abs(hand.x)>width || std::abs(hand.z)>depth || hand.y<half)) return false;
        return spawn(inventory.held(player)->sku,hand,glm::normalize(forward),mesh,false,
            [&]{return inventory.releaseHeld(player);},&grip,outdoor);
    }
    bool seatCushion(PrizeSession& inventory,PrizeSession::PlayerId player,const CushionSeats::Seat& seat,
                     glm::vec3 feet,uint32_t mesh) {
        const auto* held=inventory.held(player);
        if(!held || !PrizeCatalog::isCushion(PrizeCatalog::kind(held->sku)) || seat.occupied || !CushionSeats::reachable(seat,feet)) return false;
        for(const auto& e:items_) if(e && e->chair && e->chair->key==seat.key) return false;
        auto free=std::find_if(items_.begin(),items_.end(),[](const auto& e){return !e;});
        if(free==items_.end()) return false;
        const auto model=loadModel_ ? loadModel_(held->sku) : INVALID_ID;
        if(model==INVALID_ID && mesh==INVALID_ID) return false;
        const auto at=seat.top+glm::vec3(0,.004f,0);
        auto visual=model==INVALID_ID?engine_.addObject(mesh):engine_.addModel(model,at);
        if(!visual.isRenderable()) {visual.destroy();return false;}
        visual.setPosition(at);
        auto transfer=inventory.releaseHeld(player);
        if(!transfer){visual.destroy();return false;}
        free->emplace(Item{*transfer,std::move(visual),INVALID_ID,SoloDuckImpact{at}});
        (*free)->chair=seat;
        return true;
    }
    template<class Cue> bool observeCushion(CushionSeats::Key key,bool occupied,Cue emit) {
        for(auto& e:items_) if(e && e->chair && e->chair->key==key) {
            if(e->chair->occupied==occupied) return false;
            const bool start=occupied;
            e->chair->occupied=occupied;
            if(start) emit(e->transfer,e->chair->top);
            return true;
        }
        return false;
    }
    void advanceNativeGlides(float dt) {
        dt=std::clamp(dt,0.f,.075f);
        for(auto& item:items_) if(item && !item->exterior && item->glide && item->glide->active) {
            auto& g=*item->glide;
            const auto p=engine_.getBodyPosition(item->body);
            if(!p || !finite(*p)) {g.active=false;continue;}
            const auto d=*p-g.last;
            g.last=*p;
            g.age+=dt;
            if(glm::dot(d,g.forward)>.008f) g.unmoved=0.f;
            else g.unmoved+=dt;
            if(g.age>.67f || (g.age>.16f && g.unmoved>.10f)) {g.active=false;continue;}
            item->visual.setVelocity(glideVelocity(g));
            item->visual.setRotation(glideRotation(g));
        }
    }
    void advanceExterior(float dt) {
        constexpr float step=1.f/120.f;
        for(auto& entry:items_) if(entry && entry->exterior) {
            auto& a=*entry->exterior;
            if(a.landed) continue;
            a.remainder+=std::clamp(dt,0.f,.10f);
            while(a.remainder>=step) {
                a.remainder-=step;
                const bool gliding=entry->glide && entry->glide->active;
                if(gliding) {
                    auto& g=*entry->glide;g.age+=step;
                    if(g.age>=.67f) g.active=false;
                    else {a.velocity=glideVelocity(g);a.rotation=glideRotation(g);}
                }
                a.velocity.y-=9.81f*step;
                const auto axis=[&](int dim) {
                    auto next=a.position;
                    next[dim]+=a.velocity[dim]*step;
                    const float floor=CasinoDoorTravel::outsideGround(next);
                    if(std::isfinite(floor) && floor<a.position.y+.04f) a.position[dim]=next[dim];
                    else {
                        a.velocity[dim]*=-a.elasticity*.65f;
                        if(gliding && std::abs(a.velocity[dim])>.0001f) entry->glide->active=false;
                    }
                };
                axis(0);axis(2);
                a.position.y+=a.velocity.y*step;
                const float floor=CasinoDoorTravel::outsideGround(a.position)+a.restHeight;
                if(a.position.y<=floor) {
                    a.position.y=floor;
                    if(gliding) entry->glide->active=false;
                    if(entry->transfer.sku=="bouncy-ball-large") entry->motion.impact(-a.velocity.y);
                    if(a.velocity.y<-.52f) a.velocity.y=-a.velocity.y*a.elasticity;
                    else a.velocity.y=0.f;
                    const float roll=entry->transfer.sku=="bouncy-ball-large"?.969f:.94f;
                    a.velocity.x*=roll;a.velocity.z*=roll;
                    if(a.velocity.y==0.f && glm::length(glm::vec2(a.velocity.x,a.velocity.z))<.08f) {
                        a.landed=true;a.velocity={};a.remainder=0.f;
                        if(PrizeCatalog::toss(PrizeCatalog::kind(entry->transfer.sku)).radius<=0.f)
                            a.rotation={0.f,a.rotation.y,0.f};
                    }
                }
                a.velocity*=glm::max(0.f,1.f-a.damping*step);
                if(!a.landed && !gliding && !entry->glide) a.rotation+=glm::vec3(2.7f,3.9f,1.7f)*step*glm::min(1.f,glm::length(a.velocity));
            }
            entry->visual.setPosition(a.position);entry->visual.setRotation(a.rotation);
        }
    }
    void observeBallMotion(float dt) {
        for(unsigned i=0;i<items_.size();++i) if(auto& e=items_[i];e && BallPickup::ball(PrizeCatalog::kind(e->transfer.sku))) {
            if(e->exterior) {
                e->motion.cooldown=std::max(0.f,e->motion.cooldown-dt);
                e->motion.inFlight=std::abs(e->exterior->velocity.y)>.31f;
            } else if(auto sample=bounds(i)) e->motion.observe(sample->center.y,dt);
        }
    }
    template<class Report> void takeLargeBallLandings(Report report) {
        for(unsigned i=0;i<items_.size();++i) if(auto& e=items_[i];e && e->transfer.sku=="bouncy-ball-large" && e->motion.strength>0.f) {
            if(const auto b=bounds(i)) report(e->transfer,b->center,e->motion.strength,bool(e->exterior));
            e->motion.strength=0.f;
        }
    }
    bool pickupVisible(unsigned index,glm::vec3 eye,Net::PoseScene scene) const {
        const auto b=bounds(index);
        if(!b) return false;
        if(secureServiceFixtures_&&scene!=Net::PoseScene::Exterior&&ServiceQueues::blocksReach(eye,b->center))return false;
        const auto kind=PrizeCatalog::kind(items_[index]->transfer.sku);
        return !BallPickup::ball(kind) || (glm::distance(b->center,eye)<=BallPickup::reach(kind,items_[index]->motion.inFlight) &&
                BallPickup::clear(eye,b->center,scene,pickupBoxes_));
    }
    bool dropPurchased(PrizeSession::WorldTransfer transfer,glm::vec3 booth,uint32_t mesh) {
        const auto pad=GrandStations::prizeDropPad(booth);
        if(!transfer.id || !transfer.boothDrop() || !pad) return false;
        return spawn(transfer.sku,pad->mouth,pad->direction,mesh,true,
            [&]{return std::optional{transfer};});
    }

    template<class OnStrike>
    void stepSoloDuckImpacts(const std::array<SoloDuckImpact::AvatarTarget,4>& targets, OnStrike&& onStrike) {
        for(auto& entry:items_) {
            if(!entry || entry->exterior || entry->transfer.boothDrop() || entry->transfer.sku!="rubber-duck") continue;
            const auto center=engine_.getBodyPosition(entry->body);
            if(center && finite(*center)) entry->impact.step(*center,half,targets,onStrike);
        }
    }

    std::optional<InteractionBounds> bounds(std::size_t index) const {
        if(index>=items_.size() || !items_[index]) return {};
        const auto extent=BallPickup::extent(PrizeCatalog::kind(items_[index]->transfer.sku),items_[index]->motion.inFlight);
        if(const auto& chair=items_[index]->chair) return InteractionBounds{chair->top+glm::vec3(0,.004f,0),glm::vec3(.13f,.055f,.13f)};
        if(const auto& exterior=items_[index]->exterior) return InteractionBounds{exterior->position,extent};
        const auto pos=engine_.getBodyPosition(items_[index]->body);
        if(!pos || !finite(*pos)) return {};
        return InteractionBounds{*pos,extent};
    }

    std::optional<glm::vec3> grenadePosition(PrizeSession::InstanceId id) const {
        for(std::size_t i=0;i<items_.size();++i)
            if(items_[i] && items_[i]->transfer.id==id && !items_[i]->transfer.boothDrop() && items_[i]->transfer.sku=="grenade")
                if(const auto at=bounds(i)) return at->center;
        return {};
    }
    void removeGrenade(PrizeSession::InstanceId id) {
        for(auto& e:items_) if(e && e->transfer.id==id && !e->transfer.boothDrop() && e->transfer.sku=="grenade") {
            erase(e);return;
        }
    }
    void purgeUntrackedGrenade(const auto& keep) {
        for(auto& e:items_) if(e && !e->transfer.boothDrop() && e->transfer.sku=="grenade" && !keep(e->transfer.id)) erase(e);
    }

    std::optional<std::size_t> aim(glm::vec3 eye,glm::vec3 forward,glm::vec3 player,
                                   Net::PoseScene scene=Net::PoseScene::Legacy) const {
        if(!finite(eye)||!finite(forward)||!finite(player)||glm::dot(forward,forward)<.01f) return {};
        forward=glm::normalize(forward);
        std::optional<std::size_t> closest;
        float front=4.5f;
        for(std::size_t i=0;i<items_.size();++i) if(const auto volume=bounds(i)) {
            if(items_[i]->chair && items_[i]->chair->occupied) continue;
            if(bool(items_[i]->exterior)!=(scene==Net::PoseScene::Exterior)) continue;
            const auto kind=PrizeCatalog::kind(items_[i]->transfer.sku);
            if((items_[i]->transfer.sku=="grenade" && !items_[i]->transfer.boothDrop()) ||
               glm::distance(volume->center,player)>BallPickup::reach(kind,items_[i]->motion.inFlight) ||
               (secureServiceFixtures_&&scene!=Net::PoseScene::Exterior&&
                (ServiceQueues::blocksReach(eye,volume->center)||ServiceQueues::blocksReach(player,volume->center))) ||
               (BallPickup::ball(kind) && !BallPickup::clear(eye,volume->center,scene,pickupBoxes_))) continue;
            if(const auto hit=volume->hit(eye,forward,front); hit && *hit<front) {
                closest=i; front=*hit;
            }
        }
        return closest;
    }

    Pickup pickup(std::size_t index,PrizeSession& inventory,PrizeSession::PlayerId player) {
        if(index>=items_.size()||!items_[index]||(items_[index]->transfer.sku=="grenade" && !items_[index]->transfer.boothDrop())) return Pickup::Missing;
        if(items_[index]->chair && items_[index]->chair->occupied) return Pickup::Missing;
        if(!inventory.receiveWorld(player,items_[index]->transfer)) return Pickup::BackpackFull;
        erase(items_[index]);
        return Pickup::Applied;
    }
};
}
