#pragma once
#include "CrapsPreview.h"
#include <filesystem>
namespace Poker3D::BubblePreview {
using ChairCollisions::Box;
inline constexpr glm::vec3 shell{33.5f,0.f,1.f},origin=shell+CasinoGameplayLayout::shellOrigin;
inline constexpr std::array<glm::vec3,4> seat{{{-.56f,0,1.07f},{.56f,0,1.07f},{-.56f,0,-1.07f},{.56f,0,-1.07f}}};
inline constexpr std::array<glm::vec3,4> approach{{{-.56f,0,1.81f},{.56f,0,1.81f},{-.56f,0,-1.81f},{.56f,0,-1.81f}}};
inline constexpr std::array<Box,5> bodies{{ {origin+glm::vec3(0,.58225f,0),{1.333f,.58225f,.885f}},
 {origin+glm::vec3(-0.560000000f,.325f,1.070000000f),{.235f,.325f,.235f}},
 {origin+glm::vec3(0.560000000f,.325f,1.070000000f),{.235f,.325f,.235f}},
 {origin+glm::vec3(-0.560000000f,.325f,-1.070000000f),{.235f,.325f,.235f}},
 {origin+glm::vec3(0.560000000f,.325f,-1.070000000f),{.235f,.325f,.235f}},
}};
inline bool blocksFeet(bool installed,glm::vec3 feet){return installed&&feet.y>=-.06f&&feet.y<1.16f&&ChairCollisions::blocks(bodies,feet);}
inline bool blocksCamera(bool installed,glm::vec3 p,float r){return installed&&std::any_of(bodies.begin(),bodies.end(),[&](auto& b){return glm::all(glm::lessThan(glm::abs(p-b.center),b.half+glm::vec3(r)));});}
inline bool near(bool installed,unsigned i,glm::vec3 feet){if(!installed||i>=4||std::abs(feet.y)>.06f||blocksFeet(true,feet))return false;auto p=feet-origin-approach[i];return std::abs(p.x)<=.22f&&std::abs(p.z)<=.30f;}
struct File{const char* path;std::uintmax_t bytes;};
inline constexpr std::array<File,28> files{{
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-help-caldera.glb",7228},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-roll-caldera.glb",7240},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-wait-caldera.glb",7228},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-die-caldera.glb",11460},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-dome-glass-standard.glb",40356},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-dome-guard-caldera.glb",39232},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-shared-board-body-caldera.glb",31364},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-station-body-caldera.glb",17080},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-stool-caldera.glb",79564},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v005-table-caldera.glb",551572},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v006-shared-board-display-caldera.glb",1660},
 {"assets/models/bubble-communal-v005/wh-bubble-communal-v006-station-display-caldera.glb",1700},
 {"assets/textures/wh-bubble-v005-die-atlas.png",7306},
 {"assets/textures/wh-bubble-v005-help.png",1740},
 {"assets/textures/wh-bubble-v005-mat-amber-marker.png",74},
 {"assets/textures/wh-bubble-v005-mat-black-satin.png",73},
 {"assets/textures/wh-bubble-v005-mat-clear-concept-glass.png",74},
 {"assets/textures/wh-bubble-v005-mat-deep-green-baize.png",168},
 {"assets/textures/wh-bubble-v005-mat-ivory-dice.png",74},
 {"assets/textures/wh-bubble-v005-mat-matte-console-display.png",73},
 {"assets/textures/wh-bubble-v005-mat-oxblood-leather.png",196},
 {"assets/textures/wh-bubble-v005-mat-rich-antiqued-brass.png",74},
 {"assets/textures/wh-bubble-v005-mat-walnut.png",275},
 {"assets/textures/wh-bubble-v005-roll.png",4206},
 {"assets/textures/wh-bubble-v005-wait.png",4252},
 {"assets/textures/wh-bubble-v005-wh.png",3988},
 {"assets/textures/wh-bubble-v006-shared-offline.png",26853},
 {"assets/textures/wh-bubble-v006-station-offline.png",25681},
}};
inline bool available(){std::error_code e;for(const auto& f:files){if(std::filesystem::file_size(f.path,e)!=f.bytes||e)return false;}return true;}
enum class Module{table,stool,station_body,station_display,control_help,control_roll,control_wait,shared_board_body,shared_board_display,die,dome_glass,dome_guard};
inline constexpr std::array<const char*,12> modelPaths{{
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-table-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-stool-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-station-body-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v006-station-display-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-help-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-roll-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-control-wait-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-shared-board-body-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v006-shared-board-display-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-die-caldera.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-dome-glass-standard.glb",
 "assets/models/bubble-communal-v005/wh-bubble-communal-v005-dome-guard-caldera.glb",
}};
struct Placement{Module module;glm::vec3 local;float yaw;unsigned seat;};
inline constexpr std::array<Placement,31> placements{{
 {Module::table, {0.000000000f,0.000000000f,-0.000000000f},0.000000000f,0},
 {Module::stool, {-0.560000002f,0.000000000f,1.070000052f},0.000000000f,1},
 {Module::stool, {0.560000002f,0.000000000f,1.070000052f},0.000000000f,2},
 {Module::stool, {-0.560000002f,0.000000000f,-1.070000052f},0.000000000f,3},
 {Module::stool, {0.560000002f,0.000000000f,-1.070000052f},0.000000000f,4},
 {Module::station_body, {-0.560000002f,1.059999943f,0.460000008f},-0.282257422f,1},
 {Module::station_body, {0.560000002f,1.059999943f,0.460000008f},0.282257422f,2},
 {Module::station_body, {-0.560000002f,1.059999943f,-0.460000008f},3.423850076f,3},
 {Module::station_body, {0.560000002f,1.059999943f,-0.460000008f},2.859335232f,4},
 {Module::station_display, {-0.553315401f,1.123877525f,0.436949700f},-0.282257422f,1},
 {Module::station_display, {0.553315401f,1.123877525f,0.436949700f},0.282257422f,2},
 {Module::station_display, {-0.553315401f,1.123877525f,-0.436949700f},3.423850076f,3},
 {Module::station_display, {0.553315401f,1.123877525f,-0.436949700f},2.859335232f,4},
 {Module::control_help, {-0.698397875f,1.095959187f,0.513572752f},-0.282257422f,1},
 {Module::control_wait, {-0.471736550f,1.095959187f,0.579304516f},-0.282257422f,1},
 {Module::control_help, {0.471736550f,1.095959187f,0.579304516f},0.282257422f,2},
 {Module::control_wait, {0.698397875f,1.095959187f,0.513572752f},0.282257422f,2},
 {Module::control_help, {-0.471736550f,1.095959187f,-0.579304516f},3.423850076f,3},
 {Module::control_wait, {-0.698397875f,1.095959187f,-0.513572752f},3.423850076f,3},
 {Module::control_help, {0.698397875f,1.095959187f,-0.513572752f},2.859335232f,4},
 {Module::control_wait, {0.471736550f,1.095959187f,-0.579304516f},2.859335232f,4},
 {Module::shared_board_body, {-0.910000026f,1.057999969f,-0.000000000f},0.000000000f,0},
 {Module::shared_board_body, {0.910000026f,1.057999969f,-0.000000000f},0.000000000f,0},
 {Module::shared_board_display, {-0.910000026f,1.223999977f,0.055000000f},0.000000000f,0},
 {Module::shared_board_display, {-0.910000026f,1.223999977f,-0.055000000f},3.141592654f,0},
 {Module::shared_board_display, {0.910000026f,1.223999977f,0.055000000f},0.000000000f,0},
 {Module::shared_board_display, {0.910000026f,1.223999977f,-0.055000000f},3.141592654f,0},
 {Module::die, {-0.100000001f,1.228000045f,0.050000001f},0.000000000f,0},
 {Module::die, {0.100000001f,1.228000045f,-0.045000002f},0.000000000f,0},
 {Module::dome_glass, {0.000000000f,1.164000034f,-0.000000000f},0.000000000f,0},
 {Module::dome_guard, {0.000000000f,1.164000034f,-0.000000000f},0.000000000f,0},
}};
}
