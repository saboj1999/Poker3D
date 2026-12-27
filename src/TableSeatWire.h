#pragma once
#include "RoomPokerTables.h"
#include <array>
#include <optional>

namespace Poker3D::TableSeatWire {
inline constexpr unsigned tableLimit=Phase2::RoomPokerTables::tableLimit;
inline constexpr unsigned noSeat=tableLimit*Net::capacity;
inline constexpr unsigned queueLeave=noSeat+1, cancelLeave=noSeat+2;
inline constexpr auto seatRequest=static_cast<Net::Msg>(19), seatState=static_cast<Net::Msg>(20);
inline constexpr auto action=static_cast<Net::Msg>(21), snapshot=static_cast<Net::Msg>(22);
using Map=std::array<unsigned,Net::capacity>;

constexpr unsigned tag(unsigned table,unsigned stool) {
    return table<tableLimit && stool<Net::capacity ? table*Net::capacity+stool : noSeat;
}
constexpr unsigned table(unsigned key) {return key<noSeat ? key/Net::capacity : tableLimit;}
constexpr unsigned stool(unsigned key) {return key<noSeat ? key%Net::capacity : Net::capacity;}
inline constexpr Map standing=[] {Map out{}; out.fill(noSeat); return out;}();

inline std::string encodeRequest(unsigned key) {
    if(key>cancelLeave) return {};
    auto packet=Net::begin(seatRequest);
    packet.push_back(static_cast<char>(key));
    return packet;
}
inline bool decodeRequest(std::string_view packet,unsigned& key) {
    if(!Net::type(packet,seatRequest) || packet.size()!=1) return false;
    const auto value=static_cast<unsigned char>(packet.front());
    if(value>cancelLeave) return false;
    key=value; return true;
}
inline bool valid(const Map& keys) {
    std::array<bool,noSeat> used{};
    for(auto key:keys) {
        if(key>noSeat || (key<noSeat && used[key])) return false;
        if(key<noSeat) used[key]=true;
    }
    return true;
}
inline std::string encodeState(const Map& keys) {
    if(!valid(keys)) return {};
    auto packet=Net::begin(seatState);
    for(auto key:keys) packet.push_back(static_cast<char>(key));
    return packet;
}
inline bool decodeState(std::string_view packet,Map& out) {
    if(!Net::type(packet,seatState) || packet.size()!=Net::capacity) return false;
    Map keys{};
    for(unsigned i=0;i<keys.size();++i) keys[i]=static_cast<unsigned char>(packet[i]);
    if(!valid(keys)) return false;
    out=keys; return true;
}
inline Net::SeatMap primaryProjection(const Map& keys) {
    Net::SeatMap projected=Net::standingSeats;
    for(unsigned i=0;i<keys.size();++i)
        if(table(keys[i])==0) projected[i]=stool(keys[i]);
    return projected;
}
class Authority {
public:
    Map keys=standing;
    std::array<bool,Net::capacity> leaving{};
    bool setLeave(unsigned peer,bool enabled) {
        if(peer>=keys.size() || keys[peer]==noSeat) return false;
        leaving[peer]=enabled;
        return true;
    }

    bool change(unsigned peer,unsigned key) {
        if(peer>=keys.size() || key>noSeat || key==keys[peer]) return false;
        if(key<noSeat && (keys[peer]<noSeat || std::find(keys.begin(),keys.end(),key)!=keys.end()))
            return false;
        keys[peer]=key; leaving[peer]=false;
        return true;
    }
};
// Shared authority-only queue scan; release callback retains transport validation,
 // seat-change notification and publish behavior in SteamRoom.
template<class HandActive,class Release>
inline void completeQueuedLeaves(const Authority& seatState,HandActive&& handActive,Release&& release) {
    for(unsigned peer=0;peer<Net::capacity;++peer) {
        const auto key=seatState.keys[peer];
        if(seatState.leaving[peer] && key<noSeat && !handActive(table(key)))
            release(peer,noSeat);
    }
}
inline std::string wrap(Net::Msg kind,unsigned tableId,const std::string& body) {
    if(tableId>=tableLimit || body.empty()) return {};
    auto packet=Net::begin(kind);
    packet.push_back(static_cast<char>(tableId));
    return packet+body;
}
inline bool unwrap(std::string_view& packet,Net::Msg kind,unsigned& tableId) {
    if(!Net::type(packet,kind) || packet.empty()) return false;
    const auto tag=static_cast<unsigned char>(packet.front());
    if(tag>=tableLimit) return false;
    packet.remove_prefix(1); tableId=tag;
    return true;
}
inline std::string encodeAction(unsigned tableId,const Phase2::ActionRequest& value) {
    return wrap(action,tableId,Phase2::encodeAction(value));
}
inline std::string encodeSnapshot(unsigned tableId,const Phase2::Snapshot& value) {
    return wrap(snapshot,tableId,Phase2::encodeSnapshot(value));
}
inline bool decodeAction(std::string_view packet,unsigned& tableId,Phase2::ActionRequest& out) {
    unsigned tag;
    if(!unwrap(packet,action,tag) || !Phase2::decodeAction(packet,out)) return false;
    tableId=tag; return true;
}
inline bool decodeSnapshot(std::string_view packet,unsigned& tableId,Phase2::Snapshot& out) {
    unsigned tag;
    if(!unwrap(packet,snapshot,tag) || !Phase2::decodeSnapshot(packet,out)) return false;
    tableId=tag; return true;
}
}
