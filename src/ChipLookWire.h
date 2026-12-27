#pragma once
#include "PokerWire.h"
#include "RoomItemWire.h"
#include "ChipLooks.h"

namespace Poker3D::ChipLookWire {
inline constexpr auto msg=static_cast<Net::Msg>(30);
struct Snapshot {
    RoomItemWire::Stamp stamp{};
    std::array<ChipLook,Net::capacity> publicLooks{};
    ChipLooks::Selection own{};
    bool operator==(const Snapshot&) const=default;
};
inline bool valid(const Snapshot& s) {
    return s.stamp.epoch && s.stamp.revision && s.own.valid() &&
        std::all_of(s.publicLooks.begin(),s.publicLooks.end(),ChipLooks::valid);
}
inline std::string encode(const Snapshot& s) {
    if(!valid(s)) return {};
    auto out=Net::begin(msg);RoomItemWire::detail::put(out,s.stamp);
    for(auto a:s.publicLooks) out.push_back(static_cast<char>(a));
    out.push_back(static_cast<char>(s.own.active));
    out.push_back(static_cast<char>(s.own.unlocked));
    return out;
}
inline bool decode(std::string_view data,Snapshot& out) {
    using namespace RoomItemWire::detail;
    if(!Net::type(data,msg)||data.size()!=16+Net::capacity+2) return false;
    Snapshot s;s.stamp=stamp(data);
    for(auto& c:s.publicLooks) c=static_cast<ChipLook>(takeByte(data));
    s.own.active=static_cast<ChipLook>(takeByte(data));s.own.unlocked=takeByte(data);
    if(!valid(s)) return false;
    out=s;return true;
}
}
