#pragma once
#include "PokerWire.h"
#include <charconv>
#include <optional>

namespace Poker3D::Net {
inline constexpr auto lobbyGameKey="poker3d_game";
inline constexpr auto lobbyGameValue="poker3d";
inline constexpr auto lobbyVersionKey="poker3d_protocol";
inline constexpr auto lobbyHostKey="poker3d_host";

inline std::string lobbyProtocol() {
    return std::to_string(static_cast<unsigned char>(magic.back()));
}
inline std::optional<std::uint64_t> decimalSteamId(std::string_view text) {
    std::uint64_t id{};
    const auto result=std::from_chars(text.data(),text.data()+text.size(),id);
    if(text.empty() || result.ec!=std::errc{} || result.ptr!=text.data()+text.size() || !id) return {};
    return id;
}
inline std::optional<std::uint64_t> launchLobby(std::string_view text) {
    const auto token=[&]() {
        const auto start=text.find_first_not_of(" \t");
        if(start==std::string_view::npos) {text={};return text;}
        text.remove_prefix(start);
        const auto end=text.find_first_of(" \t");
        auto first=text.substr(0,end);
        text.remove_prefix(end==std::string_view::npos ? text.size() : end);
        if(first.size()>=2 && first.front()=='"' && first.back()=='"') {
            first.remove_prefix(1); first.remove_suffix(1);
        }
        return first;
    };
    while(!text.empty()) {
        if(token()=="+connect_lobby") return decimalSteamId(token());
    }
    return {};
}
inline bool validLobby(std::string_view game,std::string_view protocol,
                       std::string_view recordedHost,std::uint64_t owner,
                       bool hostFriend,unsigned members,unsigned limit) {
    return game==lobbyGameValue && protocol==lobbyProtocol() && owner &&
           decimalSteamId(recordedHost)==owner && hostFriend &&
           limit==capacity && members>0 && members<=capacity;
}
enum class LobbyAdmission { Denied, AwaitMembership, Eligible };
inline unsigned availableLobbySlot(const Slots& slots,std::uint64_t id,bool steamFriend,bool member) {
    if(!id || !steamFriend || !member) return capacity;
    const auto previous=slots.forPeer(id);
    if(previous<capacity) return previous;
    for(unsigned i=0;i<slots.allowed.size();++i) if(!slots.allowed[i]) return i+1;
    return capacity;
}
}
