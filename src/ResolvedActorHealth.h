#pragma once
#include "ActorHealth.h"
#include <functional>

namespace Poker3D::ResolvedActorHealth {
// An already-resolved fictional game-world health result. The upstream
// authority supplies the exact actor life and absolute health. This seam
// does not select recipients, simulate items or derive health amounts.
struct ResultEvent {std::uint64_t room{};ActorHealth::Event health{};};
class Receiver {
    std::uint64_t room_{};
    std::function<ActorHealth::Result(const ActorHealth::Event&)> patron_;
public:
    void begin(std::uint64_t authoritativeRoom){room_=authoritativeRoom;patron_={};}
    void setPatron(std::function<ActorHealth::Result(const ActorHealth::Event&)> callback){
        if(room_)patron_=std::move(callback);
    }
    template<class Human>
    ActorHealth::Result receive(const ResultEvent& result,Human&& human)const {
        using namespace ActorHealth;
        if(!room_||result.room!=room_||!valid(result.health))return Result::Rejected;
        if(result.health.actor.domain==Domain::RoomHuman)return human(result.health);
        if(result.health.actor.domain==Domain::RoomPatron&&patron_)return patron_(result.health);
        return Result::Rejected;
    }
};
}
