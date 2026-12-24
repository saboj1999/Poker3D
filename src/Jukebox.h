#pragma once
#include "InteractionBounds.h"
#include "RoomProps.h"
#include "LocalMusic.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <span>
#include <string>

namespace Poker3D::Jukebox {
using Menu=Caldera::Engine::InteractionMenu;
inline constexpr Menu::ActionId close=1, firstTrack=2, stopTrack=100, volume=101, mute=102;
static_assert(LocalMusic::maxTracks+4<=Menu::maxActions);
inline constexpr const char* emptyText="No tracks installed";
inline constexpr auto bounds=InteractionBounds{roomProps[1].center(),roomProps[1].halfSize};
inline bool inReach(glm::vec3 actor) {
    const auto delta=bounds.center-actor;
    return glm::dot(delta,delta)<=2.25f*2.25f;
}
inline bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
    return inReach(actor) && bounds.hit(eye,forward,4.5f).has_value();
}
enum class Mode { Solo, Host, Guest };
inline std::optional<unsigned> localTrack(std::span<const LocalMusic::Track> tracks,std::string_view id) {
    if(!JukeboxRoom::validId(id)) return {};
    for(unsigned i=0;i<tracks.size() && i<LocalMusic::maxTracks;++i) if(tracks[i].id==id) return i+1;
    return {};
}
inline Menu::Panel panel(std::span<const LocalMusic::Track> tracks={},Mode mode=Mode::Solo) {
    Menu::Panel out{"Jukebox",tracks.empty()?emptyText:"",{}};
    if(mode!=Mode::Guest) for(unsigned i=0;i<tracks.size() && i<LocalMusic::maxTracks;++i)
        if(mode==Mode::Solo || !tracks[i].id.empty())
            out.actions.push_back({firstTrack+i,tracks[i].title});
    if(mode==Mode::Guest) out.text="Room host controls playback";
    if(mode==Mode::Host && out.actions.empty()) out.text="No shared track IDs configured";
    if(mode==Mode::Host || (mode==Mode::Solo && !tracks.empty()))
        out.actions.push_back({stopTrack,"Stop"});
    if(mode!=Mode::Solo || !tracks.empty()) {
        out.actions.push_back({volume,"Volume"});
        out.actions.push_back({mute,"Mute"});
    }
    out.actions.push_back({close,"Close"});
    return out;
}
inline std::string actionLabel(const Menu::Action& action,LocalMusic::Gain gain) {
    if(action.id==volume) return "Volume: "+std::to_string(gain.percent)+"%";
    if(action.id==mute) return gain.muted?"Unmute music":"Mute music";
    return action.title;
}
inline std::string nowPlaying(LocalMusic::Status status,std::span<const LocalMusic::Track> tracks) {
    if(status.state==LocalMusic::State::Unavailable) return "Track unavailable";
    if(!status.track || status.track>tracks.size()) return "Now Playing: None";
    if(status.state==LocalMusic::State::Loading) return "Loading: "+tracks[status.track-1].title;
    if(status.state==LocalMusic::State::Playing) return "Now Playing: "+tracks[status.track-1].title;
    return "Now Playing: None";
}
}
