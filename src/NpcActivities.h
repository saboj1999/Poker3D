#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <vector>

namespace Poker3D::NpcActivities {
// Actor references are supplied by the local/host authority. Never deserialize
// this identity from an unauthenticated request or impersonate Steam peers.
enum class ActorKind { Player, Patron };
struct Actor {
    ActorKind kind{};
    std::uint64_t id{};
    bool operator==(const Actor&)const=default;
};
using ActivityId=std::uint32_t;
using Path=std::vector<glm::vec3>;
using Navigate=std::function<std::optional<Path>(glm::vec3,glm::vec3)>;
enum class End { Completed, Cancelled, Replaced, Timeout, Rejected };
enum class Result { Accepted, Rejected, NotArrived, AlreadyCommitted, Stale };
struct Offer {
    glm::vec3 approach{};
    float reach=.02f, approachTimeout=90.f, activeTimeout=0.f;
};
struct Definition {
    ActivityId id{};
    bool exclusive=true;
    // Supply actual authoritative availability and actor eligibility, not
    // duplicated wallet/inventory/game rules. All callbacks run synchronously
    // on one authority thread and must not re-enter this registry.
    std::function<std::optional<Offer>(Actor)> available;
    std::function<bool(Actor)> eligible;
    std::function<bool(Actor,glm::vec3)> arrival;
    std::function<bool(Actor,glm::vec3)> execute;
    std::function<void(Actor,End,bool)> cleanup;
};
struct Ticket {Actor actor{};ActivityId activity{};std::uint64_t serial{};bool operator==(const Ticket&)const=default;};
struct Start {Ticket ticket;Path path;};

class Registry {
    struct Session {Ticket ticket;Offer offer;float left{};bool committed=false;};
    std::map<ActivityId,Definition> definitions_;
    std::vector<Session> sessions_;
    std::uint64_t serial_=0;
    static bool finite(glm::vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    static bool valid(Offer o){
        return finite(o.approach)&&std::isfinite(o.reach)&&o.reach>=0.f&&o.reach<=2.f&&
            std::isfinite(o.approachTimeout)&&o.approachTimeout>0.f&&o.approachTimeout<=600.f&&
            std::isfinite(o.activeTimeout)&&o.activeTimeout>=0.f&&o.activeTimeout<=3600.f;
    }
    auto find(Ticket t){return std::find_if(sessions_.begin(),sessions_.end(),[&](const Session& s){return s.ticket==t;});}
    auto find(Ticket t)const{return std::find_if(sessions_.begin(),sessions_.end(),[&](const Session& s){return s.ticket==t;});}
    void finish(std::size_t i,End reason){
        const auto s=sessions_[i];sessions_.erase(sessions_.begin()+i);
        const auto& d=definitions_.at(s.ticket.activity);
        if(d.cleanup)d.cleanup(s.ticket.actor,reason,s.committed);
    }
public:
    Registry()=default;
    Registry(const Registry&)=delete;
    Registry& operator=(const Registry&)=delete;
    // Owner keeps services alive until registry destruction and cleanup must
    // be nonthrowing. Explicit cancelAll/reset is the scene teardown hook.
    ~Registry(){cancelAll();}
    bool add(Definition d){
        if(!d.id||!d.available||!d.eligible||!d.arrival||!d.execute)return false;
        return definitions_.emplace(d.id,std::move(d)).second;
    }
    bool contains(Ticket t)const{return find(t)!=sessions_.end();}
    bool committed(Ticket t)const{auto s=find(t);return s!=sessions_.end()&&s->committed;}
    std::optional<Start> begin(Actor a,ActivityId id,glm::vec3 from,const Navigate& navigate,bool replace=false){
        if(!a.id||!finite(from)||!navigate||serial_==UINT64_MAX)return {};
        auto definition=definitions_.find(id);if(definition==definitions_.end())return {};
        const auto& d=definition->second;
        std::optional<std::size_t> previous;
        for(std::size_t i=0;i<sessions_.size();++i){
            const auto t=sessions_[i].ticket;
            if(t.actor==a){
                if(!replace||t.activity==id)return {};
                previous=i;
            } else if(t.activity==id&&d.exclusive)return {};
        }
        if(!d.eligible(a))return {};
        auto offer=d.available(a);if(!offer||!valid(*offer))return {};
        auto path=navigate(from,offer->approach);
        if(!path||path->empty()||path->size()>100000||!finite(path->back())||
            glm::distance(path->back(),offer->approach)>.01f||
            std::any_of(path->begin(),path->end(),[](auto p){return !finite(p);}))return {};
        // Don't release an old active action until the replacement is proven
        // eligible and routable. Failed replacement leaves it untouched.
        if(previous)finish(*previous,End::Replaced);
        Ticket ticket{a,id,++serial_};
        sessions_.push_back({ticket,*offer,offer->approachTimeout,false});
        return Start{ticket,std::move(*path)};
    }
    // Stable preferred order is policy-owned; rotate only when the actor's
    // deterministic schedule changes. Failed offers don't burn a ticket.
    std::optional<Start> select(Actor a,std::span<const ActivityId> choices,std::size_t offset,
                                glm::vec3 from,const Navigate& navigate,bool replace=false){
        if(choices.empty())return {};
        for(std::size_t i=0;i<choices.size();++i)
            if(auto started=begin(a,choices[(i+offset%choices.size())%choices.size()],from,navigate,replace))
                return started;
        return {};
    }
    Result arrive(Ticket t,Actor a,glm::vec3 feet){
        if(t.actor!=a||!finite(feet))return Result::Stale;
        auto s=find(t);if(s==sessions_.end())return Result::Stale;
        if(s->committed)return Result::AlreadyCommitted;
        const auto& d=definitions_.at(t.activity);
        auto current=d.available(a);
        if(!d.eligible(a)||!current||!valid(*current)||
            glm::distance(current->approach,s->offer.approach)>.01f){
            finish(std::size_t(s-sessions_.begin()),End::Rejected);return Result::Rejected;
        }
        if(glm::distance(feet,s->offer.approach)>std::min(s->offer.reach,current->reach)||!d.arrival(a,feet))
            return Result::NotArrived;
        bool accepted=false;
        try{accepted=d.execute(a,feet);}
        catch(...){
            // Even an exceptional authority call consumes the ticket; actual
            // service transactions must themselves be atomic/idempotent.
            finish(std::size_t(s-sessions_.begin()),End::Rejected);throw;
        }
        if(!accepted){
            finish(std::size_t(s-sessions_.begin()),End::Rejected);return Result::Rejected;
        }
        s->committed=true;s->left=current->activeTimeout;return Result::Accepted;
    }
    bool cancel(Ticket t,Actor a){
        if(t.actor!=a)return false;auto s=find(t);if(s==sessions_.end())return false;
        finish(std::size_t(s-sessions_.begin()),End::Cancelled);return true;
    }
    bool complete(Ticket t,Actor a){
        if(t.actor!=a)return false;auto s=find(t);if(s==sessions_.end()||!s->committed)return false;
        finish(std::size_t(s-sessions_.begin()),End::Completed);return true;
    }
    void tick(float dt){
        if(!std::isfinite(dt)||dt<=0.f)return;
        for(std::size_t i=0;i<sessions_.size();){
            auto& s=sessions_[i];
            // Zero active timeout is deliberate (e.g. seat through whole hand).
            if(s.committed&&s.left==0.f){++i;continue;}
            s.left-=dt;
            if(s.left<=0.f)finish(i,End::Timeout);else ++i;
        }
    }
    void reset(){cancelAll();definitions_.clear();}
    void cancelAll(){
        while(!sessions_.empty())finish(sessions_.size()-1,End::Cancelled);
    }
};
}
