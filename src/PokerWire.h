#pragma once
#include "CasinoExteriorBounds.h"
#include "PrizeCatalog.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>
#include <string_view>

namespace Poker3D::Net {
constexpr unsigned capacity = 4;
constexpr std::string_view magic("P3D\x40",4);
enum class Msg : std::uint8_t { Assign=1, Pose=2, Snapshot=3, SeatRequest=4, SeatSnapshot=5, Hello=8, RouletteState=24 };
// Signed [-127,127] axes relative to the seated torso. -128 is reserved.
struct SeatLook { std::int8_t yaw{},pitch{}; };
inline constexpr std::uint8_t seatedPoseMotion=3;
enum class PoseScene : std::uint8_t { Legacy, Exterior, Interior };
enum class EquippedVisual : std::uint8_t { Empty, TestCube, RubberDuck };
inline constexpr EquippedVisual visualFor(PrizeKind kind) {
    return kind==PrizeKind::Count?EquippedVisual::Empty:static_cast<EquippedVisual>(1+static_cast<unsigned>(kind));
}
inline constexpr PrizeKind kindFor(EquippedVisual visual) {
    return visual==EquippedVisual::Empty?PrizeKind::Count:static_cast<PrizeKind>(static_cast<unsigned>(visual)-1);
}
struct Pose {
    float x{},y{},z{},yaw{},phase{};
    std::uint8_t motion{};
    bool active{};
    SeatLook gaze{};
    EquippedVisual equipped{};
    std::uint8_t eyeZoom{}; // 0..100 cosmetic strength; no camera or inventory data
    PoseScene scene=PoseScene::Legacy;
};
using Room=std::array<Pose,capacity>;
template<class Lookup> void refreshEquipped(Room& room,Lookup lookup) {
    for(unsigned i=0;i<capacity;++i)
        room[i].equipped=room[i].active ? lookup(i) : EquippedVisual::Empty;
}
inline EquippedVisual remoteEquipped(const Room* room,unsigned slot,unsigned viewer) {
    if(!room || slot>=capacity || slot==viewer || !(*room)[slot].active) return {};
    return (*room)[slot].equipped;
}
inline std::string begin(Msg m) { std::string s(magic); s.push_back(static_cast<char>(m)); return s; }
inline bool type(std::string_view& s, Msg m) {
    if (s.size()<5 || s.substr(0,4)!=magic || static_cast<std::uint8_t>(s[4])!=static_cast<std::uint8_t>(m)) return false;
    s.remove_prefix(5); return true;
}
inline void putFloat(std::string& s,float f) {
    auto v=std::bit_cast<std::uint32_t>(f);
    for (unsigned i=0;i<4;++i) s.push_back(static_cast<char>((v>>(i*8))&255));
}
inline float nextFloat(std::string_view& s) {
    std::uint32_t v=0;
    for(unsigned i=0;i<4;++i) v|=std::uint32_t(static_cast<unsigned char>(s[i]))<<(8*i);
    s.remove_prefix(4); return std::bit_cast<float>(v);
}
constexpr unsigned poseBytes=26;
inline constexpr std::uint8_t maxEyeZoom=100;
inline std::uint8_t packEyeZoom(float intensity) {
    if(!std::isfinite(intensity)) return 0;
    return static_cast<std::uint8_t>(std::lround(std::clamp(intensity,0.f,1.f)*maxEyeZoom));
}
inline constexpr float unpackEyeZoom(std::uint8_t value) {
    return static_cast<float>(std::min(value,maxEyeZoom))/maxEyeZoom;
}
inline bool valid(Pose p) {
    bool fit=false;
    switch(p.scene) {
    case PoseScene::Legacy: fit=std::abs(p.x)<=4.51f && std::abs(p.z)<=4.01f && p.y<=.85f; break;
    case PoseScene::Exterior: {
        using namespace Poker3D::CasinoExteriorBounds;
        fit=p.active && p.x>=minX && p.x<maxX && p.z>=minZ && p.z<maxZ &&
            p.y<=maxPoseY && p.motion!=seatedPoseMotion;
        break;
    }
    case PoseScene::Interior: fit=p.active && p.x>=-45.1f && p.x<=53.1f && p.z>=-37.1f && p.z<=26.1f && p.y<=6.30f; // Host verifies actual stair support and step transitions. break;
    }
    if(!fit) return false;
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
           std::isfinite(p.yaw) && std::isfinite(p.phase) && p.y>=0.f &&
           std::abs(p.yaw)<=3.15f && p.phase>=0.f && p.phase<=1.f && p.motion<=6 &&
           p.gaze.yaw>=-127 && p.gaze.pitch>=-127 &&
           (p.motion==seatedPoseMotion || (p.gaze.yaw==0 && p.gaze.pitch==0));
}
inline void appendPose(std::string& s,Pose p) {
    for (float f:{p.x,p.y,p.z,p.yaw,p.phase}) putFloat(s,f);
    s.push_back(static_cast<char>(p.motion)); s.push_back(p.active ? 1 : 0);
    s.push_back(std::bit_cast<char>(p.gaze.yaw));
    s.push_back(std::bit_cast<char>(p.gaze.pitch));
    s.push_back(static_cast<char>(p.active ? std::min(p.eyeZoom,maxEyeZoom) : 0));
    s.push_back(static_cast<char>(p.scene));
}
inline bool takePose(std::string_view& s,Pose& p) {
    if(s.size()<poseBytes) return false;
    Pose out;
    out.x=nextFloat(s);out.y=nextFloat(s);out.z=nextFloat(s);
    out.yaw=nextFloat(s);out.phase=nextFloat(s);
    out.motion=static_cast<std::uint8_t>(s[0]);
    if(s[1]!=0 && s[1]!=1) return false;
    out.active=s[1]!=0;
    out.gaze={std::bit_cast<std::int8_t>(s[2]),std::bit_cast<std::int8_t>(s[3])};
    const auto zoom=static_cast<std::uint8_t>(s[4]);
    if(zoom>maxEyeZoom || (!out.active && zoom)) return false;
    out.eyeZoom=zoom;
    out.scene=static_cast<PoseScene>(static_cast<std::uint8_t>(s[5]));
    s.remove_prefix(6);
    if(!valid(out)) return false;
    p=out; return true;
}
inline std::string encodePose(Pose p) { auto s=begin(Msg::Pose); appendPose(s,p); return s; }
inline bool decodePose(std::string_view s,Pose& p) {
    return type(s,Msg::Pose) && s.size()==poseBytes && takePose(s,p) && p.active;
}
// Equipped is host-only public presentation metadata after each base pose.
// Guest Pose intents carry gaze and quantized eye strength, never equipped visuals.
inline std::string encodeRoom(const Room& r) {
    auto s=begin(Msg::Snapshot);
    for(auto p:r) {
        appendPose(s,p);
        s.push_back(static_cast<char>(p.active ? p.equipped : EquippedVisual::Empty));
    }
    return s;
}
inline bool decodeRoom(std::string_view s,Room& r) {
    Room out{};
    if(!type(s,Msg::Snapshot) || s.size()!=capacity*(poseBytes+1)) return false;
    for(auto& p:out) {
        if(!takePose(s,p)) return false;
        const auto visual=static_cast<std::uint8_t>(s.front());
        if(visual>static_cast<std::uint8_t>(EquippedVisual::Empty)+static_cast<unsigned>(PrizeKind::Count) || (!p.active && visual)) return false;
        p.equipped=static_cast<EquippedVisual>(visual);
        s.remove_prefix(1);
    }
    r=out; return true;
}
inline constexpr std::size_t maxRouletteStatePacket=1724;
inline bool isExtendedTableState(std::string_view payload) {
    auto probe=payload;return (payload.size()<=maxRouletteStatePacket && type(probe,Msg::RouletteState)) ||
        (payload.size()<=912 && type(probe=payload,static_cast<Msg>(47))) ||
        (payload.size()<=2492 && type(payload,static_cast<Msg>(45)));
}
inline std::string assign(unsigned slot) { auto s=begin(Msg::Assign); s.push_back(static_cast<char>(slot)); return s; }
inline bool decodeAssign(std::string_view s,unsigned& slot) {
    if(!type(s,Msg::Assign) || s.size()!=1) return false;
    const auto id=static_cast<unsigned char>(s[0]);
    if(id==0 || id>=capacity) return false;
    slot=id; return true;
}

// Exact same feature state on all peers: geometry/collision must not diverge
// between a slot-enabled source candidate and the disabled base room.
inline bool slotFeatureEnabled() {
    static const bool enabled=[] {const char* env=std::getenv("POKER3D_ENABLE_SLOTS");return env&&std::string_view(env)=="1";}();
    return enabled;
}
inline bool arcadeFeatureEnabled() {
#ifdef POKER3D_CASINO_ARCADE
    static const bool enabled=[] {const char* env=std::getenv("POKER3D_ENABLE_ONLINE_ARCADE");return env&&std::string_view(env)=="1";}();
    return enabled;
#else
    return false;
#endif
}
inline constexpr bool slotBonusFeatureEnabled(){
#ifdef POKER3D_SLOT_BONUS
    return true;
#else
    return false;
#endif
}
inline std::uint8_t roomFeatureBits(bool slots,bool arcade,bool bonus=slotBonusFeatureEnabled()) {return static_cast<std::uint8_t>((slots?1u:0u)|(arcade?2u:0u)|(bonus?4u:0u));}
inline std::string hello(bool slots=slotFeatureEnabled(),bool arcade=arcadeFeatureEnabled(),bool bonus=slotBonusFeatureEnabled()) {auto s=begin(Msg::Hello);s.push_back(roomFeatureBits(slots,arcade,bonus));return s;}
inline bool decodeHello(std::string_view s,bool slots=slotFeatureEnabled(),bool arcade=arcadeFeatureEnabled(),bool bonus=slotBonusFeatureEnabled()) {return type(s,Msg::Hello)&&s.size()==1&&static_cast<std::uint8_t>(s[0])==roomFeatureBits(slots,arcade,bonus);}
inline bool otherProtocol(std::string_view s) {
    if(s.size()<5||s.substr(0,3)!=magic.substr(0,3))return false;
    if(s[3]!=magic[3])return true;
    return static_cast<std::uint8_t>(s[4])==static_cast<std::uint8_t>(Msg::Hello)&&!decodeHello(s);
}

// Indexed by transport-assigned player slot; capacity means standing.
using SeatMap = std::array<unsigned,capacity>;
constexpr SeatMap standingSeats{capacity,capacity,capacity,capacity};

inline std::string encodeSeatRequest(unsigned stool) {
    if(stool>capacity) return {};
    auto s=begin(Msg::SeatRequest); s.push_back(static_cast<char>(stool)); return s;
}
inline bool decodeSeatRequest(std::string_view s,unsigned& stool) {
    if(!type(s,Msg::SeatRequest) || s.size()!=1) return false;
    const auto k=static_cast<unsigned char>(s.front());
    if(k>capacity) return false;
    stool=k; return true;
}
inline std::string encodeSeats(const SeatMap& seats) {
    auto s=begin(Msg::SeatSnapshot);
    for(auto stool:seats) s.push_back(static_cast<char>(stool));
    return s;
}
inline bool decodeSeats(std::string_view s,SeatMap& seats) {
    if(!type(s,Msg::SeatSnapshot) || s.size()!=capacity) return false;
    unsigned seen=0;
    SeatMap next{};
    for(unsigned i=0;i<capacity;++i) {
        const auto stool=static_cast<unsigned char>(s[i]);
        if(stool>capacity) return false;
        if(stool<capacity) {
            const auto bit=1u<<stool;
            if(seen&bit) return false;
            seen|=bit;
        }
        next[i]=stool;
    }
    seats=next; return true;
}
struct SeatAuthority {
    SeatMap seats=standingSeats;
    // A seated player must explicitly stand before choosing another stool.
    bool change(unsigned player,unsigned stool) {
        if(player>=capacity || stool>capacity || seats[player]==stool) return false;
        if(stool<capacity) {
            if(seats[player]<capacity) return false;
            for(auto held:seats) if(held==stool) return false;
        }
        seats[player]=stool;
        return true;
    }
};

struct Slots {
    std::array<std::uint64_t,3> allowed{};
    // Immutable correspondence keeps color and spawn stable if a friend reconnects.
    unsigned forPeer(std::uint64_t id) const {
        if (id) for(unsigned i=0;i<allowed.size();++i) if(allowed[i]==id) return i+1;
        return capacity;
    }
};
} // namespace Poker3D::Net
