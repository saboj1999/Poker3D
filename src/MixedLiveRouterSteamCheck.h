#pragma once
#include "PokerSteam.h"
#include "RoomPokerTables.h"
#include "CasinoTableSteamRoom.h"

namespace Poker3D::Net {
// Verified opt-in room path: real human seat/action messages and shared
// RoomPokerTables, one NPF4 view/pose table while the other remains P3D.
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
    struct Guest {
        std::unique_ptr<SteamRoom> room;
        std::optional<Phase2::Snapshot> ordinary;
        std::optional<M::View> mixed;
        std::optional<CashierWire::State> wallet;
        W::PoseReplica pose;
        bool npcAuthorized{};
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
            auto& g=guests[p];M::View view;W::PoseFrame frame;
            if(W::decodeView(packet,view)){
                g.mixed=view;
                if(!g.npcAuthorized&&std::find(view.participants.begin(),view.participants.end(),patron)!=view.participants.end())
                    g.npcAuthorized=g.pose.authorize(patron);
            } else if(W::decodePoseFrame(packet,frame)){
                g.pose.observe(frame,layouts,[&](M::Identity identity,unsigned t,unsigned stool){
                    if(t!=1||!g.mixed)return false;
                    for(unsigned i=0;i<4;++i)if(g.mixed->participants[i]==identity&&g.mixed->physicalStools[i]==int(stool))return true;
                    return false;
                });
            }
        });
    }
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(guests[p].room->slot()!=p)return false;return true;}))return fail(__LINE__);
    for(unsigned p=1;p<capacity;++p)guests[p].room->checkpointGuestPose(feet[p]);
    if(!pump([&]{for(unsigned p=1;p<capacity;++p)if(!host.poses()[p].active)return false;return true;}))return fail(__LINE__);
    // Ordinary authenticated P3D seat requests in both tables under NPF4 room gate.
    if(!host.requestSeat(1,0)||!guests[1].room->requestSeat(1,1)||
       !guests[2].room->requestSeat(0,0)||!guests[3].room->requestSeat(0,1))return fail(__LINE__);
    if(!pump([&]{return host.seatTagFor(0)==TableSeatWire::tag(1,0)&&host.seatTagFor(1)==TableSeatWire::tag(1,1)&&
        host.seatTagFor(2)==TableSeatWire::tag(0,0)&&host.seatTagFor(3)==TableSeatWire::tag(0,1)&&
        guests[1].room->seatTagFor(1)==TableSeatWire::tag(1,1);}))return fail(__LINE__);
    const auto zero=Room::Clock::time_point{};
    router.updateAutoStart(zero,4831);
    if(!router.updateAutoStart(zero+std::chrono::seconds(15),4831)||!router.active(0)||!router.active(1))return fail(__LINE__);
    std::uint32_t seq=0;
    const auto publish=[&]{
        ++seq;
        const auto pt=layouts[1].seat(2).anchor;
        Pose p{pt.x,pt.y,pt.z,0,1,seatedPoseMotion,true,{},{},0,PoseScene::Interior};
        const W::PoseFrame frame{patron,seq,p,1,2};
        for(unsigned peer=1;peer<capacity;++peer){
            const auto ordinary=router.snapshot(peer,0);const auto mixed=router.mixedView(peer);
            if(!mixed||!host.sendTableState(peer,TableSeatWire::encodeSnapshot(0,ordinary))||
               !host.sendMixedState(peer,W::encodeView(*mixed))||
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
    if(!publish()||!guests[1].mixed->poker.ownHole[0].rank||guests[1].mixed->poker.recipient==1||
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
    std::cout<<"Mixed live room router Steam PASS: both actual seat/action routes, human-only Poker 1, mixed Poker 2, "
             <<humans<<" human turns, "<<seq<<" simultaneous view/wallet/NPC pose waves, private hands, away/reseat, exact shared ledger.\n";
    // Same admitted sockets and ledger, actual CasinoRoom::SteamBinding,
    // ordinary card messages plus the NPF4-only independent seat marker.
    namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
    // Release the physical poker stools before claiming another game, just
    // as the actual app requires. Shared ledger rejects debits while held.
    if(!host.releaseSeat()||!guests[1].room->releaseSeat()||
       !pump([&]{return host.seatTagFor(0)==TableSeatWire::noSeat&&host.seatTagFor(1)==TableSeatWire::noSeat;}))return fail(__LINE__);
    CR::Time nowMs=100;
    const auto permit=[&](unsigned p,CW::Key,unsigned chair){return chair<4&&host.seatTagFor(p)==TableSeatWire::noSeat;};
    const auto scene=[](unsigned){return true;};
    const auto clock=[&]{return nowMs;};
    CR::SteamBinding cardsHost(host,router,permit,scene,sync,clock);
    CR::SteamBinding cardsGuest(*guests[1].room,router,permit,scene,sync,clock);
    CR::SteamBinding cardsLate(*guests[3].room,router,permit,scene,sync,clock);
    if(!cardsHost.enableBaccaratPatron()||cardsGuest.enableBaccaratPatron())return fail(__LINE__);
    constexpr auto key=CW::npcBaccaratKey;
    const auto ready=[&](const CR::SteamBinding& b){const auto& x=b.view(key);return x&&CW::hasBaccaratPatron(*x);};
    const auto cardPump=[&](auto pred){return pump([&]{cardsHost.update();return pred();});};
    if(!cardPump([&]{return ready(cardsHost)&&ready(cardsGuest)&&ready(cardsLate);}))return fail(__LINE__);
    if(CW::hasBaccaratPatron(*cardsGuest.view(CR::baccaratKey)))return fail(__LINE__);
    if(cardsHost.request(key,CW::Action::Claim,CW::npcBaccaratChair))return fail(__LINE__);
    if(!cardsHost.request(key,CW::Action::Claim,0)||!cardsGuest.request(key,CW::Action::Claim,1))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.seat(1)&&CW::chairFor(*cardsGuest.view(key),1);}))return fail(__LINE__);
    const auto beforeHost=router.cashierState(0)->chips,beforeGuest=router.cashierState(1)->chips;
    if(!cardsHost.request(key,CW::Action::Bet,0,20)||!cardsGuest.request(key,CW::Action::Bet,1,20))return fail(__LINE__);
    if(!cardPump([&]{return cardsHost.baccaratPatronBalance()==980&&cardsGuest.view(key)->ownStakes[1]==20;}))return fail(__LINE__);
    if(router.cashierState(0)->chips!=beforeHost-20||router.cashierState(1)->chips!=beforeGuest-20||
       cardsHost.baccaratPatronStakes()[Baccarat::idx(Baccarat::Choice::Banker)]!=20||
       cardsLate.view(key)->ownStakes[0]||cardsLate.view(key)->ownStakes[1])return fail(__LINE__);
    if(!cardsGuest.request(key,CW::Action::Leave))return fail(__LINE__);
    if(!cardPump([&]{return !cardsHost.seat(1)&&!CW::chairFor(*cardsGuest.view(key),1);}))return fail(__LINE__);
    nowMs+=Baccarat::Rules{}.bettingMs;
    if(!cardPump([&]{return cardsGuest.view(key)->phase==CW::Phase::Resolved&&cardsLate.view(key)->phase==CW::Phase::Resolved;}))return fail(__LINE__);
    const auto& resolved=*cardsGuest.view(key);
    if(resolved.baccarat!=cardsLate.view(key)->baccarat||!CW::hasBaccaratPatron(resolved))return fail(__LINE__);
    const auto expected=resolved.ownReturns[1];
    if(router.cashierState(1)->chips!=beforeGuest-20+int(expected)||
       cardsHost.baccaratPatronBalance()!=980+int(expected)||
       router.cashierState(0)->chips!=beforeHost-20+int(cardsHost.view(key)->ownReturns[0]))return fail(__LINE__);
    const auto paid=cardsHost.baccaratPatronBalance();
    cardsHost.update();
    if(cardsHost.baccaratPatronBalance()!=paid||router.cashierState(1)->chips!=beforeGuest-20+int(expected))return fail(__LINE__);
    std::cout<<"Mixed Baccarat Steam PASS: real card router, independently reserved patron stool, host/guest wagers, spectator view without private bets, shared shoe, away human payout and separate patron ledger, exactly-once credit.\n";
    return true;
}
}
