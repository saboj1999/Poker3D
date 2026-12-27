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
        assert(room.tickets()==15&&room.chipLooks().active==ChipLook::Standard&&room.chipLooks().has(ChipLook::Heritage));
    assert(!rooms[0].equipChipLook(ChipLook::Deco));
    assert(rooms[0].buyChipLook(ChipLook::Deco));
    const auto receipt=push(0);assert(receipt.size()==1);sync();
    assert(rooms[0].tickets()==5&&rooms[0].chipLooks().has(ChipLook::Deco));
    assert(!rooms[0].buyChipLook(ChipLook::Deco));
    assert(host.fromPeer(transport,world,1,receipt.front(),4.5f,4.f,7,booth,quiet));sync();
    assert(rooms[0].tickets()==5);
    assert(rooms[0].buyChipLook(ChipLook::Reserve));push(0);sync();
    assert(rooms[0].tickets()==5&&!rooms[0].chipLooks().has(ChipLook::Reserve));
    assert(rooms[0].equipChipLook(ChipLook::Deco));push(0);sync();
    for(const auto& q:rooms) assert(q.publicChipLooks()[1]==ChipLook::Deco);
    assert(host.publicChipLooks()[1]==ChipLook::Deco);
    assert(!rooms[1].chipLooks().has(ChipLook::Deco)&&rooms[1].tickets()==15);
    assert(rooms[1].buyChipLook(ChipLook::Reserve));push(1);sync();
    assert(rooms[1].tickets()==5&&rooms[1].equipChipLook(ChipLook::Reserve));push(1);sync();
    assert(rooms[2].equipChipLook(ChipLook::Heritage));push(2);sync();
    for(const auto& q:rooms) {
        assert(q.publicChipLooks()[0]==ChipLook::Standard&&q.publicChipLooks()[1]==ChipLook::Deco&&
               q.publicChipLooks()[2]==ChipLook::Reserve&&q.publicChipLooks()[3]==ChipLook::Heritage);
    }
    transport.room[3].z=8;
    assert(rooms[2].buyChipLook(ChipLook::Deco));push(2);sync();
    assert(rooms[2].tickets()==15&&!rooms[2].chipLooks().has(ChipLook::Deco));
    transport.room[3].z=2;
    transport.identity[1]=104;transport.identity[3]=101;rooms[2].begin(false);sync();
    assert(rooms[2].tickets()==5&&rooms[2].chipLooks().has(ChipLook::Deco));
    SoloPrizes solo;
    assert(solo.chipLooks().has(ChipLook::Heritage)&&solo.equipChipLook(ChipLook::Heritage));
    solo.applyRouletteTickets(15);
    assert(solo.buyChipLook(ChipLook::Deco)&&solo.tickets()==5);
    assert(!solo.buyChipLook(ChipLook::Deco)&&!solo.buyChipLook(ChipLook::Reserve)&&solo.tickets()==5);
    assert(solo.equipChipLook(ChipLook::Deco)&&solo.chipLooks().active==ChipLook::Deco);
    std::cout<<"Chip looks PASS: default/free Heritage, 10 Tickets authorized once, insufficient and distant intents rejected, host + three public replicas, private unlock masks, offline.\n";
}
