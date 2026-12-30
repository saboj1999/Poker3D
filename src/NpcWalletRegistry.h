#pragma once
#include "LocalWallet.h"
#include <cstdint>
#include <limits>
#include <map>
#include <optional>

namespace Poker3D::NpcWallet {
// Server-created actor identity, not a human peer slot or a seat index.
// One room account follows the actor; a venue lease is acquired only after
// actual service admission and retained until its domain settlement finishes.
struct Key {
    unsigned id{};
    std::uint32_t generation{};
    explicit constexpr operator bool()const{return id&&generation;}
    bool operator==(const Key&)const=default;
};
enum class Venue : std::uint8_t { Poker2, Baccarat2, Blackjack2, Bar };
struct Lease {
    Key actor{};
    Venue venue{};
    std::uint64_t serial{};
    bool operator==(const Lease&)const=default;
};
class Registry {
    struct Account {Key key;int chips{};std::optional<Lease> lease;};
    std::map<unsigned,Account> accounts_;
    std::uint64_t serial_{};
    Account* find(Key key){
        auto i=accounts_.find(key.id);return i!=accounts_.end()&&i->second.key==key?&i->second:nullptr;
    }
    const Account* find(Key key)const{
        auto i=accounts_.find(key.id);return i!=accounts_.end()&&i->second.key==key?&i->second:nullptr;
    }
public:
    Registry()=default;
    Registry(const Registry&)=delete;Registry& operator=(const Registry&)=delete;
    // Idempotent enrollment does not reset an existing balance, even if a
    // second venue passes its own default initial amount.
    bool ensure(Key actor,int initial){
        if(!actor||initial<0||initial>sharedChipLimit)return false;
        if(auto i=accounts_.find(actor.id);i!=accounts_.end())return i->second.key==actor;
        return accounts_.emplace(actor.id,Account{actor,initial,{}}).second;
    }
    bool containsId(unsigned id)const{return accounts_.contains(id);}
    std::optional<int> balance(Key actor)const{
        auto a=find(actor);return a?std::optional<int>(a->chips):std::nullopt;
    }
    std::optional<Lease> active(Key actor)const{
        auto a=find(actor);return a?a->lease:std::nullopt;
    }
    bool available(Key actor)const{
        auto a=find(actor);return a&&!a->lease&&serial_!=std::numeric_limits<std::uint64_t>::max();
    }
    std::optional<Lease> acquire(Key actor,Venue venue){
        if(!available(actor)||venue>Venue::Bar)return {};
        auto* a=find(actor);a->lease=Lease{actor,venue,++serial_};return a->lease;
    }
    bool owns(Lease token)const{
        auto a=find(token.actor);return a&&a->lease&&*a->lease==token;
    }
    bool release(Lease token){
        if(!owns(token))return false;
        find(token.actor)->lease.reset();return true;
    }
    bool adjust(Lease token,std::int64_t delta){
        if(!owns(token))return false;
        auto* a=find(token.actor);
        if(delta< -std::int64_t(a->chips)||delta>std::int64_t(sharedChipLimit)-a->chips)return false;
        a->chips+=static_cast<int>(delta);return true;
    }
    // Existing Poker HostTable takes an int& chip port. Only the actual
    // authority can request a stable port while its exclusive lease is live.
    // Do not retain this pointer across lease release/account reset.
    int* pokerPort(Lease token){
        if(token.venue!=Venue::Poker2||!owns(token))return nullptr;
        return &find(token.actor)->chips;
    }
    bool renew(Key prior,Key next){
        auto* a=find(prior);
        if(!a||a->lease||!next||next.id!=prior.id||next.generation<=prior.generation)return false;
        a->key=next;return true; // existing chips are never minted again
    }
    // Whole room teardown only, after game authorities are destroyed.
    void reset(){accounts_.clear();}
};
}
