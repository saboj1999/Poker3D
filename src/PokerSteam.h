#pragma once
#include "CatWire.h"
#include "LobbyPolicy.h"
#include "PokerWire.h"
#include "PokerPhase2.h"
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
              bool externalSteam=false,std::function<LobbyAdmission(std::uint64_t)> lobbyMember={})
        : hosting(isHost), slots(invite), lobbyAdmission(std::move(lobbyMember)) {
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
                localSlot=0;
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
    bool lostHost() const { return disconnected; }
    const char* joinIssue() const { return failure; }
    bool connecting() const { return !hosting && !disconnected && localSlot>=capacity; }
    std::uint64_t ownSteamId() const { return self; }
    const SeatMap& seats() const { return seatState.seats; }
    bool isHost() const { return hosting; }
    bool peerReady(unsigned slot) const {
        return hosting && slot<capacity && (slot==0 || ready[slot]);
    }
    std::uint64_t authenticatedPeer(unsigned peer) const {
        if(!peerReady(peer)) return 0;
        return peer==0 ? self : slots.allowed[peer-1];
    }
    using PlayerPayload = std::function<void(unsigned,std::string_view)>;
    using HostPayload = std::function<void(std::string_view)>;
    void setTableHandlers(PlayerPayload player, HostPayload host) {
        playerPayload=std::move(player);
        hostPayload=std::move(host);
    }
    void setSeatLock(std::function<bool()> lock) { seatsLocked=std::move(lock); }
    void setPeerDeparture(std::function<void(unsigned)> handler) { peerDeparture=std::move(handler); }
    void setSeatsChanged(std::function<void()> handler) { seatsChanged=std::move(handler); }
    bool sendTableIntent(const std::string& payload) {
        return !hosting && !disconnected && localSlot<capacity &&
            !payload.empty() && payload.size()<=MaxTablePacket &&
            send(upstream,payload,k_nSteamNetworkingSend_ReliableNoNagle);
    }
    bool sendTableState(unsigned slot,const std::string& payload) {
        return slot>0 && peerReady(slot) && !payload.empty() &&
            payload.size()<=MaxTablePacket &&
            send(peers[slot],payload,k_nSteamNetworkingSend_ReliableNoNagle);
    }
    unsigned seatFor(unsigned slot) const { return slot<capacity ? seats()[slot] : capacity; }
    void setSeatClaimCheck(std::function<bool(unsigned,unsigned,const Pose&)> check) {
        seatClaimCheck=std::move(check);
    }
    bool requestSeat(unsigned stool) { return stool<capacity && sendSeatRequest(stool); }
    bool releaseSeat() { return sendSeatRequest(capacity); }

    static bool validId(std::uint64_t id) {
        const CSteamID steam(id);
        return steam.IsValid() && steam.GetEAccountType()==k_EAccountTypeIndividual;
    }

    void tick(float dt,Pose own,const std::function<EquippedVisual(unsigned)>& equipped={}) {
        if(hosting && valid(own)) room[0]=own;
        pump();
        if (localSlot>=capacity || disconnected) return;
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
        } else if(valid(own)) {
            send(upstream, encodePose(own), k_nSteamNetworkingSend_UnreliableNoDelay);
        }
    }
    static bool loopbackTest() {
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
        host.seatState.seats=standingSeats;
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
        return launches>=8;
    }
