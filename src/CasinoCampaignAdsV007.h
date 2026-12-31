#pragma once
#include "CombinedInteriorV011.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <glm/vec3.hpp>
#include <string_view>
namespace Poker3D::CasinoCampaignAdsV007 {
struct Asset {const char* path;std::uintmax_t bytes;};
struct Mount {const char* label;unsigned model;glm::vec3 shellPosition;float yaw;float width,height,depth;glm::vec3 normal;float floor;unsigned triangles;};
// Owner-approved five fictional campaigns. Exact active release walls, original and 21 proposed
// architectural decor mounts kept clear; no source wall or geometry changes.
inline constexpr std::array<const char*,5> models{{
    "assets/models/advertisements-v007/WH-advertisement-campaign-northern-uncomfortability-v007-caldera.glb",
    "assets/models/advertisements-v007/WH-advertisement-campaign-mack-praniels-v007-caldera.glb",
    "assets/models/advertisements-v007/WH-advertisement-campaign-monkey-drank-v007-caldera.glb",
    "assets/models/advertisements-v007/WH-advertisement-campaign-pitos-v007-caldera.glb",
    "assets/models/advertisements-v007/WH-advertisement-campaign-hoodford-reserve-v007-caldera.glb",
}};
inline constexpr std::array<Asset,2> requiredShells{{
    {"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",839600},
    {"assets/models/white-house-interior/white-house-upper-west-caldera.glb",141656},
}};
inline constexpr std::array<Asset,6> sharedTextures{{
    {"assets/textures/wh-advertisement-v005-20b7dfd15fd78e5ea26e.png",78},
    {"assets/textures/wh-advertisement-v005-33922f43628c1c6d239e.png",78},
    {"assets/textures/wh-advertisement-v005-3e15f7ef152f82448247.png",78},
    {"assets/textures/wh-advertisement-v005-9705461a30a71b2f5b82.png",78},
    {"assets/textures/wh-advertisement-v005-9db5f27c99a53f2167bf.png",78},
    {"assets/textures/wh-advertisement-v005-c7ec2c78bad455c5c816.png",222846},
}};
inline constexpr std::array<Asset,15> requiredAssets{{
    {"assets/models/advertisements-v007/WH-advertisement-campaign-hoodford-reserve-v007-caldera.glb",16152},
    {"assets/models/advertisements-v007/WH-advertisement-campaign-mack-praniels-v007-caldera.glb",16136},
    {"assets/models/advertisements-v007/WH-advertisement-campaign-monkey-drank-v007-caldera.glb",16132},
    {"assets/models/advertisements-v007/WH-advertisement-campaign-northern-uncomfortability-v007-caldera.glb",16196},
    {"assets/models/advertisements-v007/WH-advertisement-campaign-pitos-v007-caldera.glb",16096},
    {"assets/textures/wh-ad-campaign-v007-hoodford-reserve-art-spec.png",1767932},
    {"assets/textures/wh-ad-campaign-v007-hoodford-reserve-plaque-spec.png",9107},
    {"assets/textures/wh-ad-campaign-v007-mack-praniels-art-spec.png",1551873},
    {"assets/textures/wh-ad-campaign-v007-mack-praniels-plaque-spec.png",10240},
    {"assets/textures/wh-ad-campaign-v007-monkey-drank-art-spec.png",1607105},
    {"assets/textures/wh-ad-campaign-v007-monkey-drank-plaque-spec.png",10009},
    {"assets/textures/wh-ad-campaign-v007-northern-uncomfortability-art-spec.png",1835083},
    {"assets/textures/wh-ad-campaign-v007-northern-uncomfortability-plaque-spec.png",12440},
    {"assets/textures/wh-ad-campaign-v007-pitos-art-spec.png",1788977},
    {"assets/textures/wh-ad-campaign-v007-pitos-plaque-spec.png",6016},
}};
inline constexpr std::array<Mount,5> mounts{{
    {"Northern Uncomfortability / main bar entry",0, {-10.300000f,1.300000f,-26.277999f}, 0.000000f, 0.684000f,0.982000f,0.058000f, {0.000000f,0.000000f,1.000000f}, 0.000000f, 124},
    {"Mack Praniels / west gaming gallery",1, {-44.200000f,1.300000f,8.978000f}, 3.141593f, 0.684000f,0.982000f,0.058000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 124},
    {"Monkey Drank / east entertainment wall",2, {48.339484f,1.300000f,1.500000f}, -1.570796f, 0.684000f,0.982000f,0.058000f, {-1.000000f,0.000000f,0.000000f}, 0.000000f, 124},
    {"Pitos / lobby gallery",3, {-12.000000f,1.300000f,16.877999f}, 3.141593f, 0.684000f,0.982000f,0.058000f, {0.000000f,0.000000f,-1.000000f}, 0.000000f, 124},
    {"Hoodford Reserve / upper west whiskey gallery",4, {-42.000000f,7.800000f,8.978000f}, 3.141593f, 0.684000f,0.982000f,0.058000f, {0.000000f,0.000000f,-1.000000f}, 5.440000f, 124},
}};
inline constexpr float maxProjection=.060001f;
inline bool filesPresent() {
    const auto valid=[](const Asset& a){
        std::error_code ec;
        return std::filesystem::is_regular_file(a.path,ec)&&
               std::filesystem::file_size(a.path,ec)==a.bytes&&!ec;
    };
    for(const auto& a:requiredShells)if(!valid(a) && !CombinedInteriorV011::matches(a.path)) {
        std::error_code ec;
        if(std::string_view(a.path)!="assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb" ||
           !std::filesystem::is_regular_file(a.path,ec) || std::filesystem::file_size(a.path,ec)!=905476 || ec) return false;
    }
    for(const auto& a:sharedTextures)if(!valid(a))return false;
    for(const auto& a:requiredAssets)if(!valid(a))return false;
    return true;
}
}
