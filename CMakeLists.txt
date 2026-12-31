cmake_minimum_required(VERSION 3.22)
project(Poker3D VERSION 0.1.0 LANGUAGES CXX)

set(POKER3D_CALDERA_SDK "" CACHE PATH "Installed Caldera SDK prefix")
if(NOT IS_ABSOLUTE "${POKER3D_CALDERA_SDK}")
  message(FATAL_ERROR "Pass -DPOKER3D_CALDERA_SDK=<absolute installed SDK prefix>")
endif()
# Use this exact install; never silently pick an engine checkout or other SDK.
set(Caldera_DIR "${POKER3D_CALDERA_SDK}/lib/cmake/Caldera")
find_package(Caldera CONFIG REQUIRED PATHS "${Caldera_DIR}" NO_DEFAULT_PATH)
add_executable(Poker3D src/main.cpp src/ArcadeHighScores.cpp)
# The displayed version is the built project version, not a guessed playtest filename.
target_compile_definitions(Poker3D PRIVATE POKER3D_BUILD_VERSION="${PROJECT_VERSION}")
target_link_libraries(Poker3D PRIVATE Caldera::EngineSDK)
# The Windows main thread can nest the room and multiplayer state fixtures.
# Reserve address space without increasing the initial committed stack pages.
if(MSVC)
  target_link_options(Poker3D PRIVATE "/STACK:8388608")
