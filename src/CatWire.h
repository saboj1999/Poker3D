#pragma once
#include "InteractionBounds.h"
#include "CatBehavior.h"
#include "PokerWire.h"

namespace Poker3D::Net {
constexpr auto catUpdate = static_cast<Msg>(9);
constexpr auto catPet = static_cast<Msg>(10);

struct CatFrame {
    glm::vec3 pos{};
    float yaw{}, phase{};
    CatMotion motion{CatMotion::Idle};
    bool pettable{}, lowPet{};
    unsigned petter{capacity};
    unsigned petEvent{};
    glm::vec3 petPoint() const { return pos+glm::vec3(0.f,lowPet?.24f:.38f,0.f); }
};
inline CatFrame catFrame(const CatBehavior& cat,unsigned petter=capacity,unsigned event=0) {
    return {cat.position,std::remainder(cat.yaw,6.2831853f),cat.phase(),cat.motion(),
            cat.canPet(),cat.petPoint().y-cat.position.y<.3f,petter,event};
}
inline std::string encodeCat(const CatFrame& f) {
    auto s=begin(catUpdate);
    for(float v:{f.pos.x,f.pos.y,f.pos.z,f.yaw,f.phase}) putFloat(s,v);
    for(unsigned v:{static_cast<unsigned>(f.motion),f.pettable?1u:0u,f.lowPet?1u:0u,f.petter,f.petEvent&255u})
        s.push_back(static_cast<char>(v));
    return s;
}
inline bool decodeCat(std::string_view s,CatFrame& f) {
    if(!type(s,catUpdate) || s.size()!=25) return false;
    CatFrame t{};
    t.pos={nextFloat(s),nextFloat(s),nextFloat(s)};
    t.yaw=nextFloat(s); t.phase=nextFloat(s);
    const auto b=[&](unsigned i){return static_cast<unsigned char>(s[i]);};
    if(!(std::abs(t.pos.x)<=4.5f && std::abs(t.pos.z)<=4.f && t.pos.y>=0.f && t.pos.y<=1.5f &&
         std::abs(t.yaw)<=3.15f && t.phase>=0.f && t.phase<=1.f &&
         playableCatMotion(static_cast<CatMotion>(b(0))) && b(1)<=1 && b(2)<=1 && b(3)<=capacity))
        return false;
    t.motion=static_cast<CatMotion>(b(0)); t.pettable=b(1)!=0; t.lowPet=b(2)!=0;
    t.petter=b(3); t.petEvent=b(4); f=t; return true;
}
inline bool isCatPet(std::string_view s) { return type(s,catPet) && s.empty(); }
inline bool tryPet(CatBehavior& cat,const Pose& player) {
    return player.active && player.y<=.14f &&
        glm::distance(glm::vec2(player.x,player.z),glm::vec2(cat.position.x,cat.position.z))<1.25f && cat.pet();
}

inline InteractionBounds catInteraction(glm::vec3 petPoint) { return {petPoint,catPetHalf}; }
inline bool aimsAtCat(glm::vec3 cat,glm::vec3 target,glm::vec3 origin,glm::vec3 forward,glm::vec3 player) {
    return glm::distance(glm::vec2(cat.x,cat.z),glm::vec2(player.x,player.z))<1.25f &&
        catInteraction(target).hit(origin,forward,3.25f).has_value();
}
inline bool catPetPress(bool aimed,bool down,bool wasDown,bool enabled) {
    return aimed && down && !wasDown && enabled;
}

// The first reliable snapshot is a baseline, not a gesture. Deliver only
// forward revisions on the existing 8-bit host counter, including wraparound.
class CatPetEvents {
public:
    std::optional<CatFrame> observe(const CatFrame& frame) {
        const auto next=frame.petEvent&255u;
        if(!ready) { ready=true; previous=next; return {}; }
        const auto delta=(next-previous)&255u;
        if(delta==0 || delta>=128) return {};
        previous=next;
        if(frame.petter>=capacity) return {};
        return frame;
    }
private:
    unsigned previous{};
    bool ready{};
};

// One update behind gives a continuous pose without independently simulating AI.
class CatReplica {
public:
    void receive(CatFrame f,bool petPresentation=true) {
        // Always consume the event revision; never replay an off-scene pet.
        if(!petPresentation) pendingPet.reset();
        if(auto event=pets.observe(f);event && petPresentation) pendingPet=event;
        if(!ready) { from=to=f; ready=true; }
        else { from=sample(); to=f; elapsed=0.f; }
    }
    void clearPetPresentation() { pendingPet.reset(); }
    std::optional<CatFrame> takePet() {
        auto event=pendingPet; pendingPet.reset(); return event;
    }
    void tick(float dt) { elapsed=std::min(.05f,elapsed+dt); }
    CatFrame sample() const {
        auto out=to;
        const auto t=std::clamp(elapsed/.05f,0.f,1.f);
        out.pos=glm::mix(from.pos,to.pos,t);
        out.yaw=from.yaw+std::remainder(to.yaw-from.yaw,6.2831853f)*t;
        // Turn clips have authored root yaw. On exit the host commits that
        // angle; do not interpolate it a second time under the next clip.
        if constexpr(fullGuntherV059) {
            if(from.motion!=to.motion && (from.motion==CatMotion::TurnLeft || from.motion==CatMotion::TurnRight))
                out.yaw=to.yaw;
        }
        if(from.motion==to.motion) {
            const bool loops=loopedCatMotion(to.motion);
            const float d=to.phase-from.phase;
            out.phase=from.phase+(loops && d<-.5f ? d+1.f : d)*t;
            if(out.phase>1.f) out.phase-=1.f;
        }
        return out;
    }
    bool ready=false;
private:
    CatPetEvents pets;
    std::optional<CatFrame> pendingPet;
    CatFrame from{},to{};
    float elapsed=.05f;
};
}
