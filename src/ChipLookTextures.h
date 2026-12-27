#pragma once
#include "ChipLooks.h"
#include <Caldera/Engine/Caldera.h>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace Poker3D {
class ChipLookTextures {
public:
    using Pair=std::array<std::uint32_t,2>;
private:
    Caldera::Engine::Engine& engine_;
    std::array<std::array<Pair,6>,4> ids_{};
    std::array<bool,4> attempted_{},ready_{};
    static constexpr std::array colors{"ivory","red","blue","emerald","violet","charcoal"};
    static std::string asset(ChipLook look,unsigned color,unsigned face) {
        std::string name;
        const auto folder=ChipLooks::folders[static_cast<unsigned>(look)];
        if(!folder.empty()) name="chip-looks/"+std::string(folder)+"/";
        return name+"poker3d-chip-"+colors[color]+(face?"-side.png":"-face.png");
    }
public:
    explicit ChipLookTextures(Caldera::Engine::Engine& engine):engine_(engine) {}
    bool ready(ChipLook look) {
        if(!ChipLooks::valid(look)) return false;
        const auto family=static_cast<unsigned>(look);
        if(attempted_[family]) return ready_[family];
        attempted_[family]=true;
        if(look!=ChipLook::Standard) {
            for(unsigned i=0;i<6;++i) for(unsigned j=0;j<2;++j) {
                std::error_code ec;
                if(!std::filesystem::is_regular_file("assets/textures/"+asset(look,i,j),ec)) return false;
            }
        }
        for(unsigned i=0;i<6;++i) for(unsigned j=0;j<2;++j) {
            const auto name=asset(look,i,j);const auto id=engine_.addTexture(name);
            if(id==INVALID_ID) {
                if(look==ChipLook::Standard) throw std::runtime_error("Missing chip texture: "+name);
                return false;
            }
            ids_[family][i][j]=id;
        }
        return ready_[family]=true;
    }
    const Pair& get(ChipLook look,unsigned ascendingColor) {
        if(!ready(look)) {look=ChipLook::Standard;ready(look);}
        return ids_[static_cast<unsigned>(look)][std::min(ascendingColor,5u)];
    }
};
}