private:
    SteamRoom() = default;
    static inline SteamRoom* active=nullptr;
    static constexpr int virtualPort=320;
    bool hosting{},initialized{},disconnected{};
    static constexpr int RejectedPrivate=1001, RejectedUnavailable=1002,
                         RejectedFull=1003, RejectedVersion=1004, RejectedDuplicate=1005;
    const char* failure="Could not join. Check the host SteamID64 and invite.";
    std::array<std::chrono::steady_clock::time_point,capacity> helloDeadline{};
    void admit(unsigned i) {
        ready[i]=true;
        send(peers[i],assign(i),k_nSteamNetworkingSend_Reliable);
        send(peers[i],encodeSeats(seats()),k_nSteamNetworkingSend_Reliable);
    }
    Slots slots;
    std::uint64_t self{};
    std::chrono::steady_clock::time_point joinDeadline{};
    SeatAuthority seatState;
    std::function<bool(unsigned,unsigned,const Pose&)> seatClaimCheck;
    static constexpr std::size_t MaxTablePacket=512;
    PlayerPayload playerPayload;
    HostPayload hostPayload;
    std::function<bool()> seatsLocked;
    std::function<void(unsigned)> peerDeparture;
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
                send(upstream,hello(),k_nSteamNetworkingSend_Reliable);
            }
        }
        if(state!=k_ESteamNetworkingConnectionState_ClosedByPeer &&
           state!=k_ESteamNetworkingConnectionState_ProblemDetectedLocally) return;
        if(hosting) {
            for(auto& record:awaitLobby) if(record.connection==connection) record={};
            for(unsigned i=1;i<capacity;++i) if(peers[i]==connection) {
                const bool admitted=ready[i];
                ready[i]=false;peers[i]=0;room[i]={};receivedSeq[i]=0;helloDeadline[i]={};
                if(seatState.change(i,capacity)) publishSeats();
                if(admitted && peerDeparture) peerDeparture(i);
                if(lobbyAdmission) slots.allowed[i-1]=0;
                std::cout << "Player " << i+1 << " disconnected.\n" << std::flush;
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
            room={}; seatState.seats=standingSeats; disconnected=true; upstream=0;
            std::cerr << "Steam host disconnected. Reopen Join to reconnect.\n" << std::flush;
        }
        sockets->CloseConnection(connection,0,nullptr,false);
    }

    void pump() {
        SteamAPI_RunCallbacks();
        sockets->RunCallbacks();
        assignWaitingLobbyPeers();
        if(!hosting && !upstream) return;
        SteamNetworkingMessage_t* received[32]{};
        const int count=hosting ? sockets->ReceiveMessagesOnPollGroup(group,received,32) :
                                  sockets->ReceiveMessagesOnConnection(upstream,received,32);
        for(int j=0;j<count;++j) {
            auto* msg=received[j];
            if(msg->m_cbSize>=5 && static_cast<std::size_t>(msg->m_cbSize)<=MaxTablePacket) {
                const std::string_view payload(static_cast<const char*>(msg->m_pData),static_cast<std::size_t>(msg->m_cbSize));
                if(hosting) {
                    // The transport binding, not the network packet, owns the player slot.
                    for(unsigned i=1;i<capacity;++i) if(peers[i]==msg->m_conn) {
                        if(!ready[i]) {
                            if(decodeHello(payload)) {
                                admit(i);
                                std::cout << "Player " << i+1 << " connected.\n" << std::flush;
                            } else if(otherProtocol(payload)) {
                                rejectVersion(i);
                            }
                            break;
                        }
                        Pose incoming{};
                        if(msg->m_nMessageNumber>receivedSeq[i] && decodePose(payload,incoming)) {
                            room[i]=incoming;
                            receivedSeq[i]=msg->m_nMessageNumber;
                        } else {
                            unsigned stool=capacity;
                            if(decodeSeatRequest(payload,stool)) {
                                if(!applySeatRequest(i,stool))
                                    send(peers[i],encodeSeats(seats()),k_nSteamNetworkingSend_Reliable);
                            } else if(playerPayload) playerPayload(i,payload);
                        }
                        break;
                    }
                } else if(msg->m_conn==upstream) {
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
                        if(!decodeSeats(payload,seatState.seats)) {
                            if(msg->m_nMessageNumber>receivedSeq[0] && decodeRoom(payload,room))
                                receivedSeq[0]=msg->m_nMessageNumber;
                            else if(hostPayload) hostPayload(payload);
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
    bool sendSeatRequest(unsigned stool) {
        if(localSlot>=capacity || disconnected || stool>capacity) return false;
        // Use the same connection ordering as the request; the host proximity
        // policy works against the last pose sent in the normal tick.
        if(hosting) return applySeatRequest(localSlot,stool);
        return send(upstream,encodeSeatRequest(stool),k_nSteamNetworkingSend_ReliableNoNagle);
    }
    bool applySeatRequest(unsigned player,unsigned stool) {
        if(player>=capacity || stool>capacity || (seatsLocked && seatsLocked())) return false;
        if(stool<capacity && (!room[player].active ||
           (seatClaimCheck && !seatClaimCheck(player,stool,room[player])))) return false;
        if(!seatState.change(player,stool)) return false;
        if(seatsChanged) seatsChanged();
        publishSeats();
        return true;
    }
    void publishSeats() {
        const auto packet=encodeSeats(seats());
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
