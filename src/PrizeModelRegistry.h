#pragma once
#include <array>
#include <string_view>
#include <glm/vec3.hpp>
namespace Poker3D::PrizeModels {
struct Entry { const char* sku; const char* path; glm::vec3 grip; };
inline constexpr std::array<Entry,25> entries{{
    {"novelty-cigar-band","assets/models/prize-novelty-pack/novelty-cigar-band-caldera.glb",{0.00000f,0.00972f,-0.00014f}},
    {"novelty-cigar","assets/models/prize-novelty-pack/novelty-cigar-caldera.glb",{0.03290f,0.00922f,0.00003f}},
    {"novelty-cigarette-fartbreathe","assets/models/prize-novelty-pack/novelty-cigarette-fartbreathe-caldera.glb",{0.02570f,0.00406f,-0.00000f}},
    {"novelty-cigarette-pack-fartbreathe","assets/models/prize-novelty-pack/novelty-cigarette-pack-fartbreathe-caldera.glb",{0.00000f,0.04300f,-0.00000f}},
    {"novelty-cigarette-pack-tiger","assets/models/prize-novelty-pack/novelty-cigarette-pack-tiger-caldera.glb",{0.00000f,0.04300f,-0.00000f}},
    {"novelty-cigarette-tiger","assets/models/prize-novelty-pack/novelty-cigarette-tiger-caldera.glb",{0.02570f,0.00406f,-0.00000f}},
    {"novelty-confetti-popper","assets/models/prize-novelty-pack/novelty-confetti-popper-caldera.glb",{0.00000f,0.00345f,-0.00000f}},
    {"novelty-inert-orange-tip-toy","assets/models/prize-novelty-pack/novelty-inert-orange-tip-toy-caldera.glb",{-0.07475f,0.03466f,-0.00000f}},
    {"novelty-paper-airplane","assets/models/prize-novelty-pack/novelty-paper-airplane-caldera.glb",{-0.02200f,0.01820f,-0.00000f}},
    {"novelty-rubber-chicken","assets/models/prize-novelty-pack/novelty-rubber-chicken-caldera.glb",{-0.05606f,0.12800f,-0.00000f}},
    {"novelty-whoopee-cushion","assets/models/prize-novelty-pack/novelty-whoopee-cushion-caldera.glb",{-0.00136f,0.01900f,-0.00545f}},
    {"bouncy-ball-large","assets/models/prize-prop-pack/bouncy-ball-large-caldera.glb",{0.00000f,0.05000f,0.00000f}},
    {"bouncy-ball-medium","assets/models/prize-prop-pack/bouncy-ball-medium-caldera.glb",{0.00000f,0.03600f,0.00000f}},
    {"bouncy-ball-small","assets/models/prize-prop-pack/bouncy-ball-small-caldera.glb",{0.00000f,0.02250f,0.00000f}},
    {"spray-paint-can","assets/models/prize-prop-pack/spray-paint-can-caldera.glb",{0.00000f,0.07700f,0.00000f}},
    {"squeaky-hammer","assets/models/prize-prop-pack/squeaky-hammer-caldera.glb",{0.00000f,0.07800f,0.00000f}},
    {"novelty-cigarillo-pack-crack-blow","assets/models/prize-novelty-pack/novelty-cigarillo-pack-crack-blow-caldera.glb",{0.0000000f,0.0680000f,0.0000000f}},
    {"novelty-cigarillo-crack-blow","assets/models/prize-novelty-pack/novelty-cigarillo-crack-blow-caldera.glb",{0.0420000f,0.0056870f,0.0000460f}},
    {"novelty-whoopee-cushion-burgundy","assets/models/prize-novelty-pack/novelty-whoopee-cushion-burgundy-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-charcoal","assets/models/prize-novelty-pack/novelty-whoopee-cushion-charcoal-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-cream","assets/models/prize-novelty-pack/novelty-whoopee-cushion-cream-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"novelty-whoopee-cushion-green","assets/models/prize-novelty-pack/novelty-whoopee-cushion-green-caldera.glb",{-0.0013650f,0.0190000f,-0.0054500f}},
    {"rubber-duck","assets/models/prize-base/rubber-duck-caldera.glb",{0.0000f,0.0400f,0.0000f}},
    {"pistol","assets/models/prize-base/pistol-caldera.glb",{0.0000f,0.0570f,-0.0390f}},
    {"grenade","assets/models/prize-base/grenade-caldera.glb",{0.0000f,0.0500f,0.0000f}},
}};
inline constexpr const Entry* find(std::string_view sku) {
    for(const auto& e:entries) if(e.sku==sku) return &e;
    return nullptr;
}
}
