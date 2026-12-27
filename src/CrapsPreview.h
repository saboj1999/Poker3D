#pragma once
#include "CasinoGameplayLayout.h"
#include "ChairCollisions.h"
#include <string_view>

namespace Poker3D::CrapsPreview {
using ChairCollisions::Box;
// Rev03 downstairs East South Room. Independent of the upstairs Reserve
// placeholder and the existing casino table IDs. Validated on the v031 shell.
inline constexpr glm::vec3 shell{39.4f,0.f,.98f};
inline constexpr glm::vec3 origin=shell+CasinoGameplayLayout::shellOrigin;
inline constexpr std::array<const char*,3> models{{
    "assets/models/craps/craps-regular-caldera.glb",
    "assets/models/craps/craps-regular-rail-stitch-caldera.glb",
    "assets/models/craps/craps-regular-drink-holders-caldera.glb"
}};
inline constexpr std::array<const char*,12> textures{{
    "assets/textures/wh-craps-v003-stained-walnut.png",
    "assets/textures/wh-craps-v003-antique-brass.png",
    "assets/textures/wh-craps-v003-pyramid-end-rubber.png",
    "assets/textures/wh-craps-v003-dark-bumper-side.png",
    "assets/textures/wh-craps-v003-black-leather.png",
    "assets/textures/wh-craps-v003-regular-felt.png",
    "assets/textures/wh-craps-v003-recessed-plinth-black.png",
    "assets/textures/wh-craps-v003-black-walnut-recess.png",
    "assets/textures/wh-craps-v003-dark-bronze-bracket-shadow.png",
    "assets/textures/wh-craps-v003-craps-holder-aged-brass.png",
    "assets/textures/wh-craps-v003-wh-coaster-exact-roulette-v022.png",
    "assets/textures/wh-craps-v003-craps-regular-rail-stitch-thread.png"
}};
template<class Exists> bool available(Exists exists) {
    return std::all_of(models.begin(),models.end(),exists) &&
           std::all_of(textures.begin(),textures.end(),exists);
}
// Floor-anchored, glTF +Y up. Derived from the authored collision GLBs and
// placement manifest. Existing SDK static boxes approximate the trough;
// this is scenery obstruction, not a die/cup contact setup.
inline constexpr float felt=.886f, top=1.15f;
inline constexpr glm::vec2 outside{2.07f,.89f}, inside{1.916f,.666f};
constexpr Box cuboid(glm::vec3 center,glm::vec3 half) { return {origin+center,half}; }
constexpr Box holder(float x,float z) {return cuboid({x,.955f,z},{.042f,.041f,.043f});}
inline constexpr std::array<Box,9> bodies{{
    cuboid({0,felt*.5f,0},{outside.x,felt*.5f,outside.y}),
    cuboid({ (outside.x+inside.x)*.5f,(felt+top)*.5f,0},{(outside.x-inside.x)*.5f,(top-felt)*.5f,inside.y}),
    cuboid({-(outside.x+inside.x)*.5f,(felt+top)*.5f,0},{(outside.x-inside.x)*.5f,(top-felt)*.5f,inside.y}),
    cuboid({0,(felt+top)*.5f, (outside.y+inside.y)*.5f},{outside.x,(top-felt)*.5f,(outside.y-inside.y)*.5f}),
    cuboid({0,(felt+top)*.5f,-(outside.y+inside.y)*.5f},{outside.x,(top-felt)*.5f,(outside.y-inside.y)*.5f}),
    holder(-.64f,-.945f),holder(.64f,-.945f),holder(-.64f,.945f),holder(.64f,.945f)
}};
// Ignore elevated floors: the upper Reserve navigation remains unchanged.
inline bool blocksFeet(bool installed,glm::vec3 feet) {
    return installed && feet.y<origin.y+top && feet.y>=origin.y-.06f &&
           ChairCollisions::blocks(bodies,feet);
}
inline bool blocksCamera(bool installed,glm::vec3 p,float radius) {
    return installed && std::any_of(bodies.begin(),bodies.end(),[&](const auto& b){
        return glm::all(glm::lessThan(glm::abs(p-b.center),b.half+glm::vec3(radius)));
    });
}
// Converted from Blender (x,z,-y); these are clearance witnesses, never
// chairs or interaction triggers. Last entry is the dealer.
inline constexpr std::array<glm::vec3,5> stands{{
    {-1.05f,0,1.25f},{1.05f,0,1.25f},{-1.05f,0,-1.25f},
    {1.05f,0,-1.25f},{0,0,-1.25f}
}};
}
