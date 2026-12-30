#pragma once
#include "CasinoInteriorStairs.h"
#include "PokerWire.h"
#include <array>
#include <cstdint>
#include <cmath>
#include <string_view>
#include <optional>
#include <vector>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
namespace Poker3D::BarPint {
// Only the existing main bar pint and one measured WH IPA tap are interactive.
// The upstairs pint and other display props remain static. No wallet, inventory
// purchase or player-effect state is touched. A room owns this transient glass.
using Layout=CasinoGameplayLayout;
inline constexpr glm::vec3 glassShell=glm::vec3{.50f,1.204f,-34.50f}+CasinoBars::counterShift;
inline constexpr glm::vec3 tapShell=CasinoBars::visuals[11].local+glm::vec3{-.70f,.598f,.0517f};
inline constexpr glm::vec3 glassWorld=Layout::shellOrigin+glassShell;
inline constexpr glm::vec3 tapWorld=Layout::shellOrigin+tapShell;
inline constexpr std::string_view glassModel="assets/models/pint-glass/pint-shaker-wh.glb";
inline constexpr std::string_view tapName="White House IPA";
enum class Action : unsigned { PickUp, Fill, Drink, Return, Abandon };
enum class Contents : unsigned { RestingEmpty, HeldEmpty, HeldFull };
enum class Result : unsigned { Applied, Unchanged, Stale, NotReady, WrongPlace, Busy, NotHolder, AlreadyEmpty, AlreadyFull };
struct Actor {
    Net::Pose pose{}; // authoritative feet, scene and facing from the existing room
    bool standing{}, emptyOtherHand{}, interactionAllowed{};
};
inline bool finite(const glm::vec3& p) {
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
inline bool standingInterior(const Actor& a) {
    const auto& p=a.pose; const glm::vec3 feet{p.x,p.y,p.z};
    return p.active && a.standing && a.emptyOtherHand && a.interactionAllowed &&
        p.scene==Net::PoseScene::Interior && finite(feet) && std::abs(p.y)<.05f &&
        Layout::permitsFeet(feet) &&
        CasinoInteriorStairs::advertisedGround(feet,p.motion,p.phase).value_or(-1.f)==0.f;
}
// The facing argument is an authenticated host-side camera/pose ray, not the
// remote target position. Exact input binding remains a separate live adapter.
inline bool reach(const Actor& a,glm::vec3 aim,Action op) {
    if(!standingInterior(a) || !finite(aim)) return false;
    const float l=glm::length(aim);
    if(l<.995f || l>1.005f) return false;
    const glm::vec3 eye{a.pose.x,a.pose.y+CasinoInteriorStairs::eyeHeight,a.pose.z};
    const auto local=eye-Layout::shellOrigin;
    const bool fill=op==Action::Fill;
    if(fill) {
        // Only the actual rear tap lane, not via the solid guest counter.
        if(std::abs(local.x-tapShell.x)>.42f || local.z< -40.10f || local.z> -38.91f) return false;
    } else {
        // Existing glass is on the front countertop; behind-bar reach denied.
        if(std::abs(local.x-glassShell.x)>.60f || local.z< -36.48f || local.z> -35.80f) return false;
    }
    const auto target=fill?tapWorld:glassWorld+glm::vec3{0,.075f,0};
    const auto delta=target-eye; const float distance=glm::length(delta);
    return distance<1.65f && distance>.15f && glm::dot(aim/l,delta/distance)>.965f;
}
struct Snapshot {
    std::uint64_t epoch{},revision{},holder{},generation{};
    Contents contents=Contents::RestingEmpty;
    bool operator==(const Snapshot&) const=default;
};
struct Request {
    std::uint64_t epoch{},revision{},sequence{};
    Action action{};
};
class Room {
    struct Peer {std::uint64_t player{},generation{},lastSequence{};};
    std::array<Peer,Net::capacity> peers_{};
    Snapshot glass_{};
    bool heldBy(const Peer& p) const {
        return p.player && p.player==glass_.holder && p.generation==glass_.generation;
    }
    void change(Contents state,const Peer& p) {
        ++glass_.revision;glass_.contents=state;
        glass_.holder=p.player;glass_.generation=p.generation;
    }
    void change(Contents state) {change(state,Peer{});}
public:
    explicit Room(std::uint64_t epoch):glass_{epoch,1,0,0,Contents::RestingEmpty} {}
    const Snapshot& snapshot() const {return glass_;}
    // Host transport supplies a unique connection generation. Exact slot reuse
    // cannot transfer glass ownership; same generation preserves replay fence.
    bool bind(unsigned slot,std::uint64_t player,std::uint64_t generation) {
        if(slot>=peers_.size() || !player || !generation || !glass_.epoch) return false;
        auto& p=peers_[slot];
        if(p.player==player && p.generation==generation) return true;
        for(unsigned i=0;i<peers_.size();++i) if(i!=slot && peers_[i].player==player) return false;
        if(heldBy(p)) change(Contents::RestingEmpty);
        p={player,generation,0};return true;
    }
    void disconnect(unsigned slot,std::uint64_t player,std::uint64_t generation) {
        if(slot>=peers_.size())return;
        auto& p=peers_[slot];
        if(p.player!=player||p.generation!=generation)return;
        if(heldBy(p))change(Contents::RestingEmpty);
        p={};
    }
    // Host calls on actual modal/seat/other-held/scene lifecycle transitions;
    // this returns one vessel without granting an inventory item or payout.
    void reconcile(unsigned slot,const Actor& actor) {
        if(slot>=peers_.size()||!heldBy(peers_[slot]))return;
        if(!standingInterior(actor))
            change(Contents::RestingEmpty);
    }
    Result apply(unsigned slot,std::uint64_t player,std::uint64_t generation,
                 const Actor& actor,glm::vec3 hostAim,Request request) {
        if(slot>=peers_.size()||!glass_.epoch)return Result::NotReady;
        auto& p=peers_[slot];
        if(!p.player||p.player!=player||p.generation!=generation)return Result::NotReady;
        if(request.epoch!=glass_.epoch||!request.sequence||request.sequence<=p.lastSequence)return Result::Stale;
        p.lastSequence=request.sequence;
        // Lifecycle abandonment is holder-scoped and safe even after a stale revision.
        if(request.action==Action::Abandon){if(!heldBy(p))return Result::NotHolder;change(Contents::RestingEmpty);return Result::Applied;}
        if(request.revision!=glass_.revision)return Result::Stale;
        if(!standingInterior(actor))return Result::NotReady;
        switch(request.action) {
        case Action::PickUp:
            if(glass_.contents!=Contents::RestingEmpty)return Result::Busy;
            if(!reach(actor,hostAim,request.action))return Result::WrongPlace;
            change(Contents::HeldEmpty,p);return Result::Applied;
        case Action::Fill:
            if(!heldBy(p))return Result::NotHolder;
            if(glass_.contents==Contents::HeldFull)return Result::AlreadyFull;
            if(!reach(actor,hostAim,request.action))return Result::WrongPlace;
            change(Contents::HeldFull,p);return Result::Applied;
        case Action::Drink:
            if(!heldBy(p))return Result::NotHolder;
            if(glass_.contents!=Contents::HeldFull)return Result::AlreadyEmpty;
            change(Contents::HeldEmpty,p);return Result::Applied;
        case Action::Return:
            if(!heldBy(p))return Result::NotHolder;
            if(!reach(actor,hostAim,request.action))return Result::WrongPlace;
            change(Contents::RestingEmpty);return Result::Applied;
        case Action::Abandon:break; // processed before revision/standing guards
        }
        return Result::Unchanged;
    }
};
// Single-instance render contract: no simultaneously visible static pickup
// and held copy. The native adapter must use the existing exact base-centred
// glass mesh and its verified inner profile; no invented model is required.
struct Presentation {
    bool restingGlass{},heldGlass{},filled{};
    std::uint64_t holder{};
    std::string_view action{};
};
inline Presentation present(const Snapshot& s,std::uint64_t viewer) {
    const bool held=s.contents!=Contents::RestingEmpty && s.holder!=0;
    if(!held)return {true,false,false,0,"Pick up glass"};
    const bool full=s.contents==Contents::HeldFull;
    return {false,true,full,s.holder,viewer!=s.holder?"Glass in use":
        (full?"Drink or return glass":"Fill at WH IPA tap or return")};
}
// From exact manifest-pinned v001 shaker inner wall rings at y=.012/.142,
// r=.029/.0397. Keep liquid entirely inside with a 0.7mm radial gap.
inline constexpr float liquidBottom=.013f,liquidTop=.125f;
inline constexpr float liquidBottomRadius=.0283f;
inline constexpr float liquidTopRadius=.029f+(.0397f-.029f)*(liquidTop-.012f)/(.142f-.012f)-.0007f;
// Actual renderer mesh shared with the CPU verification/export fixture.
// Caldera's preview convention uses clockwise front-face winding.
struct LiquidVertex {glm::vec3 position,color,normal;glm::vec2 uv;};
struct LiquidMesh {std::vector<LiquidVertex> vertices;std::vector<std::uint32_t> indices;};
inline LiquidMesh liquidMesh() {
    LiquidMesh liquid;constexpr unsigned segments=48;
    const glm::vec3 amber(.58f,.32f,.08f),top(.72f,.45f,.14f);
    for(unsigned j=0;j<segments;++j) {
        const float a=glm::two_pi<float>()*float(j)/segments,b=glm::two_pi<float>()*float(j+1)/segments;
        const glm::vec3 u(std::cos(a),0,std::sin(a)),v(std::cos(b),0,std::sin(b));
        const auto base=std::uint32_t(liquid.vertices.size());
        liquid.vertices.insert(liquid.vertices.end(),{
            {u*liquidBottomRadius+glm::vec3(0,liquidBottom,0),amber,u,{0,0}},
            {v*liquidBottomRadius+glm::vec3(0,liquidBottom,0),amber,v,{1,0}},
            {v*liquidTopRadius+glm::vec3(0,liquidTop,0),amber,v,{1,1}},
            {u*liquidTopRadius+glm::vec3(0,liquidTop,0),amber,u,{0,1}},
            {{0,liquidTop,0},top,{0,1,0},{.5f,.5f}},
            {u*liquidTopRadius+glm::vec3(0,liquidTop,0),top,{0,1,0},{0,0}},
            {v*liquidTopRadius+glm::vec3(0,liquidTop,0),top,{0,1,0},{1,0}},
            {{0,liquidBottom,0},amber,{0,-1,0},{.5f,.5f}},
            {v*liquidBottomRadius+glm::vec3(0,liquidBottom,0),amber,{0,-1,0},{0,0}},
            {u*liquidBottomRadius+glm::vec3(0,liquidBottom,0),amber,{0,-1,0},{1,0}}});
        liquid.indices.insert(liquid.indices.end(),{base,base+1,base+2,base,base+2,base+3,base+4,base+5,base+6,base+7,base+8,base+9});
    }
    return liquid;
}
// Client input fence for the private solo adapter. Poll raw edges once per
// frame even in menus; a held press may never be reinterpreted on a new target.
struct Controls {
    bool eWas=true,fWas=true,eOwned{},fOwned{};
    struct Frame {bool consumeE{},consumeF{};std::optional<Action> action;};
    Frame update(bool focused,bool e,bool f,std::optional<Action> target,bool holdingPint,bool canDrink) {
        Frame out;
        if(!focused) {eWas=fWas=true;out.consumeE=eOwned;out.consumeF=fOwned;return out;}
        if(!e)eOwned=false;
        if(!f)fOwned=false;
        if(e&&!eWas&&target){eOwned=true;out.action=target;}
        // A held empty pint also owns F, so a blind extra press cannot trigger unrelated gameplay.
        // Capturing the pickup press must also capture a simultaneously held F.
        if(f&&out.action==Action::PickUp)fOwned=true;
        if(f&&!fWas&&holdingPint){fOwned=true;if(canDrink&&!out.action)out.action=Action::Drink;}
        eWas=e;fWas=f;
        out.consumeE=eOwned;out.consumeF=fOwned;return out;
    }
};
inline std::optional<Action> target(const Snapshot& s,std::uint64_t local,const Actor& actor,glm::vec3 aim) {
    if(s.contents==Contents::RestingEmpty) {
        if(reach(actor,aim,Action::PickUp))return Action::PickUp;
    } else if(s.holder==local) {
        if(reach(actor,aim,Action::Return))return Action::Return;
        // Also reserve E at an already-full tap: authority rejects duplicate fills.
        if(reach(actor,aim,Action::Fill))return Action::Fill;
    }
    return {};
}
// Restore owner-selected V006 single-line prompts; V007 eligibility remains authoritative.
inline std::string_view prompt(const Snapshot& s,std::uint64_t local,std::optional<Action> hit,const Actor& a,glm::vec3 aim) {
    if(!standingInterior(a))return "";
    const bool full=s.contents==Contents::HeldFull;
    if(hit)switch(*hit){
        case Action::PickUp:return "E  Pick up pint";
        case Action::Fill:return full?"F  Drink   |   Return at counter":"E  Fill at WH IPA";
        case Action::Return:return "E  Return pint";
        default:break;
    }
    if(s.holder!=local)return s.holder&&reach(a,aim,Action::PickUp)?"Glass in use":"";
    return full?"F  Drink   |   Return at counter":"Empty pint   |   WH IPA tap or return";
}
inline glm::mat4 atPalm(const glm::mat4& palm,float facing) {
    // Glass base-centred, attach at the middle of the exact .154m vessel.
    return glm::translate(glm::rotate(glm::translate(glm::mat4(1.f),glm::vec3(palm[3])),facing,{0,1,0}),{0,-.075f,0});
}
inline std::string_view feedback(Result r) {
    switch(r) {
    case Result::Applied:return "Done";
    case Result::Busy:return "Glass in use";
    case Result::WrongPlace:return "Move closer and face the target";
    case Result::NotHolder:return "Pick up the glass first";
    case Result::AlreadyEmpty:return "Glass is empty";
    case Result::AlreadyFull:return "Glass is already full";
    case Result::NotReady:return "Stand with an empty hand";
    default:return "State changed; try again";
    }
}
}
