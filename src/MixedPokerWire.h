#pragma once
#include "MixedPokerAuthority.h"
#include <span>
namespace Poker3D::MixedPoker::Wire {
// Deliberately NOT P3D magic or a registered Steam dispatch message. This
// candidate codec can be tested without admitting old peers to new gameplay.
// Production registration requires a coordinated protocol/feature bump.
inline constexpr std::string_view magic="NPF1";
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
    for(unsigned i=0;i<v.participants.size();++i){
        const auto& p=s.players[i];
        if(p.connected&&!v.participants[i])return false;
        if(p.connected)for(unsigned j=0;j<i;++j)
            if(s.players[j].connected&&v.participants[i].kind==v.participants[j].kind&&v.participants[i].id==v.participants[j].id)return false;
        if(p.inHand&&!v.handParticipants[i])return false;
        if(p.connected&&p.inHand&&v.handParticipants[i]!=v.participants[i])return false;
        if(s.handId==0&&v.handParticipants[i])return false;
    }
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
    out+=poker;return out;
}
inline bool decodeView(std::string_view bytes,View& out){
    constexpr unsigned ids=1+2*Phase2::capacity;
    constexpr unsigned pokerBytes=5+113;
    if(bytes.size()!=5+ids*9+pokerBytes||bytes.substr(0,5)!="NPF1V")return false;
    Phase2::Detail::Reader r{bytes.substr(5,ids*9)};
    View v;v.viewer=takeId(r);
    for(auto& id:v.participants)id=takeId(r);
    for(auto& id:v.handParticipants)id=takeId(r);
    if(!Phase2::decodeSnapshot(bytes.substr(5+ids*9),v.poker)||!validView(v))return false;
    out=v;return true;
}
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
        (f.pose.motion==Net::seatedPoseMotion?(f.table<2&&f.stool<4):(f.table==2&&f.stool==4));
}
inline std::string encodePoseFrame(const PoseFrame& f){
    if(!validPoseFrame(f))return {};
    std::string out(magic);out+='P';putId(out,f.npc);
    Phase2::Detail::num(out,f.sequence);
    Phase2::Detail::byte(out,f.table);Phase2::Detail::byte(out,f.stool);
    Net::appendPose(out,f.pose);return out;
}
inline bool decodePoseFrame(std::string_view bytes,PoseFrame& out){
    if(bytes.size()!=5+9+4+2+Net::poseBytes||bytes.substr(0,5)!="NPF1P")return false;
    Phase2::Detail::Reader r{bytes.substr(5)};PoseFrame f;
    f.npc=takeId(r);f.sequence=r.num();f.table=r.byte();f.stool=r.byte();
    if(!Net::takePose(r.s,f.pose)||!validPoseFrame(f))return false;
    out=f;return true;
}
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
    void retire(Identity npc){if(expected_==npc){expected_={};frame_.reset();}}
    bool observe(const PoseFrame& frame,std::span<const PokerTableLayout> tables,
                 const std::function<bool(Identity,unsigned,unsigned)>& assignedSeat) {
        if(frame.npc!=expected_||!validPoseFrame(frame)||frame.sequence<=last_)return false;
        if(frame.pose.motion==Net::seatedPoseMotion){
            if(frame.table>=tables.size()||!assignedSeat(frame.npc,frame.table,frame.stool))return false;
            const auto anchor=tables[frame.table].seat(frame.stool).anchor;
            const glm::vec3 feet(frame.pose.x,frame.pose.y,frame.pose.z);
            if(glm::distance(feet,anchor)>.06f)return false;
        }
        last_=frame.sequence;frame_=frame;return true;
    }
    const auto& frame()const{return frame_;}
};
}
