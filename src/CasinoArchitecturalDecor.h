#pragma once
#include "CombinedInteriorV011.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <glm/vec3.hpp>
#include <string_view>
namespace Poker3D::CasinoArchitecturalDecor {
struct Asset {const char* path;std::uintmax_t bytes;};
struct Mount {const char* label;unsigned model;glm::vec3 shellPosition;float yaw;float width,height,depth;glm::vec3 normal;float floor;unsigned triangles;};
// Mounts verified on actual pinned B+ lower / composed upper wall faces, render-only. Existing 24
// art/sign/ad mounts remain untouched. 2 mm inward offset; 65 mm max projection.
// Normal points into room. Repeated architectural accents, not duplicated posters.
// No mount on pending divider/portal infill. All three exact shell modules are gated.
inline constexpr std::array<const char*,3> models{{
    "assets/models/decor-v002/WH-decor-v002-gallery-fluted-fan-caldera.glb",
    "assets/models/decor-v002/WH-decor-v002-gallery-garnet-cartouche-caldera.glb",
    "assets/models/decor-v002/WH-decor-v002-reserve-fan-insert-caldera.glb",
}};
inline constexpr std::array<Asset,3> requiredShells{{
    {"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",839600},
    {"assets/models/white-house-interior/white-house-upper-west-caldera.glb",141656},
    {"assets/models/white-house-interior/white-house-upper-east-caldera.glb",136816},
}};
inline constexpr std::array<Asset,10> requiredAssets{{
    {"assets/models/decor-v002/WH-decor-v002-gallery-fluted-fan-caldera.glb",23404},
    {"assets/models/decor-v002/WH-decor-v002-gallery-garnet-cartouche-caldera.glb",19196},
    {"assets/models/decor-v002/WH-decor-v002-reserve-fan-insert-caldera.glb",29640},
    {"assets/textures/wh-decor-v002-05a3a35804b140bc24c5.png",367499},
    {"assets/textures/wh-decor-v002-40aba00660f34faf04ef.png",78},
    {"assets/textures/wh-decor-v002-684fc050bc781a03d792.png",78},
    {"assets/textures/wh-decor-v002-7c3f57cb24248e7f7dce.png",201665},
    {"assets/textures/wh-decor-v002-8dc87c1de22a6bbbc1d9.png",211987},
    {"assets/textures/wh-decor-v002-bdfa2cb3c41d683b2952.png",78},
    {"assets/textures/wh-decor-v002-dc59554a6166681e52bf.png",201704},
}};
inline constexpr std::array<Mount,21> mounts{{
    {"Lobby west accent",0, {5.400000f,1.300000f,16.877999f}, 3.141593f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 288},
    {"Lobby east accent",0, {8.600000f,1.300000f,16.877999f}, 3.141593f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 288},
    {"Poker exterior wall cartouche",1, {-48.339484f,1.480000f,-20.500000f}, 1.570796f, 0.480000f,0.810000f,0.059000f, {1.000000f,0.000000f,0.000000f}, 0.000000f, 196},
    {"Reserve poker north hero",2, {-37.800000f,7.800000f,-30.677998f}, 0.000000f, 1.800000f,1.200000f,0.063000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 392},
    {"Lobby exit left fan",0, {-5.800000f,1.300000f,16.877999f}, 3.141593f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 288},
    {"Lobby west gallery fan",0, {-8.800000f,1.300000f,16.877999f}, 3.141593f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 288},
    {"Poker north wall rhythm",0, {-48.339484f,1.300000f,-25.000000f}, 1.570796f, 0.340000f,1.200000f,0.049000f, {1.000000f,0.000000f,0.000000f}, 0.000000f, 288},
    {"Poker south wall rhythm",0, {-48.339484f,1.300000f,-18.000000f}, 1.570796f, 0.340000f,1.200000f,0.049000f, {1.000000f,0.000000f,0.000000f}, 0.000000f, 288},
    {"Baccarat west cartouche",1, {-48.339484f,1.480000f,2.000000f}, 1.570796f, 0.480000f,0.810000f,0.059000f, {1.000000f,0.000000f,0.000000f}, 0.000000f, 196},
    {"East roulette north rhythm",0, {48.339484f,1.300000f,-24.000000f}, -1.570796f, 0.340000f,1.200000f,0.049000f, {-1.000000f,0.000000f,0.000000f}, 0.000000f, 288},
    {"East roulette cartouche",1, {48.339484f,1.480000f,-20.000000f}, -1.570796f, 0.480000f,0.810000f,0.059000f, {-1.000000f,0.000000f,0.000000f}, 0.000000f, 196},
    {"East roulette south rhythm",0, {48.339484f,1.300000f,-22.000000f}, -1.570796f, 0.340000f,1.200000f,0.049000f, {-1.000000f,0.000000f,0.000000f}, 0.000000f, 288},
    {"Reserve west north fan",0, {-42.000000f,7.800000f,-30.677998f}, 0.000000f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 288},
    {"Reserve west south fan",0, {-33.200000f,7.800000f,-30.677998f}, 0.000000f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 288},
    {"Reserve east north hero",2, {34.500000f,7.800000f,-30.677998f}, 0.000000f, 1.800000f,1.200000f,0.063000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 392},
    {"Reserve east north fan",0, {30.200000f,7.800000f,-30.677998f}, 0.000000f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 288},
    {"Reserve east south fan",0, {38.700000f,7.800000f,-30.677998f}, 0.000000f, 0.340000f,1.200000f,0.049000f, {0.000000f,0.000000f,1.000000f}, 5.440000f, 288},
    {"Reserve west southern gallery crest",2, {-37.500000f,7.800000f,8.978000f}, 3.141593f, 1.800000f,1.200000f,0.063000f, {0.000000f,0.000000f,-1.000000f}, 5.440000f, 392},
    {"Reserve east southern gallery crest",2, {36.000000f,7.800000f,8.978000f}, 3.141593f, 1.800000f,1.200000f,0.063000f, {0.000000f,0.000000f,-1.000000f}, 5.440000f, 392},
    {"Reserve east outer lounge cartouche",1, {48.378001f,7.900000f,1.500000f}, -1.570796f, 0.480000f,0.810000f,0.059000f, {-1.000000f,0.000000f,0.000000f}, 5.440000f, 196},
    {"Reserve west outer lounge cartouche",1, {-48.378001f,7.900000f,1.500000f}, 1.570796f, 0.480000f,0.810000f,0.059000f, {1.000000f,0.000000f,0.000000f}, 5.440000f, 196},
}};
inline constexpr float maxProjection=.065001f;
inline bool filesPresent() {
    const auto valid=[](const Asset& a){
        std::error_code ec;
        return std::filesystem::is_regular_file(a.path,ec)&&
               std::filesystem::file_size(a.path,ec)==a.bytes&&!ec;
    };
    // Guard known geometry revisions and incomplete overlay. SHA256 validation
    // of exact shell/asset bytes is performed by Install-ArchitecturalDecorV002.
    for(const auto& a:requiredShells)if(!valid(a) && !CombinedInteriorV011::matches(a.path)) {
        std::error_code ec;
        if(std::string_view(a.path)!="assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb" ||
           !std::filesystem::is_regular_file(a.path,ec) || std::filesystem::file_size(a.path,ec)!=905476 || ec) return false;
    }
    for(const auto& a:requiredAssets)if(!valid(a))return false;
    return true;
}
}
