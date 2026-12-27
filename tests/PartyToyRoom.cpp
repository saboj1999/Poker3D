#include "../src/OnlineItemRoom.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <thread>
using namespace Poker3D;
using Event=RoomItemWire::Event;
struct Link {
    Net::Room room{};
    std::array<std::vector<std::string>,4> out;
    std::vector<std::string> in;
    Link(){for(auto& p:room) p={0,0,2,0,0,0,true};}
    unsigned connected=3;
    bool peerReady(unsigned i) const{return i<connected;}
    unsigned seatFor(unsigned) const{return 4;}
    std::uint64_t authenticatedPeer(unsigned i) const{return peerReady(i)?100+i:0;}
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
    std::optional<glm::vec3> grenadePosition(PrizeSession::InstanceId id) const {
        for(const auto& e:data) if(e&&e->transfer.id==id) return e->p;
        return {};
    }
    void removeGrenade(PrizeSession::InstanceId id) {
        for(auto& e:data) if(e&&e->transfer.id==id) e.reset();
    }
    void purgeUntrackedGrenade(const auto& keep) {
        for(auto& e:data) if(e&&e->transfer.sku=="grenade"&&!keep(e->transfer.id)) e.reset();
    }
    Pickup pickup(unsigned i,PrizeSession& s,std::uint64_t actor) {
        if(!data[i]) return Pickup::Missing;
        if(!s.receiveWorld(actor,data[i]->transfer)) return Pickup::Full;
        data[i].reset();return Pickup::Applied;
    }
};
int main() {
    const glm::vec3 booth{0.f,1.f,2.f};
    Link link,aa,bb; World world;
    OnlineItemRoom host,a,b;
    host.begin(true);a.begin(false);b.begin(false);
    std::vector<Event> he,ae,be;
    const auto ch=[&](auto e){he.push_back(e);};
    const auto ca=[&](auto e){ae.push_back(e);};
    const auto cb=[&](auto e){be.push_back(e);};
    const auto sync=[&] {
        host.tick(link,world,.05f,4.5f,4.f,7,booth,ch);
        for(const auto& p:link.out[1]) assert(a.fromHost(p,ca));
        for(const auto& p:link.out[2]) assert(b.fromHost(p,cb));
        link.out[1].clear();link.out[2].clear();
    };
    const auto pump=[&](unsigned slot,OnlineItemRoom& client,Link& transport,auto cue) {
        client.tick(transport,world,0,4.5f,4.f,7,booth,cue);
        for(const auto& p:transport.in) assert(host.fromPeer(link,world,slot,p,4.5f,4.f,7,booth,ch));
        transport.in.clear();
    };
    host.tick(link,world,0,4.5f,4.f,7,booth,ch);
    link.out[2].clear();pump(2,b,bb,cb);sync();
    host.award(link,1,1,true);host.award(link,1,2,true);sync();
    a.buy({1,"pistol"},true);pump(1,a,aa,ca);sync();
    assert(a.tickets()==2&&a.takePurchaseResult()==PrizeResult::Applied);
    assert(a.equip("pistol"));pump(1,a,aa,ca);sync();
    assert(a.held(0)->sku=="pistol");
    link.room[0].z=8;link.room[2].z=4;
    a.useToy(ItemAction::Pistol,{0,0,1});pump(1,a,aa,ca);sync();
    assert(he.size()==2&&ae==he&&be==he&&he[0].actor==2&&he[0].hp==90);
    assert(he[1].effect==RoomItemWire::Effect::PistolFx&&he[1].actor==1&&he[1].point[2]>2.f);
    assert(a.fromHost(RoomItemWire::encodeEvent(he[1]),ca)&&ae==he);
    a.useToy(ItemAction::Pistol,{0,0,1});pump(1,a,aa,ca);sync();assert(he.size()==2);
    std::this_thread::sleep_for(std::chrono::milliseconds(660));
    a.useToy(ItemAction::Pistol,{0,0,-1});pump(1,a,aa,ca);sync();
    assert(he.size()==3&&ae==he&&be==he&&he.back().effect==RoomItemWire::Effect::PistolFx);
    assert(he.back().point[2]<2.f);
    a.buy({2,"grenade"},true);pump(1,a,aa,ca);sync();
    assert(a.tickets()==0&&a.takePurchaseResult()==PrizeResult::Applied);
    assert(a.equip("grenade"));pump(1,a,aa,ca);sync();
    a.armToy();pump(1,a,aa,ca);sync();
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    a.useToy(ItemAction::Grenade,{0,0,1});pump(1,a,aa,ca);sync();
    assert(he.size()==4&&he.back().effect==RoomItemWire::Effect::Throw);
    assert(!a.held(0)&&world.data[0]&&world.data[0]->transfer.sku=="grenade");
    world.data[0]->p={0,1.1f,4.f};
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    sync();
    assert(!world.data[0]&&he.size()==6&&ae==he&&be==he&&he[4].actor==2&&he[4].hp==70);
    assert(he.back().effect==RoomItemWire::Effect::GrenadeFx&&he.back().point[2]==4.f);
    sync();assert(he.size()==6);
    host.award(link,1,3,true);sync(); a.buy({3,"grenade"},true);pump(1,a,aa,ca);sync();assert(a.takePurchaseResult()==PrizeResult::Applied);
    assert(a.equip("grenade"));pump(1,a,aa,ca);sync();a.armToy();pump(1,a,aa,ca);sync();
    std::this_thread::sleep_for(std::chrono::milliseconds(1350));sync();
    assert(!a.held(0)&&he.size()==8&&he[6].effect==RoomItemWire::Effect::GrenadeFx&&he[6].point[2]==2.f&&he.back().actor==1&&he.back().hp==80&&ae==he&&be==he);
    host.award(link,1,4,true);host.award(link,1,5,true);sync();
    a.buy({4,"novelty-cigarette-pack-tiger"},true);pump(1,a,aa,ca);sync();
    assert(a.takePurchaseResult()==PrizeResult::Applied);
    assert(a.equip("novelty-cigarette-pack-tiger"));pump(1,a,aa,ca);sync();
    auto oldPack=a.hotbarId(0,*a.selectedSlot(0));
    a.useHeld();pump(1,a,aa,ca);sync();
    assert(a.held(0)->sku=="novelty-cigarette-pack-tiger"&&a.hotbarId(0,*a.selectedSlot(0))==oldPack);
    assert(a.slotted(0,2) && a.slotted(0,2)->sku=="novelty-cigarette-tiger");
    assert(Net::kindFor(host.publicEquipped(link,1))==PrizeKind::TigerPack);
    assert(!a.equip("novelty-cigarette-tiger"));
    a.buy({5,"novelty-confetti-popper"},true);pump(1,a,aa,ca);sync();
    assert(a.takePurchaseResult()==PrizeResult::Applied);
    assert(a.equip("novelty-confetti-popper"));pump(1,a,aa,ca);sync();
    a.useHeld();pump(1,a,aa,ca);sync();
    assert(!a.held(0)&&he.size()==9&&ae==he&&be==he);
    assert(he.back().effect==RoomItemWire::Effect::NoveltyFx&&he.back().item.kind==PrizeKind::Confetti);
    std::cout<<"Prize pack host and replicas passed stable pack ownership and individual extraction and harmless confetti consumption.\n";
    std::cout<<"Authenticated host and two replicas agree on accepted hit/miss FX, cooldown, dedup, and moved/held detonation locations.\n";
}
