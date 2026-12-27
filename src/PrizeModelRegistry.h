#pragma once
#include <array>
#include <string_view>
#include <glm/vec3.hpp>
namespace Poker3D::PrizeModels {
struct Entry { const char* sku; const char* path; glm::vec3 grip; };
inline constexpr std::array<Entry,26> entries{{
    {"novelty-cigar-band","assets/models/prize-items/cigar-band-caldera.glb",{0.00000f,0.00972f,-0.00014f}},
    {"novelty-cigar","assets/models/prize-items/cigar-caldera.glb",{0.03290f,0.00922f,0.00003f}},
    {"novelty-cigarette-fartbreathe","assets/models/prize-items/cigarette-fartbreathe-caldera.glb",{0.02570f,0.00406f,-0.00000f}},
    {"novelty-cigarette-pack-fartbreathe","assets/models/prize-items/cigarette-pack-fartbreathe-caldera.glb",{0.00000f,0.04300f,-0.00000f}},
    {"novelty-cigarette-pack-tiger","assets/models/prize-items/cigarette-pack-tiger-caldera.glb",{0.00000f,0.04300f,-0.00000f}},
    {"novelty-cigarette-tiger","assets/models/prize-items/cigarette-tiger-caldera.glb",{0.02570f,0.00406f,-0.00000f}},
    {"novelty-confetti-popper","assets/models/prize-items/confetti-popper-caldera.glb",{0.00000f,0.00345f,-0.00000f}},
    {"novelty-inert-orange-tip-toy","assets/models/prize-items/inert-orange-tip-toy-caldera.glb",{-0.07475f,0.03466f,-0.00000f}},
    {"novelty-paper-airplane","assets/models/prize-items/paper-airplane-centered.glb",{-.022f,.00510f,0.f}},
    {"novelty-rubber-chicken","assets/models/prize-items/rubber-chicken-centered.glb",{-.05606f,-.0500f,0.f}},
    {"novelty-whoopee-cushion","assets/models/prize-items/whoopee-cushion-caldera.glb",{-0.00136f,0.01900f,-0.00545f}},
    {"bouncy-ball-large","assets/models/prize-items/bouncy-ball-large-centered.glb",{0.f,0.f,0.f}},
    {"bouncy-ball-medium","assets/models/prize-items/bouncy-ball-medium-centered.glb",{0.f,0.f,0.f}},
    {"bouncy-ball-small","assets/models/prize-items/bouncy-ball-small-centered.glb",{0.f,0.f,0.f}},
    {"spray-paint-can","assets/models/prize-items/spray-paint-can-caldera.glb",{0.00000f,0.07700f,0.00000f}},
    {"squeaky-hammer","assets/models/prize-items/squeaky-hammer-centered.glb",{0.f,-.0615f,0.f}},
    {"novelty-cigarillo-pack-crack-blow","assets/models/prize-items/cigarillo-pack-crack-blow-caldera.glb",{0.0000000f,0.0680000f,0.0000000f}},
    {"novelty-cigarillo-crack-blow","assets/models/prize-items/cigarillo-crack-blow-caldera.glb",{0.0420000f,0.0056870f,0.0000460f}},
    {"novelty-whoopee-cushion-burgundy","assets/models/prize-items/whoopee-cushion-burgundy-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-charcoal","assets/models/prize-items/whoopee-cushion-charcoal-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-cream","assets/models/prize-items/whoopee-cushion-cream-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-green","assets/models/prize-items/whoopee-cushion-green-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    // Native collider center (0, .055, -.014) is rebased in the mesh and subtracted from the original grip.
    {"rubber-duck","assets/models/prize-base/rubber-duck-centered.glb",{0.f,-.015f,.014f}},
    {"pistol","assets/models/prize-base/pistol-caldera.glb",{0.0000f,0.0570f,-0.0390f}},
    {"vesper","assets/models/prize-vesper/vesper-caldera.glb",{0.f,.0476956f,-.08017288f}},
    {"grenade","assets/models/prize-base/grenade-caldera.glb",{0.0000f,0.0500f,0.0000f}},
}};
inline constexpr const Entry* find(std::string_view sku) {
    for(const auto& e:entries) if(e.sku==sku) return &e;
    return nullptr;
}
}
