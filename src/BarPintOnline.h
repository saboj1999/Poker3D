#pragma once
#include "BarPintInteraction.h"
#include <limits>
namespace Poker3D::BarPintOnline {
namespace BP=BarPint;
inline constexpr auto intentType=static_cast<Net::Msg>(50),stateType=static_cast<Net::Msg>(51);
struct Intent {std::uint64_t epoch{},revision{},token{},sequence{}; BP::Action action{};glm::vec3 aim{};};
struct State {std::uint64_t epoch{},revision{},token{},ack{};unsigned recipient{},holder{};BP::Contents contents{};BP::Result result{};bool operator==(const State&) const=default;};
inline constexpr unsigned noHolder=Net::capacity;
inline void put64(std::string& s,std::uint64_t n){for(unsigned i=0;i<8;++i)s.push_back(static_cast<char>((n>>(8*i))&255u));}
inline std::uint64_t take64(std::string_view& s){std::uint64_t x=0;for(unsigned i=0;i<8;++i)x|=std::uint64_t(static_cast<unsigned char>(s[i]))<<(8*i);s.remove_prefix(8);return x;}
inline unsigned byte(std::string_view& s){const auto b=static_cast<unsigned char>(s.front());s.remove_prefix(1);return b;}
inline bool family(std::string_view s){return Net::type(s,intentType)||Net::type(s,stateType);}
inline bool directed(BP::Action op){return op==BP::Action::PickUp||op==BP::Action::Fill||op==BP::Action::Return;}
inline bool valid(const Intent& i){
    if(!i.epoch||!i.revision||!i.token||!i.sequence||unsigned(i.action)>unsigned(BP::Action::Abandon)||!BP::finite(i.aim))return false;
    if(!directed(i.action))return i.aim==glm::vec3{};
    const auto l=glm::length(i.aim);return l>=.995f&&l<=1.005f;
}
inline bool valid(const State& s){
    return s.epoch&&s.revision&&s.token&&s.recipient<Net::capacity&&s.holder<=noHolder&&
      unsigned(s.contents)<=unsigned(BP::Contents::HeldFull)&&unsigned(s.result)<=unsigned(BP::Result::AlreadyFull)&&
      ((s.contents==BP::Contents::RestingEmpty)==(s.holder==noHolder));
}
inline std::string encode(const Intent& i){
    if(!valid(i))return {};auto s=Net::begin(intentType);put64(s,i.epoch);put64(s,i.revision);put64(s,i.token);put64(s,i.sequence);
    s.push_back(static_cast<char>(i.action));for(float x:{i.aim.x,i.aim.y,i.aim.z})Net::putFloat(s,x);return s;
}
inline std::optional<Intent> decodeIntent(std::string_view s){
    if(!Net::type(s,intentType)||s.size()!=45)return {};Intent i;
    i.epoch=take64(s);i.revision=take64(s);i.token=take64(s);i.sequence=take64(s);i.action=static_cast<BP::Action>(byte(s));
    i.aim={Net::nextFloat(s),Net::nextFloat(s),Net::nextFloat(s)};return valid(i)?std::optional{i}:std::nullopt;
}
inline std::string encode(const State& x){
    if(!valid(x))return {};auto s=Net::begin(stateType);put64(s,x.epoch);put64(s,x.revision);put64(s,x.token);put64(s,x.ack);
    s.push_back(static_cast<char>(x.recipient));s.push_back(static_cast<char>(x.holder));s.push_back(static_cast<char>(x.contents));s.push_back(static_cast<char>(x.result));return s;
}
inline std::optional<State> decodeState(std::string_view s,unsigned recipient){
    if(!Net::type(s,stateType)||s.size()!=36)return {};State x;
    x.epoch=take64(s);x.revision=take64(s);x.token=take64(s);x.ack=take64(s);x.recipient=byte(s);x.holder=byte(s);
    x.contents=static_cast<BP::Contents>(byte(s));x.result=static_cast<BP::Result>(byte(s));
    return valid(x)&&x.recipient==recipient?std::optional{x}:std::nullopt;
}
// Host-assigned pose is authoritative. Pitch is an intent, not a position;
// insist horizontal direction matches the admitted standing yaw. Exact ray
// geometry uses the admitted feet/eye and existing measured counter.
inline bool matchesYaw(const BP::Actor& a,glm::vec3 aim){
    const float l=std::hypot(aim.x,aim.z);
    if(!std::isfinite(a.pose.yaw)||l<.10f)return false;
    return (aim.x*std::sin(a.pose.yaw)+aim.z*std::cos(a.pose.yaw))/l>.94f;
}
class Host {
    struct Peer {std::uint64_t authenticated{},token{},ack{}; BP::Result result=BP::Result::Unchanged;};
    BP::Room room_;
    std::array<Peer,Net::capacity> peers_{};
    std::uint64_t nextToken_=0;
public:
    explicit Host(std::uint64_t epoch):room_(epoch),nextToken_(epoch){}
    const BP::Snapshot& snapshot()const{return room_.snapshot();}
    bool bind(unsigned peer,std::uint64_t identity){
        if(peer>=peers_.size()||!identity)return false;auto& p=peers_[peer];if(p.authenticated==identity)return true;
        for(unsigned i=0;i<peers_.size();++i)if(i!=peer&&peers_[i].authenticated==identity)return false;
        if(p.authenticated)depart(peer);
        if(nextToken_==std::numeric_limits<std::uint64_t>::max())return false;
        if(!room_.bind(peer,peer+1,++nextToken_))return false;
        p={identity,nextToken_};return true;
    }
    void depart(unsigned peer){
        if(peer>=peers_.size())return;auto& p=peers_[peer];if(!p.authenticated)return;
        room_.disconnect(peer,peer+1,p.token);p={};
    }
    void reconcile(unsigned peer,const BP::Actor& actor){room_.reconcile(peer,actor);}
    std::optional<State> frame(unsigned peer)const{
        if(peer>=peers_.size()||!peers_[peer].authenticated)return {};
        const auto& p=peers_[peer];const auto& x=room_.snapshot();
        return State{x.epoch,x.revision,p.token,p.ack,peer,x.holder?unsigned(x.holder-1):noHolder,x.contents,p.result};
    }
    bool submit(unsigned peer,std::uint64_t authenticated,const BP::Actor& actor,const Intent& i){
        if(peer>=peers_.size()||!valid(i))return false;auto& p=peers_[peer];
        if(!authenticated||p.authenticated!=authenticated||p.token!=i.token||room_.snapshot().epoch!=i.epoch||i.sequence<=p.ack)return false;
        // Record a valid connection's sequence even if the request is refused.
        p.ack=i.sequence;
        if(directed(i.action)&&!matchesYaw(actor,i.aim)){p.result=BP::Result::WrongPlace;return true;}
        p.result=room_.apply(peer,peer+1,p.token,actor,i.aim,{i.epoch,i.revision,i.sequence,i.action});return true;
    }
};
class Replica {
    std::optional<State> state_;
public:
    void reset(){state_.reset();}
    const std::optional<State>& frame()const{return state_;}
    bool accept(const State& x,unsigned expected){
        if(!valid(x)||x.recipient!=expected)return false;
        if(state_&&(state_->epoch!=x.epoch||state_->token!=x.token||x.revision<state_->revision||x.ack<state_->ack))return false;
        if(state_&&x.revision==state_->revision&&(x.contents!=state_->contents||x.holder!=state_->holder))return false;
        if(state_&&x.ack==state_->ack&&x.result!=state_->result)return false;
        state_=x;return true;
    }
    BP::Snapshot snapshot()const{
        if(!state_)return {};const auto& x=*state_;
        return {x.epoch,x.revision,x.holder==noHolder?0ull:std::uint64_t(x.holder+1),x.holder==noHolder?0ull:1ull,x.contents};
    }
};
inline Intent intent(const State& s,std::uint64_t seq,BP::Action op,glm::vec3 aim){
    return {s.epoch,s.revision,s.token,seq,op,directed(op)?aim:glm::vec3{}};
}
}

