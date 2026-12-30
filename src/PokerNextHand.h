#pragma once
#include "CasualTimingPolicy.h"
#include "PokerWire.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <optional>

namespace Poker3D::NextHand {
// Optional extension: existing betting requests and snapshots are unchanged.
// Unknown messages are ignored by earlier same-protocol clients. They cannot
// vote early, so the ordinary automatic countdown still resolves the hand.
inline constexpr auto requestMsg=static_cast<Net::Msg>(34);
inline constexpr auto statusMsg=static_cast<Net::Msg>(35);
inline constexpr unsigned tableLimit=2;
inline constexpr auto resultDwell=std::chrono::seconds(CasualTiming::pokerVoteReadableSeconds);
struct Request {
    unsigned table{}; std::uint32_t hand{},epoch{};
    bool operator==(const Request&) const = default;
};
struct Status {
    unsigned table{},recipient{},eligible{},ready{};
    std::uint32_t hand{},epoch{};
    bool localEligible{},open{},voted{};
    bool operator==(const Status&) const = default;
};
// During acknowledged/queued leave, a stale status may arrive before the
// seat release snapshot. Do not advertise a ready action that is blocked.
inline std::optional<Status> forPresentation(std::optional<Status> state,bool leaveQueued){
    return leaveQueued?std::nullopt:state;
}
inline bool valid(Request v) {return v.table<tableLimit && v.hand && v.epoch;}
inline bool valid(Status v) {
    return v.table<tableLimit && v.recipient<Net::capacity && v.eligible<=Net::capacity &&
        v.ready<=v.eligible && (!v.localEligible || v.eligible>=2) &&
        (!v.open || (v.localEligible && v.hand && v.epoch)) &&
        (!v.voted || (v.localEligible && v.ready && v.hand && v.epoch)) &&
        (v.hand || (!v.localEligible && !v.open && !v.voted && !v.eligible && !v.ready)) &&
        (v.localEligible || (!v.eligible && !v.ready));
}
// Poll raw physical state even while menus/other stations own input. A
// focus gain or held key does not produce a new action.
class KeyEdge {
    bool down_{},focused_{};
public:
    bool poll(bool down,bool focused){
        const bool edge=focused && focused_ && down && !down_;
        down_=down;focused_=focused;return edge;
    }
};
namespace Detail {
inline void put(std::string& s,std::uint32_t v){for(unsigned i=0;i<4;++i)s.push_back(char((v>>(8*i))&255));}
inline unsigned byte(std::string_view& s){auto v=static_cast<unsigned char>(s.front());s.remove_prefix(1);return v;}
inline std::uint32_t take(std::string_view& s){std::uint32_t n=0;for(unsigned i=0;i<4;++i)n|=std::uint32_t(byte(s))<<(8*i);return n;}
}
inline std::string encode(Request v){
    if(!valid(v))return {};
    auto p=Net::begin(requestMsg);p.push_back(char(v.table));Detail::put(p,v.hand);Detail::put(p,v.epoch);return p;
}
inline std::optional<Request> decodeRequest(std::string_view p){
    if(!Net::type(p,requestMsg)||p.size()!=9)return {};
    Request v;v.table=Detail::byte(p);v.hand=Detail::take(p);v.epoch=Detail::take(p);
    return valid(v)?std::optional{v}:std::nullopt;
}
inline std::string encode(Status v){
    if(!valid(v))return {};
    auto p=Net::begin(statusMsg);for(unsigned n:{v.table,v.recipient,v.eligible,v.ready})p.push_back(char(n));
    Detail::put(p,v.hand);Detail::put(p,v.epoch);p.push_back(char(unsigned(v.localEligible)|(unsigned(v.open)<<1)|(unsigned(v.voted)<<2)));return p;
}
inline std::optional<Status> decodeStatus(std::string_view p){
    if(!Net::type(p,statusMsg)||p.size()!=13)return {};
    Status v;v.table=Detail::byte(p);v.recipient=Detail::byte(p);v.eligible=Detail::byte(p);v.ready=Detail::byte(p);
    v.hand=Detail::take(p);v.epoch=Detail::take(p);const auto f=Detail::byte(p);if(f>7)return {};
    v.localEligible=f&1;v.open=f&2;v.voted=f&4;
    return valid(v)?std::optional{v}:std::nullopt;
}
}
