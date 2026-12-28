#pragma once
#include "ChipLookTextures.h"

#include "RouletteBettingPreview.h"
#include "RoulettePlacement.h"
#include "RouletteRound.h"
#include "RouletteChipArt.h"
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
        std::vector<Layer> layers;
        RouletteRound::ChipStack stack{};
        ChipLook look=ChipLook::Standard;
    };
    std::optional<MeshPair> mesh_;
    std::optional<ChipLookTextures> textures_;
    std::array<std::optional<MeshPair>,RouletteRound::chipAmounts.size()> selectorTextures_{};
    std::vector<std::array<Marker,RoulettePreview::zones.size()>> markers_=std::vector<std::array<Marker,RoulettePreview::zones.size()>>(RouletteRound::SeatCount);
    unsigned count_{};
public:
    unsigned count() const { return count_; }
    unsigned height(unsigned peer,unsigned zone) const {return RouletteRound::chipLayers(markers_[peer][zone].stack);}
    unsigned denomination(unsigned peer,unsigned zone,unsigned layer) const {
        const auto code=RouletteRound::chipAt(markers_[peer][zone].stack,layer);
        return code ? RouletteRound::chipAmounts[code-1] : 0u;
    }
    void update(Caldera::Engine::Engine& engine,const Stakes& stakes,unsigned table=0,
                const std::array<ChipLook,RouletteRound::SeatCount>& looks=ChipLooks::houseLooks) {
        for(unsigned peer=0;peer<stakes.size();++peer) {
            for(unsigned zone=0;zone<stakes[peer].size();++zone) {
                const auto& stack=stakes[peer][zone];
                auto& marker=markers_[peer][zone];
                // Both live RoulettePlacement tables are ground-floor House
                // stations; upper ReservePlan's props do not run this view.
                const auto look=ChipLooks::atTable(looks[peer]);
                if(stack==marker.stack && look==marker.look) continue;
                // Never index denomination art using a malformed stack code.
                // The authority validates packets; retain the previous marker
                // if an invalid display-only input reaches this layer.
                if(!RouletteRound::validChipStack(stack)) continue;
                const auto newHeight=RouletteRound::chipLayers(stack);
                marker.layers.resize(std::max<std::size_t>(marker.layers.size(),newHeight));
                for(unsigned layer=0;layer<marker.layers.size();++layer) {
                    const auto prior=RouletteRound::chipAt(marker.stack,layer);
                    const auto code=RouletteRound::chipAt(stack,layer);
                    if(prior==code && (!code || marker.look==look)) continue;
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
                    MeshPair tex{};
                    const MeshPair* themedHigh=nullptr;
                    if(look!=ChipLook::Standard) {
                        if(!textures_) textures_.emplace(engine);
                        if(code>6)
                            themedHigh=textures_->tryHighDenomination(look,RouletteRound::chipAmounts[code-1]);
                    }
                    if(code<=6 && look!=ChipLook::Standard) {
                        tex=textures_->get(look,code-1);
                    } else if(themedHigh) {
                        tex=*themedHigh;
                    } else {
                        auto& cached=selectorTextures_[code-1];
                        if(!cached) {
                            const auto& art=RouletteChipArt::textures[code-1];
                            cached=MeshPair{engine.addTexture(art.face),engine.addTexture(art.side)};
                            for(auto id:*cached) if(id==INVALID_ID) throw std::runtime_error("Roulette chip texture unavailable");
                        }
                        tex=*cached;
                    }
                    for(unsigned j=0;j<objects.size();++j) {
                        auto& o=objects[j];
                        if(o) o->setTexture(tex[j]);
                        else o=engine.addObject((*mesh_)[j],tex[j]);
                        if(!o->hasMesh()) throw std::runtime_error("Roulette chip renderable unavailable");
                        o->setPosition(chipCenter(zone,peer,table)+glm::vec3(0.f,layer*(tableProps::chipT+.00015f),0.f));
                    }
                    if(!prior) ++count_;
                }
                marker.layers.resize(newHeight);
                marker.stack=stack;marker.look=look;
            }
        }
    }
};


inline std::string phaseText(RouletteRound::Phase phase,unsigned ms,bool online) {
    using Phase=RouletteRound::Phase;
    if(phase==Phase::Waiting) return "First bet starts 15s timer";
    if(phase==Phase::Betting) return "Bets close: "+std::to_string((ms+999)/1000)+"s";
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
                else if(phase==Phase::Result) play(chipsWon?"win":"check");
            }
            if(phase==Phase::Betting && total>(round_==round?total_:0u)) play("bet");
        }
        prior_=phase;round_=round;total_=total;
    }
};
}
