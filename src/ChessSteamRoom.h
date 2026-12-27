#pragma once
#include "ChessHistoryReplica.h"
#include "PokerSteam.h"
#include <functional>

namespace chess {
class SteamBinding {
public:
    using Permit=std::function<bool(unsigned,int)>;
    using SceneReady=std::function<bool(unsigned)>;
private:
    Poker3D::Net::SteamRoom& transport_;
    Room host_{};
    RoomState replica_{};
    HistoryReplica historyReplica_;
    Permit permit_;
    SceneReady scene_;
    std::array<std::uint32_t,roomCapacity> received_{},published_{};
    std::uint32_t command_{};
    struct HistoryCursor {std::uint32_t match{};std::size_t sent{};};
    std::array<HistoryCursor,roomCapacity> historySent_{};
    bool ready(unsigned slot) const {
        return slot<roomCapacity && transport_.peerReady(slot);
    }
    bool apply(unsigned slot,const wire::Intent& x) {
        if(!ready(slot) || !x.sequence || x.sequence<=received_[slot])return false;
        received_[slot]=x.sequence;
        const auto& now=host_.state();
        if(x.match!=now.match)return false;
        const auto id=static_cast<Player>(slot+1);
        if(x.action==wire::Action::Stand)return host_.stand(id);
        if(scene_ && !scene_(slot))return false;
        switch(x.action){
            case wire::Action::Sit:
                return x.color>=0 && x.color<2 && (!permit_ || permit_(slot,x.color)) && host_.sit(id,x.color);
            case wire::Action::MovePiece:
                return host_.move(id,x.match,x.revision,x.move);
            case wire::Action::Rematch:
                return host_.rematch(id,x.match);
            case wire::Action::Stand:
                return false;
        }
        return false;
    }
    bool request(wire::Action a,int color=0,Move m={}) {
        const auto slot=transport_.slot();
        const auto& s=state();
        if(slot>=roomCapacity || !s.match)return false;
        const wire::Intent x{a,s.match,s.revision,++command_,color,m};
        return transport_.isHost()?apply(slot,x):transport_.sendChessIntent(x);
    }
public:
    SteamBinding(Poker3D::Net::SteamRoom& transport,Permit permit={},SceneReady scene={}):
      transport_(transport),permit_(std::move(permit)),scene_(std::move(scene)) {
        transport_.setChessHandlers(
            [this](unsigned slot,const wire::Intent& x){if(transport_.isHost())apply(slot,x);},
            [this](const RoomState& s){
                if(!transport_.isHost() && s.revision>replica_.revision &&
                   (s.match>replica_.match || (s.match==replica_.match && s.plyCount>=replica_.plyCount))){
                    historyReplica_.observe(s);
                    replica_=s;
                }
            },
            [this](const wire::HistoryChunk& chunk){if(!transport_.isHost())historyReplica_.accept(chunk,replica_);});
    }
    // The owner must destroy/detach this binding before replacing transport.
    ~SteamBinding(){transport_.setChessHandlers({},{},{});}
    SteamBinding(const SteamBinding&)=delete;
    SteamBinding& operator=(const SteamBinding&)=delete;
    const RoomState& state()const{return transport_.isHost()?host_.state():replica_;}
    std::optional<std::span<const Move>> history() const {
        return transport_.isHost()?host_.history():historyReplica_.history(replica_);
    }
    std::optional<int> seat(unsigned slot)const {
        if(slot>=roomCapacity)return {};
        return colorOf(state().seats,static_cast<Player>(slot+1));
    }
    bool sit(int color){return color>=0 && color<2 && request(wire::Action::Sit,color);}
    bool stand(){return request(wire::Action::Stand);}
    bool move(Move m){return wire::validMove(m) && request(wire::Action::MovePiece,0,m);}
    bool rematch(){return request(wire::Action::Rematch);}
    void forceStand(unsigned slot) {
        if(transport_.isHost() && slot<roomCapacity) host_.stand(static_cast<Player>(slot+1));
    }
    void depart(unsigned slot) {
        if(!transport_.isHost() || slot>=roomCapacity)return;
        host_.disconnect(static_cast<Player>(slot+1));
        published_[slot]=received_[slot]=0;
        historySent_[slot]={};
    }
    void update() {
        if(!transport_.isHost())return;
        for(unsigned p=0;p<roomCapacity;++p) {
            if(!ready(p))depart(p);
            else if(scene_ && !scene_(p))host_.stand(static_cast<Player>(p+1));
        }
        const auto& s=host_.state();
        const auto moves=*host_.history();
        for(unsigned p=1;p<roomCapacity;++p) {
            if(!ready(p))continue;
            if(published_[p]!=s.revision) {
                if(!transport_.sendChessState(p,s))continue;
                published_[p]=s.revision;
            }
            auto& cursor=historySent_[p];
            if(cursor.match!=s.match)cursor={s.match,0};
            // Smooth worst-case late discovery without delaying live board packets.
            for(unsigned burst=0;burst<4 && cursor.sent<moves.size();++burst){
                const auto size=std::min(wire::historyMovesPerPacket,moves.size()-cursor.sent);
                if(!transport_.sendChessHistory(p,s.match,cursor.sent,moves.subspan(cursor.sent,size)))break;
                cursor.sent+=size;
            }
        }
    }
};
}
