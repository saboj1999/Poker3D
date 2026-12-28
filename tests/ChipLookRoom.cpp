#include "../src/OnlineItemRoom.h"
#include "../src/SoloPrizes.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace Poker3D;
using Event=RoomItemWire::Event;
struct Link {
    Net::Room room{};
    std::array<std::vector<std::string>,4> out;
    std::vector<std::string> in;
    Link(){for(auto& p:room) p={0,0,2,0,0,0,true};}
    unsigned connected=3;
    std::array<std::uint64_t,4> identity{100,101,102,103};
    bool peerReady(unsigned i) const{return i<connected;}
    unsigned seatFor(unsigned) const{return 4;}
    std::uint64_t authenticatedPeer(unsigned i) const{return peerReady(i)?identity[i]:0;}
    const Net::Room& poses() const{return room;}
    bool sendTableState(unsigned i,const std::string& s){assert(!s.empty()&&s.size()<=512);out[i].push_back(s);return true;}
    bool sendTableIntent(const std::string& s){assert(!s.empty());in.push_back(s);return true;}
};
struct World {
    enum class Pickup {Missing, Full, Applied};
    struct Item{PrizeSession::WorldTransfer transfer;glm::vec3 p;};
    std::array<std::optional<Item>,20> data{};
    const auto& items() const{return data;}
    std::optional<InteractionBounds> bounds(unsigned i) const {
        return data[i]?std::optional{InteractionBounds{data[i]->p,looseItemHalf}}:std::nullopt;
    }
    bool throwHeld(PrizeSession& s,std::uint64_t actor,glm::vec3 hand,glm::vec3 forward,float,float,std::uint32_t) {
        for(auto& slot:data) if(!slot) {
            if(auto t=s.releaseHeld(actor)) {slot=Item{*t,hand+.24f*forward};return true;}
            break;
        }
        return false;
    }
    bool noThrowSpace=false;
    bool throwFromGrip(PrizeSession& s,std::uint64_t actor,const glm::mat4& hand,glm::vec3,float,float,std::uint32_t) {
        if(noThrowSpace) return false;
        for(auto& slot:data) if(!slot) {
            if(auto t=s.releaseHeld(actor)) {slot=Item{*t,glm::vec3(hand[3])};return true;}
            break;
        }
        return false;
    }
    bool noDropSpace=false;
    bool dropPurchased(PrizeSession::WorldTransfer t,glm::vec3 booth,std::uint32_t) {
        if(noDropSpace || !t.boothDrop()) return false;
        for(auto& entry:data) if(!entry) {entry=Item{t,booth+glm::vec3(.6f,-.7f,0)};return true;}
        return false;
    }
    Pickup pickup(unsigned i,PrizeSession& s,std::uint64_t actor) {
        if(!data[i]) return Pickup::Missing;
        if(!s.receiveWorld(actor,data[i]->transfer)) return Pickup::Full;
        data[i].reset();return Pickup::Applied;
    }
};

