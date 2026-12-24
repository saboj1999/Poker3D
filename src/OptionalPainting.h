#pragma once
#include <filesystem>

namespace Poker3D {
inline constexpr char paintingAtlasName[]="poker3d-big-lez-choomah-atlas.png";
inline bool paintingAtlasPresent(const std::filesystem::path& textureRoot) {
    std::error_code ec;
    return std::filesystem::is_regular_file(textureRoot/paintingAtlasName,ec);
}
}
