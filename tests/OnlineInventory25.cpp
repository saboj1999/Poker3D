#include "../src/OnlineItemRoom.h"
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
    Pickup pickup(unsigned i,PrizeSession& s,std::uint64_t actor) {
        if(!data[i]) return Pickup::Missing;
        if(!s.receiveWorld(actor,data[i]->transfer)) return Pickup::Full;
        data[i].reset();return Pickup::Applied;
    }
};
int main() {
    using R=PrizeSession::Region;
    {
        // Host + two private replicas bootstrap from one authority. Rewards,
        // spending and a guest reconnect must not reissue the starting grant.
        const glm::vec3 booth{0.f,1.f,2.f};
        Link link,aWire; World world;
        OnlineItemRoom host,a,b;
        host.begin(true,100); a.begin(false); b.begin(false);
        const auto cue=[](auto){};
        const auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,cue);
            for(const auto& p:link.out[1]) assert(a.fromHost(p,cue));
            for(const auto& p:link.out[2]) assert(b.fromHost(p,cue));
            link.out[1].clear();link.out[2].clear();
        };
        const auto pumpA=[&] {
            a.tick(aWire,world,0,4.5f,4.f,7,booth,cue);
            for(const auto& p:aWire.in) assert(host.fromPeer(link,world,1,p,4.5f,4.f,7,booth,cue));
            aWire.in.clear();
        };
        assert(!a.syncedTickets() && !b.syncedTickets());
        sync(); sync();
        assert(host.syncedTickets()==100 && a.syncedTickets()==100 && b.syncedTickets()==100);
        assert(host.hotbarId(0,0) && a.hotbarId(0,0) && b.hotbarId(0,0));
        assert(host.hotbarId(0,0)!=a.hotbarId(0,0) && a.hotbarId(0,0)!=b.hotbarId(0,0));
        a.buy({1,"rubber-duck"},true); pumpA(); sync();
        assert(a.takePurchaseResult()==PrizeResult::Applied && a.syncedTickets()==97);
        const auto bought=a.hotbarId(0,1);
        host.award(link,1,1,false); host.award(link,1,1,false); sync();
        assert(a.syncedTickets()==98 && host.syncedTickets()==100 && b.syncedTickets()==100);
        // Ordinary departure preserves the retained authenticated identity
        // in its slot. A clean guest replica must receive its remaining funds.
        host.departed(1); a.begin(false); pumpA(); sync();
        assert(a.syncedTickets()==98 && bought && a.hotbarId(0,1)==bought);
        assert(host.syncedTickets()==100 && b.syncedTickets()==100);
        // Reclaim the old network slot with a different identity; the
        // previous guest returns in slot 2 with its original wallet.
        host.departed(1); host.departed(2);
        link.identity[1]=103; link.identity[2]=101;
        a.begin(false); b.begin(false); sync();
        assert(a.syncedTickets()==100 && b.syncedTickets()==98 && b.hotbarId(0,1)==bought);
        host.award(link,2,1,false); sync(); assert(b.syncedTickets()==98);
        host.begin(true,100); a.begin(false); b.begin(false); sync();
        assert(host.syncedTickets()==100 && a.syncedTickets()==100 && b.syncedTickets()==100 && !a.hotbarId(0,1));
        std::cout<<"PASS: private playtest starting tickets for host and two guests, repeat sync, spend/award, retained reconnect and fresh reset.\n";
    }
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
    using Visual=Net::EquippedVisual;
    const auto expectVisual=[&](Visual expected) {
        Net::refreshEquipped(link.room,[&](unsigned slot){return host.publicEquipped(link,slot);});
        auto packet=Net::encodeRoom(link.room);
        assert(packet.size()==5+Net::capacity*(Net::poseBytes+1));
        Net::Room replicaA,replicaB;
        assert(Net::decodeRoom(packet,replicaA) && Net::decodeRoom(packet,replicaB));
        assert(Net::remoteEquipped(&replicaA,1,1)==Visual::Empty);
        assert(Net::remoteEquipped(&replicaB,1,2)==expected);
        packet.back()=static_cast<char>(255);
        assert(!Net::decodeRoom(packet,replicaB));
        auto claimed=link.room[1]; claimed.equipped=Visual::RubberDuck;
        Net::Pose decoded;
        assert(Net::decodePose(Net::encodePose(claimed),decoded) && decoded.equipped==Visual::Empty);
    };
    const auto pump=[&](unsigned slot,OnlineItemRoom& client,Link& transport,auto cue) {
        client.tick(transport,world,0,4.5f,4.f,7,booth,cue);
        for(const auto& p:transport.in) assert(host.fromPeer(link,world,slot,p,4.5f,4.f,7,booth,ch));
        transport.in.clear();
    };
    host.tick(link,world,0,4.5f,4.f,7,booth,ch);
    link.out[2].clear(); pump(2,b,bb,cb); sync(); // Blocking join reseed.
    assert(a.hotbarId(0,0)&&b.hotbarId(0,0)&&a.hotbarId(0,0)!=b.hotbarId(0,0));
    const auto cube=a.hotbarId(0,0);
    host.award(link,1,1,true); host.award(link,1,1,true); sync();
    assert(a.tickets()==3 && b.tickets()==0);
    a.buy({1,"rubber-duck"},true);pump(1,a,aa,ca);sync();
    assert(a.tickets()==0 && a.takePurchaseResult()==PrizeResult::Applied);
    const auto duck=a.hotbarId(0,1);
    assert(duck && a.slotted(0,1)->sku=="rubber-duck" && !b.hotbarId(0,1));
    host.award(link,1,2,true); sync();
    a.buy({2,"rubber-duck"},true);
    a.tick(aa,world,0,4.5f,4.f,7,booth,ca);
    assert(aa.in.size()==1);
    const auto same=aa.in.front();
    pump(1,a,aa,ca); sync();
    assert(a.tickets()==0 && a.takePurchaseResult()==PrizeResult::Applied);
    const auto second=a.hotbarId(0,2);
    assert(second && second!=duck && !b.hotbarId(0,2));
    assert(host.fromPeer(link,world,1,same,4.5f,4.f,7,booth,ch)); sync();
    assert(a.hotbarId(0,2)==second && !a.hotbarId(0,3) && a.tickets()==0);
    assert(a.move(0,{R::Hotbar,1},{R::Backpack,19}));pump(1,a,aa,ca);sync();
    assert(!a.hotbarId(0,1) && a.instanceId(0,19)==duck);
    assert(a.move(0,{R::Hotbar,0},{R::Backpack,19}));pump(1,a,aa,ca);sync();
    assert(a.hotbarId(0,0)==duck && a.instanceId(0,19)==cube);
    assert(a.selectSlot(0));pump(1,a,aa,ca);sync();
    assert(a.held(0)->sku=="rubber-duck");
    expectVisual(Visual::RubberDuck);
    a.unequip();pump(1,a,aa,ca);sync();expectVisual(Visual::Empty);
    assert(a.selectSlot(0));pump(1,a,aa,ca);sync();expectVisual(Visual::RubberDuck);
    link.connected=1;expectVisual(Visual::Empty);link.connected=3;
    a.useHeld();pump(1,a,aa,ca);sync();
    assert(he.size()==1 && he[0].effect==RoomItemWire::Effect::DuckSqueak && ae==he && be==he);
    a.throwHeld({0,.6f,.8f});pump(1,a,aa,ca);sync();expectVisual(Visual::Empty);
    assert(!a.hotbarId(0,0) && a.instanceId(0,19)==cube && he.size()==2);
    std::optional<RoomItemWire::Descriptor> id;
    a.visitWorld([&](auto w){
        id=w.item;
        assert(std::abs(w.y-(1.12f+.24f*.6f))<.001f && std::abs(w.z-(2.f+.24f*.8f))<.001f);
    }); assert(id && id->id==duck);
    b.visitWorld([&](auto w){assert(w.item==*id);});
    std::array<SoloDuckImpact::AvatarTarget,4> targets{{
        {{0,0,2.70f},true,true}, {{0,0,2.65f},true,true},
        {{0,0,3.20f},true,false}, {{0,0,2.65f},true,true}}};
    assert(world.data[0]);
    world.data[0]->p={0,1.12f,2.72f};
    host.stepDuckImpacts(link,world,targets,.073f,ch);
    assert(he.size()==3 && he.back().actor==0 && he.back().item==*id &&
           he.back().effect==RoomItemWire::Effect::DuckHitSeated && he.back().shoveX==0 && he.back().shoveZ==0);
    const auto seatedPacket=link.out[1].back();
    assert(!host.fromPeer(link,world,2,seatedPacket,4.5f,4.f,7,booth,ch));
    sync();
    assert(he==ae && he==be);
    assert(a.fromHost(seatedPacket,ca) && ae.size()==3);
    auto stale=he.back(); ++stale.stamp.epoch; stale.stamp.revision+=99;
    assert(a.fromHost(RoomItemWire::encodeEvent(stale),ca) && ae.size()==3);
    stale=he.back(); stale.item.kind=RoomItemWire::Kind::TestCube;
    assert(RoomItemWire::encodeEvent(stale).empty());
    world.data[0]->p={0,1.12f,3.15f};
    a.stepDuckImpacts(aa,world,targets,.073f,ca);
    assert(ae.size()==3);
    host.stepDuckImpacts(link,world,targets,.073f,ch);
    assert(he.size()==4 && he.back().actor==2 && he.back().effect==RoomItemWire::Effect::DuckHitStanding);
    const auto standingPacket=link.out[2].back();
    const auto standing=he.back();
    assert(standing.shoveX==0 && standing.shoveZ>=28 && standing.shoveZ<=30);
    assert(!host.fromPeer(link,world,2,standingPacket,4.5f,4.f,7,booth,ch));
    auto badDirection=standing; badDirection.shoveX=31;
    assert(RoomItemWire::encodeEvent(badDirection).empty());
    auto badSeated=standing; badSeated.effect=RoomItemWire::Effect::DuckHitSeated;
    assert(RoomItemWire::encodeEvent(badSeated).empty());
    auto badSuffix=standingPacket; badSuffix.pop_back(); RoomItemWire::Event ignored;
    assert(!RoomItemWire::decodeEvent(badSuffix,ignored));
    world.data[0]->p={0,1.12f,2.54f};
    host.stepDuckImpacts(link,world,targets,.073f,ch);
    assert(he.size()==4); // Actor, replayed sweep and disconnected slot produce nothing.
    sync();
    assert(he==ae && he==be);
    assert(b.fromHost(standingPacket,cb) && b.fromHost(standingPacket,cb) && be.size()==4);
    WalkController guest{targets[2].feet,4.5f,4.f};
    const auto shove=guest.shove(glm::vec2(standing.shoveX,standing.shoveZ)*.01f);
    assert(shove.y>.27f && shove.y<=.301f && guest.eye.y==targets[2].feet.y);
    WalkController wall{{4.27f,0,2.8f},4.5f,4.f};
    assert(wall.shove({.30f,0.f}).x<.031f && wall.usable(wall.eye));
    WalkController table{{0,0,1.00f},4.5f,4.f};
    const auto intoTable=table.shove({0.f,-.30f});
    assert(intoTable.y>-.225f && intoTable.y<-.15f && table.usable(table.eye));
    WalkController boothBlock{{-2.73f,0,-2.78f},4.5f,4.f};
    assert(boothBlock.shove({0.f,-.30f}).y>-.10f && boothBlock.usable(boothBlock.eye));
    const auto checkBoxes=[&](const OnlineItemRoom& source,std::optional<glm::vec3> expected) {
        unsigned count=0;
        source.visitPickupBounds([&](const auto& item,const InteractionBounds& volume){
            ++count;
            assert(expected && item.id==duck && volume.center==*expected && volume.half==looseItemHalf);
            const auto eye=volume.center+glm::vec3(0,0,.70f), forward=glm::vec3(0,0,-1);
            assert(source.aim(eye,forward,eye)==item);
            auto miss=eye+glm::vec3(looseItemHalf.x+.01f,0,0);
            assert(!source.aim(miss,forward,miss));
        });
        assert(count==(expected?1u:0u));
    };
    checkBoxes(host,world.data[0]->p); checkBoxes(a,world.data[0]->p); checkBoxes(b,world.data[0]->p);
    world.data[0]->p.z+=.13f; sync(); // A later solver/replica position moves the existing box.
    checkBoxes(host,world.data[0]->p); checkBoxes(a,world.data[0]->p); checkBoxes(b,world.data[0]->p);
    b.pickup(*id);pump(2,b,bb,cb);a.pickup(*id);pump(1,a,aa,ca);sync();
    assert(b.hotbarId(0,1)==duck && !a.hotbarId(0,0));
    assert(he.size()==5 && he.back().actor==2 && ae==he && be==he);
    a.visitWorld([&](auto){assert(false);});b.visitWorld([&](auto){assert(false);});
    checkBoxes(host,{}); checkBoxes(a,{}); checkBoxes(b,{});
    RoomItemWire::Request aim{1,9,RoomItemWire::Op::Throw,255,255,1,0,1,0,{0,.6f,.8f}};
    auto encoded=RoomItemWire::encodeRequest(aim);
    RoomItemWire::Request decoded;
    assert(RoomItemWire::decodeRequest(encoded,decoded) && decoded.aim==aim.aim);
    encoded.pop_back(); assert(!RoomItemWire::decodeRequest(encoded,decoded));
    aim.aim={0,0,0}; assert(RoomItemWire::encodeRequest(aim).empty());
    aim.aim={2,0,0}; assert(RoomItemWire::encodeRequest(aim).empty());
    aim.aim={std::numeric_limits<float>::quiet_NaN(),0,1}; assert(RoomItemWire::encodeRequest(aim).empty());
    aim.operation=RoomItemWire::Op::Pickup; assert(RoomItemWire::encodeRequest(aim).empty());
    auto bad=RoomItemWire::encodeRequest({1,99,RoomItemWire::Op::Buy});bad.pop_back();
    assert(!host.fromPeer(link,world,2,bad,4.5f,4.f,7,booth,ch));
    b.begin(false); checkBoxes(b,{});
    std::cout<<"PASS: host and replica pickup bounds match aim and clear when picked up or reset; private 25 cells, reward once, hotbar-first purchase and pickup, drag move/swap, one squeak, same ID, one winner, bootstrap retry; bounded public remote equipped visual clears on unequip, throw, disconnect; pose intent ignores equipment; collision-bounded standing shove and seated zero displacement; host swept duck strikes replicate once to connected targets, reject forged and stale/replayed hits.\n";
}