endif()
file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/Engine.h" POKER3D_BODY_POSITION_API REGEX "getBodyPosition[(]")
if(NOT POKER3D_BODY_POSITION_API)
  message(FATAL_ERROR "Poker3D native inventory physics requires the Caldera SDK Engine::getBodyPosition() accessor (CAL-125).")
endif()
target_compile_features(Poker3D PRIVATE cxx_std_20)
file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/Engine.h" POKER3D_HUD_API REGEX "screenHud[(]")
if(POKER3D_HUD_API)
  target_compile_definitions(Poker3D PRIVATE POKER3D_SCREEN_HUD=1)
  file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/ScreenHud.h" POKER3D_HUD_SIZE_API REGEX "setGlyphPixels[(]")
  if(POKER3D_HUD_SIZE_API)
    target_compile_definitions(Poker3D PRIVATE POKER3D_HUD_SIZE=1)
  endif()
endif()
file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/Engine.h" POKER3D_SPRITE_API REGEX "screenSprites[(]")
if(POKER3D_HUD_API AND POKER3D_SPRITE_API)
  target_compile_definitions(Poker3D PRIVATE POKER3D_SCREEN_SPRITES=1)
  message(STATUS "Poker3D: retained wallet sprites and text")
endif()
if(WIN32)
  target_compile_definitions(Poker3D PRIVATE NOMINMAX)
endif()

# Poker3D-only preview light shader. Keep the external SDK vertex interface.
find_program(POKER3D_GLSLC NAMES glslc HINTS "$ENV{VULKAN_SDK}/Bin" REQUIRED)
set(ROOM_SHADER "${CMAKE_CURRENT_SOURCE_DIR}/shaders/room.frag")
file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/Engine.h" POKER3D_SPOTLIGHT_API REGEX "addSpotLight[(]")
if(POKER3D_SPOTLIGHT_API)
  set(ROOM_SHADER "${CMAKE_CURRENT_SOURCE_DIR}/shaders/room-native-spot.frag")
  target_compile_definitions(Poker3D PRIVATE POKER3D_NATIVE_SPOTLIGHT=1)
  message(STATUS "Poker3D: native shadow-casting pendant")
else()
  message(STATUS "Poker3D: legacy pendant without shadow map")
endif()
set(ROOM_FRAG "${CMAKE_CURRENT_BINARY_DIR}/poker3d-room.frag.spv")
file(STRINGS "${POKER3D_CALDERA_SDK}/include/Caldera/Engine/Engine.h" POKER3D_NORMAL_DEBUG_API REGEX "setNormalDebugDraw[(]")
# Set this for a playtest/package that promises the F4 normals switch.
option(POKER3D_REQUIRE_NORMAL_DEBUG "Require the Caldera normal debug API and spotlight room shader" OFF)
if(NOT POKER3D_SPOTLIGHT_API OR NOT POKER3D_NORMAL_DEBUG_API)
  if(POKER3D_REQUIRE_NORMAL_DEBUG)
    message(FATAL_ERROR "F4 normal visualization requires an installed Caldera SDK with addSpotLight() and setNormalDebugDraw(). Refresh the matched SDK; do not override the feature define.")
  endif()
  message(STATUS "Poker3D: F4 normals unavailable with this Caldera SDK")
endif()
if(POKER3D_NATIVE_SPOTLIGHT OR POKER3D_SPOTLIGHT_API)
  if(POKER3D_NORMAL_DEBUG_API)
    target_compile_definitions(Poker3D PRIVATE POKER3D_FELT_NORMAL=1)
    set(ROOM_DEFINES -DPOKER3D_FELT_NORMAL=1)
  endif()
endif()
# Use shared alpha/emissive shaders only when the installed SDK layout matches.
if(EXISTS "${POKER3D_CALDERA_SDK}/include/Caldera/Graphics/MaterialProperties.h")
  include(CheckCXXSourceCompiles)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_REQUIRED_LIBRARIES Caldera::EngineSDK)
  unset(POKER3D_MATCHED_MATERIAL_PUSH CACHE)
  check_cxx_source_compiles([=[
#include <Caldera/Graphics/GraphicsPipeline.h>
#include <cstddef>
using Caldera::Graphics::MeshDrawPush;
static_assert(sizeof(MeshDrawPush) == 48);
static_assert(offsetof(MeshDrawPush, alphaMode) == 4);
static_assert(offsetof(MeshDrawPush, specularScale) == 12);
static_assert(offsetof(MeshDrawPush, baseColor) == 16);
static_assert(offsetof(MeshDrawPush, emission) == 32);
int main() {}
]=] POKER3D_MATCHED_MATERIAL_PUSH)
  unset(CMAKE_REQUIRED_LIBRARIES)
  if(NOT POKER3D_MATCHED_MATERIAL_PUSH)
    message(FATAL_ERROR "Caldera material push layout mismatch. Use the matching CAL-129/CAL-134 SDK.")
  endif()
  if(POKER3D_SPOTLIGHT_API)
    set(ROOM_SHADER "${CMAKE_CURRENT_SOURCE_DIR}/shaders/room-native-spot-emissive.frag")
  else()
    set(ROOM_SHADER "${CMAKE_CURRENT_SOURCE_DIR}/shaders/room-emissive.frag")
  endif()
endif()
add_custom_command(OUTPUT "${ROOM_FRAG}"
  COMMAND "${POKER3D_GLSLC}" ${ROOM_DEFINES} -fshader-stage=frag "${ROOM_SHADER}" -o "${ROOM_FRAG}"
  DEPENDS "${ROOM_SHADER}" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/diffuse-normal.glsl" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
  VERBATIM)
add_custom_target(Poker3DRoomShader DEPENDS "${ROOM_FRAG}")
add_custom_target(Poker3DAssets ALL
  COMMAND ${CMAKE_COMMAND} "-DENGINE_ASSETS=${CALDERA_ASSET_DIR}" "-DGAME_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets"
          "-DDEST=$<TARGET_FILE_DIR:Poker3D>/assets" -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/CopyRuntimeAssets.cmake"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/caldera.toml" "$<TARGET_FILE_DIR:Poker3D>/caldera.toml"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ROOM_FRAG}" "$<TARGET_FILE_DIR:Poker3D>/assets/compiled_shaders/graphics/shaders/pipelines/basic.frag.spv"
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Poker3D>/logs"
  VERBATIM)
add_dependencies(Poker3DAssets Poker3D Poker3DRoomShader)
set_property(TARGET Poker3D PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Poker3D>")

option(POKER3D_STEAM_PLAYTEST "Enable private Steam Spacewar playtest" OFF)
set(POKER3D_STEAMWORKS_SDK "" CACHE PATH "External Steamworks sdk directory")
if(POKER3D_STEAM_PLAYTEST)
  if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "The private Steam package currently targets x64 Windows")
  endif()
  set(STEAM_WIN64 "${POKER3D_STEAMWORKS_SDK}/redistributable_bin/win64")
  foreach(steamFile "${POKER3D_STEAMWORKS_SDK}/public/steam/steam_api.h" "${STEAM_WIN64}/steam_api64.lib" "${STEAM_WIN64}/steam_api64.dll")
    if(NOT EXISTS "${steamFile}")
      message(FATAL_ERROR "Missing external Steamworks file: ${steamFile}")
    endif()
  endforeach()
  target_compile_definitions(Poker3D PRIVATE POKER3D_STEAM_PLAYTEST=1)
  target_include_directories(Poker3D PRIVATE "${POKER3D_STEAMWORKS_SDK}/public")
  target_link_libraries(Poker3D PRIVATE "${STEAM_WIN64}/steam_api64.lib")
  foreach(playtest_test CasinoGuestSteamLoopback CashierSteamLoopback BubbleSteamLoopback)
    add_executable(${playtest_test} EXCLUDE_FROM_ALL tests/${playtest_test}.cpp)
    target_compile_features(${playtest_test} PRIVATE cxx_std_20)
    target_compile_definitions(${playtest_test} PRIVATE NOMINMAX POKER3D_STEAM_PLAYTEST=1)
    target_include_directories(${playtest_test} PRIVATE src "${POKER3D_STEAMWORKS_SDK}/public")
    target_link_libraries(${playtest_test} PRIVATE Caldera::EngineSDK "${STEAM_WIN64}/steam_api64.lib")
  endforeach()
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/steam_appid.txt" "480\n")
  add_custom_command(TARGET Poker3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${STEAM_WIN64}/steam_api64.dll" "$<TARGET_FILE_DIR:Poker3D>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/steam_appid.txt" "$<TARGET_FILE_DIR:Poker3D>"
    VERBATIM)
endif()

# Isolated native SDK fixture. Not part of normal app build / packaging.
add_executable(ItemPhysicsNative EXCLUDE_FROM_ALL tests/ItemPhysicsSmoke.cpp)
target_link_libraries(ItemPhysicsNative PRIVATE Caldera::EngineSDK)
target_compile_features(ItemPhysicsNative PRIVATE cxx_std_20)

add_executable(PlayerVitalsSmoke EXCLUDE_FROM_ALL tests/PlayerVitalsSmoke.cpp)
target_compile_features(PlayerVitalsSmoke PRIVATE cxx_std_17)

# Chess PGN exports use the Windows Documents known folder.
target_sources(Poker3D PRIVATE src/ChessPgnFiles.cpp)
if(WIN32)
  target_link_libraries(Poker3D PRIVATE shell32 ole32 uuid)
endif()

if(WIN32)
  add_executable(ChipContactGain EXCLUDE_FROM_ALL tests/ChipContactGain.cpp)
  target_compile_features(ChipContactGain PRIVATE cxx_std_20)
  add_executable(RecordedTableFoley EXCLUDE_FROM_ALL tests/RecordedTableFoley.cpp)
  target_compile_features(RecordedTableFoley PRIVATE cxx_std_20)
  target_link_libraries(RecordedTableFoley PRIVATE Caldera::EngineSDK)
endif()


# Optional standalone developer lab. Default build and ordinary game unchanged.
option(POKER3D_BUILD_SINK_BALL_LAB "Build isolated score-only Sink-a-Ball lab" OFF)
if(POKER3D_BUILD_SINK_BALL_LAB)
  set(SINK_BALL_PRIVATE_DATA "${CMAKE_CURRENT_SOURCE_DIR}/.private-sink-ball-v009")
  foreach(required Geometry.h DecodedCupMesh.h assets/playfield.png assets/layout.py)
    if(NOT EXISTS "${SINK_BALL_PRIVATE_DATA}/${required}")
      message(FATAL_ERROR "SinkBallLab requires separately approved private V009 asset/mesh provision")
    endif()
  endforeach()
  add_executable(SinkBallLab EXCLUDE_FROM_ALL
    src/sink-ball-lab/SinkBallMain.cpp src/ArcadeHighScores.cpp)
  target_include_directories(SinkBallLab PRIVATE src "${SINK_BALL_PRIVATE_DATA}")
  target_compile_features(SinkBallLab PRIVATE cxx_std_20)
  if(WIN32)
    target_compile_definitions(SinkBallLab PRIVATE NOMINMAX)
  endif()
endif()
