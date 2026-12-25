#pragma once
#include "CasinoInteriorLightPlan.h"
#include <Caldera/Engine/Engine.h>
#include <algorithm>
#include <stdexcept>
#include <iostream>

namespace Poker3D {
class CasinoInteriorLighting {
    Caldera::Engine::Engine& engine_;
    std::array<unsigned,InteriorLighting::beams.size()> ids_;
    bool enabled_=false,baseline_=false;
    unsigned changes_{};
public:
    explicit CasinoInteriorLighting(Caldera::Engine::Engine& engine):engine_(engine) {
        ids_.fill(INVALID_ID);
    }
    // Rare transition only. Do not alter the original room's other lights,
    // exposure or shadow maps, and keep exactly these slots on repeat travel.
    void setEnabled(bool enable) {
        if(enable==enabled_) return;
        apply(enable);
        ++changes_;
    }
    void setBaseline(bool baseline) {
        if(baseline==baseline_) return;
        baseline_=baseline;
        if(initialized_) apply(enabled_);
        std::cout<<"Interior lighting: "<<(baseline?"baseline":"room accents")<<std::endl;
    }
private:
    bool initialized_=false;
    void apply(bool enable) {
        initialized_=true;
        using namespace InteriorLighting;
        for(unsigned i=0;i<beams.size();++i) {
            const auto& b=baseline_ && i<baseline.size()?baseline[i]:beams[i];
            const auto from=world(b.from);
            const auto direction=glm::normalize(b.target-b.from);
            const auto tint=enable && (!baseline_ || i<baseline.size())?b.color:glm::vec3(0);
            if(ids_[i]==INVALID_ID) {
                ids_[i]=engine_.addSpotLight(false,from,direction,tint,b.range,b.inner,b.outer);
                if(ids_[i]==INVALID_ID) throw std::runtime_error("Interior accent spotlight could not be created.");
            } else if(!engine_.updateSpotLight(ids_[i],from,direction,tint,b.range,b.inner,b.outer))
                throw std::runtime_error("Interior accent spotlight could not change scene state.");
        }
        enabled_=enable;
    }
public:
    bool enabled() const {return enabled_;}
    unsigned changes() const {return changes_;}
    unsigned registered() const {
        return static_cast<unsigned>(std::count_if(ids_.begin(),ids_.end(),[](auto id){return id!=INVALID_ID;}));
    }
};
}
