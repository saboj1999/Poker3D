#pragma once
#include "MixedPokerAuthority.h"
#include "OnlineNpcLifecycle.h"
#include <bit>
#include <span>
namespace Poker3D::MixedPoker::Wire {
// Deliberately separate from P3D magic. SteamRoom only dispatches this
// version after reciprocal NPFH admission in the explicit experiment.
// No ordinary room can negotiate it or accept these packets.
inline constexpr std::string_view magic="NPFH";
inline bool family(std::string_view s){return s.size()>=3&&s.substr(0,3)=="NPF";}
inline std::string hello(bool slots=Net::slotFeatureEnabled(),bool arcade=Net::arcadeFeatureEnabled(),bool bonus=Net::slotBonusFeatureEnabled()){
    std::string out(magic);out+='H';out.push_back(Net::roomFeatureBits(slots,arcade,bonus));return out;
}
inline bool decodeHello(std::string_view s,bool slots=Net::slotFeatureEnabled(),bool arcade=Net::arcadeFeatureEnabled(),bool bonus=Net::slotBonusFeatureEnabled()){
    return s==hello(slots,arcade,bonus);
}
struct Assignment {unsigned peer{};std::uint32_t generation{};};
inline std::string assignment(Assignment a){
    if(a.peer==0||a.peer>=Net::capacity||!a.generation)return {};
    std::string out(magic);out+='A';Phase2::Detail::byte(out,a.peer);Phase2::Detail::num(out,a.generation);return out;
}
inline bool decodeAssignment(std::string_view s,Assignment& out){
    if(s.size()!=10||s.substr(0,5)!="NPFHA")return false;
    Phase2::Detail::Reader r{s.substr(5)};Assignment a{r.byte(),r.num()};
    if(a.peer==0||a.peer>=Net::capacity||!a.generation)return false;
    out=a;return true;
}
enum class IntentKind:std::uint8_t {Claim,Stand,Action,QueueLeave,CancelLeave};
struct Intent {
    // No participant ID or table-local index may be provided by the client.
    // The generation is echoed solely to fence old sessions.
    std::uint32_t generation{},sequence{};
    IntentKind kind{};
    unsigned stool=4;
    Phase2::ActionRequest action{};
};
inline bool validIntent(const Intent& i){
    if(!i.generation||!i.sequence||i.kind>IntentKind::CancelLeave)return false;
    if(i.kind==IntentKind::Action)return i.stool==4&&Phase2::validAction(i.action);
    if(i.action.revision||i.action.raiseTo||i.action.action!=Action::Check)return false;
    return i.kind==IntentKind::Claim?i.stool<4:i.stool==4;
}
inline std::string encodeIntent(const Intent& i){
    if(!validIntent(i))return {};
    std::string out(magic);out+='I';Phase2::Detail::num(out,i.generation);Phase2::Detail::num(out,i.sequence);
    Phase2::Detail::byte(out,unsigned(i.kind));Phase2::Detail::byte(out,i.stool);
    Phase2::Detail::num(out,i.action.revision);Phase2::Detail::byte(out,unsigned(i.action.action));
    Phase2::Detail::num(out,static_cast<unsigned>(i.action.raiseTo));return out;
}
inline bool decodeIntent(std::string_view s,Intent& out){
    if(s.size()!=24||s.substr(0,5)!="NPFHI")return false;
    Phase2::Detail::Reader r{s.substr(5)};Intent i;i.generation=r.num();i.sequence=r.num();
    i.kind=static_cast<IntentKind>(r.byte());i.stool=r.byte();i.action.revision=r.num();
    i.action.action=static_cast<Action>(r.byte());i.action.raiseTo=r.chips();
    if(!r.ok||!validIntent(i))return false;
    out=i;return true;
}
inline void putId(std::string& out,Identity id){
    Phase2::Detail::byte(out,unsigned(id.kind));
    Phase2::Detail::num(out,id.id);Phase2::Detail::num(out,id.generation);
}
inline Identity takeId(Phase2::Detail::Reader& r){
    return {static_cast<Kind>(r.byte()),r.num(),r.num()};
}
inline bool validRoster(const std::array<Identity,Phase2::capacity>& ids){
    for(unsigned i=0;i<ids.size();++i){
        if(!ids[i].valid())return false;
        if(ids[i])for(unsigned j=0;j<i;++j)if(ids[i]==ids[j])return false;
    }
    return true;
}
inline bool validView(const View& v){
    const auto& s=v.poker;
    if(v.viewer.kind!=Kind::Human||!v.viewer||!validRoster(v.participants)||!validRoster(v.handParticipants))return false;
    if(s.recipient<-1||!s.revision)return false;
    if(s.recipient>=0){
        if(!Phase2::validPeer(s.recipient)||v.participants[s.recipient]!=v.viewer||
           !s.players[s.recipient].connected)return false;
    } else {
        if(s.ownHole[0].rank||s.ownHole[1].rank)return false;
        for(unsigned i=0;i<v.participants.size();++i)
            if(s.players[i].connected&&v.participants[i]==v.viewer)return false;
    }
    std::array<bool,Phase2::capacity> physicalUsed{};
    for(unsigned i=0;i<v.participants.size();++i){
        const auto& p=s.players[i];
        const int physical=v.physicalStools[i];
        if(physical<-1||physical>=Phase2::capacity)return false;
        if(physical>=0){
            if(!p.connected||physicalUsed[physical])return false;
            physicalUsed[physical]=true;
        }
        if(p.connected&&!v.participants[i])return false;
        if(p.connected)for(unsigned j=0;j<i;++j)
            if(s.players[j].connected&&v.participants[i].kind==v.participants[j].kind&&v.participants[i].id==v.participants[j].id)return false;
        if(p.inHand&&!v.handParticipants[i])return false;
        if(p.connected&&p.inHand&&v.handParticipants[i]!=v.participants[i])return false;
        if(s.handId==0&&v.handParticipants[i])return false;
    }
    if(v.viewerLeaveQueued&&(s.recipient<0||v.physicalStools[s.recipient]<0||!s.players[s.recipient].inHand))return false;
    if(s.ownHole[0].rank&&(s.recipient<0||v.physicalStools[s.recipient]!=s.players[s.recipient].handStool))return false;
    for(int i:{s.actor,s.dealer,s.smallBlind,s.bigBlind})
        if(i<-1||(i>=0&&(!Phase2::validPeer(i)||!v.handParticipants[i])))return false;
    return true;
}
inline std::string encodeView(const View& v){
    if(!validView(v))return {};
    const auto poker=Phase2::encodeSnapshot(v.poker);
    Phase2::Snapshot check;
    if(!Phase2::decodeSnapshot(poker,check))return {};
    std::string out(magic);out+='V';putId(out,v.viewer);
    for(auto id:v.participants)putId(out,id);
    for(auto id:v.handParticipants)putId(out,id);
    for(int physical:v.physicalStools)Phase2::Detail::index(out,physical);
    Phase2::Detail::byte(out,v.viewerLeaveQueued?1:0);
    out+=poker;return out;
}
inline bool decodeView(std::string_view bytes,View& out){
    constexpr unsigned ids=1+2*Phase2::capacity;
    constexpr unsigned pokerBytes=5+113;
    constexpr unsigned extra=Phase2::capacity+1;
    if(bytes.size()!=5+ids*9+extra+pokerBytes||bytes.substr(0,5)!="NPFHV")return false;
    Phase2::Detail::Reader r{bytes.substr(5,ids*9+extra)};
    View v;v.viewer=takeId(r);
    for(auto& id:v.participants)id=takeId(r);
    for(auto& id:v.handParticipants)id=takeId(r);
    for(auto& physical:v.physicalStools)physical=r.index();
    const auto queued=r.byte();if(!r.ok||queued>1)return false;v.viewerLeaveQueued=queued!=0;
    if(!Phase2::decodeSnapshot(bytes.substr(5+ids*9+extra),v.poker)||!validView(v))return false;
    out=v;return true;
}
struct WalletFrame {Identity recipient;std::uint32_t sequence{};CashierWire::State state;};
inline std::string encodeWallet(const WalletFrame& w){
    if(w.recipient.kind!=Kind::Human||!w.recipient||!w.sequence||w.state.recipient!=w.recipient.id)return {};
    const auto state=CashierWire::encodeState(w.state);if(state.empty())return {};
    std::string out(magic);out+='W';putId(out,w.recipient);Phase2::Detail::num(out,w.sequence);out+=state;return out;
}
inline bool decodeWallet(std::string_view s,WalletFrame& out){
    if(s.size()<18||s.substr(0,5)!="NPFHW")return false;
    Phase2::Detail::Reader r{s.substr(5,13)};WalletFrame w;w.recipient=takeId(r);w.sequence=r.num();
    const auto state=CashierWire::decodeState(s.substr(18));
    if(w.recipient.kind!=Kind::Human||!w.recipient||!w.sequence||!state||state->recipient!=w.recipient.id)return false;
    w.state=*state;out=w;return true;
}
class WalletReplica {
    Identity who_{};std::optional<WalletFrame> last_;
public:
    explicit WalletReplica(Identity who):who_(who){}
    bool observe(const WalletFrame& w){
        if(w.recipient!=who_||encodeWallet(w).empty()||(last_&&w.sequence<=last_->sequence))return false;
        last_=w;return true;
    }
    const auto& frame()const{return last_;}
};
class ViewReplica {
    Identity viewer_{};
    std::optional<View> view_;
public:
    explicit ViewReplica(Identity viewer):viewer_(viewer){}
    bool observe(const View& view){
        if(view.viewer!=viewer_||!validView(view))return false;
        if(view_&&(view.poker.revision<=view_->poker.revision||view.poker.handId<view_->poker.handId))return false;
        view_=view;return true;
    }
    const auto& view()const{return view_;}
};
inline void lifeNum(std::string& out,std::uint64_t n){
    Phase2::Detail::num(out,static_cast<std::uint32_t>(n));Phase2::Detail::num(out,static_cast<std::uint32_t>(n>>32));
}
inline std::uint64_t takeLifeNum(Phase2::Detail::Reader& r){
    const auto low=r.num(),high=r.num();return std::uint64_t(low)|(std::uint64_t(high)<<32);
}
inline bool lifeActorId(unsigned id){return id==101||id==102||(id>=104&&id<=110);}
inline std::string encodeLife(const OnlineNpcLife::PublicState& life){
    if(!OnlineNpcLife::valid(life)||!lifeActorId(life.who.id))return {};
    std::string out(magic);out+='L';lifeNum(out,life.room);lifeNum(out,life.revision);putId(out,life.who);
    Phase2::Detail::num(out,std::bit_cast<std::uint32_t>(life.health));
    for(unsigned i=0;i<3;++i)Phase2::Detail::num(out,std::bit_cast<std::uint32_t>(life.feet[i]));
    Phase2::Detail::byte(out,life.alive);return out;
}
inline bool decodeLife(std::string_view bytes,OnlineNpcLife::PublicState& out){
    if(bytes.size()!=47||bytes.substr(0,5)!="NPFHL")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};OnlineNpcLife::PublicState life;
    life.room=takeLifeNum(r);life.revision=takeLifeNum(r);life.who=takeId(r);
    life.health=std::bit_cast<float>(r.num());for(unsigned i=0;i<3;++i)life.feet[i]=std::bit_cast<float>(r.num());
    const auto alive=r.byte();if(alive>1)return false;life.alive=alive!=0;
    if(!r.ok||!OnlineNpcLife::valid(life)||!lifeActorId(life.who.id))return false;
    out=life;return true;
}
inline std::string encodeLootOffer(const OnlineNpcLife::LootOffer& offer){
    if(!OnlineNpcLife::valid(offer)||!lifeActorId(offer.corpse.id))return {};
    std::string out(magic);out+='O';lifeNum(out,offer.room);lifeNum(out,offer.revision);putId(out,offer.corpse);
    Phase2::Detail::byte(out,unsigned(offer.at.region));Phase2::Detail::byte(out,unsigned(offer.at.index));
    lifeNum(out,offer.item);lifeNum(out,offer.itemRevision);Phase2::Detail::byte(out,unsigned(offer.kind));return out;
}
inline bool decodeLootOffer(std::string_view bytes,OnlineNpcLife::LootOffer& out){
    if(bytes.size()!=49||bytes.substr(0,5)!="NPFHO")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};OnlineNpcLife::LootOffer o;
    o.room=takeLifeNum(r);o.revision=takeLifeNum(r);o.corpse=takeId(r);
    const auto region=r.byte();if(region>1)return false;o.at.region=static_cast<PrizeSession::Region>(region);
    o.at.index=r.byte();o.item=takeLifeNum(r);o.itemRevision=takeLifeNum(r);o.kind=static_cast<PrizeKind>(r.byte());
    if(!r.ok||!OnlineNpcLife::valid(o)||!lifeActorId(o.corpse.id))return false;out=o;return true;
}
struct LootRequest {std::uint32_t generation{};OnlineNpcLife::LootIntent intent{};};
inline bool validLootRequest(const LootRequest& request){
    const auto& i=request.intent;
    return request.generation&&i.sequence&&i.room&&i.corpse.kind==Kind::Npc&&i.corpse&&lifeActorId(i.corpse.id)&&i.item&&i.itemRevision&&
        ((i.at.region==PrizeSession::Region::Hotbar&&i.at.index<PrizeSession::slotCount)||
         (i.at.region==PrizeSession::Region::Backpack&&i.at.index<PrizeSession::backpackCount));
}
inline std::string encodeLootRequest(const LootRequest& request){
    if(!validLootRequest(request))return {};
    const auto& i=request.intent;std::string out(magic);out+='Q';
    Phase2::Detail::num(out,request.generation);Phase2::Detail::num(out,i.sequence);putId(out,i.corpse);
    Phase2::Detail::byte(out,unsigned(i.at.region));Phase2::Detail::byte(out,unsigned(i.at.index));
    lifeNum(out,i.item);lifeNum(out,i.itemRevision);lifeNum(out,i.room);return out;
}
inline bool decodeLootRequest(std::string_view bytes,LootRequest& out){
    if(bytes.size()!=48||bytes.substr(0,5)!="NPFHQ")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};LootRequest request;
    request.generation=r.num();auto& i=request.intent;i.sequence=r.num();i.corpse=takeId(r);
    const auto region=r.byte();if(region>1)return false;i.at.region=static_cast<PrizeSession::Region>(region);
    i.at.index=r.byte();i.item=takeLifeNum(r);i.itemRevision=takeLifeNum(r);i.room=takeLifeNum(r);
    if(!r.ok||!validLootRequest(request))return false;out=request;return true;
}
struct RosterFrame {Identity npc;};
inline std::string encodeRoster(RosterFrame f){
    if(f.npc.kind!=Kind::Npc||!f.npc)return {};
    std::string out(magic);out+='R';putId(out,f.npc);return out;
}
inline bool decodeRoster(std::string_view bytes,RosterFrame& out){
    if(bytes.size()!=14||bytes.substr(0,5)!="NPFHR")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};RosterFrame f{takeId(r)};
    if(!r.ok||f.npc.kind!=Kind::Npc||!f.npc)return false;
    out=f;return true;
}
inline constexpr unsigned baccaratSeatTable=3;
struct PoseFrame {
    Identity npc;
    std::uint32_t sequence{};
    Net::Pose pose{};
    // Standing/walking patrons use no table/stool. Seat pose must match
    // both a host-authorized occupant and the local authored seat anchor.
    unsigned table=2,stool=4;
};
inline bool validPoseFrame(const PoseFrame& f){
    return f.npc.kind==Kind::Npc&&f.npc&&f.sequence&&f.pose.active&&
        f.pose.scene==Net::PoseScene::Interior&&Net::valid(f.pose)&&
        f.pose.equipped==Net::EquippedVisual::Empty&&
        (f.pose.motion==Net::seatedPoseMotion?((f.table<2&&f.stool<4)||(f.table==baccaratSeatTable&&f.stool==2)):(f.table==2&&f.stool==4));
}
inline std::string encodePoseFrame(const PoseFrame& f){
    if(!validPoseFrame(f))return {};
    std::string out(magic);out+='P';putId(out,f.npc);
    Phase2::Detail::num(out,f.sequence);
    Phase2::Detail::byte(out,f.table);Phase2::Detail::byte(out,f.stool);
    Net::appendPose(out,f.pose);return out;
}
inline bool decodePoseFrame(std::string_view bytes,PoseFrame& out){
    if(bytes.size()!=5+9+4+2+Net::poseBytes||bytes.substr(0,5)!="NPFHP")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};PoseFrame f;
    f.npc=takeId(r);f.sequence=r.num();f.table=r.byte();f.stool=r.byte();
    if(!Net::takePose(r.s,f.pose)||!validPoseFrame(f))return false;
    out=f;return true;
}
// NPFH extended roaming-only visual channel. Existing seated actor
// authority remains separate; guests cannot submit these as intentions.
inline bool roamingId(unsigned id){return id==102||(id>=104&&id<=110);}
inline std::string encodeRoamer(const PoseFrame& f){
    if(!roamingId(f.npc.id)||!((f.table==2&&f.stool==4&&f.pose.motion<=1)||((f.table==baccaratSeatTable||f.table==1)&&f.stool==2&&f.pose.motion==Net::seatedPoseMotion)))return {};
    auto b=encodePoseFrame(f);if(!b.empty())b[4]='U';return b;
}
inline bool decodeRoamer(std::string_view b,PoseFrame& f){
    if(b.size()!=5+9+4+2+Net::poseBytes||b.substr(0,4)!=magic||b[4]!='U')return false;
    std::string p(b);p[4]='P';return decodePoseFrame(p,f)&&!encodeRoamer(f).empty();
}
struct BaccaratSeatOwner {Identity who{};std::uint32_t revision{};};
inline std::string encodeBaccaratSeatOwner(BaccaratSeatOwner f){
    if(!f.revision||!f.who.valid()||(f.who&&(f.who.kind!=Kind::Npc||(f.who.id!=101&&!roamingId(f.who.id)))))return {};
    std::string out(magic);out+='Y';putId(out,f.who);Phase2::Detail::num(out,f.revision);return out;
}
inline bool decodeBaccaratSeatOwner(std::string_view bytes,BaccaratSeatOwner& out){
    if(bytes.size()!=18||bytes.substr(0,5)!="NPFHY")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};BaccaratSeatOwner f{takeId(r),r.num()};
    if(!r.ok||encodeBaccaratSeatOwner(f).empty())return false;out=f;return true;
}
class BaccaratSeatReplica {
    BaccaratSeatOwner state_{};
public:
    bool observe(BaccaratSeatOwner f){if(encodeBaccaratSeatOwner(f).empty()||f.revision<state_.revision||
        (f.revision==state_.revision&&f.who!=state_.who))return false;state_=f;return true;}
    bool authorizes(Identity who)const{return who&&state_.who==who;}
    Identity owner()const{return state_.who;}
};
class PoseReplica {
    Identity expected_{};
    std::uint32_t generation_{},last_{};
    std::optional<PoseFrame> frame_;
public:
    // Only the authenticated host roster/transport can call this. A received
    // pose frame cannot enroll or resurrect itself.
    bool authorize(Identity npc) {
        if(npc.kind!=Kind::Npc||!npc||npc.generation<=generation_)return false;
        expected_=npc;generation_=npc.generation;last_=0;frame_.reset();return true;
    }
    bool observeRoster(RosterFrame f){return f.npc.kind==Kind::Npc&&f.npc&&(f.npc==expected_||authorize(f.npc));}
    void retire(Identity npc){if(expected_==npc){expected_={};frame_.reset();}}
    bool observe(const PoseFrame& frame,std::span<const PokerTableLayout> tables,
                 const std::function<bool(Identity,unsigned,unsigned)>& assignedSeat,
                 const std::function<std::optional<glm::vec3>(unsigned)>& baccaratAnchor={}) {
        if(frame.npc!=expected_||!validPoseFrame(frame)||frame.sequence<=last_)return false;
        if(frame.pose.motion==Net::seatedPoseMotion){
            if(!assignedSeat(frame.npc,frame.table,frame.stool))return false;
            std::optional<glm::vec3> anchor;
            if(frame.table==baccaratSeatTable){if(baccaratAnchor)anchor=baccaratAnchor(frame.stool);}
            else if(frame.table<tables.size())anchor=tables[frame.table].seat(frame.stool).anchor;
            const glm::vec3 feet(frame.pose.x,frame.pose.y,frame.pose.z);
            if(!anchor||glm::distance(feet,*anchor)>.06f)return false;
        }
        last_=frame.sequence;frame_=frame;return true;
    }
    const auto& frame()const{return frame_;}
};
}
