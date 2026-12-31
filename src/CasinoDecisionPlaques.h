#pragma once
#include "CombinedInteriorV011.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <glm/vec3.hpp>
namespace Poker3D::CasinoDecisionPlaques {
struct Asset {const char* path; std::uintmax_t bytes;};
struct Mount { const char* model; glm::vec3 shellPosition; float yaw; };
inline constexpr std::array<Asset,6> assets{{
    {"assets/models/decision-wayfinding/wh-decision-plaque-east-v001-caldera.glb", 19640},
    {"assets/models/decision-wayfinding/wh-decision-plaque-south-v001-caldera.glb", 19644},
    {"assets/models/decision-wayfinding/wh-decision-plaque-west-v001-caldera.glb", 19640},
    {"assets/textures/wh-decision-plaque-east-v001.png", 12045},
    {"assets/textures/wh-decision-plaque-south-v001.png", 14627},
    {"assets/textures/wh-decision-plaque-west-v001.png", 15342},
}};
inline constexpr std::array<Mount,3> mounts{{
    {"assets/models/decision-wayfinding/wh-decision-plaque-west-v001-caldera.glb", {-17.035733419f, 1.880000001f, -15.284466319f}, 1.063697812f},
    {"assets/models/decision-wayfinding/wh-decision-plaque-east-v001-caldera.glb", {17.200038900f, 1.880000001f, -14.988716745f}, -1.063697682f},
    {"assets/models/decision-wayfinding/wh-decision-plaque-south-v001-caldera.glb", {-18.451257352f, 1.880000000f, 10.323791375f}, 0.785397700f},
}};
inline bool filesPresent(const std::filesystem::path& root = ".") {
    unsigned found=0;
    for(const auto& asset:assets) {
        const auto p=root/asset.path;
        if(std::filesystem::exists(p)) ++found;
    }
    if(!found) return false; // No overlay is an intentional baseline.
    if(found!=assets.size()) throw std::runtime_error("Incomplete decision plaque overlay.");
    for(const auto& asset:assets) {
        const auto p=root/asset.path;
        if(std::filesystem::is_symlink(p)||!std::filesystem::is_regular_file(p)||std::filesystem::file_size(p)!=asset.bytes)
            throw std::runtime_error("Decision plaque asset differs from expected size/type.");
    }
    const auto shell=root/"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb";
    if(std::filesystem::is_symlink(shell)||!std::filesystem::is_regular_file(shell))
        throw std::runtime_error("Decision plaque shell missing.");
    const auto bytes=std::filesystem::file_size(shell);
    if(bytes!=496316 && bytes!=839600 && bytes!=905476 && !CombinedInteriorV011::matches("assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",root))
        throw std::runtime_error("Decision plaque shell has unknown layout size.");
    return true; // Installer and package perform exact SHA256 verification.
}
} // namespace Poker3D::CasinoDecisionPlaques
