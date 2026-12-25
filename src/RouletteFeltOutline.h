#pragma once

#include "RouletteWinner.h"
#include "TableProps.h"
#include <optional>
#include <stdexcept>
#include <string>

namespace Poker3D::RouletteWinner {
class FeltOutline {
    std::array<std::optional<uint32_t>,RoulettePreview::zones.size()> meshes_{};
    std::optional<Caldera::Engine::CalderaObject> marker_;
    uint32_t texture_=INVALID_ID;
    unsigned shown_=noZone;
public:
    unsigned shownZone() const noexcept { return shown_; }
    void update(Caldera::Engine::Engine& engine,RouletteRound::Phase phase,unsigned pocket,unsigned table=0) {
        const auto index=zoneFor(phase,pocket);
        if(index==shown_) return;
        if(index==noZone) {
            marker_->destroy();marker_.reset();shown_=noZone;
            return;
        }
        auto& mesh=meshes_[index];
        if(!mesh) {
            tableProps::Batch batch;
            // 1.1 mm above the decal, below the banked chips.
            constexpr float height=RoulettePreview::feltHeight+.0011f;
            const auto to3=[height,table](glm::vec2 p){return RoulettePlacement::localToWorld({p.x,height,p.y},table);};
            const auto& zone=RoulettePreview::zones[index];
            for(unsigned i=0;i<zone.count;++i) {
                const auto e=edge(zone,i);
                batch.quad({0,1,0},{to3(e[0]),to3(e[1]),to3(e[2]),to3(e[3])},
                           {{{.5f,.5f},{.5f,.5f},{.5f,.5f},{.5f,.5f}}});
            }
            mesh=engine.addMesh(batch.vertices,batch.indices);
        }
        if(texture_==INVALID_ID) texture_=engine.addTexture("wh-roulette-ivory-resin-807dd6922d.png");
        if(*mesh==INVALID_ID || texture_==INVALID_ID) throw std::runtime_error("Roulette winning number outline is unavailable");
        if(marker_) marker_->setMesh(*mesh,texture_);
        else marker_.emplace(engine.addObject(*mesh,texture_));
        if(!marker_->hasMesh()) throw std::runtime_error("Roulette winning number outline failed to attach");
        shown_=index;
    }
};
}
