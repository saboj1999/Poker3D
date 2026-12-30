#pragma once
#include "PokerSteam.h"
#include "RoomPokerTables.h"
#include "CasinoTableSteamRoom.h"
#include "MixedPatronRoamingFixture.h"
#include "MigratingPatron.h"
#include "LiveNpcPopulation.h"
#include "OnlineItemRoom.h"

namespace Poker3D::Net {
// Verified opt-in room path: real human seat/action messages and shared
// RoomPokerTables, one NPFH view/pose table while the other remains P3D.
inline bool SteamRoom::mixedLiveRouterTest(){
    namespace M=MixedPoker;namespace W=M::Wire;
    using Room=Phase2::RoomPokerTables;
    const auto fail=[](int line){std::cerr<<"Mixed live router Steam fixture failed at line "<<line<<'\n';return false;};
    constexpr auto reliable=k_nSteamNetworkingSend_ReliableNoNagle;
    constexpr std::array<PokerTableLayout,2> layouts{{{0,{0,0,0}},{1,{-33.5f,0,-14.85f}}}};
    constexpr auto patron=M::Identity::npc(101,1);
    SteamRoom host;host.hosting=true;host.localSlot=0;host.mixedProtocol_=true;host.mixedGeneration_[0]=1;
    host.sockets=SteamNetworkingSockets();if(!host.sockets)return fail(__LINE__);
    host.group=host.sockets->CreatePollGroup();if(!host.group)return fail(__LINE__);
    Room router(2);if(!router.enableMixed(layouts[1]))return fail(__LINE__);
        M::RoamingFixture roam;if(!roam.setup(patron,layouts[1],"assets/nav/casino.nav"))return fail(__LINE__);
#ifdef POKER3D_NPC_NAV
    if(!roam.usingCache||!roam.patron.hasLongRest())return fail(__LINE__);
#endif
    struct Guest {
        std::unique_ptr<SteamRoom> room;
        std::optional<Phase2::Snapshot> ordinary;
        std::optional<M::View> mixed;
        std::optional<CashierWire::State> wallet;
        W::PoseReplica pose;
        NpcPopulation::LiveReplica population;
        std::optional<OnlineNpcLife::Replica> life;
        std::optional<OnlineNpcLife::LootOffer> loot;
        bool npcAuthorized{};
        std::function<bool(unsigned)> baccaratSeat;
    };
    std::array<Guest,capacity> guests;
    const auto foot=[](unsigned table,unsigned stool){
        const auto p=layouts[table].seat(stool).anchor;
        Pose pose{p.x,p.y,p.z,0,0,0,true};pose.scene=PoseScene::Interior;return pose;
    };
    // Host takes Poker 2 stool 0, guest1 stool 1. Guests2/3 use normal Poker 1.
    const std::array<Pose,capacity> feet{foot(1,0),foot(1,1),foot(0,0),foot(0,1)};
    const auto sync=[&]{
        std::array<bool,capacity> connected{};std::array<std::uint32_t,capacity> generations{};
        Room::SeatMap seats{};
        for(unsigned p=0;p<capacity;++p){
            connected[p]=host.peerReady(p);generations[p]=host.mixedGeneration(p);
            const auto key=host.seatTagFor(p);
            if(key<TableSeatWire::noSeat)seats[p]=Room::Seat{TableSeatWire::table(key),int(TableSeatWire::stool(key))};
        }
        router.sync(connected,seats,generations);
    };
    host.setPoseAdmission([](unsigned,Pose,Pose p){return p.active&&p.scene==PoseScene::Interior&&valid(p);});
    host.setTableSeatClaimCheck(2,[&](unsigned peer,unsigned table,unsigned stool,const Pose& pose){
        sync();
        return router.permitsSeatClaim(peer,{table,int(stool)})&&pose.scene==PoseScene::Interior&&
            layouts[table].acceptsClaim(stool,{pose.x,pose.y,pose.z});
    });
    host.setSeatsChanged(sync);
    host.setPeerDeparture([&](unsigned peer){router.peerDisconnected(peer);});
    unsigned accepted=0;
    host.setTableHandlers([&](unsigned peer,std::string_view packet){
        Phase2::ActionRequest a;unsigned t;
        if(TableSeatWire::decodeAction(packet,t,a)&&router.submit(peer,a,t))++accepted;
    },{});
    const auto pump=[&](auto condition){
        for(unsigned tries=0;tries<120;++tries){
            host.tick(.05f,feet[0]);sync();
            for(unsigned p=1;p<capacity;++p)if(guests[p].room)guests[p].room->pump();
            if(condition())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
        return false;
    };
    for(unsigned p=1;p<capacity;++p){
        HSteamNetConnection socket{};
        if(!host.sockets->CreateSocketPair(&host.peers[p],&socket,false,nullptr,nullptr)||
           !host.sockets->SetConnectionPollGroup(host.peers[p],host.group))return fail(__LINE__);
        auto guest=std::unique_ptr<SteamRoom>(new SteamRoom);
        guest->sockets=host.sockets;guest->upstream=socket;guest->mixedProtocol_=true;
        guest->joinDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        if(!guest->send(socket,W::hello(),reliable))return fail(__LINE__);
        guests[p].room=std::move(guest);
        guests[p].room->setTableHandlers({},[&,p](std::string_view packet){
            auto& g=guests[p];Phase2::Snapshot state;unsigned table;
            if(TableSeatWire::decodeSnapshot(packet,table,state)&&table==0&&state.recipient==int(p))g.ordinary=state;
            else if(const auto money=CashierWire::decodeState(packet);money&&money->recipient==p)g.wallet=money;
        });
        guests[p].room->setMixedHandlers({},[&,p](std::string_view packet){
            auto& g=guests[p];M::View view;W::PoseFrame frame;W::RosterFrame roster;OnlineNpcLife::PublicState life;OnlineNpcLife::LootOffer loot;
            {OnlineNpcLife::PublicState extraLife;OnlineNpcLife::LootOffer extraOffer;W::PoseFrame extraPose;W::BaccaratSeatOwner extraSeat;
                if(W::decodeBaccaratSeatOwner(packet,extraSeat)||(W::decodeLife(packet,extraLife)&&NpcPopulation::roamingId(extraLife.who.id))||
                   (W::decodeLootOffer(packet,extraOffer)&&NpcPopulation::roamingId(extraOffer.corpse.id))||
                   W::decodeRoamer(packet,extraPose)){g.population.receive(packet);return;}}
            if(W::decodeLootOffer(packet,loot)){
                if(g.life&&g.life->view()&&g.life->view()->who==loot.corpse&&g.life->view()->revision==loot.revision)g.loot=loot;
            } else if(W::decodeLife(packet,life)){
                if(!g.life)g.life.emplace(life.room,101);
                if(g.life->accept(life)){g.loot.reset();if(!life.alive)g.pose.retire(life.who);}
            } else if(W::decodeView(packet,view)){
                g.population.observePokerView(view);g.mixed=view;

            } else if(W::decodeRoster(packet,roster)){
                if((!g.life&&roster.npc==patron)||(g.life&&g.life->view()&&g.life->view()->alive&&g.life->view()->who==roster.npc))
                    g.npcAuthorized=g.pose.observeRoster(roster);
            } else if(W::decodePoseFrame(packet,frame)){
                if(g.life&&(!g.life->view()||!g.life->view()->alive||g.life->view()->who!=frame.npc))return;
                g.pose.observe(frame,layouts,[&](M::Identity identity,unsigned t,unsigned stool){
                    if(t==W::baccaratSeatTable)return identity.id==101&&g.population.seatedOwner(identity)&&g.baccaratSeat&&g.baccaratSeat(stool);
                    if(t!=1||!g.mixed)return false;
                    for(unsigned i=0;i<4;++i)if(g.mixed->participants[i]==identity&&g.mixed->physicalStools[i]==int(stool))return true;
                    return false;
                },[](unsigned stool)->std::optional<glm::vec3>{
                    if(stool>=BaccaratPresentation::seats.size())return {};
                    return CasinoGameplayLayout::cardTableOrigin(0,1)+BaccaratPresentation::seats[stool];
                });
            }
        });
    }
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].room->slot()!=p)return false;return true;}))return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)guests[p].room->checkpointGuestPose(feet[p]);
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(!host.poses()[p].active)return false;return true;}))return fail(__LINE__);
    // Ordinary authenticated P3D seat requests in both tables under NPFH room gate.
    if(!host.requestSeat(1,0)||!guests[1].room->requestSeat(1,1)||
       !guests[2].room->requestSeat(0,0)||!guests[3].room->requestSeat(0,1))return fail(__LINE__);
    if(!pump([&]{return host.seatTagFor(0)==TableSeatWire::tag(1,0)&&host.seatTagFor(1)==TableSeatWire::tag(1,1)&&
        host.seatTagFor(2)==TableSeatWire::tag(0,0)&&host.seatTagFor(3)==TableSeatWire::tag(0,1)&&
        guests[1].room->seatTagFor(1)==TableSeatWire::tag(1,1);}))return fail(__LINE__);
    const auto zero=Room::Clock::time_point{};
    std::uint32_t seq=0;
    const auto publish=[&]{
        ++seq;
        const auto frame=roam.patron.frame(seq);
        for(unsigned peer=1;peer<capacity;++peer){
            const auto ordinary=router.snapshot(peer,0);const auto mixed=router.mixedView(peer);
            if(!mixed||!host.sendTableState(peer,TableSeatWire::encodeSnapshot(0,ordinary))||
               !host.sendMixedState(peer,W::encodeView(*mixed))||!host.sendMixedState(peer,W::encodeRoster({patron}))||
               !host.sendTableState(peer,CashierWire::encodeState(*router.cashierState(peer)))||
               !host.sendMixedState(peer,W::encodePoseFrame(frame)))return false;
        }
        return pump([&]{for(unsigned peer=1;peer<capacity;++peer){
            const auto& g=guests[peer];const auto ordinary=router.snapshot(peer,0);const auto mixed=router.mixedView(peer);
            if(!g.ordinary||!g.mixed||!g.wallet||!g.pose.frame()||
               g.ordinary->revision!=ordinary.revision||g.ordinary->ownHole!=ordinary.ownHole||
               g.mixed->poker.revision!=mixed->poker.revision||g.mixed->poker.ownHole!=mixed->poker.ownHole||
               g.wallet->chips!=router.cashierState(peer)->chips||g.pose.frame()->sequence!=seq)return false;
        }return true;});
    };
    // Guests receive the authenticated off-table pose before the NPC can
    // reserve a stool. Walking frames are genuine controller positions.
    if(!publish()||router.mixedNpcStool(patron)>=0||guests[1].pose.frame()->table!=2)return fail(__LINE__);
    auto before=roam.patron.feet();bool sawWalk=false;
    for(unsigned i=0;i<160&&roam.patron.stool()<0;++i){
        roam.patron.tick(.10f,router);
        if(roam.patron.phase()==M::RoamingPatron::Phase::Approaching&&glm::distance(before,roam.patron.feet())>.05f&&!sawWalk){
            if(!publish()||guests[1].pose.frame()->pose.motion!=1||router.mixedNpcStool(patron)>=0)return fail(__LINE__);
            sawWalk=true;
        }
    }
    if(!sawWalk||roam.patron.stool()<0||router.mixedNpcStool(patron)!=roam.patron.stool()||!publish())return fail(__LINE__);
    router.updateAutoStart(zero,4831);
    if(!router.updateAutoStart(zero+std::chrono::seconds(15),4831)||!router.active(0)||!router.active(1))return fail(__LINE__);
    if(!publish()||!guests[1].mixed->poker.ownHole[0].rank||guests[1].mixed->poker.recipient<0||
       guests[1].mixed->participants[guests[1].mixed->poker.recipient]!=M::Identity::human(1,host.mixedGeneration(1))||
       !guests[2].ordinary->ownHole[0].rank||guests[2].mixed->poker.ownHole[0].rank)return fail(__LINE__);
    // Real physical leave + rejoin path; the mixed hand stays reserved.
    const auto privateCards=guests[1].mixed->poker.ownHole;
    if(!guests[1].room->releaseSeat()||!pump([&]{return host.seatTagFor(1)==TableSeatWire::noSeat;})||
       router.activeTable(1)!=1||!publish()||guests[1].mixed->poker.ownHole[0].rank)return fail(__LINE__);
    const auto prior=router.cashierState(1)->chips;
    std::array<std::optional<int>,capacity> credits{};credits[1]=prior+45;
    if(!router.commitRouletteBalances(credits)||!guests[1].room->requestSeat(1,1)||
       !pump([&]{return host.seatTagFor(1)==TableSeatWire::tag(1,1);})||!publish()||
       guests[1].mixed->poker.ownHole!=privateCards||guests[1].wallet->chips!=prior+45)return fail(__LINE__);
    unsigned humans=0;auto now=zero+std::chrono::seconds(15);
    for(unsigned step=0;step<60&&(router.active(0)||router.active(1));++step){
        for(unsigned t=0;t<2;++t)if(router.active(t)){
            const auto s=router.snapshot(0,t);
            int peer=s.actor;
            if(t==1){
                const auto actor=router.mixedView(0)->handParticipants[s.actor];
                if(actor.kind==M::Kind::Npc)continue;
                peer=int(actor.id);
            }
            const Phase2::ActionRequest a{s.revision,s.toCall?Action::Call:Action::Check,0};
            if(peer==0){if(!router.submit(0,a,t))return fail(__LINE__);}
            else{
                const auto before=accepted;
                if(!guests[peer].room->sendTableIntent(TableSeatWire::encodeAction(t,a))||
                   !pump([&]{return accepted==before+1;}))return fail(__LINE__);
            }
            ++humans;
        }
        now+=std::chrono::milliseconds(700);
        router.updateAutoStart(now,45,{true,true,true,true});
        if(!publish())return fail(__LINE__);
    }
    if(router.active(0)||router.active(1))return fail(__LINE__);
    int total=0;for(unsigned p=0;p<capacity;++p)total+=router.cashierState(p)->chips;
    const auto done=*router.mixedView(0);
    for(unsigned i=0;i<4;++i)if(done.participants[i]==patron)total+=done.poker.players[i].stack;
    if(total!=5045)return fail(__LINE__);
    router.markResultPublished(1,done.poker.handId);
    if(!host.releaseSeat()||!guests[1].room->releaseSeat()||
       !pump([&]{return host.seatTagFor(0)==TableSeatWire::noSeat&&host.seatTagFor(1)==TableSeatWire::noSeat;}))return fail(__LINE__);
    const auto resting=roam.patron.feet();float travelled=0;
    const float goalDistance=roam.patron.hasLongRest()?10.f:1.f;
    for(unsigned i=0;i<2400&&travelled<goalDistance;++i){
        roam.patron.tick(.1f,router);
        travelled=glm::distance(resting,roam.patron.feet());
    }
    if(travelled<goalDistance||router.mixedNpcStool(patron)>=0||!publish()||
       guests[1].pose.frame()->table!=2||glm::distance(roam.patron.feet(),
          glm::vec3(guests[1].pose.frame()->pose.x,guests[1].pose.frame()->pose.y,guests[1].pose.frame()->pose.z))>.001f)return fail(__LINE__);
    std::cout<<"Mixed patron after settled hand travelled "<<travelled<<"m, verified by all guests.\n";
    std::cout<<"Mixed live room router Steam PASS: both actual seat/action routes, human-only Poker 1, mixed Poker 2, "
             <<humans<<" human turns, "<<seq<<" simultaneous view/wallet/NPC pose waves, actual off-table walk and admitted stool, private hands, away/reseat, exact shared ledger.\n";
    // Life states travel on the same authenticated sockets, not the human
    // pose array. Actual host adapter owns death/respawn and shared item IDs.
    OnlineItemRoom hostItemAuthority;hostItemAuthority.begin(true);
    auto& npcItems=*hostItemAuthority.hostNpcInventory();
    OnlineNpcLife::Authority life(*router.mixedAuthority(),npcItems,hostItemAuthority.hostNpcEpoch());
    hostItemAuthority.setPatronActor([&]()->std::optional<RoomActors::Entry>{
        const auto actor=life.actorSnapshot();if(!actor)return {};
        Pose pose{actor->feet.x,actor->feet.y,actor->feet.z,0,0,0,actor->alive};pose.scene=PoseScene::Interior;
        return RoomActors::Entry{*actor,pose,{}};
    });
    hostItemAuthority.setResolvedPatronHealth([&](const ActorHealth::Event& result){return life.health(result);});
    if(!life.attach(patron,10001,roam.patron.feet()))return fail(__LINE__);
    const auto living=life.snapshot();const auto stalePose=roam.patron.frame(++seq);
    const auto sendLife=[&](const OnlineNpcLife::PublicState& state){
        for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeLife(state)))return false;
        return true;
    };
    const auto observedLife=[&](M::Identity who,bool alive){
        for(unsigned p=1;p<capacity;++p)if(!guests[p].life||!guests[p].life->view()||
           guests[p].life->view()->who!=who||guests[p].life->view()->alive!=alive)return false;
        return true;
    };
    if(!sendLife(living)||!pump([&]{return observedLife(patron,true);}))return fail(__LINE__);
    if(hostItemAuthority.receiveResolvedActorHealth({hostItemAuthority.hostNpcEpoch(),{OnlineNpcLife::address(patron),1,0}})!=ActorHealth::Result::Died||
       router.mixedNpcLive(patron)||!sendLife(life.snapshot())||!pump([&]{return observedLife(patron,false);}))return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)if(guests[p].pose.frame()||
        !host.sendMixedState(p,W::encodeLife(living))||!host.sendMixedState(p,W::encodePoseFrame(stalePose)))return fail(__LINE__);
    const auto offer=life.offer();if(!offer.item)return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeLootOffer(offer)))return fail(__LINE__);
    if(!pump([&]{return guests[1].loot&&guests[1].loot->item==offer.item;}))return fail(__LINE__);
    unsigned requests=0,looted=0;
    host.setNpcLootHandler([&](unsigned peer,std::uint32_t gen,const OnlineNpcLife::LootIntent& req){
        ++requests;
        looted+=life.loot(M::Identity::human(peer,gen),req,[&](M::Identity who)->std::optional<OnlineNpcLife::HumanContext>{
            return OnlineNpcLife::HumanContext{20000+who.id,life.snapshot().feet};
        },[](glm::vec3,glm::vec3){return true;});
    });
    const W::LootRequest req{host.mixedGeneration(1),{1,offer.corpse,offer.at,offer.item,offer.itemRevision,offer.room}};
    if(!guests[1].room->sendNpcLoot(req)||!pump([&]{return requests==1;})||looted!=1)return fail(__LINE__);
    const PrizeSession::Location first{PrizeSession::Region::Hotbar,0};
    if(!npcItems.describe(20001,first)||npcItems.describe(20001,first)->id!=offer.item||
       !guests[1].room->sendNpcLoot(req)||!pump([&]{return requests==2;})||looted!=1)return fail(__LINE__);
    if(!sendLife(life.snapshot()))return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeLootOffer(life.offer())))return fail(__LINE__);
    if(!pump([&]{return guests[1].loot&&!guests[1].loot->item;}))return fail(__LINE__);
    host.setNpcLootHandler({});
    std::cout<<"NPFH corpse loot Steam PASS: authenticated guest request transferred exact item once; duplicate rejected; empty offer replicated.\n";
    for(unsigned i=0;i<240&&!life.snapshot().alive;++i)life.tick(.1f,[&]{return roam.patron.respawnFeet();});
    const auto revived=life.snapshot();
    if(!revived.alive||revived.who!=M::Identity::npc(101,2)||!roam.patron.resume(revived.who,revived.feet)||
       !sendLife(revived)||!pump([&]{return observedLife(revived.who,true);}))return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeRoster({revived.who}))||
       !host.sendMixedState(p,W::encodePoseFrame(roam.patron.frame(1))))return fail(__LINE__);
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(!guests[p].pose.frame()||
        guests[p].pose.frame()->npc!=revived.who)return false;return true;}))return fail(__LINE__);
    std::cout<<"NPFH NPC life Steam PASS: all three authenticated guests saw neutral death and fresh-generation respawn; stale old-life state/pose did not revive the patron.\n";
    // Same admitted sockets and ledger, actual CasinoRoom::SteamBinding,
    // ordinary card messages plus the NPFH-only independent seat marker.
    namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
    // The roaming fixture has already released both poker stools above.
    // Confirm that cross-game claims start without a held poker seat.
    if(host.seatTagFor(0)!=TableSeatWire::noSeat||host.seatTagFor(1)!=TableSeatWire::noSeat)return fail(__LINE__);
    CR::Time nowMs=100;
    const auto permit=[&](unsigned p,CW::Key,unsigned chair){return chair<4&&host.seatTagFor(p)==TableSeatWire::noSeat;};
    const auto scene=[](unsigned){return true;};
    const auto clock=[&]{return nowMs;};
    auto deck=BlackjackRound::shuffled(31);
    auto next=deck.begin();
    for(Card c:std::array<Card,13>{{{10,0},{9,0},{8,0},{6,0},{7,0},{7,1},{8,1},{10,1},{3,0},{2,0},{10,2},{9,1},{10,3}}}) {
        const auto where=std::find(next,deck.end(),c);if(where==deck.end())return fail(__LINE__);
        std::iter_swap(next++,where);
    }
    CR::SteamBinding cardsHost(host,router,permit,scene,sync,clock,[&]{return deck;});
    CR::SteamBinding cardsGuest(*guests[1].room,router,permit,scene,sync,clock);
    CR::SteamBinding cardsLate(*guests[3].room,router,permit,scene,sync,clock);
    CR::SteamBinding cardsGuest2(*guests[2].room,router,permit,scene,sync,clock);
    constexpr auto key=CW::npcBaccaratKey;
    const auto ready=[&](const CR::SteamBinding& b){const auto& x=b.view(key);return x&&CW::hasBaccaratPatron(*x);};
    guests[1].baccaratSeat=[&](unsigned stool){return stool==CW::npcBaccaratChair&&ready(cardsGuest);};
    guests[2].baccaratSeat=[&](unsigned stool){return stool==CW::npcBaccaratChair&&ready(cardsGuest2);};
    guests[3].baccaratSeat=[&](unsigned stool){return stool==CW::npcBaccaratChair&&ready(cardsLate);};
    const auto cardPump=[&](auto pred){return pump([&]{cardsHost.update();return pred();});};
