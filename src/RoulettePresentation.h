#pragma once

#include "RouletteBettingPreview.h"
#include "RoulettePlacement.h"
#include "RouletteRound.h"
#include "TableProps.h"
#include <array>
#include <optional>
#include <vector>

namespace Poker3D::RoulettePresentation {
inline constexpr float feltHeight=RoulettePreview::feltHeight;
using Stakes=std::array<std::array<RouletteRound::ChipStack,RoulettePreview::zones.size()>,RouletteRound::SeatCount>;

inline glm::vec3 chipCenter(unsigned zone,unsigned peer,unsigned table=0) {
    const auto c=RoulettePreview::zones[zone].center;
    const float x=(peer&1u) ? .021f : -.021f;
    const float z=(peer&2u) ? .021f : -.021f;
    return RoulettePlacement::localToWorld({c.x+x,feltHeight+.0015f,c.y+z},table);
}

class Chips {
    using Object=Caldera::Engine::CalderaObject;
    using MeshPair=std::array<uint32_t,2>;
    struct Layer {
        std::array<std::optional<Object>,2> objects{};
    };
    struct Marker {
        std::array<Layer,RouletteRound::maxShownChips> layers{};
        RouletteRound::ChipStack stack{};
    };
    std::optional<MeshPair> mesh_;
    std::array<std::optional<MeshPair>,RouletteRound::chipAmounts.size()> textures_{};
    std::vector<std::array<Marker,RoulettePreview::zones.size()>> markers_=std::vector<std::array<Marker,RoulettePreview::zones.size()>>(RouletteRound::SeatCount);
    unsigned count_{};
public:
    unsigned count() const { return count_; }
    unsigned height(unsigned peer,unsigned zone) const {return RouletteRound::chipLayers(markers_[peer][zone].stack);}
    unsigned denomination(unsigned peer,unsigned zone,unsigned layer) const {
        const auto code=RouletteRound::chipAt(markers_[peer][zone].stack,layer);
        return code ? RouletteRound::chipAmounts[code-1] : 0u;
    }
    void update(Caldera::Engine::Engine& engine,const Stakes& stakes,unsigned table=0) {
        static constexpr std::array<const char*,6> colors{"ivory","red","blue","emerald","violet","charcoal"};
        for(unsigned peer=0;peer<stakes.size();++peer) {
            for(unsigned zone=0;zone<stakes[peer].size();++zone) {
                const auto stack=stakes[peer][zone];
                auto& marker=markers_[peer][zone];
                if(stack==marker.stack) continue;
                for(unsigned layer=0;layer<RouletteRound::maxShownChips;++layer) {
                    const auto prior=RouletteRound::chipAt(marker.stack,layer);
                    const auto code=RouletteRound::chipAt(stack,layer);
                    if(prior==code) continue;
                    auto& objects=marker.layers[layer].objects;
                    if(!code) {
                        for(auto& o:objects) if(o) {o->destroy();o.reset();}
                        --count_;
                        continue;
                    }
                    if(!mesh_) {
                        tableProps::Batches batches;
                        tableProps::chip(batches,{},0.f,"red");
                        auto& pair=mesh_.emplace();
                        for(unsigned j=0;j<2;++j) {
                            const auto& data=batches.at(j?"poker3d-chip-red-side.png":"poker3d-chip-red-face.png");
                            pair[j]=engine.addMesh(data.vertices,data.indices);
                            if(pair[j]==INVALID_ID) throw std::runtime_error("Roulette chip mesh unavailable");
                        }
                    }
                    auto& tex=textures_[code-1];
                    if(!tex) {
                        const auto stem=std::string("poker3d-chip-")+colors[code-1];
                        tex=MeshPair{engine.addTexture(stem+"-face.png"),engine.addTexture(stem+"-side.png")};
                        for(auto id:*tex) if(id==INVALID_ID) throw std::runtime_error("Roulette chip texture unavailable");
                    }
                    for(unsigned j=0;j<objects.size();++j) {
                        auto& o=objects[j];
                        if(o) o->setMesh((*mesh_)[j],(*tex)[j]);
                        else o=engine.addObject((*mesh_)[j],(*tex)[j]);
                        if(!o->hasMesh()) throw std::runtime_error("Roulette chip renderable unavailable");
                        o->setPosition(chipCenter(zone,peer,table)+glm::vec3(0.f,layer*(tableProps::chipT+.00015f),0.f));
                    }
                    if(!prior) ++count_;
                }
                marker.stack=stack;
            }
        }
    }
};


inline std::string phaseText(RouletteRound::Phase phase,unsigned ms,bool online) {
    using Phase=RouletteRound::Phase;
    if(phase==Phase::Waiting) return "Place the first bet to start the 15s countdown";
    if(phase==Phase::Betting) return "Bets close in "+std::to_string((ms+999)/1000)+"s";
    if(phase==Phase::Spinning) return "Bets closed / Wheel spinning";
    if(phase==Phase::Result) return "Round settled";
    return online?"Waiting for betting to open":"B: Open bets";
}

class Cues {
    using Phase=RouletteRound::Phase;
    std::optional<Phase> prior_;
    uint64_t round_{};
    unsigned total_{};
public:
    void reset() { prior_.reset(); }
    template<class Play>
    void update(Phase phase,uint64_t round,unsigned total,unsigned chipsWon,Play play) {
        if(prior_) {
            if(*prior_!=phase || round_!=round) {
                if(phase==Phase::Betting) play("booth-open");
                else if(phase==Phase::Spinning) play("deal");
                else if(phase==Phase::Result) play(chipsWon?"win":"check");
            }
            if(phase==Phase::Betting && total>(round_==round?total_:0u)) play("bet");
        }
        prior_=phase;round_=round;total_=total;
    }
};
}
