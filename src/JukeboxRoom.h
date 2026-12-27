#pragma once
#include "PokerWire.h"
#include <algorithm>
#include <array>
#include <optional>

namespace Poker3D::JukeboxRoom {
inline constexpr auto stateMsg=static_cast<Net::Msg>(18);
inline constexpr std::size_t maxId=24;
inline constexpr unsigned sources=24;
constexpr unsigned sourceTag(unsigned source) {
    return source<2?0xf4u+source:0x80u+source;
}
constexpr std::optional<unsigned> sourceIndex(unsigned tag) {
    if(tag>=0xf4u && tag<=0xf5u) return tag-0xf4u;
    if(tag>=0x82u && tag<0x80u+sources) return tag-0x80u;
    return {};
}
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
    return s.revision && s.elapsedMs<=maxAge && s.source<sources &&
           (s.id.empty()?s.elapsedMs==0:validId(s.id));
}
inline std::string encode(const State& s) {
    if(!valid(s)) return {};
    auto out=Net::begin(stateMsg);
    for(auto value:{s.revision,s.elapsedMs})
        for(unsigned i=0;i<4;++i) out.push_back(static_cast<char>((value>>(i*8))&255));
    out.push_back(static_cast<char>(sourceTag(s.source)));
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
    const auto source=sourceIndex(tag);
    if(!source) return {};
    State out{revision,elapsed,std::string(s),*source};
    if(!valid(out)) return {};
    return out;
}
class Host {
    std::array<State,sources> state_=[]{
        std::array<State,sources> all{};
        for(unsigned i=0;i<all.size();++i) all[i]={1,0,{},i};
        return all;
    }();
    std::array<std::uint64_t,sources> began_{};
public:
    bool select(std::string_view id,std::uint64_t nowMs,unsigned source=0) {
        if(source>=sources || (!id.empty()&&!validId(id))) return false;
        auto& state=state_[source];
        if(state.revision==UINT32_MAX || (id.empty() && state.id.empty())) return false;
        state.id=id; ++state.revision; began_[source]=nowMs; return true;
    }
    State snapshot(std::uint64_t nowMs,unsigned source=0) const {
        auto state=state_.at(source);
        if(!state.id.empty() && nowMs>=began_[source])
            state.elapsedMs=static_cast<std::uint32_t>(std::min<std::uint64_t>(nowMs-began_[source],maxAge));
        return state;
    }
};
class Guest {
    std::array<State,sources> state_{};
public:
    template<class IsActive>
    std::optional<unsigned> acceptActiveSource(std::string_view payload,IsActive isActive) {
        auto next=decode(payload);
        if(!next || !isActive(next->source) || next->revision<=state_[next->source].revision) return {};
        const auto source=next->source;
        state_[source]=std::move(*next);return source;
    }
    std::optional<unsigned> acceptSource(std::string_view payload,unsigned activeSources=sources) {
        return acceptActiveSource(payload,[activeSources](unsigned source){return source<activeSources;});
    }
    bool accept(std::string_view payload) {return acceptSource(payload).has_value();}
    const State& state(unsigned source=0) const {return state_.at(source);}
};
}
