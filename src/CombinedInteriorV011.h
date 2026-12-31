#pragma once
#include <array>
#include <filesystem>
#include <cstdint>
#include <string_view>
namespace Poker3D::CombinedInteriorV011 {
struct Row {const char* path;std::uintmax_t bytes;};
inline constexpr std::array<Row,8> postimages{{
    {"assets/models/white-house-interior/white-house-ceiling-lower-central-caldera.glb",58908},
    {"assets/models/white-house-interior/white-house-ceiling-lower-east-caldera.glb",136524},
    {"assets/models/white-house-interior/white-house-ceiling-lower-west-caldera.glb",182076},
    {"assets/models/white-house-interior/white-house-ceiling-upper-east-caldera.glb",136540},
    {"assets/models/white-house-interior/white-house-ceiling-upper-west-caldera.glb",182076},
    {"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",513140},
    {"assets/models/white-house-interior/white-house-upper-east-caldera.glb",63684},
    {"assets/models/white-house-interior/white-house-upper-west-caldera.glb",73460},
 }};
// Runtime presence only, as with prior visual gates. Installer and packager
// check exact SHA256 of all postimages and dependencies before shipping.
inline bool complete(const std::filesystem::path& root=".") {
    for(const auto& r:postimages) {
        const auto p=root/r.path;std::error_code ec;
        const auto status=std::filesystem::symlink_status(p,ec);
        if(ec||!std::filesystem::is_regular_file(status)||
            std::filesystem::file_size(p,ec)!=r.bytes||ec) return false;
    }
    return true;
}
inline bool matches(std::string_view path,const std::filesystem::path& root=".") {
    for(const auto& r:postimages) if(path==r.path) return complete(root);
    return false;
}
}
