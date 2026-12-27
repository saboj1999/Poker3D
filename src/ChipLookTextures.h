#pragma once
#include "ChipLooks.h"
#include <Caldera/Engine/Caldera.h>
#include <algorithm>
#include <array>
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
    // High-value art is optional. Keep the original six-colour index API
    // unchanged so cosmetic stack/throw indices cannot be mistaken for values.
    std::array<std::array<Pair,4>,4> highIds_{};
    std::array<std::array<bool,4>,4> highAttempted_{},highReady_{};
    static constexpr std::array colors{"ivory","red","blue","emerald","violet","charcoal"};
    static constexpr std::array highColors{"plum","amber","rose","porcelain"};
    static std::string asset(ChipLook look,unsigned color,unsigned face) {
        std::string name;
        const auto folder=ChipLooks::folders[static_cast<unsigned>(look)];
        if(!folder.empty()) name="chip-looks/"+std::string(folder)+"/";
        return name+"poker3d-chip-"+(color<colors.size()?colors[color]:highColors[color-colors.size()])+(face?"-side.png":"-face.png");
    }
    bool readyHigh(ChipLook look,unsigned high) {
        const auto family=static_cast<unsigned>(look);
        if(highAttempted_[family][high]) return highReady_[family][high];
        highAttempted_[family][high]=true;
        // A missing/failed face or side must not disable the six original
        // textures, the selected family's unlock, or another high value.
        for(unsigned j=0;j<2;++j) {
            std::error_code ec;
            if(!std::filesystem::is_regular_file("assets/textures/"+asset(look,high+6,j),ec)) return false;
        }
        Pair pair{};
        for(unsigned j=0;j<2;++j) {
            pair[j]=engine_.addTexture(asset(look,high+6,j));
            if(pair[j]==INVALID_ID) return false;
        }
        highIds_[family][high]=pair;
        return highReady_[family][high]=true;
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
    static constexpr std::array<unsigned,10> denominations{1,5,10,25,50,100,500,1000,5000,10000};
    const Pair& get(ChipLook look,unsigned ascendingColor) {
        if(!ready(look)) {look=ChipLook::Standard;ready(look);}
        return ids_[static_cast<unsigned>(look)][std::min(ascendingColor,5u)];
    }
    // Roulette can fall back to its explicit approved denomination art rather
    // than representing a missing optional high family with a lower chip.
    const Pair* tryHighDenomination(ChipLook look,unsigned amount) {
        if(look==ChipLook::Standard || !ChipLooks::valid(look) || !ready(look)) return nullptr;
        const auto at=std::find(denominations.begin()+6,denominations.end(),amount);
        if(at==denominations.end()) return nullptr;
        const auto high=static_cast<unsigned>(at-denominations.begin()-6);
        return readyHigh(look,high)?&highIds_[static_cast<unsigned>(look)][high]:nullptr;
    }
    // Actual validated denomination only. This does not create new wager
    // values or alter the authoritative stack, wallet, or protocol.
    const Pair& getForDenomination(ChipLook look,unsigned amount) {
        const auto at=std::find(denominations.begin(),denominations.end(),amount);
        if(at==denominations.end()) throw std::invalid_argument("Unknown chip denomination");
        const auto index=static_cast<unsigned>(at-denominations.begin());
        if(index<6) return get(look,index);
        if(!ready(look)) look=ChipLook::Standard;
        // Standard has no approved >100 artwork of its own. Use the approved
        // Deco high pair in that case; Standard's original six stay exact.
        const auto highLook=look==ChipLook::Standard?ChipLook::Deco:look;
        if(readyHigh(highLook,index-6)) return highIds_[static_cast<unsigned>(highLook)][index-6];
        // Legacy safe visual fallback only, with the actual amount still
        // represented by authoritative UI/ledger. Packaged high art is gated.
        return get(look,5);
    }
};
}
