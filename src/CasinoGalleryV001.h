#pragma once
#include "CombinedInteriorV011.h"
// Optional render-only gallery, exact Rev13 wall and prior artwork.
#include <array>
#include <glm/vec3.hpp>
#include <filesystem>
namespace Poker3D::CasinoGalleryV001 {
struct Mount{const char* model;glm::vec3 shellPosition;float yaw;float width,height,depth;float faceScale;};
struct Pin{const char* path;unsigned bytes;const char* sha256;};
inline constexpr std::array<Mount,5> mounts{{
  {"assets/models/gallery-v001/wh-gallery-v001-coolidge-caldera.glb",{-48.33948400f,1.93000000f,-22.70000000f},1.57079633f,1.580000f,1.320000f,0.055000f,1.f},
  {"assets/models/gallery-v001/wh-gallery-v001-other-platform-caldera.glb",{11.60000000f,1.85000000f,16.87800000f},3.14159265f,0.897000f,1.081000f,0.055000f,1.15f},
  {"assets/models/gallery-v001/wh-gallery-v001-bush-committee-caldera.glb",{-7.25000000f,1.85000000f,16.87800000f},3.14159265f,0.897000f,1.081000f,0.055000f,1.15f},
  {"assets/models/gallery-v001/wh-gallery-v001-after-the-signal-caldera.glb",{13.25000000f,1.85000000f,16.87800000f},3.14159265f,0.897000f,1.081000f,0.055000f,1.15f},
  {"assets/models/gallery-v001/wh-gallery-v001-memory-circuit-caldera.glb",{-10.25000000f,1.85000000f,16.87800000f},3.14159265f,0.897000f,1.081000f,0.055000f,1.15f},
}};
inline constexpr std::array<Pin,14> pins{{
  {"assets/models/gallery-v001/wh-gallery-v001-after-the-signal-caldera.glb",18700,"cbaa9c5b622f65c99f8dd3ec54786cd3b65afba7c37c91403873789941870698"},
  {"assets/models/gallery-v001/wh-gallery-v001-bush-committee-caldera.glb",18692,"019b304f993670097bce59a30287f060ef9752ce8d20c11400ca3105e3d95042"},
  {"assets/models/gallery-v001/wh-gallery-v001-coolidge-caldera.glb",20620,"79fa2f7a9cdd28bab0819579a8a85cecb9fa4c1b7f03e8232e2dcf5e42678057"},
  {"assets/models/gallery-v001/wh-gallery-v001-memory-circuit-caldera.glb",18692,"a930ea95da2d7b41be0f1c1a7a30218651d08efa8f1b45ab2e68f6fed20c7076"},
  {"assets/models/gallery-v001/wh-gallery-v001-other-platform-caldera.glb",18692,"8a6b3c28d124eff4353f454aef86d3ef1a5157ccd6c3d685784a1eb09e18b7dd"},
  {"assets/textures/wh-gallery-v001-after-the-signal.png",824316,"54280a070a43b86cd9be37a61d64fb43faeed57234efc149a9fe69e546a3c3dd"},
  {"assets/textures/wh-gallery-v001-antique-brass.png",86,"328a024f2c405df56520ddd3bc341c1539815ead68adc710c573e6fb886c7726"},
  {"assets/textures/wh-gallery-v001-bush-committee.png",822243,"ee62d4ca01ad56af724f08538b1547d113c3525fe2c7c7e93affadfca0464d5e"},
  {"assets/textures/wh-gallery-v001-coolidge-art.png",2329174,"0164bb150c43b9ccb048d4be4b3a0b867ead21fb2b75042427252ec9f9f8bb3a"},
  {"assets/textures/wh-gallery-v001-coolidge-plaque.png",15463,"e62010aa051da05c1000fa488d5909b2b286ab706a6496a45068009e861df7e4"},
  {"assets/textures/wh-gallery-v001-memory-circuit.png",818358,"a890f0179e9add61994df240a200fb1a32b556b43a28ed915fd65769f1bd59f0"},
  {"assets/textures/wh-gallery-v001-other-platform.png",866202,"1f525664badb6b3dcddc97d2734c249d1172fe5563ec158899ca62d6467debd8"},
  {"assets/textures/wh-gallery-v001-recess.png",86,"de7bba1a4c834266a3b125330aa8e98ddf8c1a7045e612c7cd1eb203405cb67f"},
  {"assets/textures/wh-gallery-v001-walnut.png",105,"655096cdecb548ffec67faa5e6448ba95e76ec0d7af16f48894d90304a3a141f"},
}};
inline constexpr Pin reviewedShell{"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",905476,"a90e3060cd66d32cb4bca0aaa7871a60b73d6b07169e24ed6dc4a573a322e22c"};
// All artwork is optional. An incomplete or stale display does not load
// or affect other walls / sign overlays. Installer and packaging prove hashes.
inline bool filesPresent(const std::filesystem::path& root=".") {
    const auto valid=[&](const Pin& pin){
        const auto file=root/pin.path;std::error_code ec;
        const auto status=std::filesystem::symlink_status(file,ec);
        if(ec||!std::filesystem::is_regular_file(status))return false;
        return std::filesystem::file_size(file,ec)==pin.bytes&&!ec;
    };
    if(!valid(reviewedShell) && !CombinedInteriorV011::matches(reviewedShell.path,root))return false;
    for(const auto& pin:pins)if(!valid(pin))return false;
    return true;
}
}
