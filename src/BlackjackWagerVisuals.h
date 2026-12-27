#pragma once
#include "BlackjackWagerMotion.h"
#include "CasinoTableWire.h"
#include "TableProps.h"
#include <glm/gtc/matrix_transform.hpp>

namespace Poker3D {
class BlackjackWagerVisuals {
    using Obj=Caldera::Engine::CalderaObject;
    using Totals=BlackjackWagers::Totals;
    BlackjackWagers::Motion motion_;
    static constexpr unsigned slots=2*Baccarat::ChipMotion::stackCapacity;
    std::array<std::array<std::optional<Obj>,2>,slots> tokens_{};
    std::array<std::uint32_t,2> mesh_{INVALID_ID,INVALID_ID},tex_{INVALID_ID,INVALID_ID};
    std::uint64_t localRound_=1,localRev_{},onlineRound_{};
    unsigned acceptedChair_=4;
public:
    void clear() {
        if(!localRev_ && !onlineRound_) return;
        for(auto& pair:tokens_) for(auto& part:pair) if(part){part->destroy();part.reset();}
        motion_.clear();localRound_=1;localRev_=0;onlineRound_=0;acceptedChair_=4;
    }
    void observeSoloPending(unsigned seat,unsigned amount) {
        if(localRev_) ++localRound_;
        else motion_.observe({localRound_,++localRev_},seat,{},{},false);
        motion_.observe({localRound_,++localRev_},seat,{amount,0,0},{},false);
    }
    void observeSolo(unsigned seat,const BlackjackRound& state,bool newHand) {
        if(newHand && localRev_) ++localRound_;
        if(!localRev_) motion_.observe({localRound_,++localRev_},seat,{},{},false);
        Totals stakes{},returns{};
        for(int h=0;h<state.handCount();++h){
            stakes[h]=static_cast<unsigned>(state.hand(h).stake);
            returns[h]=static_cast<unsigned>(state.hand(h).returned);
        }
        motion_.observe({localRound_,++localRev_},seat,stakes,returns,state.phase()==BlackjackRound::Phase::Result);
    }
    void observeOnline(const CasinoTableWire::State& state,unsigned slot) {
        if(state.round!=onlineRound_){acceptedChair_=4;onlineRound_=state.round;}
        const bool accepted=state.ownStakes[0]||state.ownStakes[1];
        const auto chair=CasinoTableWire::chairFor(state,slot);
        if(chair && (acceptedChair_>=4 || !accepted)) acceptedChair_=*chair;
        if(acceptedChair_<4)
            motion_.observe({state.round,state.revision},acceptedChair_,
                state.ownStakes,state.ownReturns,state.phase==CasinoTableWire::Phase::Resolved);
    }
    void draw(Caldera::Engine::Engine& e,glm::vec3 origin,float dt) {
        motion_.tick(dt);
        for(unsigned i=0;i<tokens_.size();++i) {
            const auto sample=motion_.sample(i);
            auto& token=tokens_[i];
            if(!sample.visible){
                for(auto& p:token) if(p){p->destroy();p.reset();}
                continue;
            }
            if(mesh_[0]==INVALID_ID) {
                tableProps::Batches b;tableProps::chip(b,{},0.f,"blue");
                unsigned j=0;
                for(const auto& [name,batch]:b) {
                    mesh_.at(j)=e.addMesh(batch.vertices,batch.indices);
                    tex_.at(j++)=e.addTexture(name);
                }
            }
            const auto& at=sample.pose;
            const auto pose=glm::rotate(glm::translate(glm::mat4(1.f),origin+glm::vec3(at.x,at.y,at.z)),
                at.yaw,glm::vec3(0,1,0));
            for(unsigned j=0;j<2;++j) {
                if(!token[j]) token[j].emplace(e.addObject(mesh_[j],tex_[j]));
                token[j]->setModelMatrix(pose);
            }
        }
    }
};
}
