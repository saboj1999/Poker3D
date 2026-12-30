#pragma once
#include <memory>
#include "CatWire.h"
#include "GuestPoseStream.h"
#include "CasinoTableWire.h"
#include "BubbleRoomWire.h"
#include "SlotWire.h"
#include "SlotBonusWire.h"
#include "ChessWire.h"
#include "LobbyPolicy.h"
#include "MixedPokerWire.h"
#include "PokerWire.h"
#include "PokerPhase2.h"
#include "RouletteWire.h"
#include "TableSeatWire.h"
#include <steam/steam_api.h>
#include <steam/isteamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <functional>
#include <utility>
#include <stdexcept>
#include <thread>

namespace Poker3D::Net {
class SteamRoom {
public:
    SteamRoom(bool isHost, Slots invite, std::uint64_t host, bool nonblockingJoin=false,
              bool externalSteam=false,std::function<LobbyAdmission(std::uint64_t)> lobbyMember={},bool mixedRoom=false)
        : hosting(isHost), mixedProtocol_(mixedRoom), slots(invite), lobbyAdmission(std::move(lobbyMember)) {
        // Startup may throw; keep all partially created handles owned.
        try {
            if(!externalSteam) {
                if(!SteamAPI_Init()) throw std::runtime_error("Steam did not start. Open Steam, sign in, and check steam_appid.txt.");
                initialized=true;
            }
            sockets = SteamNetworkingSockets();
            if (!sockets || !SteamNetworkingUtils() || !SteamUser())
                throw std::runtime_error("Steam networking is unavailable.");
            if (SteamUtils()->GetAppID() != 480)
                throw std::runtime_error("This private build is for Spacewar App ID 480 only.");
            self=SteamUser()->GetSteamID().ConvertToUint64();
            if(!nonblockingJoin) std::cout << "Your SteamID64: " << self << '\n' << std::flush;
            for (auto id:slots.allowed)
                if (id && (id==self || !validId(id))) throw std::runtime_error("Enter your friends' SteamID64s, not your own.");
            if(!hosting && (host==self || !validId(host))) throw std::runtime_error("Join requires another Steam user's SteamID64.");
            SteamNetworkingUtils()->InitRelayNetworkAccess();
            active=this;
            SteamNetworkingConfigValue_t callback;
            callback.SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged,
                            reinterpret_cast<void*>(&SteamRoom::changed));
            if (hosting) {
                localSlot=0;if(mixedProtocol_)mixedGeneration_[0]=1;
                group=sockets->CreatePollGroup();
                if(!group) throw std::runtime_error("Could not initialize Steam poll group.");
                listener=sockets->CreateListenSocketP2P(virtualPort,1,&callback);
                if(!listener) throw std::runtime_error("Could not open the private Steam room.");
                std::cout << "Private Steam room listening (up to 3 invited guests).\n" << std::flush;
            } else {
                SteamNetworkingIdentity identity;
                identity.Clear();
                identity.SetSteamID64(host);
                upstream=sockets->ConnectP2P(identity,virtualPort,1,&callback);
                if(!upstream) throw std::runtime_error("Could not start the Steam connection.");
                joinDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
                if(!nonblockingJoin) {
                    while(connecting()) {
                        pump();
                        if(connecting()) std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    }
                    if(localSlot>=capacity) throw std::runtime_error(joinIssue());
                }
            }
        } catch(...) { close(); throw; }
    }
    ~SteamRoom() { close(); }
    SteamRoom(const SteamRoom&)=delete;
    SteamRoom& operator=(const SteamRoom&)=delete;
    unsigned slot() const { return localSlot; }
    const Room& poses() const { return room; }
    // Presentation-only accepted pose sequence. Host uses per-peer admission;
    // a guest can observe only freshness of authenticated host snapshots.
    std::optional<std::int64_t> mapPoseSequence(unsigned peer) const {
        if(disconnected || localSlot>=capacity || peer>=capacity || peer==localSlot || !room[peer].active)
            return {};
        if(hosting && !peerReady(peer)) return {};
        const auto seq=receivedSeq[hosting?peer:0];
        return seq>0 ? std::optional<std::int64_t>{seq} : std::nullopt;
    }

