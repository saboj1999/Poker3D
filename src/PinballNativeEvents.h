#pragma once
#include "PinballContract.h"
#include "PinballBoardV006.h"
#include <optional>
#include <string>

// Machine presentation/scoring/input owner. The game engine's native
// PinballPhysicsPort (developer-provided) owns all ball motion, collisions,
// sensor crossings, physical impulse, body lifecycles and launch/drain.
namespace Poker3D::PinballNativeEvents {
namespace C=PinballMidnight;
using C::View;
using C::Phase;
using C::EventKind;
using C::Vec;
using C::Input;
struct Stamp {
    std::uint64_t generation{};
    unsigned ball{};
    constexpr bool operator==(const Stamp&) const=default;
};
enum class Part:std::uint8_t {PopBumper,Slingshot,StationTarget,TopLane,Spinner,Flipper,Drain,Route};
enum class Edge:std::uint8_t {Begin,End};
struct Contact {
    Stamp stamp{};
    std::uint64_t sequence{}; // monotonically increasing contact stream per stamp
    Part part{};
    unsigned index{};         // zero-based, contract order (bumper L,R,C)
    Edge edge{};
};
struct Pose {
    Stamp stamp{};
    std::uint64_t sequence{}; // independent monotonically increasing pose stream
    Vec surface{};             // ball projection in authored (x,s) metres
    double normalOffset{C::radius}; // native visual centre height above surface
};
struct Launch {
    Stamp stamp{};
    std::uint64_t sequence{}; // one request, repeat polls idempotent
    double charge{};           // normalized requested power, not native impulse
};
struct Commands {
    Stamp stamp{};
    bool active{}; // false suspends/disarms native physics; do not process contacts
    Phase phase{};
    std::array<double,2> paddleAngles{}; // absolute plane radians, +X rest contract
    std::array<bool,2> paddleHeld{};
    double plungerCharge{};
    std::optional<Launch> launch;
    bool sameBallReturn{};
};
enum class Receipt:std::uint8_t {Applied,Ignored,Debounced,Stale,Invalid,Unavailable};
constexpr std::optional<unsigned> slot(Part part,unsigned i) {
    switch(part){
    case Part::PopBumper:return i<3?std::optional<unsigned>(i):std::nullopt;
    case Part::Slingshot:return i<2?std::optional<unsigned>(3+i):std::nullopt;
    case Part::StationTarget:return i<5?std::optional<unsigned>(5+i):std::nullopt;
    case Part::TopLane:return i<3?std::optional<unsigned>(10+i):std::nullopt;
    case Part::Spinner:return i==0?std::optional<unsigned>(13):std::nullopt;
    case Part::Flipper:return i<2?std::optional<unsigned>(14+i):std::nullopt;
    case Part::Drain:return i==0?std::optional<unsigned>(16):std::nullopt;
    case Part::Route:return i<4?std::optional<unsigned>(17+i):std::nullopt;
    }
    return {};
}
inline constexpr unsigned partSlots=21;
inline constexpr float flashSeconds=.24f;
constexpr std::uint32_t awarded(std::uint32_t score,EventKind kind){
    return score>=C::scoreCap?0u:std::min(C::points(kind),C::scoreCap-score);
}
inline constexpr float debounce(Part p) {
    switch(p){
    case Part::PopBumper:case Part::StationTarget:return .12f;
    case Part::Slingshot:return .10f;
    case Part::TopLane:case Part::Spinner:return .08f;
    case Part::Flipper:return .05f;
    default:return 0.f;
    }
}
class Session {
    View v_{};
    bool open_{},focused_{},armed_{},launchHeld_{},returned_{};
    std::array<bool,2> held_{};
    Stamp stamp_{};
    std::uint64_t lastContact_{},lastPose_{},nextLaunch_{};
    std::optional<Launch> pending_{};
    std::array<bool,partSlots> inside_{};
    std::array<float,partSlots> cooldown_{};
    bool active()const{return open_&&focused_&&stamp_.generation!=0;}
    void resetFlashes(){
        v_.popFlash={};v_.slingFlash={};v_.targetFlash={};v_.laneFlash={};v_.flipperFlash={};v_.spinnerFlash=0;v_.routeFlash={};
    }
    void cancelHeld(){
        armed_=false;launchHeld_=false;held_={};v_.charge=0;v_.flippers=C::restAngles;
        if(v_.phase==Phase::AwaitingLaunch){
            pending_.reset();v_.phase=Phase::Ready;
            if(!returned_){v_.ball=C::launchPosition;v_.ballPoseValid=true;v_.ballNormalOffset=C::radius;}
        }
    }
    bool newStamp(bool clearContacts=false){
        if(stamp_.generation==(std::numeric_limits<std::uint64_t>::max)()){
            open_=focused_=false;cancelHeld();return false;
        }
        ++stamp_.generation;stamp_.ball=v_.ballNumber;lastContact_=lastPose_=0;
        if(clearContacts || v_.phase!=Phase::Playing){inside_={};cooldown_={};}
        // The same paused ball retains contact latches across focus/exit;
        // backend must report End after resume before a repeated Begin scores.
        // Stale samples from a former visit or ball cannot display or score.
        if(v_.phase==Phase::Playing)v_.ballPoseValid=false;
        return true;
    }
    void emit(EventKind kind,unsigned index=0){
        if(v_.eventSerial==(std::numeric_limits<std::uint64_t>::max)())return;
        const auto gain=awarded(v_.score,kind);
        v_.score+=gain;v_.best=std::max(v_.best,v_.score);
        const auto serial=++v_.eventSerial;
        v_.events[(serial-1)%v_.events.size()]={serial,kind,static_cast<std::uint8_t>(index),gain};
    }
    template<class Array> static void decay(Array& a,float dt){for(auto& f:a)f=std::max(0.f,f-dt);}
    void ready(){
        v_.phase=Phase::Ready;v_.ball=C::launchPosition;v_.ballPoseValid=true;v_.ballNormalOffset=C::radius;v_.velocity={};
        returned_=false;v_.charge=0;pending_.reset();launchHeld_=false;armed_=false;held_={};v_.flippers=C::restAngles;
        // Masks persist from ball to ball; short hit flashes are cleared.
        resetFlashes();
    }
public:
    Session(){v_.explicitLights=true;}
    const View& view()const{return v_;}
    Commands commands()const{return {stamp_,active(),v_.phase,v_.flippers,held_,v_.charge,pending_,returned_};}
    bool open(){
        if(open_)return false;
        open_=focused_=true;cancelHeld();
        return newStamp();
    }
    void close(){
        if(!open_)return;
        cancelHeld();resetFlashes();open_=focused_=false;newStamp();
    }
    void focus(bool focused){
        if(!open_||focused_==focused)return;
        focused_=focused;cancelHeld();if(!focused)resetFlashes();newStamp();
    }
    // Cancel unlaunched power on modal/focus entry; do not move any ball.
    void suspendInputs(){cancelHeld();}
    bool restart(){
        if(!active()||v_.phase!=Phase::GameOver)return false;
        const auto best=v_.best;const auto serial=v_.eventSerial,reset=v_.visualReset;
        v_={};v_.explicitLights=true;v_.best=best;v_.eventSerial=serial;
        v_.visualReset=reset+1;ready();
        if(!newStamp())return false;
        emit(EventKind::Reset);return true;
    }
    // Online rooms score one native ball before handing off. Keep the event
    // serial and monotonically increasing native stamp when changing turns;
    // never recycle a frozen/previous player's body or replay its contacts.
    bool resetForRoomBall() {
        const auto serial=v_.eventSerial, visualReset=v_.visualReset;
        open_=focused_=true;
        v_={};v_.explicitLights=true;v_.eventSerial=serial;v_.visualReset=visualReset+1;
        ready();
        return newStamp(true);
    }
    void advanceInput(double elapsed,Input input){
        if(!active()||!std::isfinite(elapsed)||elapsed<0)return;
        const float dt=static_cast<float>(std::min(elapsed,.10));
        decay(cooldown_,dt);decay(v_.popFlash,dt);decay(v_.slingFlash,dt);
        decay(v_.targetFlash,dt);decay(v_.laneFlash,dt);decay(v_.flipperFlash,dt);decay(v_.routeFlash,dt);
        v_.spinnerFlash=std::max(0.f,v_.spinnerFlash-dt);
        if(!armed_){
            if(!input.launch&&!input.left&&!input.right)armed_=true;
            return; // entry/focus/ball change must see real neutral controls
        }
        held_={input.left,input.right};
        for(unsigned i=0;i<2;++i){
            const double target=held_[i]?C::upAngles[i]:C::restAngles[i];
            const double delta=target-v_.flippers[i],limit=(held_[i]?23.:17.)*dt;
            v_.flippers[i]=std::abs(delta)<=limit?target:v_.flippers[i]+std::clamp(delta,-limit,limit);
        }
        if(v_.phase!=Phase::Ready)return;
        if(input.launch){
            launchHeld_=true;v_.charge=std::min(1.,v_.charge+double(dt)/.80);
        }else if(launchHeld_){
            const double charge=v_.charge;
            v_.charge=0;launchHeld_=false;
            if(nextLaunch_==(std::numeric_limits<std::uint64_t>::max)())return;
            pending_=Launch{stamp_,++nextLaunch_,charge};
            v_.phase=Phase::AwaitingLaunch;
        }
    }
    // Solver escaped or lost the ball: offer the SAME count at Ready.
    // Not a physical Drain, not a score event, and never replay old authority.
    bool recoverLostBall(Stamp stamp) {
        if(stamp!=stamp_||!active()||v_.phase!=Phase::Playing)return false;
        ready();return newStamp(true);
    }
    // Native-only acknowledgment after a slow, settled physical return to
    // the actual shooter stop. No drain, new stamp, replacement, or score.
    bool returnToShooter(Stamp stamp) {
        if(stamp!=stamp_||!active()||v_.phase!=Phase::Playing||!v_.ballPoseValid||
           !PinballBoardV006::shooterRest(v_.ball,v_.ballNormalOffset,0.))return false;
        returned_=true;v_.phase=Phase::Ready;v_.velocity={};v_.charge=0;
        armed_=false;launchHeld_=false;pending_.reset();held_={};v_.flippers=C::restAngles;
        return true;
    }
    // Exactly one acknowledgment from Jake's native physics when a pending
    // release was actually accepted. A stale acknowledgment is harmless.
    Receipt acknowledgeLaunch(Stamp stamp,std::uint64_t sequence){
        if(stamp!=stamp_)return Receipt::Stale;
        if(!active()||v_.phase!=Phase::AwaitingLaunch||!pending_)return Receipt::Unavailable;
        if(sequence!=pending_->sequence)return Receipt::Invalid;
        pending_.reset();returned_=false;v_.phase=Phase::Playing;v_.ballPoseValid=false;emit(EventKind::Launch);
        return Receipt::Applied;
    }
    Receipt pose(Pose p){
        if(p.stamp!=stamp_||!p.sequence||p.sequence<=lastPose_)return Receipt::Stale;
        if(!active()||v_.phase!=Phase::Playing)return Receipt::Unavailable;
        if(!std::isfinite(p.surface.x)||!std::isfinite(p.surface.s)||
           std::abs(p.surface.x)>.40||p.surface.s<-.12||p.surface.s>1.32||
           !std::isfinite(p.normalOffset)||p.normalOffset<0||p.normalOffset>.30)return Receipt::Invalid;
        lastPose_=p.sequence;v_.ball=p.surface;v_.ballNormalOffset=p.normalOffset;v_.ballPoseValid=true;
        return Receipt::Applied; // presentation sample only; never infer collisions
    }
    Receipt contact(Contact c){
        if(c.stamp!=stamp_||!c.sequence||c.sequence<=lastContact_)return Receipt::Stale;
        if(!active()||v_.phase!=Phase::Playing)return Receipt::Unavailable;
        const auto i=slot(c.part,c.index);
        if(!i||(c.edge!=Edge::Begin&&c.edge!=Edge::End))return Receipt::Invalid;
        lastContact_=c.sequence;
        if(c.edge==Edge::End){
            const bool was=inside_[*i];inside_[*i]=false;return was?Receipt::Applied:Receipt::Ignored;
        }
        if(inside_[*i])return Receipt::Ignored;
        inside_[*i]=true;
        if(cooldown_[*i]>0.f)return Receipt::Debounced;
        cooldown_[*i]=debounce(c.part);
        switch(c.part){
        case Part::PopBumper:v_.popFlash[c.index]=flashSeconds;emit(EventKind::Pop,c.index);break;
        case Part::Slingshot:v_.slingFlash[c.index]=flashSeconds;emit(EventKind::Sling,c.index);break;
        case Part::StationTarget:
            v_.targetFlash[c.index]=flashSeconds;emit(EventKind::Target,c.index);
            v_.targetMask|=std::uint8_t(1u<<c.index);
            if(v_.targetMask==31){emit(EventKind::TargetBank);v_.targetMask=0;v_.targetFlash.fill(flashSeconds);}
            break;
        case Part::TopLane:
            v_.laneFlash[c.index]=flashSeconds;emit(EventKind::Lane,c.index);
            v_.laneMask|=std::uint8_t(1u<<c.index);
            if(v_.laneMask==7){emit(EventKind::LaneBank);v_.laneMask=0;v_.laneFlash.fill(flashSeconds);}
            break;
        case Part::Spinner:
            v_.spinnerFlash=flashSeconds;emit(EventKind::Spinner);v_.spinnerSerial=v_.eventSerial;break;
        case Part::Flipper:
            // Meaningfully different from key activation: only an actual
            // native ball contact illuminates the stationary paddle lamp.
            v_.flipperFlash[c.index]=flashSeconds;emit(EventKind::FlipperContact,c.index);break;
        case Part::Route:v_.routeFlash[c.index]=flashSeconds;break; // scoreless, actual sampled traversal
        case Part::Drain:
            emit(EventKind::Drain,v_.ballNumber-1);
            if(v_.ballNumber>=C::ballsPerGame){
                v_.phase=Phase::GameOver;v_.ballPoseValid=false;cancelHeld();resetFlashes();
                emit(EventKind::GameOver);newStamp();
            }else{
                ++v_.ballNumber;ready();newStamp();
            }
            break;
        }
        return Receipt::Applied;
    }
};
inline std::string contactLabel(const C::Event& e){
    switch(e.kind){
    case EventKind::Pop:return e.index==0?"LEFT POP BUMPER":e.index==1?"RIGHT POP BUMPER":"CENTER POP BUMPER";
    case EventKind::Sling:return e.index==0?"LEFT SLINGSHOT":"RIGHT SLINGSHOT";
    case EventKind::Target:return "STATION TARGET "+std::to_string(unsigned(e.index)+1);
    case EventKind::Lane:return "TOP LANE "+std::to_string(unsigned(e.index)+1);
    case EventKind::FlipperContact:return e.index==0?"LEFT FLIPPER CONTACT":"RIGHT FLIPPER CONTACT";
    default:return std::string(C::label(e.kind));
    }
}
inline std::string feedback(const View& v){
    if(!v.eventSerial)return {};
    const auto& e=v.events[(v.eventSerial-1)%v.events.size()];
    if(e.serial!=v.eventSerial)return {};
    auto text=contactLabel(e)+(e.awarded?" +"+std::to_string(e.awarded):"");
    if((e.kind==EventKind::TargetBank||e.kind==EventKind::LaneBank)&&v.eventSerial>1){
        const auto& prior=v.events[(v.eventSerial-2)%v.events.size()];
        if(prior.serial==v.eventSerial-1&&prior.awarded)
            text=contactLabel(prior)+" +"+std::to_string(prior.awarded)+" | "+text;
    }
    return text;
}
// Jake implements this one explicit native bridge. Commands are snapshot by
// value at frame boundary; call sink.* only from this owning game thread.
// NULL port in first revision means no native physics is running.
class PhysicsPort {
public:
    virtual ~PhysicsPort()=default;
    // elapsedSeconds is zero for lifecycle-only sync; native physics may
    // advance only on a positive active frame. Do not step twice for entry.
    virtual void update(Commands commands,double elapsedSeconds,Session& sink)=0;
};
inline void sync(PhysicsPort* physics,Session& session,double elapsed=0){
    if(!physics)return;
    const auto command=session.commands();
    physics->update(command,command.active&&std::isfinite(elapsed)?std::clamp(elapsed,0.,.10):0.,session);
}
}
