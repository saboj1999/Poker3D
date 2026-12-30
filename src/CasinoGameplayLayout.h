#pragma once
#include "EntrancePreviewState.h"
#include "CasinoBarLayout.h"
#include "MainBarLounge.h"
#include "SlotCabinetLayout.h"

namespace Poker3D {
struct CasinoGameplayLayout {
    // Ground-floor Revision 03; P1 is the legacy zero and calibrates the shell.
    static constexpr glm::vec3 loungeInShell{-4.f,0.f,-8.f};
    static constexpr glm::vec3 shellOrigin=-loungeInShell;
    static constexpr glm::vec3 lobbySpawn=EntrancePreview::interior.spawn+shellOrigin;
    static constexpr glm::vec3 floorCenter=glm::vec3(0,-.05f,-13.4f)+shellOrigin;
    static constexpr glm::vec3 floorHalf{49.f,.05f,31.f};
    static constexpr float maxCeiling=30.85f;
    // Stable IDs are independent of placement. P2 is in the west/north room,
    // R2 in the opposite east/north room; guests still face the +Z aisle.
    static constexpr std::array<glm::vec3,2> pokerOrigins{{
        shellOrigin+loungeInShell, shellOrigin+glm::vec3{-37.5f,0.f,-22.85f}
    }};
    static constexpr glm::vec3 rouletteInShell{3.95f,0.f,-13.45f};
    static constexpr std::array<glm::vec3,2> rouletteOrigins{{
        shellOrigin+rouletteInShell, shellOrigin+glm::vec3{36.6f,0.f,-22.85f}
    }};
    static constexpr glm::vec3 rouletteOrigin=rouletteOrigins[0];
    static constexpr glm::vec3 chessOrigin=shellOrigin+glm::vec3{-36.55f,0.f,5.13f};
    struct PreviewTable { const char* model; glm::vec3 origin; glm::vec3 bodyOffset; glm::vec3 bodyHalf; };
    // Baccarat west/south; Blackjack northwest and northeast in Grand Hall.
    // Keep the v005 +Z guest-facing orientation and floor-centered pivots.
    // Hull AABBs are conservative walk barriers; never use them for chip contacts.
    static constexpr std::array<PreviewTable,4> newGamePreviews{{
        {"assets/models/baccarat/baccarat-emerald.glb",shellOrigin+glm::vec3{-39.55f,0.f,-.1f},
            {0.f,.4275f,.207915f},{1.386f,.428f,.772f}},
        {"assets/models/blackjack/blackjack-emerald.glb",shellOrigin+glm::vec3{-8.4f,0.f,-16.95f},
            {0.f,.4255f,.1995f},{1.326f,.426f,.675f}},
        {"assets/models/baccarat/baccarat-emerald.glb",shellOrigin+glm::vec3{-32.6f,0.f,-.1f},
            {0.f,.4275f,.207915f},{1.386f,.428f,.772f}},
        {"assets/models/blackjack/blackjack-emerald.glb",shellOrigin+glm::vec3{8.4f,0.f,-21.35f},
            {0.f,.4255f,.1995f},{1.326f,.426f,.675f}},
    }};
    static constexpr glm::vec3 cardTableOrigin(unsigned variant,unsigned ordinal) {
        return newGamePreviews.at(ordinal*2u+variant).origin;
    }
    static constexpr std::array<const char*,28> shellModules{{
        "assets/models/white-house-interior/white-house-balcony-deck-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-01-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-02-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-03-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-04-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-05-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-06-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-07-caldera.glb",
        "assets/models/white-house-interior/white-house-balcony-railing-08-caldera.glb",
        "assets/models/white-house-interior/white-house-ceiling-lower-central-caldera.glb",
        "assets/models/white-house-interior/white-house-ceiling-lower-east-caldera.glb",
        "assets/models/white-house-interior/white-house-ceiling-lower-west-caldera.glb",
        "assets/models/white-house-interior/white-house-ceiling-upper-east-caldera.glb",
        "assets/models/white-house-interior/white-house-ceiling-upper-west-caldera.glb",
        "assets/models/white-house-interior/white-house-dome-panels-caldera.glb",
        "assets/models/white-house-interior/white-house-grand-stair-caldera.glb",
        "assets/models/white-house-interior/white-house-grand-stair-rail-01-caldera.glb",
        "assets/models/white-house-interior/white-house-grand-stair-rail-02-caldera.glb",
        "assets/models/white-house-interior/white-house-grand-stair-rail-03-caldera.glb",
        "assets/models/white-house-interior/white-house-grand-stair-rail-04-caldera.glb",
        "assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",
        "assets/models/white-house-interior/white-house-secondary-rail-01-caldera.glb",
        "assets/models/white-house-interior/white-house-secondary-rail-02-caldera.glb",
        "assets/models/white-house-interior/white-house-secondary-rail-03-caldera.glb",
        "assets/models/white-house-interior/white-house-secondary-rail-04-caldera.glb",
        "assets/models/white-house-interior/white-house-secondary-stair-caldera.glb",
        "assets/models/white-house-interior/white-house-upper-east-caldera.glb",
        "assets/models/white-house-interior/white-house-upper-west-caldera.glb",
    }};
    static constexpr float movementSpeed(bool casino,bool sprint) {return sprint ? (casino ? 4.2f : 3.8f) : 2.1f;}
    static bool permitsFeet(glm::vec3 world) {
        if(Slots::Cabinet::blocksAtFloor(world,0.f))return false;
        for(const auto center:rouletteOrigins) {
            const auto rel=world-center;
            if(std::abs(rel.x)<1.78f && std::abs(rel.z)<.96f) return false;
        }
        for(const auto& table:newGamePreviews) {
            const auto rel=world-table.origin-table.bodyOffset;
            if(std::abs(rel.x)<table.bodyHalf.x+.20f &&
               std::abs(rel.z)<table.bodyHalf.z+.20f) return false;
        }
        const auto p=world-shellOrigin;
        if(MainBarLounge::blocks(p))return false;
        for(const auto& box:CasinoBars::bodies)
            if(std::abs(p.x-box.center.x)<box.half.x+.20f &&
               std::abs(p.z-box.center.z)<box.half.z+.20f) return false;
        return EntrancePreview::walkable(EntrancePreview::Scene::Interior,p);
    }
};
}
