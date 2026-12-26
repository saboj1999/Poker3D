#pragma once
#include "PokerWire.h"
#include <algorithm>
#include <optional>

namespace Poker3D::JukeboxRoom {
inline constexpr auto stateMsg=static_cast<Net::Msg>(18);
inline constexpr std::size_t maxId=24;
inline constexpr std::uint32_t maxAge=86400000;
inline bool validId(std::string_view id) {
    return !id.empty() && id.size()<=maxId &&
        std::all_of(id.begin(),id.end(),[](unsigned char c){
            return (c>='a' && c<='z') || (c>='0' && c<='9') || c=='-' || c=='_';
        });
}
struct State {
    std::uint32_t revision{},elapsedMs{};
    std::string id;
    unsigned source{};
};
inline bool valid(const State& s) {
    return s.revision && s.elapsedMs<=maxAge && s.source<2 &&
           (s.id.empty()?s.elapsedMs==0 && s.source==0:validId(s.id));
}
inline std::string encode(const State& s) {
    if(!valid(s)) return {};
    auto out=Net::begin(stateMsg);
    for(auto value:{s.revision,s.elapsedMs})
        for(unsigned i=0;i<4;++i) out.push_back(static_cast<char>((value>>(i*8))&255));
    out.push_back(static_cast<char>(0xf0u+s.source));
    return out+s.id;
}
inline std::optional<State> decode(std::string_view s) {
    if(!Net::type(s,stateMsg) || s.size()<9 || s.size()>9+maxId) return {};
    const auto unpack=[&] {
        std::uint32_t n=0;
        for(unsigned i=0;i<4;++i) n|=std::uint32_t(static_cast<unsigned char>(s[i]))<<(i*8);
        s.remove_prefix(4); return n;
    };
    const auto revision=unpack(),elapsed=unpack();
    const auto tag=static_cast<unsigned char>(s.front());s.remove_prefix(1);
    if(tag!=0xf0u && tag!=0xf1u) return {};
    State out{revision,elapsed,std::string(s),unsigned(tag-0xf0u)};
    if(!valid(out)) return {};
    return out;
}
class Host {
    State state_{1,0,{}};
    std::uint64_t began_{};
public:
    bool select(std::string_view id,std::uint64_t nowMs,unsigned source=0) {
        if(source>=2 || (!id.empty()&&!validId(id)) || state_.revision==UINT32_MAX) return false;
        if(id.empty() && state_.id.empty()) return false;
        state_.id=id; state_.source=id.empty()?0:source; ++state_.revision; began_=nowMs; return true;
    }
    State snapshot(std::uint64_t nowMs) const {
        auto state=state_;
        if(!state.id.empty() && nowMs>=began_)
            state.elapsedMs=static_cast<std::uint32_t>(std::min<std::uint64_t>(nowMs-began_,maxAge));
        return state;
    }
};
class Guest {
    State state_{};
public:
    bool accept(std::string_view payload) {
        auto next=decode(payload);
        if(!next || next->revision<=state_.revision) return false;
        state_=std::move(*next); return true;
    }
    const State& state() const {return state_;}
};
}
