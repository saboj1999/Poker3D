#pragma once
#include "CombinedInteriorV011.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include "ServiceQueues.h"
namespace Poker3D::PrizeStaticDisplayV001 {
struct Asset {const char* path;std::uintmax_t bytes;};
struct Mount {const char* model;glm::vec3 position;float yaw;};
// Display-only actual approved 15 static props + nine supports in a single
// grouped GLB and two independent neutral stock-directory signs. No game IDs.
inline constexpr std::array<Mount,3> mounts{{
    {"assets/models/prize-stock-directory/wh-prize-shelf-static-v001-caldera.glb",ServiceQueues::prize.origin,ServiceQueues::prize.yaw},
    {"assets/models/prize-stock-directory/wh-prize-stock-directory-tobacco-v001-caldera.glb",{-13.1641312f,1.89f,6.2512907f},ServiceQueues::prize.yaw},
    {"assets/models/prize-stock-directory/wh-prize-stock-directory-new-display-v001-caldera.glb",{-12.3871021f,1.89f,7.6499423f},ServiceQueues::prize.yaw},
}};
inline constexpr std::array<Asset,56> required{{
    {"assets/models/regular-prize-exchange/WH-Regular-Prize-Exchange-v004-combined-caldera.glb",1219896},
    {"assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",905476},
    {"assets/models/prize-stock-directory/wh-prize-shelf-static-v001-caldera.glb",1178884},
    {"assets/models/prize-stock-directory/wh-prize-stock-directory-new-display-v001-caldera.glb",5144},
    {"assets/models/prize-stock-directory/wh-prize-stock-directory-tobacco-v001-caldera.glb",5136},
    {"assets/textures/prize-v005-cigarillo-natural-leaf-v005.png",665821},
    {"assets/textures/prize-v005-cream-tip-visual-v005.png",83},
    {"assets/textures/prize-v005-fartbreathe-flecked-cork-v005.png",220632},
    {"assets/textures/prize-v005-fartbreathe-natural-paper-v005.png",333827},
    {"assets/textures/prize-v005-filter-end-pale-fibrous-game-surface-v005.png",83},
    {"assets/textures/prize-v005-natural-closed-leaf-cut-edge-v005.png",42911},
    {"assets/textures/prize-v005-tiger-natural-paper-v005.png",318774},
    {"assets/textures/prize-v005-unlit-visual-cut-end-v005.png",42922},
    {"assets/textures/wh-prize-display-neutral-support-v001.png",78},
    {"assets/textures/wh-prize-souvenir-v002-black.png",77},
    {"assets/textures/wh-prize-souvenir-v002-brass.png",77},
    {"assets/textures/wh-prize-souvenir-v002-dice-case.png",7917},
    {"assets/textures/wh-prize-souvenir-v002-die-1.png",913},
    {"assets/textures/wh-prize-souvenir-v002-die-2.png",1077},
    {"assets/textures/wh-prize-souvenir-v002-die-3.png",1180},
    {"assets/textures/wh-prize-souvenir-v002-die-4.png",1220},
    {"assets/textures/wh-prize-souvenir-v002-die-5.png",1332},
    {"assets/textures/wh-prize-souvenir-v002-die-6.png",1401},
    {"assets/textures/wh-prize-souvenir-v002-emerald.png",77},
    {"assets/textures/wh-prize-souvenir-v002-gold.png",77},
    {"assets/textures/wh-prize-souvenir-v002-ivory.png",78},
    {"assets/textures/wh-prize-souvenir-v002-keyring-face.png",19333},
    {"assets/textures/wh-prize-souvenir-v002-steel.png",77},
    {"assets/textures/wh-prize-souvenir-v002-trophy-plaque.png",11601},
    {"assets/textures/wh-prize-souvenir-v002-walnut.png",77},
    {"assets/textures/wh-prize-souvenir-v005-accent.png",77},
    {"assets/textures/wh-prize-souvenir-v005-black.png",77},
    {"assets/textures/wh-prize-souvenir-v005-buul-back.png",27578},
    {"assets/textures/wh-prize-souvenir-v005-buul-front.png",22033},
    {"assets/textures/wh-prize-souvenir-v005-buul-mark.png",2504},
    {"assets/textures/wh-prize-souvenir-v005-buul-side.png",7406},
    {"assets/textures/wh-prize-souvenir-v005-clay.png",77},
    {"assets/textures/wh-prize-souvenir-v005-graphite.png",77},
    {"assets/textures/wh-prize-souvenir-v005-ivory.png",78},
    {"assets/textures/wh-prize-souvenir-v005-offs-front.png",27867},
    {"assets/textures/wh-prize-souvenir-v005-offs-shell.png",77},
    {"assets/textures/wh-prize-souvenir-v005-offs-side.png",8117},
    {"assets/textures/wh-prize-souvenir-v005-paper.png",78},
    {"assets/textures/wh-prize-souvenir-v005-poonorts-back.png",29271},
    {"assets/textures/wh-prize-souvenir-v005-poonorts-front.png",26823},
    {"assets/textures/wh-prize-souvenir-v005-poonorts-side.png",9207},
    {"assets/textures/wh-prize-souvenir-v005-slate.png",77},
    {"assets/textures/wh-prize-souvenir-v005-steel.png",78},
    {"assets/textures/wh-prize-souvenir-v005-wyn-alt-front.png",33340},
    {"assets/textures/wh-prize-souvenir-v005-wyn-alt-side.png",11210},
    {"assets/textures/wh-prize-souvenir-v005-wyn-front.png",33696},
    {"assets/textures/wh-prize-souvenir-v005-wyn-side.png",11332},
    {"assets/textures/wh-prize-stock-directory-new-display-v001.png",296344},
    {"assets/textures/wh-prize-stock-directory-tobacco-v001.png",193005},
    {"assets/textures/wh-stock-directory-brass-spec.png",78},
    {"assets/textures/wh-stock-directory-walnut-spec.png",78},
}};
inline bool filesPresent() {
    const auto valid=[](const Asset& a){std::error_code ec;return std::filesystem::is_regular_file(a.path,ec)&&std::filesystem::file_size(a.path,ec)==a.bytes&&!ec;};
    for(const auto& a:required)if(!valid(a) && !CombinedInteriorV011::matches(a.path))return false;
    return true;
}
}