    bool lostHost() const { return disconnected; }
    const char* joinIssue() const { return failure; }
    bool connecting() const { return !hosting && !disconnected && localSlot>=capacity; }
    std::uint64_t ownSteamId() const { return self; }
    SeatMap seats() const { return TableSeatWire::primaryProjection(seatState.keys); }
    bool isHost() const { return hosting; }
    bool peerReady(unsigned slot) const {
        return hosting && slot<capacity && (slot==0 || ready[slot]);
    }
    std::uint64_t authenticatedPeer(unsigned peer) const {
        if(!peerReady(peer)) return 0;
        return peer==0 ? self : slots.allowed[peer-1];
    }
    // Isolated experimental table stream. Default Steam rooms never opt in.
    // A future live room binding must deliberately initialize this mode.
    using MixedGuestPayload=std::function<void(unsigned,std::uint32_t,const MixedPoker::Wire::Intent&)>;
    using MixedHostPayload=std::function<void(std::string_view)>;
    void setMixedHandlers(MixedGuestPayload guest,MixedHostPayload host){
        mixedGuestPayload_=std::move(guest);mixedHostPayload_=std::move(host);
    }
    using NpcLootPayload=std::function<void(unsigned,std::uint32_t,const OnlineNpcLife::LootIntent&)>;
    void setNpcLootHandler(NpcLootPayload handler){npcLootPayload_=std::move(handler);}
    bool sendNpcLoot(const MixedPoker::Wire::LootRequest& request){
        return mixedProtocol_&&!hosting&&request.generation==mixedLocalGeneration_&&sendTableIntent(MixedPoker::Wire::encodeLootRequest(request));
    }
    bool mixedEnabled()const{return mixedProtocol_;}
    std::uint32_t mixedGeneration(unsigned peer)const{
        if(!mixedProtocol_)return 0;
        if(hosting)return peerReady(peer)?mixedGeneration_[peer]:0;
        return peer==localSlot?mixedLocalGeneration_:0;
    }
    bool sendMixedIntent(const MixedPoker::Wire::Intent& i){
        return mixedProtocol_&&!hosting&&i.generation==mixedLocalGeneration_&&sendTableIntent(MixedPoker::Wire::encodeIntent(i));
    }
    bool sendMixedState(unsigned peer,const std::string& data){
        if(!mixedProtocol_||!peerReady(peer)||peer==0)return false;
        MixedPoker::View view;MixedPoker::Wire::WalletFrame wallet;MixedPoker::Wire::PoseFrame pose;MixedPoker::Wire::RosterFrame roster;MixedPoker::Wire::BaccaratSeatOwner bacOwner;OnlineNpcLife::PublicState life;OnlineNpcLife::LootOffer offer;
        const auto recipient=MixedPoker::Identity::human(peer,mixedGeneration_[peer]);
        if(MixedPoker::Wire::decodeView(data,view)) {
            if(view.viewer!=recipient)return false;
        } else if(MixedPoker::Wire::decodeWallet(data,wallet)) {
            if(wallet.recipient!=recipient)return false;
        } else if(!MixedPoker::Wire::decodePoseFrame(data,pose)&&!MixedPoker::Wire::decodeRoamer(data,pose)&&!MixedPoker::Wire::decodeBaccaratSeatOwner(data,bacOwner)&&!MixedPoker::Wire::decodeRoster(data,roster)&&!MixedPoker::Wire::decodeLife(data,life)&&!MixedPoker::Wire::decodeLootOffer(data,offer))return false;
        return sendTableState(peer,data);
    }
    static bool mixedLoopbackTest();
    static bool impossibleLoopbackTest();
    static bool mixedLiveRouterTest();
    using PlayerPayload = std::function<void(unsigned,std::string_view)>;
    using HostPayload = std::function<void(std::string_view)>;
    void setTableHandlers(PlayerPayload player, HostPayload host) {
        playerPayload=std::move(player);
        hostPayload=std::move(host);
    }
    using CasinoPlayerPayload = std::function<void(unsigned,const CasinoTableWire::Intent&)>;
    using CasinoHostPayload = std::function<void(const CasinoTableWire::State&)>;
    void setCasinoTableHandlers(CasinoPlayerPayload guest, CasinoHostPayload host) {
        casinoPlayerPayload=std::move(guest);
        casinoHostPayload=std::move(host);
    }
    bool sendCasinoTableIntent(const CasinoTableWire::Intent& x) {
        return sendTableIntent(CasinoTableWire::encodeIntent(x));
    }
    bool sendCasinoTableState(unsigned slot,const CasinoTableWire::State& x) {
        return x.recipient==slot && (!CasinoTableWire::hasCardPatron(x)||mixedProtocol_) && sendTableState(slot,CasinoTableWire::encodeState(x));
    }
    using SlotPlayerPayload=std::function<void(unsigned,const Poker3D::Slots::Intent&)>;
    using SlotHostPayload=std::function<void(const Poker3D::Slots::State&)>;
    using SlotBonusGuest=std::function<void(unsigned,const Poker3D::Slots::Bonus::Wire::Request&)>;
    using SlotBonusHost=std::function<void(std::string_view)>;
    void setSlotBonusHandlers(SlotBonusGuest guest,SlotBonusHost host){slotBonusGuest=std::move(guest);slotBonusHost=std::move(host);}
    void setSlotHandlers(SlotPlayerPayload guest,SlotHostPayload host){slotPlayerPayload=std::move(guest);slotHostPayload=std::move(host);}
    bool sendSlotIntent(const Poker3D::Slots::Intent& i){return sendTableIntent(Poker3D::Slots::Wire::encode(i));}
    bool sendSlotState(unsigned slot,const Poker3D::Slots::State& state){return hosting&&state.recipient==slot&&sendTableState(slot,Poker3D::Slots::Wire::encode(state));}
    using BubblePlayerPayload=std::function<void(unsigned,const BubbleRoom::Intent&)>;
    using BubbleHostPayload=std::function<void(const BubbleRoom::OwnState&)>;
    void setBubbleHandlers(BubblePlayerPayload guest,BubbleHostPayload host) {
        bubblePlayerPayload=std::move(guest); bubbleHostPayload=std::move(host);
    }
    bool sendBubbleIntent(const BubbleRoom::Intent& message) {
        return sendTableIntent(BubbleRoomWire::encodeIntent(message));
    }
    bool sendBubbleState(unsigned slot,const BubbleRoom::OwnState& message) {
        return hosting && message.recipient==slot && sendTableState(slot,BubbleRoomWire::encodeState(message));
    }
    using ChessPlayerPayload=std::function<void(unsigned,const chess::wire::Intent&)>;
    using ChessHostPayload=std::function<void(const chess::RoomState&)>;
    using ChessHistoryPayload=std::function<void(const chess::wire::HistoryChunk&)>;
    void setChessHandlers(ChessPlayerPayload guest,ChessHostPayload host,ChessHistoryPayload history={}) {
        chessHistoryPayload=std::move(history);
        chessPlayerPayload=std::move(guest);chessHostPayload=std::move(host);
    }
    bool sendChessIntent(const chess::wire::Intent& x) {
        return sendTableIntent(chess::wire::encodeIntent(x));
    }
    bool sendChessState(unsigned slot,const chess::RoomState& x) {
        return hosting && sendTableState(slot,chess::wire::encodeState(x));
    }
    bool sendChessHistory(unsigned slot,std::uint32_t match,std::size_t first,std::span<const chess::Move> moves) {
        return hosting && sendTableState(slot,chess::wire::encodeHistory(match,first,moves));
    }
    void setSeatLock(std::function<bool()> lock) { seatsLocked=std::move(lock); }
    // An optional authority may finish deterministic pending outcomes before the
    // transport destroys the old authenticated wallet slot. False quarantines
    // the connection index and retries; no guest payload or replacement enters.
    void setBeforePeerDeparture(std::function<bool(unsigned)> handler){beforePeerDeparture=std::move(handler);}
    void setPeerDeparture(std::function<void(unsigned)> handler) { peerDeparture=std::move(handler); }
    void setSeatsChanged(std::function<void()> handler) { seatsChanged=std::move(handler); }
    bool sendTableIntent(const std::string& payload) {
        return !hosting && !disconnected && localSlot<capacity &&
            !payload.empty() && payload.size()<=MaxTablePacket && flushGuestCheckpoints() &&
            send(upstream,payload,k_nSteamNetworkingSend_ReliableNoNagle);
    }
    void checkpointGuestPose(Pose pose) {
        if(hosting || disconnected || localSlot>=capacity || !valid(pose) || !pose.active ||
           pose.scene==PoseScene::Legacy) return;
        if(!guestPoses.enqueue(pose)) {
            failure="Movement connection stalled. Rejoin the room to recover.";
            sockets->CloseConnection(upstream,RejectedUnavailable,failure,false);
            disconnected=true;upstream=0;room={};
            return;
        }
        flushGuestCheckpoints();
    }
    bool sendTableState(unsigned slot,const std::string& payload) {
        return slot>0 && peerReady(slot) && !payload.empty() &&
            (payload.size()<=MaxTablePacket || isExtendedTableState(payload)) &&
            send(peers[slot],payload,k_nSteamNetworkingSend_ReliableNoNagle);
    }
    unsigned seatFor(unsigned slot) const { return slot<capacity ? seats()[slot] : capacity; }
    unsigned seatTagFor(unsigned slot) const {
        return slot<capacity ? seatState.keys[slot] : TableSeatWire::noSeat;
    }
    void setPoseAdmission(std::function<bool(unsigned,Pose,Pose)> check) {poseAdmission_=std::move(check);}
    void setTableSeatClaimCheck(unsigned count,std::function<bool(unsigned,unsigned,unsigned,const Pose&)> check) {
        configuredTables=std::clamp(count,1u,TableSeatWire::tableLimit);
        seatClaimCheck=std::move(check);
    }
    bool requestSeat(unsigned stool) {return requestSeat(0,stool);}
    bool requestSeat(unsigned table,unsigned stool) {
        return table<TableSeatWire::tableLimit && stool<capacity &&
               sendSeatRequest(TableSeatWire::tag(table,stool));
    }
    bool releaseSeat() { return sendSeatRequest(TableSeatWire::noSeat); }
    bool hostRespawn(unsigned peer,Pose spawn) {
        if(!peerReady(peer) || !spawn.active || spawn.motion!=0 || !valid(spawn) || spawn.scene==PoseScene::Exterior)
            return false;
        room[peer]=spawn;
        if(peer!=0) awaitRespawnPose_[peer]=spawn;
        if(seatState.change(peer,TableSeatWire::noSeat)) {
            if(seatsChanged) seatsChanged();
            publishSeats();
        }
        return true;
    }
    bool leavePokerAfterHand(bool enabled) {
        return sendSeatRequest(enabled ? TableSeatWire::queueLeave : TableSeatWire::cancelLeave);
    }
    void completePokerLeaves(const std::function<bool(unsigned)>& handActive) {
        if(!hosting) return;
        TableSeatWire::completeQueuedLeaves(seatState,handActive,
            [&](unsigned peer,unsigned key){applySeatRequest(peer,key);});
    }
    // Loopback exercises the real tagged wire through the primary-table view.
    static std::string encodeSeatRequest(unsigned stool) {
        return TableSeatWire::encodeRequest(stool<capacity ? TableSeatWire::tag(0,stool) : TableSeatWire::noSeat);
    }
    static bool decodeSeats(std::string_view payload,SeatMap& out) {
        TableSeatWire::Map tagged;
        if(!TableSeatWire::decodeState(payload,tagged)) return false;
        out=TableSeatWire::primaryProjection(tagged);
        return true;
    }

