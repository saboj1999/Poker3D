#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <exception>

namespace Poker3D::JukeboxVisuals {
enum class Variant : unsigned { Legacy=0, NightShift=1, RecordRoom=2, Concerto=3 };
// Model selection is presentation only: released wire source IDs remain authoritative.
constexpr Variant variantForSource(unsigned source) {
    switch(source) {
    case 1:case 4:case 5:return Variant::NightShift;
    case 10:return Variant::RecordRoom;
    case 12:return Variant::Concerto;
    default:return Variant::Legacy;
    }
}
inline constexpr std::array<const char*,3> models{{
    "assets/models/night-shift-jukebox-v003/WH-Night-Shift-A-Arch-v003-caldera.glb",
    "assets/models/night-shift-jukebox-v003/WH-Record-Room-B-Step-v003-caldera.glb",
    "assets/models/night-shift-jukebox-v004/WH-Concerto-C-Reserve-v004-caldera.glb",
 }};
struct FilePin {const char* path;std::uintmax_t bytes;};
inline constexpr std::array<FilePin,11> files{{
    {"assets/models/night-shift-jukebox-v003/WH-Night-Shift-A-Arch-v003-caldera.glb",556392u},
    {"assets/models/night-shift-jukebox-v003/WH-Record-Room-B-Step-v003-caldera.glb",527044u},
    {"assets/models/night-shift-jukebox-v004/WH-Concerto-C-Reserve-v004-caldera.glb",565208u},
    {"assets/textures/wh-jukebox-v003-cloth-atlas.png",832u},
    {"assets/textures/wh-jukebox-v003-metal-atlas.png",203u},
    {"assets/textures/wh-jukebox-v003-paint-atlas.png",373384u},
    {"assets/textures/wh-jukebox-v003-wood-atlas.png",28070u},
    {"assets/textures/wh-jukebox-v004-cloth-atlas.png",789u},
    {"assets/textures/wh-jukebox-v004-metal-atlas.png",203u},
    {"assets/textures/wh-jukebox-v004-paint-atlas.png",152235u},
    {"assets/textures/wh-jukebox-v004-wood-atlas.png",74711u},
 }};
enum class Readiness { Starter, Incomplete, LoadFailed, Collection };
inline bool filesPresent(const std::filesystem::path& root) {
    for(const auto& pin:files) {
        const auto p=root/pin.path;
        std::error_code ec;
        const auto status=std::filesystem::symlink_status(p,ec);
        if(ec || !std::filesystem::is_regular_file(status))return false;
        if(std::filesystem::file_size(p,ec)!=pin.bytes || ec)return false;
    }
    return true;
}
template<class Id> struct Loaded {
    std::array<Id,4> model{};
    Readiness state=Readiness::Starter;
    Id forSource(unsigned source) const{return model[static_cast<unsigned>(variantForSource(source))];}
};
template<class Id,class Load> Loaded<Id> resolve(bool casino,const std::filesystem::path& root,Id legacy,Id invalid,Load load) {
    Loaded<Id> out;out.model.fill(legacy);
    if(!casino)return out;
    out.state=Readiness::Incomplete;
    if(!filesPresent(root))return out;
    out.state=Readiness::LoadFailed;
    std::array<Id,4> staged=out.model;
    try {
        for(unsigned i=0;i<models.size();++i) {
            const auto id=load(models[i]);
            if(id==invalid)return out; // no partially enabled collection
            staged[i+1]=id;
        }
    } catch(const std::exception&) {return out;}
    out.model=staged;out.state=Readiness::Collection;
    return out;
}
}
