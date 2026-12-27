#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace Poker3D {
class PartyToys {
public:
    using Tick=std::uint64_t;
    static constexpr Tick armMin=350,cookTime=1300;
    struct Target {glm::vec3 center{}; bool active=false;};
    using Targets=std::array<Target,4>;
    class AimPresentation {
        bool prepared_{};
        float recoil_{};
    public:
        bool update(bool allowed,bool button) noexcept {
            if(!allowed) {prepared_=false;return false;}
            if(!button) {prepared_=true;return false;}
            return prepared_;
        }
        void kick() noexcept {recoil_=1.f;}
        void step(float dt) noexcept {if(std::isfinite(dt)) recoil_=std::max(0.f,recoil_-std::max(dt,0.f)*9.f);}
        float fov(float ordinary,bool aiming) const noexcept {
            return ordinary*(aiming?.76f:1.f)+recoil_*2.f;
        }
    };
    class ArmInput {
        std::optional<Tick> start_;
    public:
        bool arming() const {return start_.has_value();}
        bool update(Tick tick,bool enabled,bool started,bool held) {
            if(!enabled) {start_.reset();return false;}
            if(started && held) start_=tick;
            if(!start_ || held) return false;
            const bool ready=tick>=*start_ && tick-*start_>=armMin && tick-*start_<cookTime;
            start_.reset();
            return ready;
        }
    };
private:
    std::array<unsigned,4> hp_{100,100,100,100};
    std::array<Tick,4> shots_{};
    struct Pop {glm::vec3 center; unsigned owner; Tick at;};
    std::array<std::optional<Pop>,4> confetti_{};
    static bool sane(glm::vec3 v) {return std::isfinite(glm::dot(v,v));}
    template<class Hit> void damage(unsigned slot,unsigned points,Hit&& hit) {
        if(hp_[slot]==0) return;
        hp_[slot]-=std::min(hp_[slot],points);
        hit(slot,hp_[slot]);
    }
public:
    void cancel(unsigned slot) {if(slot<confetti_.size()) confetti_[slot].reset();}
    void reset(unsigned slot) {if(slot<hp_.size()) {hp_[slot]=100;shots_[slot]=0;cancel(slot);}}
    // Restore the player's health pool after authority accepts Respawn.
    // Existing timing, effects and in-flight game items are unchanged.
    void restoreHealth(unsigned slot) {if(slot<hp_.size()) hp_[slot]=100;}
    unsigned hp(unsigned slot) const {return slot<hp_.size()?hp_[slot]:0;}
    template<class Hit,class Cover> bool fire(unsigned owner,Tick now,glm::vec3 eye,glm::vec3 aim,const Targets& targets,Hit&& hit,Cover&& cover) {
        const float norm=glm::dot(aim,aim);
        if(owner>=hp_.size()||now<shots_[owner]||!sane(eye)||!sane(aim)||norm<.9f||norm>1.1f) return false;
        shots_[owner]=now+650;
        aim/=std::sqrt(norm);
        float distance=4.f;
        unsigned selected=unsigned(targets.size());
        for(unsigned i=0;i<targets.size();++i) {
            if(i==owner||!targets[i].active||!hp_[i]||!sane(targets[i].center)) continue;
            const auto rel=targets[i].center-eye;
            const float along=glm::dot(rel,aim);
            const auto offset=rel-along*aim;
            if(along>0.f&&along<distance&&glm::dot(offset,offset)<.35f*.35f) {
                selected=i;distance=along;
            }
        }
        if(selected<targets.size() && !cover(eye,aim,distance)) damage(selected,10,hit);
        return true;
    }
    template<class Hit> bool fire(unsigned owner,Tick now,glm::vec3 eye,glm::vec3 aim,const Targets& targets,Hit&& hit) {
        return fire(owner,now,eye,aim,targets,hit,[](glm::vec3,glm::vec3,float){return false;});
    }
    template<class Hit> void popHeld(unsigned owner,Hit&& hit) {
        if(owner<hp_.size()) damage(owner,20,hit);
    }
    bool tossGrenade(unsigned owner,Tick now,glm::vec3 center) {
        if(owner>=hp_.size()||confetti_[owner]||!sane(center)) return false;
        confetti_[owner]=Pop{center,owner,now+cookTime};
        return true;
    }
    void moveGrenade(unsigned owner,glm::vec3 center) {
        if(owner<confetti_.size() && confetti_[owner] && sane(center)) confetti_[owner]->center=center;
    }
    template<class Hit,class Done> void step(Tick now,const Targets& targets,Hit&& hit,Done&& done) {
        for(auto& item:confetti_) {
            if(!item||now<item->at) continue;
            for(unsigned i=0;i<targets.size();++i) {
                if(i==item->owner||!targets[i].active||!sane(targets[i].center)) continue;
                const auto delta=targets[i].center-item->center;
                if(glm::dot(delta,delta)<1.8f*1.8f) damage(i,20,[&](unsigned target,unsigned hp){hit(item->owner,target,hp);});
            }
            const unsigned owner=item->owner;
            item.reset();done(owner);
        }
    }
    template<class Hit> void step(Tick now,const Targets& targets,Hit&& hit) {step(now,targets,hit,[](unsigned){});}
};
}
