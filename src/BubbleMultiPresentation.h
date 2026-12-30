#pragma once
// Generated from exact approved V003 world face UVs and actual extracted module
// pins. Review-only contract, not wired into native app or installer.
#include "BubbleMultiPlacement.h"
#include "DecoHudArt.h"
#include <glm/gtc/matrix_transform.hpp>
#include <filesystem>
#include <numbers>
#include <string>
#include <vector>
namespace Poker3D::BubbleMultiPresentation {
using BubbleMultiMachine::Id;
using BubbleMultiMachine::validId;
enum class Role { Display,Help,Roll,Leave };
struct Face {
    Id machine;unsigned station;Role role;
    glm::vec3 tl,tr,bl,br,normal;
    constexpr glm::vec3 at(float u,float v)const{return tl+(tr-tl)*u+(bl-tl)*v;}
};

inline constexpr std::array<Face,20> faces{{
    {Id::Crown,0,Role::Display,{0.354999989f,1.177312493f,-0.769999981f},{-0.354999989f,1.177312493f,-0.769999981f},{0.354999989f,1.081687450f,-1.110000014f},{-0.354999989f,1.081687450f,-1.110000014f},{0.000000000f,0.962666392f,-0.270690560f}},
    {Id::Crown,0,Role::Help,{-0.160999998f,1.073484421f,-1.192499995f},{-0.298999995f,1.073484421f,-1.192499995f},{-0.160999998f,1.052390575f,-1.267500043f},{-0.298999995f,1.052390575f,-1.267500043f},{0.000000000f,0.962666392f,-0.270690560f}},
    {Id::Crown,0,Role::Roll,{0.068999998f,1.073484421f,-1.192499995f},{-0.068999998f,1.073484421f,-1.192499995f},{0.068999998f,1.052390575f,-1.267500043f},{-0.068999998f,1.052390575f,-1.267500043f},{0.000000000f,0.962666392f,-0.270690560f}},
    {Id::Crown,0,Role::Leave,{0.298999995f,1.073484421f,-1.192499995f},{0.160999998f,1.073484421f,-1.192499995f},{0.298999995f,1.052390575f,-1.267500043f},{0.160999998f,1.052390575f,-1.267500043f},{0.000000000f,0.962666392f,-0.270690560f}},
    {Id::Crown,1,Role::Display,{-0.769999981f,1.177312493f,-0.354999989f},{-0.769999981f,1.177312493f,0.354999989f},{-1.110000014f,1.081687450f,-0.354999989f},{-1.110000014f,1.081687450f,0.354999989f},{-0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,1,Role::Help,{-1.192499995f,1.073484421f,0.160999998f},{-1.192499995f,1.073484421f,0.298999995f},{-1.267500043f,1.052390575f,0.160999998f},{-1.267500043f,1.052390575f,0.298999995f},{-0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,1,Role::Roll,{-1.192499995f,1.073484421f,-0.068999998f},{-1.192499995f,1.073484421f,0.068999998f},{-1.267500043f,1.052390575f,-0.068999998f},{-1.267500043f,1.052390575f,0.068999998f},{-0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,1,Role::Leave,{-1.192499995f,1.073484421f,-0.298999995f},{-1.192499995f,1.073484421f,-0.160999998f},{-1.267500043f,1.052390575f,-0.298999995f},{-1.267500043f,1.052390575f,-0.160999998f},{-0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,2,Role::Display,{-0.354999989f,1.177312493f,0.769999981f},{0.354999989f,1.177312493f,0.769999981f},{-0.354999989f,1.081687450f,1.110000014f},{0.354999989f,1.081687450f,1.110000014f},{0.000000000f,0.962666392f,0.270690560f}},
    {Id::Crown,2,Role::Help,{0.160999998f,1.073484421f,1.192499995f},{0.298999995f,1.073484421f,1.192499995f},{0.160999998f,1.052390575f,1.267500043f},{0.298999995f,1.052390575f,1.267500043f},{0.000000000f,0.962666392f,0.270690560f}},
    {Id::Crown,2,Role::Roll,{-0.068999998f,1.073484421f,1.192499995f},{0.068999998f,1.073484421f,1.192499995f},{-0.068999998f,1.052390575f,1.267500043f},{0.068999998f,1.052390575f,1.267500043f},{0.000000000f,0.962666392f,0.270690560f}},
    {Id::Crown,2,Role::Leave,{-0.298999995f,1.073484421f,1.192499995f},{-0.160999998f,1.073484421f,1.192499995f},{-0.298999995f,1.052390575f,1.267500043f},{-0.160999998f,1.052390575f,1.267500043f},{0.000000000f,0.962666392f,0.270690560f}},
    {Id::Crown,3,Role::Display,{0.769999981f,1.177312493f,0.354999989f},{0.769999981f,1.177312493f,-0.354999989f},{1.110000014f,1.081687450f,0.354999989f},{1.110000014f,1.081687450f,-0.354999989f},{0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,3,Role::Help,{1.192499995f,1.073484421f,-0.160999998f},{1.192499995f,1.073484421f,-0.298999995f},{1.267500043f,1.052390575f,-0.160999998f},{1.267500043f,1.052390575f,-0.298999995f},{0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,3,Role::Roll,{1.192499995f,1.073484421f,0.068999998f},{1.192499995f,1.073484421f,-0.068999998f},{1.267500043f,1.052390575f,0.068999998f},{1.267500043f,1.052390575f,-0.068999998f},{0.270690560f,0.962666392f,0.000000000f}},
    {Id::Crown,3,Role::Leave,{1.192499995f,1.073484421f,0.298999995f},{1.192499995f,1.073484421f,0.160999998f},{1.267500043f,1.052390575f,0.298999995f},{1.267500043f,1.052390575f,0.160999998f},{0.270690560f,0.962666392f,0.000000000f}},
    {Id::Personal,0,Role::Display,{0.375000000f,1.160529375f,0.010000000f},{-0.375000000f,1.160529375f,0.010000000f},{0.375000000f,1.060529470f,-0.330000013f},{-0.375000000f,1.060529470f,-0.330000013f},{0.000000000f,0.959359169f,-0.282187998f}},
    {Id::Personal,0,Role::Help,{-0.160999998f,1.051264763f,-0.412499994f},{-0.298999995f,1.051264763f,-0.412499994f},{-0.160999998f,1.029205918f,-0.487500012f},{-0.298999995f,1.029205918f,-0.487500012f},{0.000000000f,0.959359169f,-0.282187998f}},
    {Id::Personal,0,Role::Roll,{0.068999998f,1.051264763f,-0.412499994f},{-0.068999998f,1.051264763f,-0.412499994f},{0.068999998f,1.029205918f,-0.487500012f},{-0.068999998f,1.029205918f,-0.487500012f},{0.000000000f,0.959359169f,-0.282187998f}},
    {Id::Personal,0,Role::Leave,{0.298999995f,1.051264763f,-0.412499994f},{0.160999998f,1.051264763f,-0.412499994f},{0.298999995f,1.029205918f,-0.487500012f},{0.160999998f,1.029205918f,-0.487500012f},{0.000000000f,0.959359169f,-0.282187998f}},
}};
struct Die {Id machine;unsigned die;glm::vec3 sample,settled;std::array<unsigned,6> values;};
inline constexpr std::array<Die,4> dice{{
    {Id::Crown,0,{-0.104999997f,1.190000057f,0.045000002f},{-0.104999997f,1.184000053f,0.045000002f},{1,6,4,3,5,2}},
    {Id::Crown,1,{0.104999997f,1.190000057f,-0.064999998f},{0.104999997f,1.184000053f,-0.064999998f},{1,6,2,5,4,3}},
    {Id::Personal,0,{-0.104999997f,1.445000052f,0.294999987f},{-0.104999997f,1.439000048f,0.294999987f},{1,6,4,3,5,2}},
    {Id::Personal,1,{0.104999997f,1.445000052f,0.185000002f},{0.104999997f,1.439000048f,0.185000002f},{1,6,2,5,4,3}},
}};
struct Pin {const char* path;std::uintmax_t bytes;const char* sha256;};
inline constexpr std::array<Pin,56> assetPins{{
    { "assets/models/bubble-multi-v001/wh-bubble-crown-cabinet-caldera.glb",677176,"c3b55118adcf7c7a23aefb01f355a79b85dcf7f390e485f476ab48237bb27b0f"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-die-a-caldera.glb",49176,"e6693da7e613801c2c21ac28f1f57dd4f6245baee0f647153f3a2357600dbdc4"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-die-b-caldera.glb",49176,"b69cd183cf234ea65ecd9e16f608d7171cf707083363ce11a33c72213d18bb36"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-glass-caldera.glb",20212,"f26b8079488783c9b67ad162ae9dfc665da1bcfbd90cdf80ed78e71ff5853ec1"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s0-display-live-caldera.glb",1616,"6d0bcb333f4cfa97d4aa4db8a02ae7e7633c1655a91ed45e85fc5545c22d67af"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s0-display-offline-caldera.glb",1632,"444d728b3aca3a64d3c78421469ed5f0ca6c96c216a473eba45a91e72f85a6fd"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s0-help-caldera.glb",10220,"e93b9b6755a4e4962fe4fb276f9d3e0d3c6f4540dd03984a7a1e57828346af78"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s0-leave-caldera.glb",10224,"74d1497aed33240ef234e9375d1348ba3a87db1d5dd16313310b7580574a9687"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s0-roll-caldera.glb",10220,"e5c00c5dcd4febc4457311c8ffef08e72b27f514776deca484ecdc2fbf5ba1d9"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s1-display-live-caldera.glb",1616,"e282448f8e48f0d88004731b1796bd5b352e54b3d2df1ab89d9d5afac6d203c5"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s1-display-offline-caldera.glb",1632,"38c862dbbe6f93d9975a1fac6b1f272be31a7453e55e1f08e6f964932aade508"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s1-help-caldera.glb",10224,"88beff8b90569b0f269cfb48f3179edba7560c0b6dbc51e101bb1534c069ef7a"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s1-leave-caldera.glb",10224,"5e4905d17f32cc1315d7a39ee91dab7283ee38745117395aa5d304af6d22aeca"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s1-roll-caldera.glb",10224,"5503818c6f8b67d034a53ed1710b7dd76876ee53f7ec81a99d02baf8e750df12"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s2-display-live-caldera.glb",1616,"0731ecc0dc97f6aa43b812fccba22d8b5d602cc82110e3f642eeac7cc2da5a7b"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s2-display-offline-caldera.glb",1632,"977875dbda254f3862d68f92403faddfa3f85a692371ddf47139874bd9ea0be3"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s2-help-caldera.glb",10220,"e01a45d92a4455033a3f36e8e09db6325a78fb8747c3601a181e3478d9f9ebed"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s2-leave-caldera.glb",10224,"4fcffcd5611df3bf6fe9423b70fdc749858b7f039cd9567c3781166875a0f804"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s2-roll-caldera.glb",10220,"345ccf3ccdfc82ab986f95a1b2490859ae6ac89ee93b88bc1cfa449874cccdc6"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s3-display-live-caldera.glb",1616,"45955d351d0f04102440a9923fb9169dab9db38420b72e06cef0f4c72431fed7"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s3-display-offline-caldera.glb",1632,"3f01d1b420e94323ecb2eb2d61895b99cf7fc6933eae4b89850ea5c1e20d53e8"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s3-help-caldera.glb",10224,"16598ac6b07a0374bda74844d29b1b17adae8ac87a70d62b83244646d50599a7"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s3-leave-caldera.glb",10224,"9145978b5d6e1c0810c88d15da55dfb8726efaf0db2c256aa3a48853874cf61c"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-s3-roll-caldera.glb",10224,"1cac8ece5548160b0cca03700bf9891956d206e5a3a183981946bfa139ec6434"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-sign-live-caldera.glb",1992,"690e74d8265de08a149ceb7a925e4f8c092d63be8036f2a8dd2290e45a4b0919"},
    { "assets/models/bubble-multi-v001/wh-bubble-crown-sign-offline-caldera.glb",1996,"8de90239e27f3372081f1f778577307d013c2af54496e621d78d4d310fbeba06"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-cabinet-caldera.glb",308680,"fefd341180caa3f8f65d034411b7c2289eeb55999c0f809b3854b0b93dc44a63"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-die-a-caldera.glb",49188,"33fde6d23fb0312c98e374dfb610515a465d586a6456d4b9dce5cd120b1e25fb"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-die-b-caldera.glb",49188,"804fd4d34b0fad6fc142d12d6453e88826f69f5a4529d06c285356506d4e443e"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-glass-caldera.glb",20216,"8045cb5dcbf8727675c71e4ab099887d4e728743e8d5694d85c6697e7a060cf0"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-s0-display-live-caldera.glb",1588,"878c5fcd9dd6dc0516ecf8f3b8994fda6c7ac3614709a785e8386a26afe74299"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-s0-display-offline-caldera.glb",1608,"ea54b0af89c3229bef386b5f2400bde559f611a45d6593427010b5abe82b534d"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-s0-help-caldera.glb",10232,"f323d56d561ffcbd737d1ca3bad490e7747e2fa4ec42e452d84eac31ac7b3d3c"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-s0-leave-caldera.glb",10232,"a6a6cbb811ce3f149a3472f41752eda4f646283af50dd66f7c252d4cec96c413"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-s0-roll-caldera.glb",10232,"d73635e15a4bf154d651a27675eb241856bcf0c56ec95b56e5c9ab72cd655c7f"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-sign-live-caldera.glb",1576,"6a1c108fde2badce8b4c7e2d2f77774b5ef95c16455627e80852abd6b9c812ba"},
    { "assets/models/bubble-multi-v001/wh-bubble-personal-sign-offline-caldera.glb",1580,"d49ddc968e2d9758a296701b662e1ad737022a3fd7e7cf0c3856b219b7423931"},
    { "assets/textures/wh-bubble-multi-v001-13c7e74d38d6121c5705.png",936899,"13c7e74d38d6121c57051ad5b440dd89e3d384916c47b8df43212f60f66003b5"},
    { "assets/textures/wh-bubble-multi-v001-1a0f8a70fc977398fd97.png",78,"1a0f8a70fc977398fd97d68fcc8551e36092e601e0eb48d7d50b33d67b3d8447"},
    { "assets/textures/wh-bubble-multi-v001-212d12ce08a5d54007b6.png",78,"212d12ce08a5d54007b6f1bd942108f166bfd313f4c99619b34d0b2631c23082"},
    { "assets/textures/wh-bubble-multi-v001-2cd80dd9b2c97d382226.png",32867,"2cd80dd9b2c97d382226496d22fe51f8ad23c8a3888a9e2063c07ba5627ebbb5"},
    { "assets/textures/wh-bubble-multi-v001-3f65add1ea182eafd84f.png",34807,"3f65add1ea182eafd84f76bd4a8bbe3db68687f54bda8476db42584ebc1bddd0"},
    { "assets/textures/wh-bubble-multi-v001-4dbebca0a65c8402aeaf.png",78,"4dbebca0a65c8402aeaf8133544a6499f6778ce68b970aec34298f1257ec0804"},
    { "assets/textures/wh-bubble-multi-v001-61fc59c28a1fffa34f66.png",35171,"61fc59c28a1fffa34f663ca9bab4fedb1312606b19401b9ae8b9fdbe8ee42f30"},
    { "assets/textures/wh-bubble-multi-v001-6e9275edf607452e54d9.png",1390,"6e9275edf607452e54d962fde0c9fb9877e0ad39f5bd099fddff4a874439a65b"},
    { "assets/textures/wh-bubble-multi-v001-83694c4ae4dd96823281.png",78,"83694c4ae4dd96823281b93eade5e475ca227d7a1d89c96aaca6c54cd6ae3ce9"},
    { "assets/textures/wh-bubble-multi-v001-85a5ebd92dab16e097db.png",32706,"85a5ebd92dab16e097dbaec4b4de7faf41b2b65e47dd00c1bcfe923455040328"},
    { "assets/textures/wh-bubble-multi-v001-9c19ad3069a82b3b061a.png",2598,"9c19ad3069a82b3b061a2ba4582313fbbc64cd99199aef6f624f40d842fb7539"},
    { "assets/textures/wh-bubble-multi-v001-9df9139d07245dd4965f.png",78,"9df9139d07245dd4965fa01a3bd6a32f73d55dfa64485a62dfa804ef9b90c875"},
    { "assets/textures/wh-bubble-multi-v001-b7a41eba3bdd3e46d6c4.png",78,"b7a41eba3bdd3e46d6c42b97487af17309a343fb0ade50040b8015389783230b"},
    { "assets/textures/wh-bubble-multi-v001-bbf4d84f18b7afeb8895.png",11716,"bbf4d84f18b7afeb8895f2a8949bf39b564fef84e37ede98b8ac93d3cbdf2716"},
    { "assets/textures/wh-bubble-multi-v001-c3a2a6a9f1372e217f78.png",79,"c3a2a6a9f1372e217f780d1d0e994fdf35122788e8c185a5a89a223bf0e68f8d"},
    { "assets/textures/wh-bubble-multi-v001-d1e55cfb8f36ac54ee75.png",2617,"d1e55cfb8f36ac54ee75065402c8ea31cbd731f4d759123938238d728ea3bd66"},
    { "assets/textures/wh-bubble-multi-v001-e8ca3ce17c47887351e0.png",30647,"e8ca3ce17c47887351e0680fc022646bee8b2950ae3d24ed450ee9d6b7ac2859"},
    { "assets/textures/wh-bubble-multi-v001-f94ccb93a69dbae3f40f.png",30771,"f94ccb93a69dbae3f40facd767f359ce15bf99722d265ba2d180886f371135b8"},
    { "assets/textures/wh-bubble-multi-v001-fd4d3680b83c1e8d41b6.png",78,"fd4d3680b83c1e8d41b6f04661f307d24683faafd33a70c661fc1dc32bf14477"},
}};
inline constexpr Pin existingGlyph{"assets/textures/wh-bubble-v007-live-glyphs.png",134626,"359e6947446b1af0a4d8ed6e986dd7f93f01340904342e175038174b34f76d80"};
struct Module {Id machine;const char* path;glm::vec3 pivot;};
inline constexpr std::array<Module,37> modules{{
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-glass-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-die-a-caldera.glb",{-0.104999997f,1.190000057f,0.045000002f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-die-b-caldera.glb",{0.104999997f,1.190000057f,-0.064999998f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-sign-offline-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-sign-live-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s0-display-offline-caldera.glb",{0.000000000f,1.129499972f,-0.939999998f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s0-display-live-caldera.glb",{0.000000000f,1.129499972f,-0.939999998f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s0-help-caldera.glb",{-0.230000004f,1.049926266f,-1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s0-roll-caldera.glb",{0.000000000f,1.049926266f,-1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s0-leave-caldera.glb",{0.230000004f,1.049926266f,-1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s1-display-offline-caldera.glb",{-0.939999998f,1.129499972f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s1-display-live-caldera.glb",{-0.939999998f,1.129499972f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s1-help-caldera.glb",{-1.230000019f,1.049926266f,0.230000004f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s1-roll-caldera.glb",{-1.230000019f,1.049926266f,-0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s1-leave-caldera.glb",{-1.230000019f,1.049926266f,-0.230000004f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s2-display-offline-caldera.glb",{0.000000000f,1.129499972f,0.939999998f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s2-display-live-caldera.glb",{0.000000000f,1.129499972f,0.939999998f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s2-help-caldera.glb",{0.230000004f,1.049926265f,1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s2-roll-caldera.glb",{-0.000000000f,1.049926265f,1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s2-leave-caldera.glb",{-0.230000004f,1.049926265f,1.230000019f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s3-display-offline-caldera.glb",{0.939999998f,1.129499972f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s3-display-live-caldera.glb",{0.939999998f,1.129499972f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s3-help-caldera.glb",{1.230000019f,1.049926266f,-0.230000004f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s3-roll-caldera.glb",{1.230000019f,1.049926266f,0.000000000f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-s3-leave-caldera.glb",{1.230000019f,1.049926266f,0.230000004f}},
    {Id::Crown,"assets/models/bubble-multi-v001/wh-bubble-crown-cabinet-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-glass-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-die-a-caldera.glb",{-0.104999997f,1.445000052f,0.294999987f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-die-b-caldera.glb",{0.104999997f,1.445000052f,0.185000002f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-sign-offline-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-sign-live-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-s0-display-offline-caldera.glb",{0.000000000f,1.110529423f,-0.160000007f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-s0-display-live-caldera.glb",{0.000000000f,1.110529423f,-0.160000007f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-s0-help-caldera.glb",{-0.230000004f,1.027273758f,-0.449999988f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-s0-roll-caldera.glb",{0.000000000f,1.027273758f,-0.449999988f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-s0-leave-caldera.glb",{0.230000004f,1.027273758f,-0.449999988f}},
    {Id::Personal,"assets/models/bubble-multi-v001/wh-bubble-personal-cabinet-caldera.glb",{0.000000000f,0.000000000f,0.000000000f}},
}};

inline bool exactSizesPresent(){
    for(auto& p:assetPins){std::error_code ec;if(std::filesystem::file_size(p.path,ec)!=p.bytes||ec)return false;}std::error_code ec;return std::filesystem::file_size(existingGlyph.path,ec)==existingGlyph.bytes&&!ec;
}
inline const Face* face(Id id,unsigned station,Role role){
    const auto it=std::find_if(faces.begin(),faces.end(),[&](auto& f){return f.machine==id&&f.station==station&&f.role==role;});
    return it==faces.end()?nullptr:&*it;
}
struct Hit {Role role;float distance,u,v;};
inline std::optional<Hit> faceHit(const Face& f,glm::vec3 worldEye,glm::vec3 dir,float maxDistance=2.6f) {
    if(!std::isfinite(dir.x)||!std::isfinite(dir.y)||!std::isfinite(dir.z)||glm::dot(dir,dir)<1e-8f)return {};
    dir=glm::normalize(dir);const float den=glm::dot(dir,f.normal);
    if(den>=-.001f)return {}; // actual outward surface, never back-side proxy
    const auto eye=worldEye-BubbleMultiPlacement::origin(f.machine);
    const float distance=glm::dot(f.tl-eye,f.normal)/den;
    if(!std::isfinite(distance)||distance<0||distance>maxDistance)return {};
    const auto q=eye+dir*distance-f.tl,u=f.tr-f.tl,v=f.bl-f.tl;
    const auto s=glm::dot(q,u)/glm::dot(u,u),t=glm::dot(q,v)/glm::dot(v,v);
    if(s<0||s>1||t<0||t>1)return {};
    return Hit{f.role,distance,s,t};
}
inline std::optional<Hit> pick(Id id,unsigned station,glm::vec3 eye,glm::vec3 dir){
    std::optional<Hit> best;
    for(auto& f:faces)if(f.machine==id&&f.station==station&&f.role!=Role::Display){
        auto h=faceHit(f,eye,dir);if(h&&(!best||h->distance<best->distance))best=h;
    }
    return best; // caller owns actual authenticated machine, seat and input fence
}
inline std::array<std::string,3> publicLines(const BubbleSolo::PublicView& v){
    std::string first=std::string(BubbleSolo::phaseLabel(v.phase));
    if(v.seconds&&(v.phase==BubbleSolo::Phase::Betting||v.phase==BubbleSolo::Phase::Shooter))first+=" "+std::to_string(v.seconds)+"S";
    std::string second=v.point?"POINT "+std::to_string(v.point):"POINT OFF";
    std::string third=v.shooter?"SHOOTER "+std::to_string(*v.shooter+1):v.phase==BubbleSolo::Phase::Rolling?"AWAIT RESULT":"NO SHOOTER";
    if(v.phase==BubbleSolo::Phase::Result&&v.settledDice&&v.settledDice->valid()){
        first=std::to_string(v.settledDice->first)+" + "+std::to_string(v.settledDice->second)+" = "+std::to_string(v.settledDice->total());
        third=std::string(BubbleSolo::eventLabel(v.line));
    }
    return {first,second,third}; // ONLY public state, never private wagers/balance
}
struct Glyph {unsigned char value;glm::vec3 tl,tr,bl,br;InventoryTileUv uv;float u0,v0,u1,v1;};
inline std::vector<Glyph> glyphs(const Face& f,const BubbleSolo::PublicView& state){
    if(f.role!=Role::Display)return {};
    const auto rows=publicLines(state);std::vector<Glyph> out;
    const float width=glm::length(f.tr-f.tl),height=glm::length(f.bl-f.tl);
    const auto world=BubbleMultiPlacement::origin(f.machine)+f.normal*.0018f;
    for(unsigned row=0;row<rows.size();++row){
        float adv=0;for(unsigned char c:rows[row])adv+=DecoHudArt::advance(c);
        if(adv<=0)continue;
        const float scale=std::min(width*.82f/adv,height*.22f/16.f);
        float u=.5f-adv*scale/(width*2.f),v=.15f+row*.26f;
        for(unsigned char c:rows[row]){
            const float du=DecoHudArt::inkWidth(c)*scale/width,dv=16*scale/height;
            if(c!=' ')out.push_back({c,world+f.at(u,v),world+f.at(u+du,v),world+f.at(u,v+dv),world+f.at(u+du,v+dv),
                DecoHudArt::inkGlyph(c,0),u,v,u+du,v+dv});
            u+=DecoHudArt::advance(c)*scale/width;
        }
    }
    return out;
}
inline const Die* die(Id id,unsigned which){
    const auto it=std::find_if(dice.begin(),dice.end(),[&](auto& d){return d.machine==id&&d.die==which;});return it==dice.end()?nullptr:&*it;
}
inline std::optional<glm::mat4> rotationFor(const Die& d,unsigned value){
    const auto i=std::find(d.values.begin(),d.values.end(),value);
    if(i==d.values.end())return {};
    constexpr float q=std::numbers::pi_v<float>*.5f;glm::mat4 m(1);
    switch(i-d.values.begin()){
      case 0:return glm::rotate(m,q,{0,0,1});
      case 1:return glm::rotate(m,-q,{0,0,1});
      case 2:return m;
      case 3:return glm::rotate(m,2*q,{1,0,0});
      case 4:return glm::rotate(m,-q,{1,0,0});
      case 5:return glm::rotate(m,q,{1,0,0});
      default:return {};
    }
}
inline std::optional<glm::mat4> settledDie(Id id,unsigned which,const BubbleSolo::PublicView& state){
    auto d=die(id,which);
    if(!d||state.phase!=BubbleSolo::Phase::Result||!state.settledDice||!state.settledDice->valid())return {};
    auto r=rotationFor(*d,which?state.settledDice->second:state.settledDice->first);
    if(!r)return {};
    return glm::translate(glm::mat4(1),BubbleMultiPlacement::origin(id)+d->settled) * *r;
}
}
