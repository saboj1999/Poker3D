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
    struct Item{PrizeSession::WorldTransfer transfer;glm::vec3 p;bool exterior{};BallPickup::Motion motion{};std::optional<CushionSeats::Seat> chair{};};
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
    std::array<InteractionBounds,1> blocked{};
    bool fixtureBarrier=false;
    bool pickupVisible(unsigned i,glm::vec3 eye,Net::PoseScene scene) {
        return !BallPickup::ball(PrizeCatalog::kind(data[i]->transfer.sku)) ||
            BallPickup::clear(eye,data[i]->p,scene,fixtureBarrier?std::span<const InteractionBounds>(blocked):std::span<const InteractionBounds>{});
    }
    bool noThrowSpace=false;
    bool throwFromGrip(PrizeSession& s,std::uint64_t actor,const glm::mat4& hand,glm::vec3,float,float,std::uint32_t,
                       Net::PoseScene scene=Net::PoseScene::Legacy) {
        if(noThrowSpace) return false;
        for(auto& slot:data) if(!slot) {
            if(auto t=s.releaseHeld(actor)) {slot=Item{*t,glm::vec3(hand[3]),scene==Net::PoseScene::Exterior};return true;}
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
    CushionSeats cushions;
    bool seatCushion(PrizeSession& s, std::uint64_t actor, const CushionSeats::Seat& seat,glm::vec3 feet,std::uint32_t) {
        const auto selected=s.selectedSlot(actor); if(!selected) return false;
        const auto held=s.describe(actor,{PrizeSession::Region::Hotbar,*selected}); if(!held || data[0]) return false;
        if(!cushions.place(seat,feet,true,s,actor,held->id,held->revision)) return false;
        data[0]=Item{cushions.at(seat.key)->item,seat.top,false,{},seat};return true;
    }
    template<class Cue> bool observeCushion(CushionSeats::Key key,bool occupied,Cue cue) {
        if(!data[0] || !data[0]->chair || data[0]->chair->key!=key || data[0]->chair->occupied==occupied) return false;
        cushions.observe(key,occupied,[&](const auto& placed){cue(placed.item,placed.seat.top);});
        data[0]->chair->occupied=occupied;return true;
    }
    Pickup pickup(unsigned i,PrizeSession& s,std::uint64_t actor) {
        if(!data[i]) return Pickup::Missing;
        if(data[i]->chair) {
            const auto chair=*data[i]->chair; const auto item=data[i]->transfer;
            if(!cushions.retrieve(chair.key,{0,0,2},true,s,actor,item.id,item.revision)) return Pickup::Missing;
            data[i].reset(); return Pickup::Applied;
        }
        if(!s.receiveWorld(actor,data[i]->transfer)) return Pickup::Full;
        data[i].reset();return Pickup::Applied;
    }
};
int main() {
    using R=PrizeSession::Region;
    for(const auto kind:{PrizeKind::Hammer,PrizeKind::Chicken}) {
        Link link,wire;
        World world;
        OnlineItemRoom host,guest,observer;
        host.begin(true,100);guest.begin(false);observer.begin(false);
        const glm::vec3 booth{0,1,2};
        std::array<std::vector<Event>,3> events{};
        const auto collect=[&](unsigned i){return [&,i](const Event& e){events[i].push_back(e);};};
        auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,collect(0));
            for(const auto& bytes:link.out[1]) assert(guest.fromHost(bytes,collect(1)));
            for(const auto& bytes:link.out[2]) assert(observer.fromHost(bytes,collect(2)));
            link.out[1].clear();link.out[2].clear();
        };
        auto pump=[&] {
            guest.tick(wire,world,0,4.5f,4.f,7,booth,collect(1));
            for(const auto& bytes:wire.in) {
                assert(host.fromPeer(link,world,1,bytes,4.5f,4.f,7,booth,collect(0)));
                assert(host.fromPeer(link,world,1,bytes,4.5f,4.f,7,booth,collect(0)));
            }
            wire.in.clear();sync();
        };
        sync();guest.buy({1,PrizeCatalog::sku(kind)},true);pump();
        assert(guest.takePurchaseResult()==PrizeResult::Applied && guest.selectSlot(1));pump();
        link.room[1].scene=Net::PoseScene::Exterior;
        guest.useHeld();pump();guest.useHeld();pump();
        assert(events[0].size()==1 && events[0]==events[1] && events[0]==events[2]);
        const auto& e=events[0][0];
        assert(e.effect==RoomItemWire::Effect::NoveltyFx && e.item.kind==kind && e.actor==1 &&
               e.scene==Net::PoseScene::Exterior && e.point[0]==0 && e.point[1]==1.12f && e.point[2]==2);
        assert(guest.held(0) && guest.held(0)->sku==PrizeCatalog::sku(kind));
    }
    std::cout<<"Hammer and chicken cue PASS: scene/position, unchanged ownership, cooldown, and duplicate replay to guest/observer.\n";
    {
        using K=PrizeKind;
        for(const auto pack:{K::FartPack,K::TigerPack,K::CrackBlowPack}) {
            PrizeSession items(3);
            const auto kind=PrizeCatalog::accessory(pack);
            const auto acquired=items.grantItem(1,PrizeCatalog::sku(pack));
            assert(acquired && items.selectSlot(1,0));
            auto describe=[&](unsigned player){return items.describe(player,{R::Hotbar,0}).value();};
            assert(describe(1).packRemaining==10);
            for(unsigned i=0;i<24;++i) assert(items.grantItem(1,"test-cube"));
            const auto full=describe(1);
            assert(!items.unpackHeld(1) && describe(1).revision==full.revision && describe(1).packRemaining==10);
            for(unsigned i=1;i<5;++i) assert(items.consumeOwned(1,items.hotbarId(1,i).value()));
            for(unsigned i=0;i<20;++i) assert(items.consumeOwned(1,items.instanceId(1,i).value()));
            for(unsigned n=0;n<4;++n) assert(items.unpackHeld(1));
            const auto transfer=items.releaseHeld(1).value();
            assert(transfer.id==*acquired && transfer.packRemaining==6);
            assert(items.receiveWorld(2,transfer) && items.selectSlot(2,0));
            assert(describe(2).packRemaining==6);
            for(unsigned n=0;n<6;++n) {
                assert(items.unpackHeld(2) && describe(2).id==*acquired && describe(2).packRemaining==5-n);
                const auto child=n<4 ? items.describe(2,{R::Hotbar,n+1}) : items.describe(2,{R::Backpack,n-4});
                assert(child && child->id!=*acquired && child->sku==PrizeCatalog::sku(kind));
            }
            assert(!items.unpackHeld(2) && describe(2).packRemaining==0);
        }
        std::cout<<"All three novelty packs PASS: ten units, individual IDs, full-inventory protection and transfer preservation.\n";
    }
    {
        const glm::vec3 booth{0.f,1.f,2.f};
        Link link,wire; World world; OnlineItemRoom host,guest;
        host.begin(true,100);guest.begin(false);
        const auto cue=[](auto){};
        const auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,cue);
            for(const auto& p:link.out[1]) assert(guest.fromHost(p,cue));
            link.out[1].clear();
        };
        const auto pump=[&] {
            guest.tick(wire,world,0.f,4.5f,4.f,7,booth,cue);
            for(const auto& p:wire.in) {
                assert(host.fromPeer(link,world,1,p,4.5f,4.f,7,booth,cue));
                assert(host.fromPeer(link,world,1,p,4.5f,4.f,7,booth,cue));
            }
            wire.in.clear();sync();
        };
        sync();guest.buy({1,"novelty-cigarette-pack-tiger"},true);pump();
        assert(guest.takePurchaseResult()==PrizeResult::Applied && guest.selectSlot(1));pump();
        const auto packId=guest.hotbarId(0,1);
        for(unsigned i=0;i<11;++i){guest.useHeld();pump();}
        assert(guest.hotbarId(0,1)==packId && guest.held(0)->sku=="novelty-cigarette-pack-tiger");
        unsigned count=0;
        for(unsigned i=0;i<5;++i) if(const auto* p=guest.slotted(0,i);p && p->sku=="novelty-cigarette-tiger") ++count;
        for(unsigned i=0;i<20;++i) if(const auto* p=guest.carried(0,i);p && p->sku=="novelty-cigarette-tiger") ++count;
        assert(count==10);
        std::cout<<"Novelty pack transport PASS: ten unique units after eleven commands and duplicate replay.\n";
    }
    for(const auto game:{CushionSeats::Game::Poker,CushionSeats::Game::Roulette}) {
        const glm::vec3 booth{0.f,1.f,2.f};
        Link link,aWire,bWire; World world; OnlineItemRoom host,a,b;
        host.begin(true,100);a.begin(false);b.begin(false);
        const unsigned seatId=game==CushionSeats::Game::Poker?0u:20u;
        const unsigned table=game==CushionSeats::Game::Poker?0u:1u;
        CushionSeats::Seat seat{{game,table,1},{0.f,.508f,2.65f},true};
        host.setCushionSeatLookup([&](unsigned key)->std::optional<CushionSeats::Seat>{if(key==seatId)return seat;return {};});
        unsigned counts[3]{};
        const auto cue=[&](unsigned n){return [&,n](const auto& e){if(e.effect==RoomItemWire::Effect::CushionCue) ++counts[n];};};
        const auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,cue(0));
            for(const auto& p:link.out[1]) assert(a.fromHost(p,cue(1)));
            for(const auto& p:link.out[2]) assert(b.fromHost(p,cue(2)));
            link.out[1].clear();link.out[2].clear();
        };
        const auto pump=[&](unsigned slot,OnlineItemRoom& guest,Link& wire,bool update=true) {
            guest.tick(wire,world,0.f,4.5f,4.f,7,booth,cue(slot));
            for(const auto& p:wire.in) assert(host.fromPeer(link,world,slot,p,4.5f,4.f,7,booth,cue(0)));
            wire.in.clear();if(update) sync();
        };
        sync();a.buy({1,"novelty-whoopee-cushion-burgundy"},true);pump(1,a,aWire);
        assert(a.takePurchaseResult()==PrizeResult::Applied && a.selectSlot(1));pump(1,a,aWire);
        const auto id=a.hotbarId(0,1);
        a.placeCushion(seatId);pump(1,a,aWire);assert(!world.data[0] && a.hotbarId(0,1)==id);
        seat.occupied=false;
        link.room[1].scene=Net::PoseScene::Exterior;
        a.placeCushion(seatId);pump(1,a,aWire);assert(!world.data[0] && a.hotbarId(0,1)==id);
        link.room[1].scene=Net::PoseScene::Legacy;
        a.placeCushion(seatId);pump(1,a,aWire);assert(world.data[0] && !a.hotbarId(0,1));
        const glm::vec3 eye{0,1.12f,2}, direction=glm::normalize(seat.top-eye);
        auto target=b.aim(eye,direction,eye);assert(target && target->id==id);
        const auto otherGame=game==CushionSeats::Game::Poker?CushionSeats::Game::Roulette:CushionSeats::Game::Poker;
        host.observeCushion(link,world,{otherGame,table,1},true,2,cue(0));
        assert(counts[0]==0);
        host.observeCushion(link,world,seat.key,true,2,cue(0));
        host.observeCushion(link,world,seat.key,true,2,cue(0));
        sync();
        assert(counts[0]==1 && counts[1]==1 && counts[2]==1 && !b.aim(eye,direction,eye));
        b.pickup(*target);pump(2,b,bWire);assert(world.data[0]);
        host.observeCushion(link,world,seat.key,false,0,cue(0));sync();
        assert(b.aim(eye,direction,eye)==target);
        a.pickup(*target);b.pickup(*target);
        pump(2,b,bWire,false);pump(1,a,aWire);
        assert(!world.data[0] && !a.hotbarId(0,1) && b.hotbarId(0,1)==id);
        std::cout<<(game==CushionSeats::Game::Poker?"Poker ":"Roulette ")<<"cushion transport PASS: guest place, blocked scene/occupied seat, observer visibility and once-only cue, competing retrieval.\n";
    }
    {
        const glm::vec3 booth{0.f,1.f,2.f},release{1.92f,1.12f,2.f};
        Link link,aWire,bWire;World world;OnlineItemRoom host,a,b;
        host.begin(true,100);a.begin(false);b.begin(false);
        const auto noCue=[](auto){};
        const auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,noCue);
            for(const auto& p:link.out[1]) assert(a.fromHost(p,noCue));
            for(const auto& p:link.out[2]) assert(b.fromHost(p,noCue));
            link.out[1].clear();link.out[2].clear();
        };
        const auto pump=[&](unsigned slot,OnlineItemRoom& guest,Link& wire,bool update=true) {
            guest.tick(wire,world,0.f,4.5f,4.f,7,booth,noCue);
            for(const auto& p:wire.in) assert(host.fromPeer(link,world,slot,p,4.5f,4.f,7,booth,noCue));
            wire.in.clear();if(update) sync();
        };
        auto grip=glm::mat4(1.f);grip[3]=glm::vec4(release,1.f);
        host.setPropReleaseSocket([&](unsigned)->std::optional<glm::mat4>{return grip;});
        sync();a.buy({1,"bouncy-ball-medium"},true);pump(1,a,aWire);
        assert(a.takePurchaseResult()==PrizeResult::Applied && a.selectSlot(1));pump(1,a,aWire);
        const auto id=a.hotbarId(0,1); a.throwHeld({1.f,0.f,0.f});pump(1,a,aWire);
        assert(world.data[0] && !a.hotbarId(0,1));
        const glm::vec3 eye{0.f,1.12f,2.f},direction{1.f,0.f,0.f};
        const auto descriptor=a.aim(eye,direction,eye);
        assert(descriptor && b.catchCue(*descriptor));
        world.blocked[0]={{1.f,1.12f,2.f},{.08f,.4f,.5f}};
        world.fixtureBarrier=true;
        assert(!a.aim(eye,direction,eye,Net::PoseScene::Legacy,world.blocked));
        a.pickup(*descriptor);pump(1,a,aWire);
        assert(world.data[0] && !a.hotbarId(0,1));
        world.fixtureBarrier=false;
        a.pickup(*descriptor);b.pickup(*descriptor);
        pump(2,b,bWire,false);pump(1,a,aWire);
        assert(!world.data[0] && !a.hotbarId(0,1) && b.hotbarId(0,1)==id);
        BallPickup::Motion motion;
        motion.observe(1.5f,.016f);motion.observe(1.44f,.016f);motion.observe(1.40f,.016f);
        motion.observe(1.44f,.016f);
        assert(motion.strength>.3f);
        motion.strength=0.f;motion.impact(2.f);assert(motion.strength==0.f);
        RoomItemWire::Event event{{92,1},{123,1,PrizeKind::BallLarge},0,
            RoomItemWire::Effect::BallLand,0,0,77,{0.f,1.f,4120.f},Net::PoseScene::Exterior};
        const auto packet=RoomItemWire::encodeEvent(event);RoomItemWire::Event decoded;
        assert(!packet.empty() && RoomItemWire::decodeEvent(packet,decoded) && decoded==event);
        std::cout<<"Ball catch PASS: wider airborne reach, blocked sight denial, simultaneous one-holder arbitration, thump packet/amplitude.\n";
    }
    {
        const glm::vec3 booth{0.f,1.f,2.f},release{.31f,1.38f,2.7f};
        Link link,guestWire; World world;
        OnlineItemRoom host,guest,observer;
        host.begin(true,100); guest.begin(false); observer.begin(false);
        bool ready=false;
        auto grip=glm::mat4(1.f); grip[3]=glm::vec4(release,1.f);
        host.setPropReleaseSocket([&](unsigned actor)->std::optional<glm::mat4>{
            assert(actor==1); if(ready) return grip; return {};
        });
        unsigned starts=0,ends=0,cancels=0,observedEnds=0,pops=0,squeaks=0,inspects=0;
        const auto cue=[&](auto e){
            starts+=e.effect==RoomItemWire::Effect::PropWindup;
            ends+=e.effect==RoomItemWire::Effect::Throw;
            cancels+=e.effect==RoomItemWire::Effect::PropCancel;
        };
        const auto observe=[&](auto e){
            observedEnds+=e.effect==RoomItemWire::Effect::Throw;
            squeaks+=e.effect==RoomItemWire::Effect::DuckSqueak;
            if(e.effect==RoomItemWire::Effect::NoveltyFx && e.item.kind==PrizeKind::Confetti){
                assert(e.scene==Net::PoseScene::Exterior);++pops;
            }
            if(e.effect==RoomItemWire::Effect::NoveltyFx && e.item.kind==PrizeKind::OrangeToy) ++inspects;
        };
        const auto sync=[&] {
            host.tick(link,world,.02f,4.5f,4.f,7,booth,cue);
            for(const auto& p:link.out[1]) assert(guest.fromHost(p,cue));
            for(const auto& p:link.out[2]) {
                assert(observer.fromHost(p,observe));
                assert(observer.fromHost(p,observe));
            }
            link.out[1].clear();link.out[2].clear();
        };
        const auto pump=[&] {
            guest.tick(guestWire,world,0,4.5f,4.f,7,booth,cue);
            for(const auto& p:guestWire.in) for(int i=0;i<2;++i)
                assert(host.fromPeer(link,world,1,p,4.5f,4.f,7,booth,cue));
            guestWire.in.clear();sync();
        };
        sync();
        guest.buy({1,"rubber-duck"},true);pump();assert(guest.takePurchaseResult()==PrizeResult::Applied);
        guest.buy({2,"novelty-confetti-popper"},true);pump();assert(guest.takePurchaseResult()==PrizeResult::Applied);
        assert(guest.selectSlot(0));pump();
        const auto held=guest.hotbarId(0,0);
        guest.throwHeld({0,0,1});pump();
        for(int i=0;i<8;++i) sync();
        assert(starts==2 && ends==0 && held==guest.hotbarId(0,0) && !world.data[0]);
        world.noThrowSpace=true;ready=true;sync();
        assert(cancels==2 && ends==0 && held==guest.hotbarId(0,0) && !world.data[0]);
        world.noThrowSpace=false;ready=false;
        link.room[1].motion=Net::seatedPoseMotion;
        link.room[1].scene=Net::PoseScene::Exterior;
        guest.throwHeld({0,0,1});pump();
        assert(starts==4 && ends==0 && !world.data[0]);
        ready=true;sync();
        assert(ends==2 && observedEnds==1 && !guest.hotbarId(0,0) &&
               world.data[0] && world.data[0]->transfer.id==held &&
               glm::distance(world.data[0]->p,release)<.00001f && world.data[0]->exterior);
        const glm::vec3 eye=release-glm::vec3(0.f,0.f,.25f);
        const auto seen=observer.aim(eye,{0.f,0.f,1.f},eye,Net::PoseScene::Exterior);
        assert(seen && !observer.aim(eye,{0.f,0.f,1.f},eye,Net::PoseScene::Interior));
        guest.pickup(*seen);
        link.room[1].scene=Net::PoseScene::Interior; pump();
        assert(world.data[0] && !guest.hotbarId(0,0));
        guest.pickup(*seen);
        link.room[1].scene=Net::PoseScene::Exterior; pump();
        assert(!world.data[0] && guest.hotbarId(0,0)==held);
        assert(guest.selectSlot(1));pump();guest.useHeld();pump();
        assert(squeaks==1 && guest.hotbarId(0,1));
        assert(guest.selectSlot(2));pump();guest.useHeld();pump();guest.useHeld();pump();
        assert(pops==1 && !guest.hotbarId(0,2));
        // Independent publisher checks isolate cosmetic event wire validation from cooldown timing.
        RoomItemWire::Event inspect{{92,1},{123,1,PrizeKind::OrangeToy},1,
            RoomItemWire::Effect::NoveltyFx,0,0,0,{0.f,1.f,4008.f},Net::PoseScene::Exterior};
        const auto packet=RoomItemWire::encodeEvent(inspect); RoomItemWire::Event decoded;
        assert(!packet.empty() && RoomItemWire::decodeEvent(packet,decoded));observe(decoded);assert(inspects==1);
        std::cout<<"Host/guest/observer throw marker PASS: delayed release, one world item across duplicate intent, no-loss cancel, actual host socket.\n";
    }
    {
        const glm::vec3 booth{0.f,1.f,2.f};
        Link link,aWire,bWire;
        World world;
        OnlineItemRoom host,a,b;
        host.begin(true,100);a.begin(false);b.begin(false);
        const auto cue=[](auto){};
        const auto sync=[&] {
            host.tick(link,world,.05f,4.5f,4.f,7,booth,cue);
            for(const auto& p:link.out[1]) assert(a.fromHost(p,cue));
            for(const auto& p:link.out[2]) assert(b.fromHost(p,cue));
            link.out[1].clear();link.out[2].clear();
        };
        const auto pump=[&](unsigned slot,OnlineItemRoom& guest,Link& wire) {
            guest.tick(wire,world,0,4.5f,4.f,7,booth,cue);
            // Duplicate delivery of each intent must not buy or pick twice.
            for(const auto& p:wire.in) for(int i=0;i<2;++i)
                assert(host.fromPeer(link,world,slot,p,4.5f,4.f,7,booth,cue));
            wire.in.clear();sync();
        };
        sync();
        for(unsigned i=1;i<PrizeSession::slotCount+PrizeSession::backpackCount;++i) {
            a.buy({i,"rubber-duck"},true);pump(1,a,aWire);
            assert(a.takePurchaseResult()==PrizeResult::Applied);
        }
        auto openings=[](const auto& world) {
            return std::count_if(world.data.begin(),world.data.end(),[](const auto& x){return !!x;});
        };
        assert(a.tickets()==28 && openings(world)==0);
        a.buy({25,"rubber-duck"},true);pump(1,a,aWire);
        assert(a.takePurchaseResult()==PrizeResult::Dropped && a.tickets()==25 && openings(world)==1);
        RoomItemWire::Descriptor drop;
        b.visitWorld([&](auto item){drop=item.item;});
        assert(drop.id && drop.kind==RoomItemWire::Kind::RubberDuck && drop.revision==1);
        a.pickup(drop);pump(1,a,aWire);assert(openings(world)==1 && a.tickets()==25);
        world.noDropSpace=true;
        a.buy({26,"rubber-duck"},true);pump(1,a,aWire);
        assert(a.takePurchaseResult()==PrizeResult::InventoryFull && a.tickets()==25 && openings(world)==1);
        b.pickup(drop);pump(2,b,bWire);
        assert(openings(world)==0 && b.hotbarId(0,1)==drop.id && b.tickets()==100);
        std::cout<<"Prize overflow replication PASS: one debit/drop, duplicate-safe, full floor no debit, separate guest pickup.\n";
    }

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
    return 0;
}
