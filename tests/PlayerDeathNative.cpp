#include "../src/OnlineItemRoom.h"
#include "../src/PlayerVitals.h"
#include "../src/CasinoGameplayLayout.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace Poker3D;
using Event=RoomItemWire::Event;
using Effect=RoomItemWire::Effect;

struct Link {
    Net::Room poses_{};
    std::array<std::vector<std::string>,4> sent;
    std::vector<std::string> intents;
    unsigned placed{};
    std::array<PrizeSession::PlayerId,4> ids{100,101,102,0};
    bool peerReady(unsigned i) const {return i<ids.size() && ids[i];}
    PrizeSession::PlayerId authenticatedPeer(unsigned i) const {return peerReady(i)?ids[i]:0;}
    const auto& poses() const {return poses_;}
    unsigned seatFor(unsigned) const {return 4;}
    bool hostRespawn(unsigned slot,Net::Pose pose) {
        assert(peerReady(slot)&&Net::valid(pose));poses_[slot]=pose;++placed;return true;
    }
    bool sendTableState(unsigned slot,const std::string& s){assert(!s.empty());sent[slot].push_back(s);return true;}
    bool sendTableIntent(const std::string& s){assert(!s.empty());intents.push_back(s);return true;}
};
struct World {
    enum class Pickup {Missing,Full,Applied};
    struct Item {PrizeSession::WorldTransfer transfer;};
    std::array<std::optional<Item>,20> data{};
    const auto& items() const{return data;}
    std::optional<InteractionBounds> bounds(unsigned) const{return {};}
    bool throwHeld(PrizeSession&,std::uint64_t,glm::vec3,glm::vec3,float,float,std::uint32_t){return false;}
    bool dropPurchased(PrizeSession::WorldTransfer,glm::vec3,std::uint32_t){return false;}
    Pickup pickup(unsigned,PrizeSession&,std::uint64_t){return Pickup::Missing;}
};
namespace Poker3D {
struct PlayerDeathFixture {
    static bool equipNeutralDuck(OnlineItemRoom& host,Link& link,unsigned slot) {
        const auto player=link.authenticatedPeer(slot);
        const auto duck=host.authority_->grantItem(player,"rubber-duck");
        if(!duck) return false;
        for(unsigned i=0;i<PrizeSession::slotCount;++i)
            if(host.authority_->hotbarId(player,i)==duck) return host.authority_->selectSlot(player,i);
        return false;
    }
    template<class Cue> static void confirmed(OnlineItemRoom& host,Link& link,unsigned slot,Cue cue) {
        // Synthetic already-confirmed zero health. No item actions, hit
        // detection, projectiles, or damage calculations are run in this test.
        host.publishEffect(link,{900,1,PrizeKind::Pistol},slot,Effect::PartyHit,cue,{},0);
    }
};
}
int main(){
    Link link,guestLink;World world;
    for(auto& p:link.poses_)p={10,0,-10,0,0,0,true,{}, {},0,Net::PoseScene::Interior};
    OnlineItemRoom host,guest;host.begin(true,50);guest.begin(false);std::vector<Event> hostEvents,guestEvents;
    const auto hc=[&](Event e){hostEvents.push_back(e);};
    const auto gc=[&](Event e){guestEvents.push_back(e);};
    const auto deliver=[&] {
        for(const auto& p:link.sent[1]) assert(guest.fromHost(p,gc));
        link.sent[1].clear();
    };
    host.tick(link,world,.05f,40,40,0,{},hc);deliver();
    assert(PlayerDeathFixture::equipNeutralDuck(host,link,1) && host.publicEquipped(link,1)==Net::EquippedVisual::RubberDuck);
    PlayerDeathFixture::confirmed(host,link,1,hc);deliver();
    assert(host.down(1)&&!host.down(2)&&hostEvents.size()==1);
    assert(guestEvents==hostEvents && guestEvents[0].hp==0 && guestEvents[0].actor==1);
    const auto token=guestEvents[0].stamp.revision;
    const auto send=[&](std::uint64_t nonce,unsigned peer) {
        assert(guest.requestRespawn(nonce));assert(guest.flushRespawn(guestLink,world,gc));
        assert(guestLink.intents.size()==1);
        const auto packet=guestLink.intents.front();guestLink.intents.clear();
        assert(host.fromPeer(link,world,peer,packet,40,40,0,{},hc));deliver();return packet;
    };
    const auto safe=Death::selectBar(true,1,CasinoGameplayLayout::permitsFeet,[](auto){return false;});
    assert(safe && safe->grand && safe->feet.z<-22.f);
    const auto xyz=safe->feet;
    bool open=false;
    host.setRespawnPlacement([&](unsigned slot)->std::optional<Net::Pose>{
        assert(slot==1);
        if(!open) return {};
        return Net::Pose{xyz.x,xyz.y,xyz.z,0,0,0,true,{}, {},0,Net::PoseScene::Interior};
    });
    send(token,2);send(token+1,1);
    assert(link.placed==0&&hostEvents.size()==1&&host.down(1));
    send(token,1);
    assert(link.placed==0&&guestEvents.back().effect==Effect::RespawnDenied&&host.down(1));
    open=true;
    const auto accepted=send(token,1);
    assert(link.placed==1 && !host.down(1) && guestEvents.back().effect==Effect::Respawn);
    assert(link.poses()[1].equipped==Net::EquippedVisual::RubberDuck);
    Net::Room restored{};
    assert(Net::decodeRoom(Net::encodeRoom(link.poses()),restored) && restored[1].equipped==Net::EquippedVisual::RubberDuck);
    assert(guestEvents.back().point==(std::array<float,3>{xyz.x,xyz.y,xyz.z}));
    assert(host.fromPeer(link,world,1,accepted,40,40,0,{},hc));send(token,1);
    assert(link.placed==1);
    const auto capture=guestEvents.size();
    assert(guest.fromHost(RoomItemWire::encodeEvent(guestEvents.back()),gc));
    assert(guestEvents.size()==capture);
    PlayerDeathFixture::confirmed(host,link,1,hc);deliver();send(token,1);
    assert(host.down(1)&&link.placed==1);
    PlayerVitals vitals;vitals.syncHealth(0);vitals.respawn();assert(vitals.health()==100&&vitals.stamina()==100);
    assert(!Death::selectBar(true,0,[](auto){return true;},[](auto){return true;}));
    std::cout<<"PASS: confirmed zero-health host+guest, wrong slot/token, blocked spawn retry, exact bar position, duplicates, stale token on later death, restored vitals\n";
}
