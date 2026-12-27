#pragma once
#include "PokerWire.h"
#include "ChipLooks.h"
#include "PrizeSession.h"
#include <limits>
#include <algorithm>
#include <array>
#include <optional>

namespace Poker3D::RoomItemWire {

using Id=PrizeSession::InstanceId;
inline constexpr unsigned worldLimit=20, totalSlots=25;
using Kind=PrizeKind;
enum class Op : std::uint8_t { Select, Move, Throw, Pickup, Use, Buy, Equip, Unequip, Pistol, Grenade, ArmGrenade, Respawn, UnlockLook, EquipLook, PlaceCushion };
using PrizeCatalog::sku;
using PrizeCatalog::kind;
inline constexpr auto requestMsg=static_cast<Net::Msg>(11), inventoryMsg=static_cast<Net::Msg>(12),
                      worldMsg=static_cast<Net::Msg>(13), eventMsg=static_cast<Net::Msg>(14);
inline constexpr std::size_t packetLimit=512, pageSize=16;
inline constexpr std::uint8_t noSlot=255;
struct Stamp {
    std::uint64_t epoch{}, revision{};
    bool operator==(const Stamp&) const = default;
};
struct Request {
    std::uint64_t epoch{},sequence{};
    Op operation{};
    std::uint8_t from=noSlot,to=noSlot;
    Id item{},other{};
    std::uint64_t revision{},otherRevision{};
    std::array<float,3> aim{}; // Unit camera-forward vector, Throw only.
};
struct Descriptor {
    Id id{};
    std::uint64_t revision{};
    Kind kind{};
    bool operator==(const Descriptor&) const = default;
};
struct Inventory {
    Stamp stamp{};
    std::array<Descriptor,totalSlots> cells{}; // 0ÃƒÂ¢Ã¢â€šÂ¬Ã¢â‚¬Å“4 hotbar, 5ÃƒÂ¢Ã¢â€šÂ¬Ã¢â‚¬Å“24 backpack.
    unsigned tickets{};
    std::uint64_t boothSequence{};
    PrizeResult boothResult=PrizeResult::Unavailable;
    std::uint8_t selected=noSlot;
    bool operator==(const Inventory&) const = default;
};
struct WorldItem {
    Descriptor item{};
    float x{},y{},z{};
    Net::PoseScene scene=Net::PoseScene::Legacy;
    bool airborne{},occupiedCushion{};
    bool operator==(const WorldItem&) const = default;
};
struct WorldPage {
    Stamp stamp{};
    std::uint8_t total{}, page{}, count{};
    std::array<WorldItem,pageSize> items{};
    bool operator==(const WorldPage&) const = default;
};
enum class Effect : std::uint8_t { Throw=1, Pickup=2, DuckSqueak=3, DuckHitStanding=4, DuckHitSeated=5, PartyHit=6, PistolFx=7, GrenadeFx=8, NoveltyFx=9, PropWindup=10, PropCancel=11, Respawn=12, RespawnDenied=13, BallLand=14, CushionCue=15 };
struct Event {
    Stamp stamp{}; // Host event revision, separate from item/snapshot revision.
    Descriptor item{};
    std::uint8_t actor{}; // Connected room slot; for DuckHit, the struck avatar.
    Effect effect{};
    std::int8_t shoveX{},shoveZ{}; // standing impacts only, centimetres along world X/Z
    std::uint8_t hp{};
    std::array<float,3> point{};
    Net::PoseScene scene{};
    bool operator==(const Event&) const = default;
};

namespace detail {
inline void put64(std::string& s,std::uint64_t n) {
    for (unsigned i=0;i<8;++i) s.push_back(static_cast<char>((n>>(8*i))&255));
}
inline std::uint64_t take64(std::string_view& s) {
    std::uint64_t n=0;
    for (unsigned i=0;i<8;++i) n|=std::uint64_t(static_cast<std::uint8_t>(s[i]))<<(8*i);
    s.remove_prefix(8);
    return n;
}
inline std::uint8_t takeByte(std::string_view& s) {
    const auto n=static_cast<std::uint8_t>(s.front());
    s.remove_prefix(1);
    return n;
}
inline void put(std::string& s,Stamp v) { put64(s,v.epoch); put64(s,v.revision); }
inline Stamp stamp(std::string_view& s) { return {take64(s),take64(s)}; }
inline void put(std::string& s,Descriptor v) {
    put64(s,v.id); put64(s,v.revision); s.push_back(static_cast<char>(v.kind));
}
inline Descriptor descriptor(std::string_view& s) {
    return {take64(s),take64(s),static_cast<Kind>(takeByte(s))};
}
inline bool valid(Stamp v) { return v.epoch && v.revision; }
inline bool valid(Descriptor v,bool allowEmpty=false) {
    if (!v.id) return allowEmpty && !v.revision && v.kind==Kind::TestCube;
    return v.revision && !sku(v.kind).empty();
}
inline bool validAim(std::array<float,3> aim) {
    for(float value:aim) if(!std::isfinite(value) || std::abs(value)>1.f) return false;
    const auto squared=aim[0]*aim[0]+aim[1]*aim[1]+aim[2]*aim[2];
    return squared>=.995f && squared<=1.005f;
}
inline bool valid(Request v) {
    if(!v.epoch || !v.sequence || bool(v.item)!=bool(v.revision) || bool(v.other)!=bool(v.otherRevision)) return false;
    if(v.operation!=Op::Throw && v.operation!=Op::Pistol && v.operation!=Op::Grenade && v.aim!=std::array<float,3>{}) return false;
    switch(v.operation) {
    case Op::Select:
        return v.from<PrizeSession::slotCount && v.to==noSlot && !v.other;
    case Op::Move:
        return v.from<totalSlots && v.to<totalSlots && v.from!=v.to && (v.item || v.other);
    case Op::Throw: case Op::Pistol: case Op::Grenade:
        if(!validAim(v.aim)) return false;
        [[fallthrough]];
    case Op::Pickup: case Op::Use: case Op::ArmGrenade:
        return v.from==noSlot && v.to==noSlot && v.item && !v.other;
    case Op::PlaceCushion:
        return v.from<24 && v.to==noSlot && v.item && !v.other;
    case Op::Buy: case Op::Equip:
        return (v.from==noSlot || PrizeCatalog::forSale(static_cast<Kind>(v.from))) && v.to==noSlot && !v.item && !v.other;
    case Op::Respawn:
        return v.from==noSlot && v.to==noSlot && v.item && v.revision==1 && !v.other;
    case Op::UnlockLook: case Op::EquipLook:
        return ChipLooks::valid(static_cast<ChipLook>(v.from)) && v.to==noSlot && !v.item && !v.other;
    case Op::Unequip:
        return v.from==noSlot && v.to==noSlot && !v.item && !v.other;
    }
    return false;
}
inline bool valid(const Inventory& v) {
    if(!valid(v.stamp) || (v.selected!=noSlot && v.selected>=PrizeSession::slotCount) ||
       v.tickets>static_cast<unsigned>(std::numeric_limits<int>::max()) ||
       v.boothResult>PrizeResult::Dropped) return false;
    for(std::size_t i=0;i<v.cells.size();++i) {
        const auto& d=v.cells[i];
        if(!valid(d,true)) return false;
        if(d.id) for(std::size_t j=0;j<i;++j) if(v.cells[j].id==d.id) return false;
    }
    return true;
}
inline unsigned pageCount(unsigned total) { return std::max(1u,(total+unsigned(pageSize)-1)/unsigned(pageSize)); }
inline bool valid(const WorldPage& v) {
    if (!valid(v.stamp) || v.total>worldLimit || v.page>=pageCount(v.total) ||
        v.count!=std::min(pageSize,v.total-v.page*pageSize)) return false;
    Id last=0;
    for (std::size_t i=0;i<v.count;++i) {
        const auto& w=v.items[i];
        if (!valid(w.item) || w.item.id<=last) return false;
        if(w.scene>Net::PoseScene::Interior || (w.scene==Net::PoseScene::Exterior && !PrizeCatalog::outdoorToy(w.item.kind))) return false;
        if(w.occupiedCushion && (w.airborne || w.scene==Net::PoseScene::Exterior || !PrizeCatalog::isCushion(w.item.kind))) return false;
        for (float n:{w.x,w.y,w.z}) if (!std::isfinite(n) || std::abs(n)>8192.f) return false;
        last=w.item.id;
    }
    return true;
}
inline bool cosmetic(Effect e) {return e==Effect::PistolFx || e==Effect::GrenadeFx || e==Effect::NoveltyFx || e==Effect::BallLand || e==Effect::CushionCue;}
inline bool positioned(Effect e) { return cosmetic(e) || e==Effect::Respawn; }
inline bool valid(Event v) {
    if(v.effect==Effect::Respawn || v.effect==Effect::RespawnDenied) {
        if(!valid(v.stamp) || !v.item.id || v.item.revision!=1 || v.item.kind!=Kind::TestCube ||
           v.actor>=Net::capacity || v.shoveX || v.shoveZ || v.hp) return false;
        if(v.effect==Effect::RespawnDenied)
            return v.scene==Net::PoseScene::Legacy && v.point==std::array<float,3>{};
        return v.scene!=Net::PoseScene::Exterior &&
            Net::valid(Net::Pose{v.point[0],v.point[1],v.point[2],0,0,0,true,{}, {},0,v.scene});
    }
    if(cosmetic(v.effect)) {
        if(!valid(v.stamp) || !valid(v.item) || v.actor>=Net::capacity ||
           v.shoveX||v.shoveZ||(v.effect==Effect::BallLand ? (v.item.kind!=Kind::BallLarge || v.hp==0 || v.hp>100) : v.hp!=0) ||
           (v.scene!=Net::PoseScene::Interior && v.scene!=Net::PoseScene::Legacy &&
            !(v.scene==Net::PoseScene::Exterior && ((v.effect==Effect::NoveltyFx && PrizeCatalog::outdoorToy(v.item.kind)) || v.effect==Effect::BallLand))) ||
           (v.effect==Effect::CushionCue && !PrizeCatalog::isCushion(v.item.kind)) ||
           (v.effect==Effect::PistolFx && v.item.kind!=Kind::Pistol) ||
           (v.effect==Effect::GrenadeFx && v.item.kind!=Kind::Grenade) ||
           (v.effect==Effect::NoveltyFx && v.item.kind!=Kind::SprayCan && v.item.kind!=Kind::Hammer &&
            v.item.kind!=Kind::Confetti && v.item.kind!=Kind::Chicken && v.item.kind!=Kind::OrangeToy && !PrizeCatalog::isCushion(v.item.kind)))
            return false;
        for(float n:v.point) if(!std::isfinite(n) || std::abs(n)>8192.f) return false;
        return true;
    }
    if(v.point!=std::array<float,3>{} || v.scene!=Net::PoseScene::Legacy) return false;
    return valid(v.stamp) && valid(v.item) && v.actor<Net::capacity &&
        ((v.effect==Effect::PartyHit && v.hp<=100 && (v.item.kind==Kind::Pistol || v.item.kind==Kind::Grenade)) ||
         (v.hp==0 && (v.effect==Effect::Throw || v.effect==Effect::Pickup ||
         ((v.effect==Effect::PropWindup || v.effect==Effect::PropCancel) && v.item.kind!=Kind::Grenade) ||
         ((v.effect==Effect::DuckSqueak || v.effect==Effect::DuckHitStanding ||
           v.effect==Effect::DuckHitSeated) && v.item.kind==Kind::RubberDuck))));
}
}

inline std::string encodeRequest(Request v) {
    using namespace detail;
    if(!valid(v)) return {};
    auto s=Net::begin(requestMsg);
    for(auto n:{v.epoch,v.sequence,v.item,v.revision,v.other,v.otherRevision}) put64(s,n);
    s.push_back(static_cast<char>(v.operation)); s.push_back(static_cast<char>(v.from)); s.push_back(static_cast<char>(v.to));
    if(v.operation==Op::Throw || v.operation==Op::Pistol || v.operation==Op::Grenade) for(float component:v.aim) Net::putFloat(s,component);
    return s;
}
inline bool decodeRequest(std::string_view s,Request& out) {
    using namespace detail;
    if(!Net::type(s,requestMsg) || (s.size()!=51 && s.size()!=63)) return false;
    Request v; v.epoch=take64(s); v.sequence=take64(s); v.item=take64(s); v.revision=take64(s);
    v.other=take64(s); v.otherRevision=take64(s); v.operation=static_cast<Op>(takeByte(s));
    v.from=takeByte(s); v.to=takeByte(s);
    if(v.operation==Op::Throw || v.operation==Op::Pistol || v.operation==Op::Grenade) {
        if(s.size()!=12) return false;
        for(float& value:v.aim) value=Net::nextFloat(s);
    } else if(!s.empty()) return false;
    if(!valid(v)) return false;
    out=v; return true;
}
inline constexpr std::size_t inventoryBytes=34+17*totalSlots;
static_assert(5+inventoryBytes<=packetLimit && 5+19+29*pageSize<=packetLimit);
static_assert(worldLimit<=255 && (worldLimit+pageSize-1)/pageSize<=8);

inline std::string encodeInventory(const Inventory& v) {
    using namespace detail;
    if(!valid(v)) return {};
    auto s=Net::begin(inventoryMsg); put(s,v.stamp); put64(s,v.tickets); put64(s,v.boothSequence);
    s.push_back(static_cast<char>(v.selected)); s.push_back(static_cast<char>(v.boothResult));
    for(auto d:v.cells) put(s,d);
    return s;
}
inline bool decodeInventory(std::string_view s,Inventory& out) {
    using namespace detail;
    if(!Net::type(s,inventoryMsg) || s.size()!=inventoryBytes) return false;
    Inventory v; v.stamp=stamp(s);
    const auto tickets=take64(s); v.boothSequence=take64(s);
    if(tickets>static_cast<unsigned>(std::numeric_limits<int>::max())) return false;
    v.tickets=static_cast<unsigned>(tickets);
    v.selected=takeByte(s); v.boothResult=static_cast<PrizeResult>(takeByte(s));
    for(auto& d:v.cells) d=descriptor(s);
    if(!valid(v)) return false;
    out=v; return true;
}

inline std::string encodeWorldPage(const WorldPage& v) {
    using namespace detail;
    if (!valid(v)) return {};
    auto s=Net::begin(worldMsg); put(s,v.stamp);
    for (auto n:{v.total,v.page,v.count}) s.push_back(static_cast<char>(n));
    for (std::size_t i=0;i<v.count;++i) {
        const auto& w=v.items[i]; put(s,w.item);
        for (float f:{w.x,w.y,w.z}) Net::putFloat(s,f);
        s.push_back(static_cast<char>(unsigned(w.scene)|(w.airborne?4u:0u)|(w.occupiedCushion?8u:0u)));
    }
    return s;
}
inline bool decodeWorldPage(std::string_view s,WorldPage& out) {
    using namespace detail;
    if (!Net::type(s,worldMsg) || s.size()<19 || s.size()>packetLimit-5) return false;
    WorldPage v; v.stamp=stamp(s); v.total=takeByte(s); v.page=takeByte(s); v.count=takeByte(s);
    if (v.count>pageSize || s.size()!=30*std::size_t(v.count)) return false;
    for (std::size_t i=0;i<v.count;++i) {
        auto& w=v.items[i]; w.item=descriptor(s);
        w.x=Net::nextFloat(s); w.y=Net::nextFloat(s); w.z=Net::nextFloat(s);
        const auto flags=takeByte(s); if(flags&~15u) return false;
        w.scene=static_cast<Net::PoseScene>(flags&3u);w.airborne=(flags&4u)!=0;w.occupiedCushion=(flags&8u)!=0;
    }
    if (!valid(v)) return false;
    out=v; return true;
}

inline bool validShove(const Event& event) {
    const int x=event.shoveX,z=event.shoveZ;
    return event.effect==Effect::DuckHitStanding ? x*x+z*z<=30*30 : x==0 && z==0;
}
inline std::string encodeEvent(Event v) {
    using namespace detail;
    if (!valid(v) || !validShove(v)) return {};
    auto s=Net::begin(eventMsg); put(s,v.stamp); put(s,v.item);
    s.push_back(static_cast<char>(v.actor)); s.push_back(static_cast<char>(v.effect));
    if(positioned(v.effect)) {
        s.push_back(static_cast<char>(v.scene));
        for(float n:v.point) Net::putFloat(s,n);
        if(v.effect==Effect::BallLand) s.push_back(static_cast<char>(v.hp));
    }
    if(v.effect==Effect::PartyHit) s.push_back(static_cast<char>(v.hp));
    if(v.effect==Effect::DuckHitStanding) {
        s.push_back(std::bit_cast<char>(v.shoveX)); s.push_back(std::bit_cast<char>(v.shoveZ));
    }
    return s;
}
inline bool decodeEvent(std::string_view s,Event& out) {
    using namespace detail;
    if (!Net::type(s,eventMsg) || (s.size()!=35 && s.size()!=36 && s.size()!=37 && s.size()!=48 && s.size()!=49)) return false;
    Event v; v.stamp=stamp(s); v.item=descriptor(s); v.actor=takeByte(s);
    v.effect=static_cast<Effect>(takeByte(s));
    if(positioned(v.effect)) {
        if(s.size()!=(v.effect==Effect::BallLand?14u:13u)) return false;
        v.scene=static_cast<Net::PoseScene>(takeByte(s));
        for(float& n:v.point) n=Net::nextFloat(s);
        if(v.effect==Effect::BallLand) v.hp=takeByte(s);
    } else if(v.effect==Effect::PartyHit) {
        if(s.size()!=1) return false;
        v.hp=takeByte(s);
    } else if(v.effect==Effect::DuckHitStanding) {
        if(s.size()!=2) return false;
        v.shoveX=std::bit_cast<std::int8_t>(s[0]); v.shoveZ=std::bit_cast<std::int8_t>(s[1]);
    } else if(!s.empty()) return false;
    if (!valid(v) || !validShove(v)) return false;
    out=v; return true;
}

// A replica keeps last committed world state while receiving a newer page set.
// Bind epoch once from the authenticated host/room handshake, not these pages.
class WorldInbox {
    std::uint64_t epoch_{}, pendingRevision_{}, committedRevision_{};
    unsigned total_{}, pages_{}, committedSize_{};
    std::array<WorldItem,worldLimit> staging_{}, committed_{};
public:
    void begin(std::uint64_t epoch) { *this={}; epoch_=epoch; }
    std::uint64_t revision() const { return committedRevision_; }
    unsigned size() const { return committedSize_; }
    const auto& items() const { return committed_; }
    bool accept(const WorldPage& v) {
        if (!detail::valid(v) || !epoch_ || v.stamp.epoch!=epoch_ ||
            v.stamp.revision<=committedRevision_ || v.stamp.revision<pendingRevision_) return false;
        if (v.stamp.revision>pendingRevision_) {
            pendingRevision_=v.stamp.revision; total_=v.total; pages_=0;
        }
        const unsigned bit=1u<<v.page;
        if (v.total!=total_ || (pages_&bit)) return false;
        std::copy_n(v.items.begin(),v.count,staging_.begin()+v.page*pageSize);
        pages_|=bit;
        if (pages_!=(1u<<detail::pageCount(total_))-1) return false;
        for (unsigned i=1;i<total_;++i)
            if (staging_[i-1].item.id>=staging_[i].item.id) return false;
        committed_=staging_; committedSize_=total_; committedRevision_=pendingRevision_;
        return true;
    }
};
// Accept only authenticated host messages in current room epoch and order.
class EventInbox {
    std::uint64_t epoch_{}, revision_{};
public:
    void begin(std::uint64_t epoch) { epoch_=epoch; revision_=0; }
    bool accept(Event v) {
        if (!detail::valid(v) || !epoch_ || v.stamp.epoch!=epoch_ || v.stamp.revision<=revision_) return false;
        revision_=v.stamp.revision; return true;
    }
};
} // namespace Poker3D::RoomItemWire
