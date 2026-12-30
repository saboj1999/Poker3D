#pragma once
#include "PokerSteam.h"
#include "MixedPokerAuthority.h"
#include "MixedPokerWire.h"

namespace Poker3D::Net {
// A developer-only in-process Steam socket fixture. No listen endpoint,
// physical room, input window, invitation or external account communication.
inline bool SteamRoom::mixedLoopbackTest(){
    namespace M=MixedPoker;namespace W=MixedPoker::Wire;
    const auto failed=[](int line){std::cerr<<"Mixed NPC Steam fixture failed at line "<<line<<std::endl;return false;};
    constexpr auto reliable=k_nSteamNetworkingSend_ReliableNoNagle;
    constexpr PokerTableLayout layout{0,{0,0,0}};
    const std::array<PokerTableLayout,1> layouts{layout};
    const auto npc=M::Identity::npc(101,1);
    SteamRoom host;host.hosting=true;host.localSlot=0;host.mixedProtocol_=host.mixedExperimentOnly_=true;host.mixedGeneration_[0]=1;
    host.sockets=SteamNetworkingSockets();
    if(!host.sockets)return failed(__LINE__);
    host.group=host.sockets->CreatePollGroup();
    if(!host.group)return failed(__LINE__);
    struct Guest {
        std::unique_ptr<SteamRoom> room;
        std::unique_ptr<W::ViewReplica> view;
        std::unique_ptr<W::WalletReplica> wallet;
        W::PoseReplica pose;
        bool npcAuthorized{};
        std::uint32_t sequence{},generation{};
        unsigned viewCount{},walletCount{},poseCount{};
    };
    std::array<Guest,capacity> guests;
    Phase2::RoomBankroll bankroll;
    for(unsigned p=0;p<capacity;++p)bankroll.resetPeer(p,1000);
    M::Authority authority(bankroll,layout);
    if(!authority.connectHuman(0,1)||!authority.enrollNpc(npc,1000))return failed(__LINE__);
    const auto footPose=[](glm::vec3 feet){
        Pose p{feet.x,feet.y,feet.z,0,0,0,true};p.scene=PoseScene::Interior;return p;
    };
    host.setPoseAdmission([](unsigned,Pose,Pose p){return p.scene==PoseScene::Interior&&valid(p);});
    host.room[0]=footPose(layout.seat(0).anchor);
    const auto pumpUntil=[&](const auto& predicate){
        for(unsigned n=0;n<100;++n){
            host.tick(.05f,footPose(layout.seat(0).anchor));
            for(unsigned p=1;p<capacity;++p)if(guests[p].room)guests[p].room->pump();
            if(predicate())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
        return failed(__LINE__);
    };
    const auto pair=[&](unsigned peer,std::string handshake)->bool {
        HSteamNetConnection guest{};
        if(peer==0||peer>=capacity||host.peers[peer]||
           !host.sockets->CreateSocketPair(&host.peers[peer],&guest,false,nullptr,nullptr)||
           !host.sockets->SetConnectionPollGroup(host.peers[peer],host.group))return failed(__LINE__);
        auto client=std::unique_ptr<SteamRoom>(new SteamRoom);
        client->sockets=host.sockets;client->upstream=guest;client->mixedProtocol_=client->mixedExperimentOnly_=true;
        client->joinDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        if(!client->send(guest,handshake,reliable))return failed(__LINE__);
        guests[peer]={};guests[peer].room=std::move(client);
        return true;
    };
    // Explicit reciprocal feature gate. Old human-only peers and the earlier
    // prototype version are rejected before a slot becomes authenticated.
    if(!pair(3,hello())||!pumpUntil([&]{return host.peers[3]==0;})||host.peerReady(3))return failed(__LINE__);
    guests[3]={};
    if(!pair(3,"NPF1H"+std::string(1,roomFeatureBits(slotFeatureEnabled(),arcadeFeatureEnabled())))||
       !pumpUntil([&]{return host.peers[3]==0;})||host.peerReady(3))return failed(__LINE__);
    guests[3]={};
    if(!pair(3,"NPF2H"+std::string(1,roomFeatureBits(slotFeatureEnabled(),arcadeFeatureEnabled())))||
       !pumpUntil([&]{return host.peers[3]==0;})||host.peerReady(3))return failed(__LINE__);
    guests[3]={};
    for(const auto* previous:{"NPF3H","NPF4H","NPF5H","NPF6H","NPF7H","NPF8H","NPF9H","NPFAH","NPFBH","NPFCH","NPFDH","NPFEH","NPFFH","NPFGH"}){
        if(!pair(3,std::string(previous)+std::string(1,roomFeatureBits(slotFeatureEnabled(),arcadeFeatureEnabled())))||
           !pumpUntil([&]{return host.peers[3]==0;})||host.peerReady(3))return failed(__LINE__);
        guests[3]={};
    }
    if(!pair(3,W::hello(!slotFeatureEnabled()))||
       !pumpUntil([&]{return host.peers[3]==0;})||host.peerReady(3))return failed(__LINE__);
    guests[3]={};
    const auto connect=[&](unsigned peer)->bool{
        if(!pair(peer,W::hello())||!pumpUntil([&]{return host.peerReady(peer)&&guests[peer].room->slot()==peer;}))return failed(__LINE__);
        auto& g=guests[peer];g.generation=host.mixedGeneration(peer);
        if(!g.generation||g.room->mixedGeneration(peer)!=g.generation||
           !authority.connectHuman(peer,g.generation))return failed(__LINE__);
        const auto who=M::Identity::human(peer,g.generation);
        g.view=std::make_unique<W::ViewReplica>(who);g.wallet=std::make_unique<W::WalletReplica>(who);
        g.room->setMixedHandlers({},[&,peer](std::string_view bytes){
            auto& remote=guests[peer];
            M::View view;W::WalletFrame wallet;W::PoseFrame pose;
            if(W::decodeView(bytes,view)&&remote.view->observe(view)){
                ++remote.viewCount;
                if(!remote.npcAuthorized&&std::find(view.participants.begin(),view.participants.end(),npc)!=view.participants.end())
                    remote.npcAuthorized=remote.pose.authorize(npc);
            } else if(W::decodeWallet(bytes,wallet)&&remote.wallet->observe(wallet))++remote.walletCount;
            else if(W::decodePoseFrame(bytes,pose)&&remote.pose.observe(pose,layouts,
                [&](M::Identity who,unsigned t,unsigned stool){
                    if(t!=0||!remote.view->view())return false;
                    const auto& latest=*remote.view->view();
                    for(unsigned i=0;i<latest.participants.size();++i)
                        if(latest.participants[i]==who&&latest.physicalStools[i]==int(stool))return true;
                    return false;
                }))++remote.poseCount;
        });
        return true;
    };
    if(!connect(1)||!connect(2))return failed(__LINE__);
    unsigned dispatched=0,accepted=0;
    host.setMixedHandlers([&](unsigned peer,std::uint32_t generation,const W::Intent& i){
        ++dispatched;bool ok=false;
        switch(i.kind){
            case W::IntentKind::Claim:{
                const auto p=host.poses()[peer];
                ok=p.active&&p.scene==PoseScene::Interior&&layout.acceptsClaim(i.stool,{p.x,p.y,p.z})&&
                   authority.claimHuman(peer,generation,int(i.stool));break;
            }
            case W::IntentKind::Stand:ok=authority.standHuman(peer,generation);break;
            case W::IntentKind::Action:ok=authority.submitHuman(peer,generation,i.action);break;
            case W::IntentKind::QueueLeave:ok=authority.queueHumanLeave(peer,generation,true);break;
            case W::IntentKind::CancelLeave:ok=authority.queueHumanLeave(peer,generation,false);break;
        }
        if(ok)++accepted;
    },{});
    const auto moveTo=[&](unsigned peer,glm::vec3 feet){
        guests[peer].room->checkpointGuestPose(footPose(feet));
        return pumpUntil([&]{const auto p=host.poses()[peer];return p.active&&p.scene==PoseScene::Interior&&
            glm::distance(feet,glm::vec3(p.x,p.y,p.z))<.001f;});
    };
    auto intent=[&](unsigned peer,W::IntentKind kind,unsigned stool=4,Phase2::ActionRequest action={}){
        auto& g=guests[peer];return W::Intent{g.generation,++g.sequence,kind,stool,action};
    };
    const auto transmit=[&](unsigned peer,const W::Intent& i,bool expect){
        const auto before=dispatched,prior=accepted;
        if(!guests[peer].room->sendMixedIntent(i)||!pumpUntil([&]{return dispatched>before;}))return failed(__LINE__);
        return dispatched==before+1&&accepted==prior+(expect?1u:0u);
    };
    const auto raw=[&](unsigned peer,const std::string& bytes){
        const auto before=dispatched;auto& g=*guests[peer].room;
        if(!g.send(g.upstream,bytes,reliable))return failed(__LINE__);
        // Follow with a valid fresh fence intent, guaranteed reliable order;
        // exactly that one may enter the authority callback, not the raw packet.
        auto fence=intent(peer,W::IntentKind::Action,4,{1,Action::Check,0});
        return transmit(peer,fence,false)&&dispatched==before+1;
    };
    if(!authority.claimHuman(0,1,0))return failed(__LINE__);
    if(!moveTo(1,{15,0,15})||!transmit(1,intent(1,W::IntentKind::Claim,1),false))return failed(__LINE__);

    if(!moveTo(1,layout.seat(1).anchor))return failed(__LINE__);
    const auto firstClaim=intent(1,W::IntentKind::Claim,1);
    if(!transmit(1,firstClaim,true)||!raw(1,W::encodeIntent(firstClaim)))return failed(__LINE__);
    if(!authority.claimNpc(npc,2,layout.seat(2).anchor)||!moveTo(2,layout.seat(2).anchor)||!transmit(2,intent(2,W::IntentKind::Claim,2),false))return failed(__LINE__);
    if(!moveTo(2,layout.seat(3).anchor)||!transmit(2,intent(2,W::IntentKind::Claim,3),true))return failed(__LINE__);
    // Guest cannot publish a forged host state or mutate the legacy seat map.
    if(!raw(1,W::encodeView(*authority.snapshotHuman(1,guests[1].generation)))||
       !raw(1,TableSeatWire::encodeRequest(0))||host.seats()!=standingSeats)return failed(__LINE__);
    unsigned publication=0;
    auto publish=[&](){
        ++publication;std::array<unsigned,capacity> poseCounts{},walletCounts{};
        const auto at=layout.seat(2).anchor;
        W::PoseFrame frame{npc,publication,footPose(at),0,2};frame.pose.motion=seatedPoseMotion;frame.pose.phase=1;
        const auto poseWire=W::encodePoseFrame(frame);
        for(unsigned p=1;p<capacity;++p)if(host.peerReady(p)){
            auto& g=guests[p];const auto view=authority.snapshotHuman(p,g.generation);
            if(!view)return failed(__LINE__);
            const W::WalletFrame wallet{M::Identity::human(p,g.generation),publication,
                CashierWire::State{p,bankroll.cashier.cash(p),bankroll.chips[p],bankroll.receipts[p]}};
            poseCounts[p]=g.poseCount;walletCounts[p]=g.walletCount;
            if(!host.sendMixedState(p,W::encodeView(*view))||
               !host.sendMixedState(p,W::encodeWallet(wallet))||
               !host.sendMixedState(p,poseWire))return failed(__LINE__);
        }
        return pumpUntil([&]{
            for(unsigned p=1;p<capacity;++p)if(host.peerReady(p)){
                const auto& g=guests[p];const auto expected=authority.snapshotHuman(p,g.generation);
                if(!g.view->view()||!expected||g.view->view()->poker.revision!=expected->poker.revision||
                   g.view->view()->poker.ownHole!=expected->poker.ownHole||
                   g.view->view()->physicalStools!=expected->physicalStools||
                   g.walletCount!=walletCounts[p]+1||g.wallet->frame()->state.chips!=bankroll.chips[p]||
                   g.poseCount!=poseCounts[p]+1||!g.pose.frame()||g.pose.frame()->npc!=npc)return false;
            }
            return true;
        });
    };
    if(!authority.begin(4831)||!publish())return failed(__LINE__);
    const auto first=guests[1].view->view()->poker.ownHole;
    if(!first[0].rank||guests[2].view->view()->poker.ownHole==first||
       guests[2].view->view()->poker.recipient!=3||guests[2].view->view()->participants[2]!=npc)return failed(__LINE__);
    if(host.sendMixedState(2,W::encodeView(*authority.snapshotHuman(1,guests[1].generation))))return failed(__LINE__);
    // Host reliable replay: same revision/view, wallet sequence and NPC
    // pose sequence must be ignored by the actual guest replica.
    const auto beforeReplay=guests[1].viewCount;
    if(!host.sendMixedState(1,W::encodeView(*guests[1].view->view()))||
       !host.sendMixedState(1,W::encodeWallet(*guests[1].wallet->frame()))||
       !host.sendMixedState(1,W::encodePoseFrame(*guests[1].pose.frame()))||
       !publish()||guests[1].viewCount!=beforeReplay)return failed(__LINE__);
    // Late authenticated spectator receives complete current board + pose +
    // own wallet, no dealt cards, and cannot occupy the NPC's stool.
    if(!connect(3)||!publish()||guests[3].view->view()->poker.recipient!=-1||
       guests[3].view->view()->poker.ownHole[0].rank)return failed(__LINE__);
    if(!moveTo(3,layout.seat(2).anchor)||!transmit(3,intent(3,W::IntentKind::Claim,2),false))return failed(__LINE__);
    if(!transmit(1,intent(1,W::IntentKind::Stand),true)||!publish()||
       guests[1].view->view()->physicalStools[1]!=-1||guests[1].view->view()->poker.ownHole[0].rank)return failed(__LINE__);
    if(!authority.applyExternalChips(1,guests[1].generation,bankroll.chips[1]+45)||!publish()||
       !moveTo(1,layout.seat(1).anchor)||!transmit(1,intent(1,W::IntentKind::Claim,1),true)||!publish()||
       guests[1].view->view()->poker.ownHole!=first)return failed(__LINE__);
    if(!transmit(1,intent(1,W::IntentKind::QueueLeave),true)||!publish()||!guests[1].view->view()->viewerLeaveQueued)return failed(__LINE__);

    unsigned turns=0,npcActions=0;
    while(authority.active()&&turns<40){
        const auto v=*authority.snapshotHuman(0,1);
        const auto who=v.handParticipants[v.poker.actor];
        const Phase2::ActionRequest action{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0};
        if(who.kind==M::Kind::Npc){
            if(!transmit(2,intent(2,W::IntentKind::Action,4,action),false)||!authority.tickNpc(99))return failed(__LINE__);
            ++npcActions;
        }else if(who.id==0){
            if(!authority.submitHuman(0,1,action))return failed(__LINE__);
        }else{
            const auto acceptedAction=intent(who.id,W::IntentKind::Action,4,action);
            if(!transmit(who.id,acceptedAction,true)||!raw(who.id,W::encodeIntent(acceptedAction))||
               !transmit(who.id,intent(who.id,W::IntentKind::Action,4,action),false))return failed(__LINE__);
        }
        ++turns;if(!publish())return failed(__LINE__);
        int sum=authority.npcBalance()+authority.completedGame().pot();for(auto chips:bankroll.chips)sum+=chips;
        if(sum!=5045)return failed(__LINE__);
    }
    if(authority.active()||npcActions==0||guests[1].view->view()->viewerLeaveQueued||
       guests[1].view->view()->physicalStools[1]!=-1)return failed(__LINE__);
    // Actual connection close then process its real Steam terminal info via
    // the same callback handler (socket pairs do not register P2P callback).
    const auto oldGen=guests[2].generation;
    const auto closed=host.peers[2];
    bool departed=false;
    host.setPeerDeparture([&](unsigned peer){if(peer==2)departed=authority.disconnectHuman(peer,oldGen);});
    guests[2].room.reset();
    if(!pumpUntil([&]{
        SteamNetConnectionInfo_t info{};
        if(!host.sockets->GetConnectionInfo(closed,&info))return false;
        if(info.m_eState!=k_ESteamNetworkingConnectionState_ClosedByPeer&&
           info.m_eState!=k_ESteamNetworkingConnectionState_ProblemDetectedLocally)return false;
        SteamNetConnectionStatusChangedCallback_t event{};event.m_hConn=closed;event.m_info=info;
        host.onChanged(event);return true;
    })||!departed||host.peerReady(2))return failed(__LINE__);
    if(!connect(2)||guests[2].generation<=oldGen||!publish()||
       guests[2].view->view()->poker.ownHole[0].rank)return failed(__LINE__);
    W::Intent stale{oldGen,999,W::IntentKind::Claim,3,{}};
    if(!raw(2,W::encodeIntent(stale))||!moveTo(2,layout.seat(3).anchor)||
       !transmit(2,intent(2,W::IntentKind::Claim,3),true)||!publish())return failed(__LINE__);
    const auto late=*guests[2].view->view();
    if(late.participants[3]!=M::Identity::human(2,guests[2].generation)||
       late.handParticipants[3]!=M::Identity::human(2,oldGen)||late.poker.ownHole[0].rank)return failed(__LINE__);
    std::cout<<"Mixed NPC Steam PASS: old/mismatched hello rejected; real authenticated host + 3 socket guests incl late spectator; "
             <<turns<<" actions, "<<npcActions<<" NPC-only turns, "<<publication<<" wallet/pose/view broadcasts, duplicate/stale rejected, "
             <<"away/reseat, queued leave, conserved payout and real disconnect/rejoin generation.\n";
    return true;
}
}