int main() {
    Link transport, clients[3];transport.connected=4;
    World world;OnlineItemRoom host,rooms[3];
    host.begin(true,15);
    for(auto& c:rooms) c.begin(false);
    const auto quiet=[](auto){};
    const glm::vec3 booth{0.f,1.f,2.f};
    const auto push=[&](unsigned guest) {
        rooms[guest].tick(clients[guest],world,0.f,4.5f,4.f,7,booth,quiet);
        for(const auto& packet:clients[guest].in)
            assert(host.fromPeer(transport,world,guest+1,packet,4.5f,4.f,7,booth,quiet));
        const auto packets=clients[guest].in;clients[guest].in.clear();return packets;
    };
    const auto sync=[&] {
        host.tick(transport,world,.05f,4.5f,4.f,7,booth,quiet);
        for(unsigned i=0;i<3;++i) {
            for(const auto& packet:transport.out[i+1]) assert(rooms[i].fromHost(packet,quiet));
            transport.out[i+1].clear();
        }
    };
    sync();
    for(const auto& room:rooms)
        assert(room.tickets()==15&&room.chipLooks().active==ChipLook::Deco&&
               room.chipLooks().unlocked==7&&room.chipLooks().has(ChipLook::Heritage));
    for(const auto look:ChipLooks::values) {
        assert(!rooms[0].buyChipLook(look)); // free House sets, Reserve unavailable
        assert(rooms[0].tickets()==15);
    }
    assert(!rooms[0].equipChipLook(ChipLook::Reserve));
    assert(rooms[0].equipChipLook(ChipLook::Heritage));
    const auto receipt=push(0);assert(receipt.size()==1);sync();
    assert(rooms[0].chipLooks().active==ChipLook::Heritage);
    for(const auto& q:rooms) assert(q.publicChipLooks()[1]==ChipLook::Heritage);
    assert(host.fromPeer(transport,world,1,receipt.front(),4.5f,4.f,7,booth,quiet));sync();
    assert(rooms[0].tickets()==15);
    assert(rooms[1].equipChipLook(ChipLook::Standard));push(1);sync();
    assert(rooms[1].tickets()==15&&rooms[1].chipLooks().active==ChipLook::Standard);
    // Walking away or upstairs cannot equip a cosmetic at the main booth.
    transport.room[3].z=8;
    assert(rooms[2].equipChipLook(ChipLook::Heritage));push(2);sync();
    assert(rooms[2].chipLooks().active==ChipLook::Deco);
    transport.room[3].z=2;transport.room[3].y=5.44f;
    assert(rooms[2].equipChipLook(ChipLook::Heritage));push(2);sync();
    assert(rooms[2].chipLooks().active==ChipLook::Deco);
    transport.room[3].y=0;
    // Real authenticated Interior scene, not the old Legacy harness.
    auto move=[&](unsigned guest,glm::vec3 p){auto& q=transport.room[guest+1];q.x=p.x;q.y=p.y;q.z=p.z;q.scene=Net::PoseScene::Interior;q.active=true;q.motion=1;};
    namespace SQ=ServiceQueues;
    for(unsigned side=0;side<2;++side){auto p=SQ::prize.at(1.48f,0.f,SQ::prizeTellers[side]);move(1,p);
        assert(rooms[1].equipChipLook(side?ChipLook::Deco:ChipLook::Heritage));push(1);sync();assert(rooms[1].chipLooks().active==(side?ChipLook::Deco:ChipLook::Heritage));
    }
    const int initial=rooms[1].tickets();
    move(1,SQ::prize.at(-.8f,0.f,SQ::prizeTellers[0]));
    assert(rooms[1].equipChipLook(ChipLook::Heritage));push(1);sync();assert(rooms[1].chipLooks().active==ChipLook::Deco);
    rooms[1].buy({1,"rubber-duck"},true);push(1);sync();assert(rooms[1].tickets()==initial&&rooms[1].takePurchaseResult()!=PrizeResult::Applied);
    move(1,SQ::prize.at(1.48f,0.f,SQ::prizeTellers[1]));
    rooms[1].buy({2,"rubber-duck"},true);push(1);sync();assert(rooms[1].tickets()==initial-3&&rooms[1].takePurchaseResult()==PrizeResult::Applied);
    std::cout<<"Interior authenticated two-window front chip equip and purchase; back access rejects without debit.\n";
    assert(rooms[1].equipChipLook(ChipLook::Standard));push(1);sync();
    transport.room[2].scene=Net::PoseScene::Legacy;transport.room[2].x=0;transport.room[2].y=0;transport.room[2].z=2;
    // Legacy/forged valid-wire Reserve requests must reach the authority, but
    // neither debit tickets nor grant/equip a presently unusable look.
    RoomItemWire::Request legacy;
    assert(RoomItemWire::decodeRequest(receipt.front(),legacy));
    legacy.from=static_cast<std::uint8_t>(ChipLook::Reserve);
    legacy.operation=RoomItemWire::Op::UnlockLook;legacy.sequence+=100;
    for(unsigned i=0;i<4;++i) {
        if(i==1) transport.room[1].y=5.44f;
        if(i==2){transport.room[1].y=0;transport.room[1].z=8;}
        if(i==3)transport.room[1].z=2;
        for(auto op:{RoomItemWire::Op::UnlockLook,RoomItemWire::Op::EquipLook}) {
            legacy.operation=op; ++legacy.sequence;
            const auto packet=RoomItemWire::encodeRequest(legacy);
            assert(!packet.empty() && host.fromPeer(transport,world,1,packet,4.5f,4.f,7,booth,quiet));
            sync();
            assert(rooms[0].tickets()==15&&!rooms[0].chipLooks().has(ChipLook::Reserve)&&
                   rooms[0].chipLooks().active==ChipLook::Heritage);
        }
    }
    for(const auto& q:rooms) assert(q.publicChipLooks()[0]==ChipLook::Deco&&q.publicChipLooks()[1]==ChipLook::Heritage&&
         q.publicChipLooks()[2]==ChipLook::Standard&&q.publicChipLooks()[3]==ChipLook::Deco);
    transport.identity[1]=104;transport.identity[3]=101;rooms[2].begin(false);sync();
    assert(rooms[2].tickets()==15&&rooms[2].chipLooks().active==ChipLook::Heritage);
    SoloPrizes solo;
    solo.applyRouletteTickets(15);
    assert(solo.chipLooks().active==ChipLook::Deco&&solo.chipLooks().unlocked==7);
    assert(solo.equipChipLook(ChipLook::Heritage)&&solo.equipChipLook(ChipLook::Standard)&&solo.equipChipLook(ChipLook::Deco));
    assert(!solo.buyChipLook(ChipLook::Reserve)&&!solo.equipChipLook(ChipLook::Reserve)&&
           !solo.buyChipLook(ChipLook::Deco)&&solo.tickets()==15);
    // The packet codec still accepts the original masks and IDs, including an
    // already-owned Reserve look (old host or stored selection) without mutation.
    for(unsigned f=0;f<4;++f) {
        auto active=static_cast<ChipLook>(f);
        auto mask=static_cast<std::uint8_t>(3u|ChipLooks::bit(active));
        ChipLookWire::Snapshot snapshot{{31,7},{ChipLook::Standard,ChipLook::Heritage,ChipLook::Deco,ChipLook::Reserve},{active,mask}}, decoded;
        const auto wire=ChipLookWire::encode(snapshot);
        assert(!wire.empty()&&ChipLookWire::decode(wire,decoded)&&decoded==snapshot);
        if(active==ChipLook::Reserve) {
            assert(decoded.own.has(ChipLook::Reserve));
            assert(ChipLooks::atTable(decoded.own.active)==ChipLook::Deco);
            assert(ChipLooks::atTable(decoded.own.active,ChipLooks::TableZone::Reserve)==ChipLook::Reserve);
            assert(decoded.own.active==ChipLook::Reserve&&decoded.own.unlocked==mask);
        } else assert(ChipLooks::atTable(active)==active);
    }
    assert(ChipLooks::approvedCost(ChipLook::Reserve)==10);
    std::cout<<"Chip looks PASS: House Deco default and free Heritage/Standard; 8 legacy Reserve requests denied without debit; main-booth proximity, reconnect, public/own masks; original snapshot compatibility and future table-specific Reserve visual.\n";
}
