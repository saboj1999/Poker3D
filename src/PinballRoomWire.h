#pragma once
#include "PinballRoom.h"
#include "PokerWire.h"
#include <cmath>
#include <string>
#include <string_view>

namespace Poker3D::PinballRoomWire {
namespace R=Poker3D::PinballRoom;
namespace N=Poker3D::Net;
namespace C=Poker3D::PinballMidnight;
inline constexpr auto intentType=static_cast<N::Msg>(42);
inline constexpr auto stateType=static_cast<N::Msg>(43);
inline constexpr unsigned intentBytes=21, frameBytes=78; // Includes the five-byte room header.
struct NativeVisual {
    C::Phase phase{};
    bool ballPoseValid{};
    float x{},s{},offset{},charge{},left{},right{};
    std::uint32_t ballScore{};
    std::uint8_t targetMask{},laneMask{};
    bool operator==(const NativeVisual&) const = default;
};
struct Frame {
    R::Snapshot state{};
    std::uint32_t frameSequence{};
    NativeVisual visual{};
    bool operator==(const Frame&) const = default;
};
inline NativeVisual fromNative(const C::View& v) {
    return {v.phase,v.ballPoseValid,static_cast<float>(v.ball.x),static_cast<float>(v.ball.s),
        static_cast<float>(v.ballNormalOffset),static_cast<float>(v.charge),
        static_cast<float>(v.flippers[0]),static_cast<float>(v.flippers[1]),v.score,v.targetMask,v.laneMask};
}
inline C::View toNative(const Frame& f) {
    C::View v{};
    const auto& p=f.visual;
    v.phase=p.phase;v.ballPoseValid=p.ballPoseValid;v.ball={p.x,p.s};v.ballNormalOffset=p.offset;
    v.charge=p.charge;v.flippers={p.left,p.right};v.score=p.ballScore;v.ballNumber=f.state.ballNumber();
    v.targetMask=p.targetMask;v.laneMask=p.laneMask;
    return v;
}

namespace detail {
inline void put(std::string& s,std::uint64_t x,unsigned bytes) {
    for(unsigned k=0;k<bytes;++k) s.push_back(static_cast<char>((x>>(8u*k))&255u));
}
inline std::uint64_t get(std::string_view& s,unsigned bytes) {
    std::uint64_t x=0;
    for(unsigned k=0;k<bytes;++k) x|=std::uint64_t(static_cast<unsigned char>(s[k]))<<(8u*k);
    s.remove_prefix(bytes);
    return x;
}
inline bool in(float value,float min,float max) {
    return std::isfinite(value) && value>=min && value<=max;
}
}
inline bool valid(const R::Intent& i) {
    if(i.action==R::Action::Join || (i.action==R::Action::Leave && i.token==R::Token{}))
        return i.sequence && i.token==R::Token{} && i.controls==0;
    return i.token.session && i.token.turn && i.token.turn<=R::maxTurn && i.token.slot<R::seats &&
        i.sequence && ((i.action==R::Action::Control && i.controls<=7) ||
                       ((i.action==R::Action::Leave || i.action==R::Action::Neutralize) && i.controls==0));
}
inline bool valid(const Frame& f) {
    const auto& s=f.state;
    if(!f.frameSequence || !s.session || !s.revision || !s.participants ||
       (s.participants&~R::seatMask) || (s.present&~s.participants) || !s.turn ||
       s.turn>R::maxTurn || (s.phase!=R::Phase::Playing && s.phase!=R::Phase::Complete)) return false;
    if(s.phase==R::Phase::Playing) {
        if(!R::maskContains(s.present,s.active) || s.active!=(s.turn-1u)%R::seats ||
           s.finished[s.active]!=s.ballNumber()-1u) return false;
    } else if(s.active!=R::noSeat || !(f.visual==NativeVisual{})) return false;
    for(unsigned i=0;i<R::seats;++i) {
        if(s.finished[i]>R::balls || s.scores[i]>s.finished[i]*C::scoreCap ||
           (!R::maskContains(s.participants,i)&&(s.finished[i]||s.scores[i])) ||
           (s.phase==R::Phase::Complete&&R::maskContains(s.present,i)&&s.finished[i]!=R::balls)) return false;
    }
    const auto& v=f.visual;
    return static_cast<unsigned>(v.phase)<=static_cast<unsigned>(C::Phase::AwaitingLaunch) &&
        detail::in(v.x,-1.f,1.f)&&detail::in(v.s,-.5f,2.f)&&detail::in(v.offset,-.1f,.5f)&&
        detail::in(v.charge,0.f,1.f)&&detail::in(v.left,-7.f,7.f)&&detail::in(v.right,-7.f,7.f) &&
        v.ballScore<=C::scoreCap && v.targetMask<=31 && v.laneMask<=7;
}
inline std::string encodeIntent(const R::Intent& i) {
    if(!valid(i)) return {};
    auto s=N::begin(intentType);
    detail::put(s,i.token.session,8);detail::put(s,i.sequence,4);
    s.push_back(static_cast<char>(i.token.turn));s.push_back(static_cast<char>(i.token.slot));
    s.push_back(static_cast<char>(i.action));s.push_back(static_cast<char>(i.controls));
    return s;
}
inline std::optional<R::Intent> decodeIntent(std::string_view s) {
    if(s.size()!=intentBytes || !N::type(s,intentType)) return {};
    R::Intent i;
    i.token.session=detail::get(s,8);i.sequence=static_cast<std::uint32_t>(detail::get(s,4));
    i.token.turn=static_cast<std::uint8_t>(s[0]);i.token.slot=static_cast<std::uint8_t>(s[1]);
    i.action=static_cast<R::Action>(s[2]);i.controls=static_cast<std::uint8_t>(s[3]);
    if(!valid(i)) return {};
    return i;
}
inline std::string encodeFrame(const Frame& f) {
    if(!valid(f)) return {};
    auto out=N::begin(stateType);const auto& s=f.state;const auto& v=f.visual;
    detail::put(out,s.session,8);detail::put(out,s.revision,4);detail::put(out,f.frameSequence,4);
    for(auto x:{static_cast<std::uint8_t>(s.phase),s.participants,s.present,s.turn,s.active}) out.push_back(static_cast<char>(x));
    for(auto x:s.finished) out.push_back(static_cast<char>(x));
    for(auto x:s.scores) detail::put(out,x,4);
    out.push_back(static_cast<char>(v.phase));out.push_back(v.ballPoseValid?1:0);
    for(auto x:{v.x,v.s,v.offset,v.charge,v.left,v.right}) N::putFloat(out,x);
    detail::put(out,v.ballScore,4);
    out.push_back(static_cast<char>(v.targetMask));out.push_back(static_cast<char>(v.laneMask));
    return out;
}
inline std::optional<Frame> decodeFrame(std::string_view s) {
    if(s.size()!=frameBytes || !N::type(s,stateType)) return {};
    Frame f;auto& a=f.state;auto& v=f.visual;
    const auto octet=[&](){return static_cast<std::uint8_t>(detail::get(s,1));};
    a.session=detail::get(s,8);a.revision=static_cast<std::uint32_t>(detail::get(s,4));
    f.frameSequence=static_cast<std::uint32_t>(detail::get(s,4));
    a.phase=static_cast<R::Phase>(octet());a.participants=octet();a.present=octet();a.turn=octet();a.active=octet();
    for(auto& x:a.finished) x=octet();
    for(auto& x:a.scores) x=static_cast<std::uint32_t>(detail::get(s,4));
    v.phase=static_cast<C::Phase>(octet());const auto visible=octet();if(visible>1) return {};v.ballPoseValid=visible!=0;
    for(auto* x:{&v.x,&v.s,&v.offset,&v.charge,&v.left,&v.right}) *x=N::nextFloat(s);
    v.ballScore=static_cast<std::uint32_t>(detail::get(s,4));v.targetMask=octet();v.laneMask=octet();
    if(!valid(f)) return {};
    return f;
}
// Call only for a packet from the admitted host; no replay on duplicate,
// delayed frame, old turn, or old session.
class Guest {
public:
    bool receive(const Frame& f) {
        if(!valid(f)) return false;
        if(current_) {
            const auto& old=current_->state;
            if(f.state.session<old.session) return false;
            if(f.state.session==old.session && (f.frameSequence<=current_->frameSequence ||
               f.state.revision<old.revision || f.state.turn<old.turn ||
               (old.phase==R::Phase::Complete && f.state.phase!=R::Phase::Complete))) return false;
        }
        current_=f;
        return true;
    }
    const std::optional<Frame>& frame() const {return current_;}
    void reset() {current_.reset();}
private:
    std::optional<Frame> current_;
};

inline constexpr unsigned cabinetCount=R::cabinetCount;
inline constexpr unsigned taggedIntentBytes=intentBytes+1,taggedFrameBytes=frameBytes+1;
struct TaggedIntent {unsigned cabinet{};R::Intent intent;};
struct TaggedFrame {unsigned cabinet{};Frame frame;};
inline bool valid(const TaggedIntent& x){
    return R::validCabinet(x.cabinet)&&valid(x.intent)&&
        (!x.intent.token.session||R::sessionCabinet(x.intent.token.session)==x.cabinet);
}
inline bool valid(const TaggedFrame& x){
    return R::validCabinet(x.cabinet)&&valid(x.frame)&&R::sessionCabinet(x.frame.state.session)==x.cabinet;
}
inline bool intentFamily(std::string_view bytes){return N::type(bytes,intentType);}
inline bool frameFamily(std::string_view bytes){return N::type(bytes,stateType);}
inline std::string encodeTaggedIntent(const TaggedIntent& x){
    if(!valid(x))return {};
    auto out=encodeIntent(x.intent);
    out.insert(out.begin()+5,static_cast<char>(x.cabinet));return out;
}
inline std::string encodeTaggedFrame(const TaggedFrame& x){
    if(!valid(x))return {};
    auto out=encodeFrame(x.frame);
    out.insert(out.begin()+5,static_cast<char>(x.cabinet));return out;
}
inline std::optional<TaggedIntent> decodeTaggedIntent(std::string_view bytes){
    if(bytes.size()!=taggedIntentBytes||!N::type(bytes,intentType))return {};
    const auto cabinet=static_cast<unsigned char>(bytes.front());
    if(!R::validCabinet(cabinet))return {};
    auto inner=N::begin(intentType);inner.append(bytes.substr(1));
    if(auto intent=decodeIntent(inner)){
        TaggedIntent x{cabinet,*intent};if(valid(x))return x;
    }
    return {};
}
inline std::optional<TaggedFrame> decodeTaggedFrame(std::string_view bytes){
    if(bytes.size()!=taggedFrameBytes||!N::type(bytes,stateType))return {};
    const auto cabinet=static_cast<unsigned char>(bytes.front());
    if(!R::validCabinet(cabinet))return {};
    auto inner=N::begin(stateType);inner.append(bytes.substr(1));
    if(auto frame=decodeFrame(inner)){
        TaggedFrame x{cabinet,*frame};if(valid(x))return x;
    }
    return {};
}
// Public-only cabinet frames may share the same broadcast; no private
// balance, ticket or control appears here. Each cabinet owns its own replay fence.
class CabinetGuest {
    std::array<Guest,cabinetCount> cabinets_{};
public:
    bool receive(const TaggedFrame& x){
        return valid(x)&&cabinets_[x.cabinet].receive(x.frame);
    }
    std::optional<Frame> frame(unsigned cabinet)const{
        return R::validCabinet(cabinet)?cabinets_[cabinet].frame():std::nullopt;
    }
    void reset(){for(auto& guest:cabinets_)guest.reset();}
};
// Room integration supplies the single authenticated member's current
// cabinet (pending lobby or playing), never a value from a wire token.
// One sequence space per connected peer fences replay across cabinet changes.
class IntentGate {
    std::array<std::uint32_t,N::capacity> last_{};
public:
    bool admit(unsigned actor,const TaggedIntent& x,std::optional<unsigned> current){
        if(actor>=last_.size()||!valid(x)||x.intent.sequence<=last_[actor])return false;
        if(x.intent.token.session&&x.intent.token.slot!=actor)return false;
        last_[actor]=x.intent.sequence;
        if(x.intent.action==R::Action::Join)
            return !current||*current==x.cabinet;
        return current&&*current==x.cabinet;
    }
    void reset(unsigned actor){if(actor<last_.size())last_[actor]=0;}
};
}