    static bool validId(std::uint64_t id) {
        const CSteamID steam(id);
        return steam.IsValid() && steam.GetEAccountType()==k_EAccountTypeIndividual;
    }

    void tick(float dt,Pose own,const std::function<EquippedVisual(unsigned)>& equipped={}) {
        if(hosting && valid(own)) room[0]=own;
        pump();
        if (localSlot>=capacity || disconnected) return;
        if(!hosting) flushGuestCheckpoints();
        // pump() can replace peer poses with movement-only intents every frame.
        // Recompute presentation metadata even between outgoing snapshot ticks.
        if(hosting) refreshEquipped(room,[&](unsigned i) {
            return peerReady(i) && equipped ? equipped(i) : EquippedVisual::Empty;
        });
        accumulated+=dt;
        if(accumulated < .05f) return;
        accumulated=0.f;
        if(hosting) {
            const auto packet=encodeRoom(room);
            for(unsigned i=1;i<capacity;++i)
                if(ready[i]) send(peers[i],packet,k_nSteamNetworkingSend_UnreliableNoDelay);
        } else if(valid(own) && own.active) {
            if(guestPoses.needsCheckpoint(own)) checkpointGuestPose(own);
            else if(!guestPoses.pending()) {
                guestPoses.observe(own);
                send(upstream, encodePose(own), k_nSteamNetworkingSend_UnreliableNoDelay);
            }
        }
    }
    // Hidden app fixture only: no listen endpoint, SteamID or invitation.
    static std::unique_ptr<SteamRoom> hiddenCardHost(HSteamNetConnection& guest) {
        auto room=std::unique_ptr<SteamRoom>(new SteamRoom);
        if(!SteamAPI_Init()) return {};
        room->initialized=true;
        if(!SteamUtils() || SteamUtils()->GetAppID()!=480) return {};
        room->hosting=true; room->localSlot=0;
        room->sockets=SteamNetworkingSockets();
        if(!room->sockets) return {};
        room->group=room->sockets->CreatePollGroup();
        if(!room->group || !room->sockets->CreateSocketPair(&room->peers[1],&guest,false,nullptr,nullptr) ||
           !room->sockets->SetConnectionPollGroup(room->peers[1],room->group) ||
           !room->send(guest,hello(),k_nSteamNetworkingSend_ReliableNoNagle)) {
            if(guest) room->sockets->CloseConnection(guest,0,nullptr,false);
            guest=0; return {};
        }
        return room;
    }
    // Takes only the local peer handle minted by hiddenCardHost. The host
    // owns SteamAPI lifetime, the guest owns this side of the socket.
    static std::unique_ptr<SteamRoom> hiddenCardClient(HSteamNetConnection& peer) {
        if(!peer || !SteamNetworkingSockets()) return {};
        auto client=std::unique_ptr<SteamRoom>(new SteamRoom);
        client->sockets=SteamNetworkingSockets();
        client->upstream=std::exchange(peer,0);
        client->joinDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        return client;
    }
    // Socket-pair fixture does not install the global real-room callback.
    // Read the actual closed local connection and execute the same status path.
    bool hiddenClosedPeer(unsigned peer){
        if(!hosting||listener!=k_HSteamListenSocket_Invalid||peer==0||peer>=capacity||!peers[peer])return false;
        SteamNetConnectionInfo_t info{};if(!sockets->GetConnectionInfo(peers[peer],&info))return false;
        if(info.m_eState!=k_ESteamNetworkingConnectionState_ClosedByPeer&&info.m_eState!=k_ESteamNetworkingConnectionState_ProblemDetectedLocally)return false;
        SteamNetConnectionStatusChangedCallback_t event{};event.m_hConn=peers[peer];event.m_info=info;onChanged(event);return true;
    }
    static bool arcadeAdmissionLoopbackTest() {
        for(bool mixed:{false,true})for(bool bonusMismatch:{false,true}){
            SteamRoom host;host.hosting=true;host.localSlot=0;host.mixedProtocol_=mixed;
            host.sockets=SteamNetworkingSockets();if(!host.sockets)return false;
            host.group=host.sockets->CreatePollGroup();if(!host.group)return false;
            struct Guests{ISteamNetworkingSockets* sockets;std::array<HSteamNetConnection,4> h{};
                ~Guests(){for(auto handle:h)if(handle)sockets->CloseConnection(handle,0,nullptr,false);}} guests{host.sockets};
            for(unsigned i=1;i<=3;++i){
                auto& guest=guests.h[i];if(!host.sockets->CreateSocketPair(&host.peers[i],&guest,false,nullptr,nullptr)||
                    !host.sockets->SetConnectionPollGroup(host.peers[i],host.group))return false;
                const bool arcade=i==2&&!bonusMismatch?!arcadeFeatureEnabled():arcadeFeatureEnabled();
                const bool bonus=i==2&&bonusMismatch?!slotBonusFeatureEnabled():slotBonusFeatureEnabled();
                auto packet=mixed?MixedPoker::Wire::hello(slotFeatureEnabled(),arcade,bonus):hello(slotFeatureEnabled(),arcade,bonus);
                // Prior protocol with otherwise exact feature bits must be refused.
                if(i==3)packet[3]=mixed?'G':char(0x3F);
                if(!host.send(guest,packet,k_nSteamNetworkingSend_ReliableNoNagle))return false;
            }
            for(unsigned i=0;i<100&&(!host.ready[1]||host.peers[2]||host.peers[3]);++i){host.tick(.05f,{});std::this_thread::sleep_for(std::chrono::milliseconds(5));}
            if(!host.ready[1]||host.ready[2]||host.peers[2]||host.ready[3]||host.peers[3])return false;
        }
        std::cout<<"Arcade geometry hello: actual Steam ordinary and mixed matching peer admitted; arcade/bonus feature-mismatched and prior-protocol peers refused.\n";
        return true;
    }
    using LoopbackCards=bool(*)(SteamRoom&, ISteamNetworkingSockets&, const std::array<HSteamNetConnection,capacity>&);
    static bool loopbackTest(LoopbackCards checkCards=nullptr) {
        SteamRoom host;
        host.hosting=true; host.localSlot=0; host.sockets=SteamNetworkingSockets();
        if(!host.sockets) return false;
        host.group=host.sockets->CreatePollGroup();
        if(!host.group) return false;
        struct Guests {
            ISteamNetworkingSockets* sockets;
            std::array<HSteamNetConnection,capacity> handles{};
            ~Guests(){for(auto h:handles) if(h) sockets->CloseConnection(h,0,nullptr,false);}
        } guests{host.sockets};
        for(unsigned i=1;i<capacity;++i) {
            if(!host.sockets->CreateSocketPair(&host.peers[i],&guests.handles[i],false,nullptr,nullptr) ||
               !host.sockets->SetConnectionPollGroup(host.peers[i],host.group)) return false;
            if(!host.send(guests.handles[i],hello(),k_nSteamNetworkingSend_ReliableNoNagle) ||
               !host.send(guests.handles[i],encodePose({static_cast<float>(i),.4f,2.f,0,.5f,4,true}),
                          k_nSteamNetworkingSend_ReliableNoNagle)) return false;
        }
        std::array<bool,capacity> confirmed{};
        for(unsigned attempt=0;attempt<60;++attempt) {
            host.tick(.05f,{0,0,2,0,0,0,true});
            for(unsigned i=1;i<capacity;++i) {
                SteamNetworkingMessage_t* msg{};
                if(host.sockets->ReceiveMessagesOnConnection(guests.handles[i],&msg,1)!=1) continue;
                Room received{};
                bool decoded=decodeRoom(std::string_view(static_cast<const char*>(msg->m_pData),
                                                         static_cast<std::size_t>(msg->m_cbSize)),received);
                msg->Release();
                for(unsigned j=0;j<capacity;++j) decoded=decoded && received[j].active && received[j].x==j;
                confirmed[i]=confirmed[i] || decoded;
            }
            if(confirmed[1] && confirmed[2] && confirmed[3]) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if(!(confirmed[1] && confirmed[2] && confirmed[3]) || host.seats()!=standingSeats)
            return false;
        const auto settle=[&](const SeatMap& expected) {
            std::array<bool,capacity> seen{};
            for(unsigned attempt=0;attempt<60;++attempt) {
                host.tick(.05f,{0,0,2,0,0,0,true});
                for(unsigned i=1;i<capacity;++i) {
                    SteamNetworkingMessage_t* messages[8]{};
                    const int count=host.sockets->ReceiveMessagesOnConnection(guests.handles[i],messages,8);
                    for(int k=0;k<count;++k) {
                        auto* msg=messages[k];
                        SeatMap received{};
                        const auto payload=std::string_view(static_cast<const char*>(msg->m_pData),
                                                            static_cast<std::size_t>(msg->m_cbSize));
                        if(decodeSeats(payload,received)) seen[i]=(received==expected);
                        msg->Release();
                    }
                }
                if(host.seats()==expected && seen[1] && seen[2] && seen[3]) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return false;
        };
        constexpr auto reliable=k_nSteamNetworkingSend_ReliableNoNagle;
        auto expected=standingSeats;
        expected[1]=0;
        if(!host.send(guests.handles[1],encodeSeatRequest(0),reliable) || !settle(expected)) return false;
        // Guest 2 receives the unchanged authoritative snapshot after its denial.
        if(!host.send(guests.handles[2],encodeSeatRequest(0),reliable)) return false;
        bool denied=false;
        for(unsigned attempt=0;attempt<60 && !denied;++attempt) {
            host.tick(.05f,{0,0,2,0,0,0,true});
            SteamNetworkingMessage_t* messages[8]{};
            const int count=host.sockets->ReceiveMessagesOnConnection(guests.handles[2],messages,8);
            for(int k=0;k<count;++k) {
                auto* msg=messages[k];
                SeatMap received{};
                if(decodeSeats(std::string_view(static_cast<const char*>(msg->m_pData),
                                                static_cast<std::size_t>(msg->m_cbSize)),received))
                    denied=received==expected;
                msg->Release();
            }
            if(!denied) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if(!denied || host.seats()!=expected) return false;
        if(!host.send(guests.handles[1],encodeSeatRequest(capacity),reliable) || !settle(standingSeats)) return false;
        expected=standingSeats;expected[3]=0;
        if(!host.send(guests.handles[3],encodeSeatRequest(0),reliable) || !settle(expected)) return false;

        // Exercise the real host receive path, then send one authoritative cat pose
        // to each guest, including a recently admitted peer.
        CatBehavior testCat(true);
        unsigned acceptedPet=capacity;
        host.setTableHandlers([&](unsigned i,std::string_view packet) {
            if(isCatPet(packet) && tryPet(testCat,host.poses()[i])) acceptedPet=i;
        },{});
        if(!host.send(guests.handles[1],encodePose({0,0,2,0,0,0,true}),reliable) ||
           !host.send(guests.handles[1],begin(catPet),reliable) ||
           !host.send(guests.handles[2],encodePose({.8f,0,-.2f,0,0,0,true}),reliable) ||
           !host.send(guests.handles[2],begin(catPet),reliable)) return false;
        for(unsigned n=0;acceptedPet==capacity && n<60;++n) {
            host.tick(.05f,{0,0,2,0,0,0,true});
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if(acceptedPet!=2) return false;
        testCat.tick(.05f,false,true);
        const auto expectedCat=catFrame(testCat,acceptedPet,1);
        for(unsigned i=1;i<capacity;++i)
            if(!host.sendTableState(i,encodeCat(expectedCat))) return false;
        for(unsigned i=1;i<capacity;++i) {
            CatReplica replica;
            for(unsigned n=0;!replica.ready && n<60;++n) {
                host.tick(.05f,{0,0,2,0,0,0,true});
                SteamNetworkingMessage_t* messages[16]{};
                const int count=host.sockets->ReceiveMessagesOnConnection(guests.handles[i],messages,16);
                for(int k=0;k<count;++k) {
                    auto* msg=messages[k];
                    CatFrame f;
                    if(decodeCat({static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize)},f))
                        replica.receive(f);
                    msg->Release();
                }
                if(!replica.ready) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            if(!replica.ready || encodeCat(replica.sample())!=encodeCat(expectedCat)) return false;
        }

        // Verify the real reliable send/receive path with three local socket
        // peers. These are in-process pairs: no remote accounts or room.
        host.seatState.keys=TableSeatWire::standing;
        for(unsigned i=0;i<capacity;++i) if(!host.applySeatRequest(i,i)) return false;
        Phase2::HostTable table;
        table.sync({true,true,true,true},{0,1,2,3});
        host.setTableHandlers([&](unsigned i,std::string_view packet) {
            Phase2::ActionRequest a;
            if(Phase2::decodeAction(packet,a)) table.submit(static_cast<int>(i),a);
        },{});
        std::array<Phase2::TossReplay,capacity> tossReplay{};
        int launches=0;
        const auto snapshots=[&](bool checkPrivacy) {
            const auto authoritative=table.snapshot(0);
            const auto expectedToss=tossReplay[0].observe(authoritative);
            for(auto amount:expectedToss.amount) if(amount>0) ++launches;
            for(unsigned i=1;i<capacity;++i)
                if(!host.sendTableState(i,Phase2::encodeSnapshot(table.snapshot(static_cast<int>(i))))) return false;
            std::array<bool,capacity> valid{};
            for(unsigned attempt=0;attempt<60;++attempt) {
                host.tick(.05f,{0,0,2,0,0,0,true});
                for(unsigned i=1;i<capacity;++i) {
                    SteamNetworkingMessage_t* messages[16]{};
                    const int count=host.sockets->ReceiveMessagesOnConnection(guests.handles[i],messages,16);
                    for(int k=0;k<count;++k) {
                        auto* msg=messages[k];
                        const auto payload=std::string_view(static_cast<const char*>(msg->m_pData),
                                                            static_cast<std::size_t>(msg->m_cbSize));
                        Phase2::Snapshot state;
                        if(Phase2::decodeSnapshot(payload,state) && state.revision==authoritative.revision) {
                            bool matches = state.handId==authoritative.handId &&
                                state.committedByStool==authoritative.committedByStool &&
                                state.sound==authoritative.sound && state.soundRevision==authoritative.soundRevision &&
                                tossReplay[i].observe(state)==expectedToss && state.recipient==static_cast<int>(i) && state.board==authoritative.board &&
                                state.street==authoritative.street && state.pot==authoritative.pot &&
                                state.ownHole==table.snapshot(static_cast<int>(i)).ownHole;
                            for(unsigned peer=0;peer<capacity;++peer) {
                                matches = matches && state.players[peer].stack==authoritative.players[peer].stack &&
                                    state.players[peer].payout==authoritative.players[peer].payout;
                                if(checkPrivacy) matches=matches && state.players[peer].revealed[0].rank==0 &&
                                    state.players[peer].revealed[1].rank==0;
                            }
                            valid[i]=matches;
                        }
                        msg->Release();
                    }
                }
                if(valid[1] && valid[2] && valid[3]) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return false;
        };
        if(!snapshots(true)) return false;
        int oldDealer=-1;
        for(unsigned hand=0;hand<2;++hand) {
            if(!table.start(0) || !snapshots(true)) return false;
            const auto start=table.snapshot(0);
            if(start.dealer==oldDealer) return false;
            oldDealer=start.dealer;
            for(unsigned turn=0;table.active() && turn<40;++turn) {
                const auto before=table.snapshot(0);
                const auto actor=before.actor;
                if(actor<0 || actor>=static_cast<int>(capacity)) return false;
                const auto seat=table.snapshot(actor);
                Phase2::ActionRequest action{before.revision,seat.toCall>0 ? Action::Call : Action::Check,0};
                if(actor==0) {
                    if(!table.submit(0,action)) return false;
                } else {
                    if(!host.send(guests.handles[actor],Phase2::encodeAction(action),reliable)) return false;
                    for(unsigned tries=0;tries<60 && table.snapshot(0).revision==before.revision;++tries) {
                        host.tick(.05f,{0,0,2,0,0,0,true});
                        std::this_thread::sleep_for(std::chrono::milliseconds(5));
                    }
                    if(table.snapshot(0).revision==before.revision) return false;
                }
                if(!snapshots(table.active())) return false;
            }
            if(table.active() || table.snapshot(0).street!=Street::Complete || !snapshots(false)) return false;
        }
        if(launches<8 || (checkCards && !checkCards(host,*host.sockets,guests.handles))) return false;

        // Roulette commands use the same builder and Steam reliable packet route as the room.
        namespace RW=Poker3D::RouletteWire;
        namespace RR=Poker3D::RouletteRound;
        RR::Table wheelTable;
        RW::HostGate gate;
        RR::ClockMs time=100;
        std::array<RR::Wallet,RR::SeatCount> wallets{};
        for(auto& w:wallets) w.chips=1000;
        host.setTableHandlers([&](unsigned i,std::string_view bytes) {
            if(const auto cmd=RW::decodeCommand(bytes))
                gate.apply(i,*cmd,{true,true,true,false},time,wheelTable,wallets[i]);
        },{});
        const auto transmit=[&](unsigned peer,unsigned seq,RW::Action action,
                                unsigned seat=RW::noSeat,unsigned zone=RW::noSeat,unsigned chip=0) {
            const auto cmd=RW::command(seq,wheelTable.snapshot(time).roundId,action,seat,zone,chip);
            const auto encoded=RW::encode(cmd);
            if(encoded.empty() || !host.send(guests.handles[peer],encoded,reliable)) return false;
            for(unsigned tries=0;tries<60;++tries) {
                host.tick(.05f,{0,0,2,0,0,0,true});
                if(gate.acknowledged(peer)==seq) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return false;
        };
        if(!transmit(1,1,RW::Action::Sit,0) || !wheelTable.open(time)) return false;
        if(!transmit(2,1,RW::Action::Sit,1) || gate.occupied()[1]!=0 || gate.occupied()[2]!=1)
            return false;
        if(!transmit(1,2,RW::Action::Place,RW::noSeat,0,2) ||
           !transmit(2,2,RW::Action::Place,RW::noSeat,1,1) ||
           wallets[1].chips!=990 || wallets[2].chips!=995) return false;
        unsigned serial=0;
        std::array<RW::Replica,capacity> replicas{};
        const auto publishRouletteTest=[&](RW::WheelFrame wheel) {
            const auto view=wheelTable.snapshot(time);
            for(unsigned i=1;i<=2;++i) {
                const auto packet=RW::makeState(++serial,i,view,wheelTable,gate,wallets[i],wheel);
                if(!host.sendTableState(i,RW::encode(packet))) return false;
                bool seen=false;
                for(unsigned n=0;!seen && n<60;++n) {
                    host.tick(.05f,{0,0,2,0,0,0,true});
                    SteamNetworkingMessage_t* messages[16]{};
                    const int count=host.sockets->ReceiveMessagesOnConnection(guests.handles[i],messages,16);
                    for(int k=0;k<count;++k) {
                        auto* msg=messages[k];
                        if(replicas[i].accept({static_cast<const char*>(msg->m_pData),
                                             static_cast<std::size_t>(msg->m_cbSize)},i))
                            seen=replicas[i].current()->serial==packet.serial;
                        msg->Release();
                    }
                    if(!seen) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                if(!seen) return false;
                const auto& delivered=*replicas[i].current();
                if(delivered.phase!=packet.phase || delivered.ms!=packet.ms ||
                   delivered.wallet.chips!=packet.wallet.chips ||
                   delivered.pocket!=packet.pocket || delivered.pile!=packet.pile ||
                   delivered.own!=packet.own || delivered.award.chips!=packet.award.chips ||
                   delivered.wheel.x!=wheel.x ||
                   delivered.wheel.y!=wheel.y || delivered.wheel.z!=wheel.z ||
                   delivered.wheel.yaw!=wheel.yaw || delivered.seat!=packet.seat) return false;
            }
            return true;
        };
        if(!publishRouletteTest({}) || replicas[1].current()->ms!=15000 ||
           replicas[2].current()->ms!=15000 || replicas[1].current()->shownChips(0,1)!=1 ||
           replicas[1].current()->shownChips(1,2)!=1 || replicas[1].current()->own[1] ||
           replicas[2].current()->own[0]) return false;
        time+=RR::BettingMs;
        if(!wheelTable.tick(time) || !publishRouletteTest({.4f,.2f,0.f,.1f}) ||
           !publishRouletteTest({0.f,.1f,-.4f,1.f})) return false;
        if(!transmit(2,3,RW::Action::Stand) || gate.occupied()[2]!=RW::noSeat) return false;
        if(!wheelTable.settle("00",wallets) || wheelTable.settle("00",wallets) ||
           wallets[1].chips!=1350 || wallets[2].chips!=995 ||
           !publishRouletteTest({.1f,.03f,-.1f,1.5f})) return false;
        std::cout<<"Roulette Steam socket pairs: two seats, debits, synchronized countdown/wheel/result, and standing during the spin passed.\n";

        if(!wheelTable.resetResult() || !wheelTable.open(time)) return false;
        for(unsigned peer=0;peer<capacity;++peer) {
            // Exercise all nine denominations, then retain an affordable
            // 128-action full stack under the shared worst-case payout cap.
            wallets[peer]={100000,0};
            for(unsigned i=0;i<RR::MaxActions;++i)
                if(!wheelTable.place(time,peer,peer==1?0u:i%RW::zones,
                    RR::chipAmounts[(i+peer)%(i<9?RR::chipAmounts.size():6u)],wallets[peer])) return false;
        }
        if(!publishRouletteTest({}) || replicas[2].current()->shownChips(0,1)!=RR::MaxActions) return false;
        const auto fullWire=RW::encode(*replicas[2].current());
        if(fullWire.size()<=MaxTablePacket || !isExtendedTableState(fullWire)) return false;
        std::cout<<"Roulette full stacks Steam PASS: both guests decoded the full height and denomination order, "
                 <<fullWire.size()<<" bytes through the extended state path.\n";


        return true;
    }
private:
    SteamRoom() = default;
    static inline SteamRoom* active=nullptr;
    static constexpr int virtualPort=320;
    bool hosting{},initialized{},disconnected{};
    bool mixedProtocol_{},mixedExperimentOnly_{}; // explicit opt-in, ordinary room defaults unchanged
    std::uint32_t mixedLocalGeneration_{};
    std::array<std::uint32_t,capacity> mixedGeneration_{},mixedLastIntent_{};
    MixedGuestPayload mixedGuestPayload_;
    NpcLootPayload npcLootPayload_;
    MixedHostPayload mixedHostPayload_;
    static constexpr int RejectedPrivate=1001, RejectedUnavailable=1002,
                         RejectedFull=1003, RejectedVersion=1004, RejectedDuplicate=1005;
    const char* failure="Could not join. Check the host SteamID64 and invite.";
    std::array<std::chrono::steady_clock::time_point,capacity> helloDeadline{};
    void admit(unsigned i) {
        if(mixedProtocol_){
            if(mixedGeneration_[i]==(std::numeric_limits<std::uint32_t>::max)()){rejectVersion(i);return;}
            ++mixedGeneration_[i];mixedLastIntent_[i]=0;
            ready[i]=true;
            send(peers[i],MixedPoker::Wire::assignment({i,mixedGeneration_[i]}),k_nSteamNetworkingSend_Reliable);
            if(!mixedExperimentOnly_)send(peers[i],TableSeatWire::encodeState(seatState.keys),k_nSteamNetworkingSend_Reliable);
            return;
        }
        ready[i]=true;
        send(peers[i],assign(i),k_nSteamNetworkingSend_Reliable);
        send(peers[i],TableSeatWire::encodeState(seatState.keys),k_nSteamNetworkingSend_Reliable);
    }
    Slots slots;
    std::uint64_t self{};
    std::chrono::steady_clock::time_point joinDeadline{};
    TableSeatWire::Authority seatState;
    unsigned configuredTables=1;
    std::function<bool(unsigned,unsigned,unsigned,const Pose&)> seatClaimCheck;
    std::function<bool(unsigned,Pose,Pose)> poseAdmission_;
    ChessPlayerPayload chessPlayerPayload;
    ChessHostPayload chessHostPayload;
    ChessHistoryPayload chessHistoryPayload;
    CasinoPlayerPayload casinoPlayerPayload;
    CasinoHostPayload casinoHostPayload;
    BubblePlayerPayload bubblePlayerPayload;
    BubbleHostPayload bubbleHostPayload;
    SlotPlayerPayload slotPlayerPayload;
    SlotHostPayload slotHostPayload;
    SlotBonusGuest slotBonusGuest;SlotBonusHost slotBonusHost;
    static constexpr std::size_t MaxTablePacket=CasinoTableWire::transportLimit;
    PlayerPayload playerPayload;
    HostPayload hostPayload;
    std::function<bool()> seatsLocked;
    std::function<void(unsigned)> peerDeparture;
    std::function<bool(unsigned)> beforePeerDeparture;
    std::array<bool,capacity> departingPeer_{};
    std::function<void()> seatsChanged;
    float accumulated{};
    std::function<LobbyAdmission(std::uint64_t)> lobbyAdmission;
    unsigned localSlot=capacity;
    Room room{};
    ISteamNetworkingSockets* sockets=nullptr;
    HSteamListenSocket listener=k_HSteamListenSocket_Invalid;
    HSteamNetPollGroup group=k_HSteamNetPollGroup_Invalid;
    HSteamNetConnection upstream=k_HSteamNetConnection_Invalid;
    std::array<HSteamNetConnection,capacity> peers{};
    std::array<bool,capacity> ready{};
    std::array<std::int64_t,capacity> receivedSeq{};
    GuestPoseStream guestPoses;
    bool flushGuestCheckpoints() {
        return guestPoses.flush([&](const std::string& checkpoint) {
            SteamNetConnectionRealTimeStatus_t status{};
            if(!upstream || !sockets || sockets->GetConnectionRealTimeStatus(upstream,&status,0,nullptr)!=k_EResultOK ||
               std::int64_t(status.m_cbPendingReliable)+status.m_cbSentUnackedReliable+
                    static_cast<std::int64_t>(checkpoint.size())>GuestPoseStream::steamBacklogBytes)
                return false;
            return send(upstream,checkpoint,k_nSteamNetworkingSend_ReliableNoNagle);
        });
    }
    std::array<std::optional<Pose>,capacity> awaitRespawnPose_{};

    static void changed(SteamNetConnectionStatusChangedCallback_t* c) {
        // The SDK delivers this callback only when pumped on our owner thread.
        if(active) active->onChanged(*c);
    }
    struct AwaitLobby {
        HSteamNetConnection connection{};
        std::uint64_t peer{};
        std::chrono::steady_clock::time_point expires{};
    };
    std::array<AwaitLobby,capacity-1> awaitLobby{};
    void acceptPeer(HSteamNetConnection connection,std::uint64_t id,bool authorized) {
        const auto ix=lobbyAdmission ? availableLobbySlot(slots,id,authorized,authorized) : slots.forPeer(id);
        if(ix>=capacity) {
            const bool full=std::all_of(peers.begin()+1,peers.end(),[](auto h){return h!=0;});
            sockets->CloseConnection(connection,full?RejectedFull:RejectedPrivate,
                full?"Poker3D room full":"Poker3D room is invite-only",false);
            return;
        }
        if(peers[ix]) {
            sockets->CloseConnection(connection,RejectedDuplicate,"Steam account already connected",false);
            return;
        }
        if(sockets->AcceptConnection(connection)!=k_EResultOK || !sockets->SetConnectionPollGroup(connection,group)) {
            sockets->CloseConnection(connection,RejectedUnavailable,"Room connection unavailable",false);
            return;
        }
        if(lobbyAdmission) slots.allowed[ix-1]=id;
        peers[ix]=connection;
    }
    void assignWaitingLobbyPeers() {
        if(!lobbyAdmission) return;
        const auto now=std::chrono::steady_clock::now();
        for(auto& record:awaitLobby) if(record.connection) {
            const auto admission=lobbyAdmission(record.peer);
            if(admission==LobbyAdmission::AwaitMembership && now<record.expires) continue;
            const auto finished=record; record={};
            acceptPeer(finished.connection,finished.peer,admission==LobbyAdmission::Eligible);
        }
    }
    void onChanged(const SteamNetConnectionStatusChangedCallback_t& c) {
        const auto state=c.m_info.m_eState;
        const auto connection=c.m_hConn;
        if(hosting && c.m_info.m_hListenSocket==listener && state==k_ESteamNetworkingConnectionState_Connecting) {
            const auto id=c.m_info.m_identityRemote.GetSteamID64();
            if(lobbyAdmission) {
                const auto admission=lobbyAdmission(id);
                if(admission==LobbyAdmission::AwaitMembership) {
                    // Matchmaking and sockets are separate services. A host may
                    // see the P2P attempt before it sees the Steam membership.
                    for(auto& record:awaitLobby) {
                        if(record.connection==connection) return;
                        if(!record.connection) {
                            record={connection,id,std::chrono::steady_clock::now()+std::chrono::seconds(2)};
                            return;
                        }
                    }
                }
                acceptPeer(connection,id,admission==LobbyAdmission::Eligible);
            } else acceptPeer(connection,id,false);
            return;
        }
        if(state==k_ESteamNetworkingConnectionState_Connected) {
            if(hosting) {
                for(unsigned i=1;i<capacity;++i) if(peers[i]==connection) {
                    helloDeadline[i]=std::chrono::steady_clock::now()+std::chrono::seconds(5);
                    break;
                }
            } else if(connection==upstream) {
                send(upstream,mixedProtocol_?MixedPoker::Wire::hello():hello(),k_nSteamNetworkingSend_Reliable);
            }
        }
        if(state!=k_ESteamNetworkingConnectionState_ClosedByPeer &&
           state!=k_ESteamNetworkingConnectionState_ProblemDetectedLocally) return;
        if(hosting) {
            for(auto& record:awaitLobby) if(record.connection==connection) record={};
            for(unsigned i=1;i<capacity;++i) if(peers[i]==connection) {
                if(ready[i]&&beforePeerDeparture&&!beforePeerDeparture(i))departingPeer_[i]=true;
                else finishPeerDeparture(i);
                break;
            }
        } else if(connection==upstream) {
            if(localSlot>=capacity && state==k_ESteamNetworkingConnectionState_ClosedByPeer) {
                switch(c.m_info.m_eEndReason) {
                    case RejectedPrivate: failure="Private room. Join via the host's Steam lobby or ask for an invite."; break;
                    case RejectedUnavailable: failure="The host could not open this connection."; break;
                    case RejectedFull: failure="Room full. Try again after a player leaves."; break;
                    case RejectedVersion: failure="Different Poker3D build. Extract the same ZIP as the host."; break;
                    case RejectedDuplicate: failure="This Steam account is already in the room."; break;
                }
            }
            room={}; seatState.keys=TableSeatWire::standing; disconnected=true; upstream=0;
            std::cerr << "Steam host disconnected. Reopen Join to reconnect.\n" << std::flush;
        }
        sockets->CloseConnection(connection,0,nullptr,false);
    }

    void finishPeerDeparture(unsigned i){
        departingPeer_[i]=false;
        const bool admitted=ready[i];
        ready[i]=false;peers[i]=0;room[i]={};receivedSeq[i]=0;helloDeadline[i]={};awaitRespawnPose_[i].reset();
        if(seatState.change(i,TableSeatWire::noSeat)) {if(seatsChanged) seatsChanged(); publishSeats();}
        if(admitted && peerDeparture) peerDeparture(i);
        if(lobbyAdmission) slots.allowed[i-1]=0;
        std::cout << "Player " << i+1 << " disconnected.\n" << std::flush;
    }
    void pump() {
        SteamAPI_RunCallbacks();
        sockets->RunCallbacks();
        if(hosting)for(unsigned i=1;i<capacity;++i)if(departingPeer_[i]&&beforePeerDeparture&&beforePeerDeparture(i))finishPeerDeparture(i);
        assignWaitingLobbyPeers();
        if(!hosting && !upstream) return;
        SteamNetworkingMessage_t* received[32]{};
        const int count=hosting ? sockets->ReceiveMessagesOnPollGroup(group,received,32) :
                                  sockets->ReceiveMessagesOnConnection(upstream,received,32);
        for(int j=0;j<count;++j) {
            auto* msg=received[j];
            if(msg->m_cbSize>=5 && (static_cast<std::size_t>(msg->m_cbSize)<=MaxTablePacket ||
                (!hosting && msg->m_conn==upstream && static_cast<std::size_t>(msg->m_cbSize)<=std::max<std::size_t>(maxRouletteStatePacket,2492u) &&
                 isExtendedTableState({static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize)})))) {
                const std::string_view payload(static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize));
                if(hosting) {
                    // The transport binding, not the network packet, owns the player slot.
                    for(unsigned i=1;i<capacity;++i) if(peers[i]==msg->m_conn) {
                        if(departingPeer_[i])break;
                        if(!ready[i]) {
                            if(mixedProtocol_?MixedPoker::Wire::decodeHello(payload):decodeHello(payload)) {
                                admit(i);
                                std::cout << "Player " << i+1 << " connected.\n" << std::flush;
                            } else if(otherProtocol(payload)||MixedPoker::Wire::family(payload)||(mixedProtocol_&&decodeHello(payload))) {
                                rejectVersion(i);
                            }
                            break;
                        }
                        Pose incoming{};
                        if(decodePose(payload,incoming)) {
                            // The grant rebases the host; discard pre-grant movement without
                            // retiring its sequence numbers or poisoning admitted checkpoints.
                            if(const auto& wait=awaitRespawnPose_[i]) {
                                const auto x=incoming.x-wait->x,y=incoming.y-wait->y,z=incoming.z-wait->z;
                                if(!incoming.active || incoming.scene!=wait->scene || x*x+y*y+z*z>=.4f*.4f)
                                    break;
                            }
                            if(acceptGuestPose(msg->m_nMessageNumber,incoming,receivedSeq[i],room[i],
                                [&](const Pose& prior,const Pose& next) {
                                    if(prior.active && next.scene!=prior.scene && seatFor(i)<capacity)
                                        return false;
                                    return poseAdmission_ ? poseAdmission_(i,prior,next) :
                                                           next.scene==PoseScene::Legacy;
                                }))
                                awaitRespawnPose_[i].reset();
                        } else {
                            if(mixedProtocol_&&(mixedExperimentOnly_||MixedPoker::Wire::family(payload))) {
                                MixedPoker::Wire::Intent intent;MixedPoker::Wire::LootRequest loot;
                                if(MixedPoker::Wire::decodeLootRequest(payload,loot)&&loot.generation==mixedGeneration_[i]){
                                    if(npcLootPayload_)npcLootPayload_(i,mixedGeneration_[i],loot.intent);
                                } else if(MixedPoker::Wire::decodeIntent(payload,intent)&&
                                   intent.generation==mixedGeneration_[i]&&intent.sequence>mixedLastIntent_[i]){
                                    mixedLastIntent_[i]=intent.sequence;
                                    if(mixedGuestPayload_)mixedGuestPayload_(i,mixedGeneration_[i],intent);
                                }
                                // Mixed test-table authority consumes all non-pose
                                // messages, never routes old seat/action packets.
                                break;
                            }
                            if(MixedPoker::Wire::family(payload))break;
                            unsigned key=TableSeatWire::noSeat;
                            if(TableSeatWire::decodeRequest(payload,key)) {
                                if(!applySeatRequest(i,key))
                                    send(peers[i],TableSeatWire::encodeState(seatState.keys),k_nSteamNetworkingSend_Reliable);
                            } else if(chess::wire::family(payload)) {
                                if(const auto x=chess::wire::decodeIntent(payload);x && chessPlayerPayload)chessPlayerPayload(i,*x);
                            } else if(Poker3D::Slots::Bonus::Wire::family(payload)) {
                                if(auto x=Poker3D::Slots::Bonus::Wire::decodeRequest(payload);x&&slotBonusGuest)slotBonusGuest(i,*x);
                            } else if(Poker3D::Slots::Wire::routeGuest(payload,i,[&](unsigned slot,const Poker3D::Slots::Intent& x){if(slotPlayerPayload)slotPlayerPayload(slot,x);})) {
                                // Consume the exact slot family, even if malformed or wrong direction.
                            } else if((BubbleRoomWire::intentFamily(payload) || BubbleRoomWire::stateFamily(payload))) {
                                if(auto msg=BubbleRoomWire::decodeIntent(payload);msg && bubblePlayerPayload)
                                    bubblePlayerPayload(i,*msg);
                            } else if(!CasinoTableWire::routeGuest(payload,i,[&](unsigned slot,const CasinoTableWire::Intent& x) {
                                if(casinoPlayerPayload) casinoPlayerPayload(slot,x);
                            }) && playerPayload) playerPayload(i,payload);
                        }
                        break;
                    }
                } else if(msg->m_conn==upstream) {
                    if(mixedProtocol_&&(localSlot==capacity||mixedExperimentOnly_||MixedPoker::Wire::family(payload))){
                        MixedPoker::Wire::Assignment assignedMixed;
                        if(localSlot==capacity&&MixedPoker::Wire::decodeAssignment(payload,assignedMixed)){
                            localSlot=assignedMixed.peer;mixedLocalGeneration_=assignedMixed.generation;
                        } else if(localSlot==capacity&&(otherProtocol(payload)||decodeAssign(payload,assignedMixed.peer)||MixedPoker::Wire::family(payload))){
                            failure="Different experimental Poker3D protocol.";
                            sockets->CloseConnection(upstream,RejectedVersion,"Mixed poker protocol mismatch",false);
                            upstream=0;disconnected=true;
                        } else if(localSlot<capacity){
                            if(msg->m_nMessageNumber>receivedSeq[0]&&decodeRoom(payload,room))
                                receivedSeq[0]=msg->m_nMessageNumber;
                            else {
                                MixedPoker::View view;MixedPoker::Wire::WalletFrame wallet;MixedPoker::Wire::PoseFrame pose;MixedPoker::Wire::RosterFrame roster;MixedPoker::Wire::BaccaratSeatOwner bacOwner;OnlineNpcLife::PublicState life;OnlineNpcLife::LootOffer offer;
                                const auto who=MixedPoker::Identity::human(localSlot,mixedLocalGeneration_);
                                const bool valid=(MixedPoker::Wire::decodeView(payload,view)&&view.viewer==who)||
                                    (MixedPoker::Wire::decodeWallet(payload,wallet)&&wallet.recipient==who)||
                                    MixedPoker::Wire::decodePoseFrame(payload,pose)||MixedPoker::Wire::decodeRoamer(payload,pose)||MixedPoker::Wire::decodeBaccaratSeatOwner(payload,bacOwner)||MixedPoker::Wire::decodeRoster(payload,roster)||MixedPoker::Wire::decodeLife(payload,life)||MixedPoker::Wire::decodeLootOffer(payload,offer);
                                if(valid&&mixedHostPayload_)mixedHostPayload_(payload);
                            }
                        }
                        msg->Release();continue;
                    }
                    if(MixedPoker::Wire::family(payload)){msg->Release();continue;}
                    unsigned assigned=capacity;
                    if(localSlot==capacity && otherProtocol(payload)) {
                        failure="Different Poker3D build. Extract the same ZIP as the host.";
                        sockets->CloseConnection(upstream,RejectedVersion,"Poker3D protocol mismatch",false);
                        upstream=0;
                        disconnected=true;
                    } else if(decodeAssign(payload,assigned) && localSlot==capacity) {
                        localSlot=assigned;
                        std::cout << "Admitted as player " << localSlot+1 << ".\n" << std::flush;
                    } else if(localSlot<capacity) {
                        if(!TableSeatWire::decodeState(payload,seatState.keys)) {
                            if(msg->m_nMessageNumber>receivedSeq[0] && decodeRoom(payload,room))
                                receivedSeq[0]=msg->m_nMessageNumber;
                            else if(chess::wire::family(payload)) {
                                if(const auto x=chess::wire::decodeState(payload);x && chessHostPayload)chessHostPayload(*x);
                                else if(const auto history=chess::wire::decodeHistory(payload);history && chessHistoryPayload)chessHistoryPayload(*history);
                            } else if(Poker3D::Slots::Bonus::Wire::family(payload)) {
                                if(slotBonusHost)slotBonusHost(payload);
                            } else if(Poker3D::Slots::Wire::routeHost(payload,localSlot,[&](const Poker3D::Slots::State& x){if(slotHostPayload)slotHostPayload(x);})) {
                                // Consume the exact slot family; only authenticated upstream host enters here.
                            } else if((BubbleRoomWire::intentFamily(payload) || BubbleRoomWire::stateFamily(payload))) {
                                if(auto msg=BubbleRoomWire::decodeStateFor(payload,localSlot);msg && bubbleHostPayload)
                                    bubbleHostPayload(*msg);
                            } else if(!CasinoTableWire::routeHost(payload,localSlot,[&](const CasinoTableWire::State& x) {
                                if(casinoHostPayload&&(!CasinoTableWire::hasCardPatron(x)||mixedProtocol_)) casinoHostPayload(x);
                            }) && hostPayload) hostPayload(payload);
                        }
                    }
                }
            }
            msg->Release();
        }
        const auto now=std::chrono::steady_clock::now();
        if(hosting) {
            for(unsigned i=1;i<capacity;++i)
                if(peers[i] && !ready[i] && helloDeadline[i]!=std::chrono::steady_clock::time_point{} &&
                   now>=helloDeadline[i]) rejectVersion(i);
        }
        if(connecting() && now>=joinDeadline) {
            failure="Join timed out. Check Steam and the host's invite.";
            if(upstream) sockets->CloseConnection(upstream,0,"Join timed out",false);
            upstream=0;
            disconnected=true;
        }
    }
    void rejectVersion(unsigned i) {
        sockets->CloseConnection(peers[i],RejectedVersion,"Poker3D protocol mismatch",false);
        peers[i]=0;
        helloDeadline[i]={};
        if(lobbyAdmission) slots.allowed[i-1]=0;
    }
    bool sendSeatRequest(unsigned key) {
        if(localSlot>=capacity || disconnected || key>TableSeatWire::cancelLeave) return false;
        // Use the same connection ordering as the request; the host proximity
        // policy works against the last pose sent in the normal tick.
        if(hosting) return applySeatRequest(localSlot,key);
        return flushGuestCheckpoints() &&
            send(upstream,TableSeatWire::encodeRequest(key),k_nSteamNetworkingSend_ReliableNoNagle);
    }
    bool applySeatRequest(unsigned player,unsigned key) {
        if(player>=capacity || key>TableSeatWire::cancelLeave || (seatsLocked && seatsLocked())) return false;
        if(key>TableSeatWire::noSeat) return seatState.setLeave(player,key==TableSeatWire::queueLeave);
        if(key<TableSeatWire::noSeat) {
            const auto table=TableSeatWire::table(key), stool=TableSeatWire::stool(key);
            if(table>=configuredTables || !room[player].active ||
               (seatClaimCheck && !seatClaimCheck(player,table,stool,room[player]))) return false;
        }
        if(!seatState.change(player,key)) return false;
        if(seatsChanged) seatsChanged();
        publishSeats();
        return true;
    }
    void publishSeats() {
        const auto packet=TableSeatWire::encodeState(seatState.keys);
        for(unsigned i=1;i<capacity;++i)
            if(ready[i]) send(peers[i],packet,k_nSteamNetworkingSend_Reliable);
    }
    bool send(HSteamNetConnection connection,const std::string& msg,int flags) {
        return connection && sockets &&
            sockets->SendMessageToConnection(connection,msg.data(),
                static_cast<std::uint32_t>(msg.size()),flags,nullptr)==k_EResultOK;
    }
    void close() {
        if(active==this) active=nullptr;
        if(sockets) {
            if(upstream) sockets->CloseConnection(upstream,0,"Leaving Poker3D",false);
            for(auto record:awaitLobby) if(record.connection) sockets->CloseConnection(record.connection,0,"Poker3D host closed",false);
            for(auto peer:peers) if(peer) sockets->CloseConnection(peer,0,"Poker3D host closed",false);
            if(listener) sockets->CloseListenSocket(listener);
            if(group) sockets->DestroyPollGroup(group);
        }
        if(initialized) { SteamAPI_Shutdown(); initialized=false; }
    }
};
} // namespace Poker3D::Net
