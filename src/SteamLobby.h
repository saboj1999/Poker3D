#pragma once
#include "LobbyPolicy.h"
#include <steam/steam_api.h>
#include <chrono>
#include <vector>
#include <algorithm>
#include <utility>

namespace Poker3D::Net {
class SteamLobby {
public:
    explicit SteamLobby(bool wanted) {
        if(!wanted || !SteamAPI_Init()) return;
        ownsSteam=true;
        ok=SteamUtils() && SteamUser() && SteamFriends() && SteamMatchmaking() &&
            SteamUtils()->GetAppID()==480;
        if(ok) {
            invite.Register(this,&SteamLobby::onInvite);
            if(SteamApps()) {
                char text[512]{};
                if(SteamApps()->GetLaunchCommandLine(text,sizeof text)>0)
                    requested=launchLobby(text).value_or(0);
            }
        }
    }
    ~SteamLobby() {
        invite.Unregister(); leave();
        if(ownsSteam) SteamAPI_Shutdown();
    }
    SteamLobby(const SteamLobby&)=delete;
    SteamLobby& operator=(const SteamLobby&)=delete;
    bool available() const { return ok; }
    bool busy() const { return (pending!=k_uAPICallInvalid && !cancelled) || !discovery.empty(); }
    bool hosting() const { return active.IsValid() && hostMode; }
    bool hasRoom() const { return active.IsValid(); }
    std::uint64_t owner() const { return host; }
    bool tookReady() { return std::exchange(ready,false); }
    std::string takeIssue() { return std::exchange(issue,{}); }
    void pump() {
        if(!ok) return;
        SteamAPI_RunCallbacks();
        if(!discovery.empty() && pending==k_uAPICallInvalid) {
            auto* mm=SteamMatchmaking();
            std::uint64_t discovered=0;
            for(const auto l:discovery) {
                if(std::string_view(mm->GetLobbyData(l,lobbyGameKey))==lobbyGameValue &&
                   std::string_view(mm->GetLobbyData(l,lobbyVersionKey))==lobbyProtocol()) {
                    discovered=l.ConvertToUint64(); break;
                }
            }
            if(discovered) { discovery.clear(); join(discovered); return; }
            if(std::chrono::steady_clock::now()>=deadline) {
                discovery.clear(); issue="No compatible Poker3D friends room found. Ask for a Steam invite.";
            }
        }
        if(pending==k_uAPICallInvalid) return;
        bool failed=false;
        if(!SteamUtils()->IsAPICallCompleted(pending,&failed)) {
            if(!cancelled && std::chrono::steady_clock::now()>=deadline) {
                issue="Steam lobby request timed out. Try again after Steam responds.";
                cancelled=true;
            }
            return;
        }
        const auto call=std::exchange(pending,k_uAPICallInvalid);
        if(creating) {
            LobbyCreated_t result{};
            const bool got=!failed && SteamUtils()->GetAPICallResult(call,&result,sizeof result,LobbyCreated_t::k_iCallback,&failed);
            if(got && !failed && result.m_eResult==k_EResultOK) {
                if(cancelled) { SteamMatchmaking()->LeaveLobby(CSteamID(result.m_ulSteamIDLobby)); return; }
                active=CSteamID(result.m_ulSteamIDLobby); hostMode=true;
                host=SteamUser()->GetSteamID().ConvertToUint64();
                const auto id=std::to_string(host);
                auto* mm=SteamMatchmaking();
                if(!mm->SetLobbyData(active,lobbyGameKey,lobbyGameValue) ||
                   !mm->SetLobbyData(active,lobbyVersionKey,lobbyProtocol().c_str()) ||
                   !mm->SetLobbyData(active,lobbyHostKey,id.c_str())) {
                    leave(); issue="Steam could not advertise the Poker3D room."; return;
                }
                ready=true;
            } else if(!cancelled) issue="Steam could not create the friends lobby.";
        } else {
            LobbyEnter_t result{};
            const bool got=!failed && SteamUtils()->GetAPICallResult(call,&result,sizeof result,LobbyEnter_t::k_iCallback,&failed);
            if(got && !failed && result.m_EChatRoomEnterResponse==k_EChatRoomEnterResponseSuccess) {
                const CSteamID lobby(result.m_ulSteamIDLobby);
                if(cancelled) { SteamMatchmaking()->LeaveLobby(lobby); return; }
                auto* mm=SteamMatchmaking();
                const auto owner=mm->GetLobbyOwner(lobby);
                const auto id=owner.ConvertToUint64();
                if(!owner.IsValid() || owner==SteamUser()->GetSteamID() ||
                   !validLobby(mm->GetLobbyData(lobby,lobbyGameKey),mm->GetLobbyData(lobby,lobbyVersionKey),
                       mm->GetLobbyData(lobby,lobbyHostKey),id,isFriend(id),mm->GetNumLobbyMembers(lobby),
                       mm->GetLobbyMemberLimit(lobby))) {
                    mm->LeaveLobby(lobby); issue="Not a compatible room hosted by a Steam friend."; return;
                }
                active=lobby; host=id; hostMode=false; ready=true;
            } else if(!cancelled) issue="Could not join the lobby. It may be full or closed.";
        }
    }
    void create() {
        if(!canStart()) return;
        creating=true;
        start(SteamMatchmaking()->CreateLobby(k_ELobbyTypeFriendsOnly,capacity));
    }
    void queue(std::uint64_t id) { if(id) requested=id; }
    void takeRequest(bool titleIdle) {
        const auto id=std::exchange(requested,0);
        if(titleIdle && id) join(id);
    }
    void joinFriend() {
        if(!canStart()) return;
        auto* friends=SteamFriends();
        auto* mm=SteamMatchmaking();
        for(int i=0;i<friends->GetFriendCount(k_EFriendFlagImmediate) && discovery.size()<16;++i) {
            const auto peer=friends->GetFriendByIndex(i,k_EFriendFlagImmediate);
            FriendGameInfo_t info{};
            if(!friends->GetFriendGamePlayed(peer,&info) || info.m_gameID.AppID()!=SteamUtils()->GetAppID() ||
               !info.m_steamIDLobby.IsValid()) continue;
            const auto l=info.m_steamIDLobby;
            const std::string_view game=mm->GetLobbyData(l,lobbyGameKey);
            const std::string_view version=mm->GetLobbyData(l,lobbyVersionKey);
            if(!game.empty() && game!=lobbyGameValue) continue;
            if(!version.empty() && version!=lobbyProtocol()) continue;
            if(game==lobbyGameValue && version==lobbyProtocol()) {
                discovery.clear(); join(l.ConvertToUint64()); return;
            }
            if(std::find(discovery.begin(),discovery.end(),l)==discovery.end() && mm->RequestLobbyData(l))
                discovery.push_back(l);
        }
        if(discovery.empty()) issue="No Poker3D friends room found. Ask the host for a Steam invite.";
        else deadline=Time::now()+std::chrono::seconds(4);
    }
    bool inviteFriends() const {
        if(!hosting() || !SteamUtils()->IsOverlayEnabled()) return false;
        SteamFriends()->ActivateGameOverlayInviteDialog(active); return true;
    }
    bool stillOwned() const {
        return !hasRoom() || SteamMatchmaking()->GetLobbyOwner(active).ConvertToUint64()==host;
    }
    LobbyAdmission admission(std::uint64_t id) const {
        if(!hosting() || !isFriend(id)) return LobbyAdmission::Denied;
        const auto count=SteamMatchmaking()->GetNumLobbyMembers(active);
        for(int i=0;i<count && i<static_cast<int>(capacity);++i)
            if(SteamMatchmaking()->GetLobbyMemberByIndex(active,i).ConvertToUint64()==id)
                return LobbyAdmission::Eligible;
        return LobbyAdmission::AwaitMembership;
    }
    void leave() {
        discovery.clear();
        if(active.IsValid() && SteamMatchmaking()) SteamMatchmaking()->LeaveLobby(active);
        active=CSteamID{}; host=0; hostMode=false; ready=false; requested=0;
        if(pending!=k_uAPICallInvalid) cancelled=true; // drain and leave any late success
    }
private:
    using Time=std::chrono::steady_clock;
    bool ownsSteam{},ok{},hostMode{},ready{},creating{},cancelled{};
    CSteamID active{};
    std::uint64_t host{},requested{};
    SteamAPICall_t pending=k_uAPICallInvalid;
    Time::time_point deadline{};
    std::string issue;
    std::vector<CSteamID> discovery;
    CCallbackManual<SteamLobby,GameLobbyJoinRequested_t> invite;
    void onInvite(GameLobbyJoinRequested_t* info) { queue(info->m_steamIDLobby.ConvertToUint64()); }
    bool isFriend(std::uint64_t id) const {
        const CSteamID steam(id);
        return steam.IsValid() && steam.GetEAccountType()==k_EAccountTypeIndividual &&
            SteamFriends()->HasFriend(steam,k_EFriendFlagImmediate);
    }
    bool canStart() {
        if(ok && pending==k_uAPICallInvalid && discovery.empty() && !hasRoom()) return true;
        issue=ok ? "Finish or leave your current Steam lobby first." : "Open Steam and sign in first.";
        return false;
    }
    void start(SteamAPICall_t call) {
        pending=call; cancelled=false; deadline=Time::now()+std::chrono::seconds(20);
        if(call==k_uAPICallInvalid) issue="Steam did not start the lobby request.";
    }
    void join(std::uint64_t id) {
        if(!canStart()) return;
        const CSteamID lobby(id);
        if(!lobby.IsValid() || !lobby.IsLobby()) {issue="This is not a valid Steam lobby invite.";return;}
        creating=false; start(SteamMatchmaking()->JoinLobby(lobby));
    }
};
}