#ifdef POKER3D_NPC_NAV
    auto navMesh=NpcNavigation::load("assets/nav/casino.nav");if(!navMesh)return fail(__LINE__);
    M::MigratingPatron migrant(router,cardsHost,layouts[1],CasinoGameplayLayout::cardTableOrigin(0,1));
    const auto clear=[&](glm::vec3 p){return NpcNavigation::clear(roam.walk,p);};
    const auto step=[&](glm::vec3 a,glm::vec3 b){return NpcNavigation::segment(roam.walk,a,b);};
    if(!migrant.configure(revived.who,revived.feet,NpcNavigation::provider(roam.walk,std::move(navMesh)),clear,step)||
       cardsGuest.prepareMigratingBaccarat(revived.who))return fail(__LINE__);
    const NpcWallet::Key actorKey{revived.who.id,revived.who.generation};
    const int sharedBefore=*router.npcWallets().balance(actorKey);
    std::uint32_t migrationSeq=1;
    W::BaccaratSeatOwner ownerState{};
    const auto sendBacOwner=[&]{
        M::Identity owner{};if(auto who=cardsHost.migratingBaccaratAuthority()->seatedBaccaratPatron())owner=M::Identity::npc(who->id,who->generation);
        if(!ownerState.revision||ownerState.who!=owner){ownerState.who=owner;++ownerState.revision;}
        for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeBaccaratSeatOwner(ownerState)))return false;return true;
    };
    const auto publishMigration=[&]{
        if(!life.setFeet(life.snapshot().who,migrant.feet()))return false;
        const auto f=migrant.frame(++migrationSeq);
        cardsHost.update();
        if(!sendLife(life.snapshot())||!sendBacOwner())return false;
        for(unsigned p=1;p<capacity;++p){
            const auto v=router.mixedView(p);
            if(!v||!host.sendMixedState(p,W::encodeView(*v))||
               !host.sendMixedState(p,W::encodeRoster({f.npc}))||!host.sendMixedState(p,W::encodePoseFrame(f)))return false;
        }
        return cardPump([&]{for(unsigned p=1;p<capacity;++p)
            if(!guests[p].pose.frame()||guests[p].pose.frame()->sequence!=f.sequence||
               guests[p].pose.frame()->table!=f.table||guests[p].pose.frame()->npc!=f.npc)return false;return true;});
    };
    for(unsigned i=0;i<200&&migrant.venue()!=NpcVenue::Coordinator::poker;++i)migrant.tick(.1f);
    if(migrant.venue()!=NpcVenue::Coordinator::poker||router.mixedNpcStool(revived.who)<0||
       !publishMigration()||!router.npcWallets().active(actorKey))return fail(__LINE__);
    const auto pokerFeet=migrant.feet();bool sawTravel=false;
    for(unsigned i=0;i<2000&&migrant.venue()!=NpcVenue::Coordinator::baccarat;++i){
        migrant.tick(.1f);
        if(!sawTravel&&migrant.phase()==M::RoamingPatron::Phase::Approaching&&glm::distance(pokerFeet,migrant.feet())>5.f){
            if(migrant.frame(1).table!=2||!publishMigration())return fail(__LINE__);sawTravel=true;
        }
    }
    if(!sawTravel||migrant.venue()!=NpcVenue::Coordinator::baccarat||router.mixedNpcStool(revived.who)>=0||
       cardsHost.baccaratPatronBalance()!=sharedBefore||!cardPump([&]{return ready(cardsHost)&&ready(cardsGuest)&&ready(cardsGuest2)&&ready(cardsLate);})||
       !publishMigration()||guests[1].pose.frame()->table!=W::baccaratSeatTable)return fail(__LINE__);
    if(CW::hasBaccaratPatron(*cardsGuest.view(CR::baccaratKey)))return fail(__LINE__);
    if(cardsHost.request(key,CW::Action::Claim,CW::npcBaccaratChair))return fail(__LINE__);
    if(!cardsHost.request(key,CW::Action::Claim,0)||!cardsGuest.request(key,CW::Action::Claim,1))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.seat(1)&&CW::chairFor(*cardsGuest.view(key),1);}))return fail(__LINE__);
    const auto beforeHost=router.cashierState(0)->chips,beforeGuest=router.cashierState(1)->chips;
    if(!cardsHost.request(key,CW::Action::Bet,0,20)||!cardsGuest.request(key,CW::Action::Bet,1,20))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.baccaratPatronBalance()==sharedBefore-20&&cardsGuest.view(key)->ownStakes[1]==20;}))return fail(__LINE__);
    if(router.cashierState(0)->chips!=beforeHost-20||router.cashierState(1)->chips!=beforeGuest-20||
       cardsHost.baccaratPatronStakes()[Baccarat::idx(Baccarat::Choice::Banker)]!=20||
       cardsLate.view(key)->ownStakes[0]||cardsLate.view(key)->ownStakes[1])return fail(__LINE__);
    if(!cardsGuest.request(key,CW::Action::Leave))return fail(__LINE__);
    if(!cardPump([&]{return !cardsHost.seat(1)&&!CW::chairFor(*cardsGuest.view(key),1);}))return fail(__LINE__);
    migrant.tick(.1f); // actual outstanding escrow prevents departure
    nowMs+=Baccarat::Rules{}.bettingMs;
    if(!cardPump([&]{return cardsGuest.view(key)->phase==CW::Phase::Resolved&&cardsLate.view(key)->phase==CW::Phase::Resolved;}))return fail(__LINE__);
    const auto& resolved=*cardsGuest.view(key);
    if(resolved.baccarat!=cardsLate.view(key)->baccarat||!CW::hasBaccaratPatron(resolved))return fail(__LINE__);
    const auto expected=resolved.ownReturns[1];
    if(router.cashierState(1)->chips!=beforeGuest-20+int(expected)||
       cardsHost.baccaratPatronBalance()!=sharedBefore-20+int(expected)||
       router.cashierState(0)->chips!=beforeHost-20+int(cardsHost.view(key)->ownReturns[0]))return fail(__LINE__);
    const auto paid=cardsHost.baccaratPatronBalance();
    cardsHost.update();
    if(cardsHost.baccaratPatronBalance()!=paid||router.cashierState(1)->chips!=beforeGuest-20+int(expected))return fail(__LINE__);
    std::cout<<"NPFH mixed Baccarat migration Steam PASS: shared actor101 bankroll, actual approach/seat pose across all guests, away human payout and exactly-once credit.\n";
    if(!cardsHost.request(key,CW::Action::Leave)||
       !guests[2].room->releaseSeat()||
       !pump([&]{return host.seatTagFor(2)==TableSeatWire::noSeat;}))return fail(__LINE__);
    for(unsigned i=0;i<2000&&migrant.venue()!=NpcVenue::Coordinator::poker;++i)migrant.tick(.1f);
    if(migrant.venue()!=NpcVenue::Coordinator::poker||router.mixedNpcStool(revived.who)<0||
       *router.npcWallets().balance(actorKey)!=paid||!cardPump([&]{return !ready(cardsGuest)&&!ready(cardsGuest2)&&!ready(cardsLate);})||
       !publishMigration())return fail(__LINE__);
    std::cout<<"NPFH actor101 returned to Poker2 with same life and exact "<<paid<<" chip account.\n";
    // A second visit validates neutral death during actual Baccarat escrow:
    // remove physical marker, retain the lease, and refuse respawn until
    // the old result has settled into the same actor account.
    nowMs+=Baccarat::Rules{}.resultMs+1;cardsHost.update();
    for(unsigned i=0;i<2000&&migrant.venue()!=NpcVenue::Coordinator::baccarat;++i)migrant.tick(.1f);
    if(migrant.venue()!=NpcVenue::Coordinator::baccarat)return fail(__LINE__);
    if(!cardPump([&]{return ready(cardsHost)&&ready(cardsGuest)&&ready(cardsLate);}))return fail(__LINE__);
    if(!publishMigration())return fail(__LINE__);
    if(!cardsHost.request(key,CW::Action::Claim,0))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.seat(0)&&cardsHost.view(key)&&CW::chairFor(*cardsHost.view(key),0);}))return fail(__LINE__);
    if(!cardsHost.request(key,CW::Action::Bet,1,20))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.baccaratPatronBalance()==paid-20;}))return fail(__LINE__);
    const auto deadFeet=migrant.neutralDeathFeet();if(!deadFeet||!life.setFeet(revived.who,*deadFeet))return fail(__LINE__);
    if(life.health({OnlineNpcLife::address(revived.who),life.nextHealthRevision(),0.f})!=ActorHealth::Result::Died||
       !migrant.suspend()||!router.npcWallets().active(actorKey)||!sendLife(life.snapshot())||
       !cardPump([&]{return observedLife(revived.who,false)&&!ready(cardsGuest)&&!ready(cardsLate);}))return fail(__LINE__);
    for(unsigned i=0;i<220;++i)if(life.tick(.1f,[&]{return migrant.respawnFeet();}))return fail(__LINE__);
    if(life.snapshot().alive||!router.npcWallets().active(actorKey))return fail(__LINE__);
    nowMs+=Baccarat::Rules{}.bettingMs+1;
    if(!cardPump([&]{return !router.npcWallets().active(actorKey);}))return fail(__LINE__);
    const auto oldPaid=*router.npcWallets().balance(actorKey);
    for(unsigned i=0;i<10&&!life.snapshot().alive;++i)life.tick(.1f,[&]{return migrant.respawnFeet();});
    const auto newLife=life.snapshot();
    if(!newLife.alive||newLife.who!=M::Identity::npc(101,3)||!migrant.resume(newLife.who,newLife.feet)||
       router.npcWallets().balance({101,3})!=oldPaid||router.npcWallets().balance(actorKey))return fail(__LINE__);
    migrationSeq=0;
    if(!publishMigration()||!observedLife(newLife.who,true)||!cardsHost.request(key,CW::Action::Leave))return fail(__LINE__);
    std::cout<<"NPFH Baccarat life PASS: death removed seat, old-life escrow settled, respawn preserved exact account under generation3.\n";
    constexpr auto bjKey=CW::npcBlackjackKey;
    if(!cardsHost.enableBlackjackPatron()||cardsGuest2.enableBlackjackPatron())return fail(__LINE__);
    const auto bjReady=[&](const auto& b){const auto& x=b.view(bjKey);return x&&CW::hasBlackjackPatron(*x);};
    // Fresh guest2 binding needs state publications; its previous sent revisions
    // were delivered without a receiver, so refresh that fixture generation.

    if(!cardPump([&]{return bjReady(cardsHost)&&bjReady(cardsGuest2)&&bjReady(cardsLate);}))return fail(__LINE__);
    if(cardsHost.request(bjKey,CW::Action::Claim,CW::npcBlackjackChair))return fail(__LINE__);
    if(!cardsHost.request(bjKey,CW::Action::Claim,0)||!cardsGuest2.request(bjKey,CW::Action::Claim,1))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.seat(2)&&CW::chairFor(*cardsGuest2.view(bjKey),2);}))return fail(__LINE__);
    const auto bjHost=router.cashierState(0)->chips,bjGuest=router.cashierState(2)->chips;
    if(!cardsHost.request(bjKey,CW::Action::Bet,0,20)||!cardsGuest2.request(bjKey,CW::Action::Bet,0,20))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.blackjackPatronBalance()==980&&cardsGuest2.view(bjKey)->ownStakes[0]==20;}))return fail(__LINE__);
    if(!cardsGuest2.request(bjKey,CW::Action::Leave)||
       !cardPump([&]{return !cardsHost.seat(2)&&!CW::chairFor(*cardsGuest2.view(bjKey),2);}))return fail(__LINE__);
    nowMs+=CR::cardBettingMs;
    if(!cardPump([&]{return cardsHost.view(bjKey)->phase==CW::Phase::Playing&&cardsHost.view(bjKey)->turnSlot==CW::noTurn&&!cardsHost.view(bjKey)->legalMask;}))return fail(__LINE__);
    nowMs+=CR::blackjackRevealLeadMs;
    if(!cardPump([&]{return cardsHost.view(bjKey)->turnSlot==0&&cardsGuest2.view(bjKey)->phase==CW::Phase::Playing;}))return fail(__LINE__);
    if(cardsHost.view(bjKey)->revealedDealerTail.size||cardsGuest2.view(bjKey)->revealedDealerTail.size||
       cardsLate.view(bjKey)->turn||cardsLate.view(bjKey)->legalMask||
       cardsGuest2.view(bjKey)->blackjack[CW::npcBlackjackChair][0].size!=2)return fail(__LINE__);
    if(!cardsHost.request(bjKey,CW::Action::StandHand))return fail(__LINE__);
    nowMs+=CR::blackjackAwayMs;
    if(!cardPump([&]{return cardsHost.view(bjKey)->turnSlot==CW::npcOccupant;}))return fail(__LINE__);
    if(cardsGuest2.view(bjKey)->turn||cardsGuest2.view(bjKey)->legalMask)return fail(__LINE__);
    for(unsigned step=0;step<10&&cardsHost.view(bjKey)->phase!=CW::Phase::Resolved;++step) {
        nowMs+=1000;cardsHost.update();
    }
    if(!cardPump([&]{return cardsGuest2.view(bjKey)->phase==CW::Phase::Resolved&&cardsLate.view(bjKey)->phase==CW::Phase::Resolved;}))return fail(__LINE__);
    const auto& bjDone=*cardsGuest2.view(bjKey);
    if(cardsHost.blackjackPatronActions()!=3||cardsHost.blackjackPatronBalance()!=1080||
       bjDone.blackjack[CW::npcBlackjackChair][0].size!=3||bjDone.blackjack[CW::npcBlackjackChair][1].size!=3||
       bjDone.ownReturns[0]!=40||router.cashierState(0)->chips!=bjHost+20||router.cashierState(2)->chips!=bjGuest+20)return fail(__LINE__);
    cardsHost.update();
    if(cardsHost.blackjackPatronBalance()!=1080||router.cashierState(2)->chips!=bjGuest+20)return fail(__LINE__);
    std::cout<<"Mixed Blackjack Steam PASS: real ledger and card router, independent typed patron/peer2 seat remap, masked dealer, away guest auto-stand payout, NPC split + double both hands, spectator view and exactly-once award.\n";
    NpcPopulation::LiveRoam extra;
    auto extraMesh=NpcNavigation::load("assets/nav/casino.nav");if(!extraMesh||
        !extra.configure(8,router.npcWallets(),NpcNavigation::provider(roam.walk,std::move(extraMesh)),clear,step,migrant.feet())||!extra.attachLife(npcItems,77))return fail(__LINE__);
    for(const auto& frame:extra.all())if(!router.mixedAuthority()->registerNpc(frame.npc))return fail(__LINE__);
    extra.setGenerationRenewal([&](auto prior,auto next){return router.mixedAuthority()->renewIdleRegisteredNpc(M::Identity::npc(prior.id,prior.generation),M::Identity::npc(next.id,next.generation));});
    std::array<NpcPopulation::LiveRoam::PeerCursor,capacity> cursors;
    auto previous=extra.all();std::array<float,8> travel{};unsigned published=0;
    for(unsigned tick=0;tick<160;++tick){
        extra.tick(.1f);const auto current=extra.all();if(current.size()!=8)return fail(__LINE__);
        for(std::size_t i=0;i<current.size();++i){const auto& a=previous[i].pose;const auto& b=current[i].pose;
            const auto p=glm::vec3(b.x,b.y,b.z);const float d=glm::distance(glm::vec3(a.x,a.y,a.z),p);
            if(d>.146f||!clear(p)||current[i].npc!=previous[i].npc||router.npcWallets().balance({current[i].npc.id,1})!=1000||router.npcWallets().active({current[i].npc.id,1}))return fail(__LINE__);
            travel[i]+=d;}
        previous=current;
        for(unsigned p=1;p<capacity;++p){auto updates=extra.collectUpdates({feet[p].x,feet[p].y,feet[p].z},float(tick)*.1f,cursors[p]);if(updates.size()>4)return fail(__LINE__);
            for(const auto& update:updates){if(!host.sendMixedState(p,W::encodeLife(update.life))||!update.pose||!host.sendMixedState(p,W::encodeRoamer(*update.pose)))return fail(__LINE__);++published;}}
        if(!pump([&]{return true;}))return fail(__LINE__);
    }
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].population.all().size()!=8)return false;return true;}))return fail(__LINE__);
    for(auto d:travel)if(d<2.f)return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)for(const auto& [id,frame]:guests[p].population.all()){
        if(!NpcPopulation::roamingId(id)||frame.npc.id!=id||frame.table!=2||frame.stool!=4)return fail(__LINE__);}
    { // Additional actor lifecycle fixture has independent state from patron101.
    const auto victim=extra.states().front();const auto oldPose=extra.all().front();
    if(extra.health({OnlineNpcLife::address(victim.who),1,0})!=ActorHealth::Result::Died||extra.all().size()!=7)return fail(__LINE__);
    const auto dead=extra.states().front();const auto offer=*extra.offer(victim.who);
    for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeLife(dead))||!host.sendMixedState(p,W::encodeLootOffer(offer)))return fail(__LINE__);
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].population.all().contains(victim.who.id)||
        !guests[p].population.offers().contains(victim.who.id))return false;return true;}))return fail(__LINE__);
    unsigned extraRequests=0,extraLoot=0;
    host.setNpcLootHandler([&](unsigned peer,std::uint32_t gen,const OnlineNpcLife::LootIntent& intent){
        ++extraRequests;extraLoot+=extra.loot(M::Identity::human(peer,gen),intent,[&](M::Identity who)->std::optional<OnlineNpcLife::HumanContext>{
            if(who.generation!=host.mixedGeneration(who.id))return {};
            return OnlineNpcLife::HumanContext{30000+who.id,dead.feet};
        },[](glm::vec3,glm::vec3){return true;});
    });
    const W::LootRequest extraReq{host.mixedGeneration(1),{1,offer.corpse,offer.at,offer.item,offer.itemRevision,offer.room}};
    if(!guests[1].room->sendNpcLoot(extraReq)||!pump([&]{return extraRequests==1;})||extraLoot!=1||
       !guests[1].room->sendNpcLoot(extraReq)||!pump([&]{return extraRequests==2;})||extraLoot!=1)return fail(__LINE__);
    host.setNpcLootHandler({});
    for(unsigned i=0;i<240&&!extra.states().front().alive;++i)extra.tick(.1f);
    const auto revived=extra.states().front();if(!revived.alive||revived.who.generation!=2||
        !router.mixedAuthority()->npcLive(revived.who)||router.mixedAuthority()->npcLive(victim.who)||
        router.npcWallets().balance({revived.who.id,2})!=1000||extra.offer(revived.who)->item)return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)if(!host.sendMixedState(p,W::encodeLife(victim))||
       !host.sendMixedState(p,W::encodeRoamer(oldPose))||!host.sendMixedState(p,W::encodeLife(revived))||
       !host.sendMixedState(p,W::encodeRoamer(extra.all().front())))return fail(__LINE__);
    if(!pump([&]{for(unsigned p=1;p<capacity;++p){auto i=guests[p].population.all().find(victim.who.id);
        if(i==guests[p].population.all().end()||i->second.npc!=revived.who)return false;}return true;}))return fail(__LINE__);
    std::cout<<"NPFH extra lifecycle Steam PASS: all three guests witnessed corpse, authenticated one-time loot and same-ID fresh-generation respawn; eight pose streams restored.\n";
    }
    std::cout<<"NPFH actual 10-ID room PASS: eight additional host-walking patrons, distinct idle wallets, all three guests received all eight typed poses; "<<published<<" bounded publications; existing 101/103 venue authorities preserved.\n";

    // Now allow the actual registered-roster policy to rotate a different
    // actor into the previous actor101 venue, preserving both accounts.
    auto* bac=cardsHost.migratingBaccaratAuthority();if(!bac||!cardsHost.request(bjKey,CW::Action::Leave)||
        !cardPump([&]{return !cardsHost.seat(0);}))return fail(__LINE__);
    const auto center=CasinoGameplayLayout::cardTableOrigin(0,1),anchor=center+BaccaratPresentation::seats[CW::npcBaccaratChair];
    const auto approach=anchor+glm::normalize(anchor-center)*.59f;
    if(!extra.enableGame({approach,anchor,center,
        [bac](auto who){return bac->canClaimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair);},
        [&,bac,approach](auto who,glm::vec3 feet){return clear(feet)&&glm::distance(feet,approach)<=.01f&&bac->claimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair,nowMs,true);},
        [bac](auto who){return bac->baccaratPatronBusy({who.id,who.generation});},
        [bac](auto who){return bac->standBaccaratPatron({who.id,who.generation});},W::baccaratSeatTable,2,
        [bac](auto who){return bac->suspendSharedBaccaratPatron({who.id,who.generation});},{}}))return fail(__LINE__);
    for(unsigned tick=0;tick<2500&&!bac->seatedBaccaratPatron();++tick)extra.tick(.1f);
    const auto selected=bac->seatedBaccaratPatron();if(!selected||!NpcPopulation::roamingId(selected->id)||!selected->generation||
        router.npcWallets().balance({selected->id,static_cast<std::uint32_t>(selected->generation)})!=1000||!router.npcWallets().active({selected->id,static_cast<std::uint32_t>(selected->generation)}))return fail(__LINE__);
    const auto selectedId=M::Identity::npc(selected->id,static_cast<std::uint32_t>(selected->generation));
    const auto publishExtra=[&]{cardsHost.update();if(!sendBacOwner())return false;
        for(unsigned p=1;p<capacity;++p){for(const auto& life:extra.states())if(!host.sendMixedState(p,W::encodeLife(life)))return false;
        for(auto frame:extra.all())if(!host.sendMixedState(p,W::encodeRoamer(frame)))return false;}
        return true;};
    if(!publishExtra()||!cardPump([&]{for(unsigned p=1;p<capacity;++p){const auto& all=guests[p].population.all();auto i=all.find(selected->id);
        if(i==all.end()||i->second.table!=W::baccaratSeatTable||!guests[p].population.seatedOwner(selectedId))return false;}return true;}))return fail(__LINE__);
    if(!cardsHost.request(key,CW::Action::Claim,0)||!cardPump([&]{return cardsHost.seat(0)&&cardsHost.view(key)&&CW::chairFor(*cardsHost.view(key),0);})||
        !cardsHost.request(key,CW::Action::Bet,0,20)||!cardPump([&]{return router.npcWallets().balance({selected->id,static_cast<std::uint32_t>(selected->generation)})==980;}))return fail(__LINE__);
        extra.tick(.1f);if(!bac->baccaratPatronBusy(*selected)||!bac->seatedBaccaratPatron())return fail(__LINE__);
    const auto leased=router.npcWallets().active({selected->id,static_cast<std::uint32_t>(selected->generation)});
    if(!leased||extra.health({OnlineNpcLife::address(selectedId),extra.nextHealthRevision(selectedId),0.f})!=ActorHealth::Result::Died||
       router.npcWallets().active(leased->actor)!=leased||router.npcWallets().balance(leased->actor)!=980||
       bac->seatedBaccaratPatron()||!publishExtra()||
       !cardPump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].population.all().contains(selectedId.id)||guests[p].population.seatedOwner(selectedId))return false;return true;}))return fail(__LINE__);
    if(!extra.disableGame(W::baccaratSeatTable))return fail(__LINE__);
    for(unsigned i=0;i<220;++i)extra.tick(.1f);
    if(router.npcWallets().active(leased->actor)!=leased||extra.nextHealthRevision(selectedId)==0)return fail(__LINE__);
    nowMs+=Baccarat::Rules{}.bettingMs+1;
    if(!cardPump([&]{return cardsHost.view(key)->phase==CW::Phase::Resolved&&!bac->baccaratPatronBusy(*selected);}))return fail(__LINE__);
    int payout=0;for(auto n:bac->baccaratPatronReturns(*selected))payout+=int(n);
    if(router.npcWallets().balance(leased->actor)!=980+payout||router.npcWallets().balance({101,3})!=oldPaid)return fail(__LINE__);
    const auto nextBac=M::Identity::npc(selectedId.id,selectedId.generation+1);
    for(unsigned i=0;i<30&&extra.nextHealthRevision(nextBac)==0;++i)extra.tick(.1f);
    if(router.npcWallets().active(leased->actor)||router.npcWallets().adjust(*leased,1)||
       router.npcWallets().balance({nextBac.id,nextBac.generation})!=980+payout||
       extra.health({OnlineNpcLife::address(selectedId),99,0.f})!=ActorHealth::Result::Rejected||!publishExtra()||
       !cardPump([&]{for(unsigned p=1;p<capacity;++p){const auto& all=guests[p].population.all();auto i=all.find(nextBac.id);if(i==all.end()||i->second.npc!=nextBac)return false;}return true;}))return fail(__LINE__);
    std::cout<<"Extra active Baccarat lifecycle PASS: immediate corpse and seat release, committed stake retained, exact paid wallet/new generation, stale lease rejected.\n";
    // Next registered extra patron participates in actual Poker2 after the
    // primary 101 has released it. One real NPC seat, no human impersonation.
    if(!cardsHost.request(key,CW::Action::Leave)||!cardPump([&]{return !cardsHost.seat(0);})||
        !host.requestSeat(1,0)||!pump([&]{return host.seatTagFor(0)==TableSeatWire::tag(1,0);}))return fail(__LINE__);
    const auto pokerAnchor=layouts[1].seat(2).anchor;
    const auto pokerApproach=pokerAnchor+glm::normalize(pokerAnchor-layouts[1].origin)*.59f;
    if(!extra.enableGame({pokerApproach,pokerAnchor,layouts[1].origin,
        [&](auto who){return router.permitsMixedNpcSeat(M::Identity::npc(who.id,who.generation),2);},
        [&](auto who,glm::vec3 feet){return clear(feet)&&glm::distance(feet,pokerApproach)<=.01f&&router.claimMixedNpc(M::Identity::npc(who.id,who.generation),2,feet);},
        [&](auto){return router.active(1);},
        [&](auto who){return router.standMixedNpc(M::Identity::npc(who.id,who.generation));},1,2,
        [&](auto who){return router.mixedAuthority()->suspendRegisteredNpc(M::Identity::npc(who.id,who.generation));},
        [&](auto prior,auto next){return router.mixedAuthority()->resumeRegisteredNpc(M::Identity::npc(prior.id,prior.generation),M::Identity::npc(next.id,next.generation));}}))return fail(__LINE__);
    M::Identity pokerNpc{};
    for(unsigned tick=0;tick<3000&&!pokerNpc;++tick){extra.tick(.1f);if(auto id=extra.gameActor())for(const auto& life:extra.states())if(life.who.id==*id&&router.mixedNpcStool(life.who)==2)pokerNpc=life.who;}
    if(!pokerNpc||!NpcPopulation::roamingId(pokerNpc.id)||router.mixedNpcStool(newLife.who)>=0||!router.npcWallets().active({pokerNpc.id,pokerNpc.generation}))return fail(__LINE__);
    const auto publishPokerExtra=[&]{for(unsigned p=1;p<capacity;++p){auto v=router.mixedView(p);if(!v||!host.sendMixedState(p,W::encodeView(*v)))return false;
        for(const auto& life:extra.states())if(!host.sendMixedState(p,W::encodeLife(life)))return false;
        for(const auto& f:extra.all())if(!host.sendMixedState(p,W::encodeRoamer(f)))return false;}return true;};
    if(!publishPokerExtra()||!pump([&]{for(unsigned p=1;p<capacity;++p){const auto& all=guests[p].population.all();auto i=all.find(pokerNpc.id);
        if(i==all.end()||i->second.table!=1||!guests[p].population.pokerOwner(pokerNpc))return false;}return true;}))return fail(__LINE__);
    const int pokerTotal=router.cashierState(0)->chips+*router.npcWallets().balance({pokerNpc.id,pokerNpc.generation});
    now+=std::chrono::seconds(60);router.updateAutoStart(now,9364,{false,false,true,true});now+=std::chrono::seconds(15);
    router.updateAutoStart(now,9364,{false,false,true,true});if(!router.active(1))return fail(__LINE__);
    const auto pokerLease=router.npcWallets().active({pokerNpc.id,pokerNpc.generation});
    if(!pokerLease||extra.health({OnlineNpcLife::address(pokerNpc),extra.nextHealthRevision(pokerNpc),0.f})!=ActorHealth::Result::Died||
       router.npcWallets().active(pokerLease->actor)!=pokerLease||router.mixedNpcStool(pokerNpc)>=0||
       router.mixedAuthority()->npcLive(pokerNpc)||!publishPokerExtra()||
       !pump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].population.all().contains(pokerNpc.id)||guests[p].population.pokerOwner(pokerNpc))return false;return true;}))return fail(__LINE__);
    if(!extra.disableGame(1))return fail(__LINE__);
    for(unsigned tick=0;tick<220;++tick)extra.tick(.1f);
    if(router.npcWallets().active(pokerLease->actor)!=pokerLease||extra.nextHealthRevision(pokerNpc)==0)return fail(__LINE__);
    for(unsigned turn=0;turn<80&&router.active(1);++turn){const auto v=router.mixedView(0);if(!v||v->poker.actor<0)return fail(__LINE__);
        const auto who=v->handParticipants[v->poker.actor];if(who.kind!=M::Kind::Human||who.id!=0||
           !router.submit(0,{v->poker.revision,v->poker.toCall?Action::Call:Action::Check,0},1))return fail(__LINE__);
        now+=std::chrono::milliseconds(700);router.updateAutoStart(now,9364,{true,true,true,true});
    }
    if(router.active(1)||router.cashierState(0)->chips+*router.npcWallets().balance(pokerLease->actor)!=pokerTotal||
       router.npcWallets().balance({101,3})!=oldPaid)return fail(__LINE__);
    const auto paidPoker=router.npcWallets().balance(pokerLease->actor);
    router.markResultPublished(1,router.mixedView(0)->poker.handId);
    const auto nextPoker=M::Identity::npc(pokerNpc.id,pokerNpc.generation+1);
    for(unsigned i=0;i<30&&extra.nextHealthRevision(nextPoker)==0;++i)extra.tick(.1f);
    if(router.npcWallets().adjust(*pokerLease,1)||router.npcWallets().balance({nextPoker.id,nextPoker.generation})!=paidPoker||
       !router.mixedAuthority()->npcLive(nextPoker)||extra.health({OnlineNpcLife::address(pokerNpc),99,0.f})!=ActorHealth::Result::Rejected||!publishPokerExtra()||
       !pump([&]{for(unsigned p=1;p<capacity;++p){const auto& all=guests[p].population.all();auto i=all.find(nextPoker.id);if(i==all.end()||i->second.npc!=nextPoker)return false;}return true;}))return fail(__LINE__);
    std::cout<<"Extra active Poker lifecycle PASS: immediate corpse and safe hand fold, exact old lease retained until published settlement, same-ID generation advance and stale lease rejected.\n";
    // Both genuine venue authorities can now hold different extra patrons at
    // once, with actual human company and independently committed wallets.
    nowMs+=Baccarat::Rules{}.resultMs+15000;cardsHost.update();
    if(!cardPump([&]{const auto& h=cardsHost.view(key);const auto& g=cardsGuest.view(key);return h&&g&&h->round==g->round;}))return fail(__LINE__);
    if(!cardsGuest.request(key,CW::Action::Claim,0)||!cardPump([&]{return cardsHost.seat(1)&&CW::chairFor(*cardsGuest.view(key),1);}))return fail(__LINE__);
    if(!extra.enableGame({approach,anchor,center,
        [bac](auto who){return bac->registeredBaccaratBalance({who.id,who.generation}).value_or(0)>=20&&bac->canClaimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair);},
        [&,bac,approach](auto who,glm::vec3 feet){return clear(feet)&&glm::distance(feet,approach)<=.01f&&bac->claimRegisteredBaccarat({who.id,who.generation},CW::npcBaccaratChair,nowMs,true);},
        [bac](auto who){return bac->baccaratPatronBusy({who.id,who.generation});},[bac](auto who){return bac->standBaccaratPatron({who.id,who.generation});},W::baccaratSeatTable,2,{},{},[&]{return cardsHost.seat(1).has_value();}})||
       !extra.enableGame({pokerApproach,pokerAnchor,layouts[1].origin,
        [&](auto who){return router.npcWallets().balance(who).value_or(0)>=20&&router.permitsMixedNpcSeat(M::Identity::npc(who.id,who.generation),2);},
        [&](auto who,glm::vec3 feet){return clear(feet)&&glm::distance(feet,pokerApproach)<=.01f&&router.claimMixedNpc(M::Identity::npc(who.id,who.generation),2,feet);},
        [&](auto){return router.active(1);},[&](auto who){return router.standMixedNpc(M::Identity::npc(who.id,who.generation));},1,2,{},{},[&]{return router.mixedHumanPresent();}}))return fail(__LINE__);
    M::Identity concurrentPoker{},concurrentBaccarat{};
    for(unsigned tick=0;tick<3000&&(!concurrentPoker||!concurrentBaccarat);++tick){extra.tick(.1f);concurrentPoker={};concurrentBaccarat={};for(const auto& f:extra.all()){if(f.table==1)concurrentPoker=f.npc;if(f.table==W::baccaratSeatTable)concurrentBaccarat=f.npc;}}
    if(!concurrentPoker||!concurrentBaccarat||concurrentPoker==concurrentBaccarat||router.mixedNpcStool(concurrentPoker)!=2||!bac->seatedBaccaratPatron())return fail(__LINE__);
    const auto pc=router.npcWallets().active({concurrentPoker.id,concurrentPoker.generation}),bc=router.npcWallets().active({concurrentBaccarat.id,concurrentBaccarat.generation});
    if(!pc||!bc||pc->venue!=NpcWallet::Venue::Poker2||bc->venue!=NpcWallet::Venue::Baccarat2||!publishExtra()||!publishPokerExtra()||!pump([&]{for(unsigned p=1;p<capacity;++p){const auto& all=guests[p].population.all();if(!all.contains(concurrentPoker.id)||!all.contains(concurrentBaccarat.id)||!guests[p].population.pokerOwner(concurrentPoker)||!guests[p].population.seatedOwner(concurrentBaccarat))return false;}return true;}))return fail(__LINE__);
    now+=std::chrono::seconds(60);router.updateAutoStart(now,1234,{false,false,true,true});now+=std::chrono::seconds(15);router.updateAutoStart(now,1234,{false,false,true,true});
    if(!router.active(1)||!cardsGuest.request(key,CW::Action::Bet,0,20)||!cardPump([&]{return bac->baccaratPatronBusy({concurrentBaccarat.id,concurrentBaccarat.generation});}))return fail(__LINE__);
    extra.tick(.1f);if(!router.active(1)||!bac->baccaratPatronBusy({concurrentBaccarat.id,concurrentBaccarat.generation})||!router.npcWallets().owns(*pc)||!router.npcWallets().owns(*bc))return fail(__LINE__);
    std::cout<<"Concurrent extra venue Steam PASS: two distinct host-routed patrons simultaneously seated/active in Poker2 and Baccarat2, independent authoritative leases, all three guests saw both.\n";
    return true;
#else
    // Live migration acceptance requires the matching CAL-128 cache.
    return fail(__LINE__);
#endif
}
}
