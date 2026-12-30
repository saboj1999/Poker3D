#include "NpcPopulation.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace Poker3D;
using namespace NpcPopulation;
int main(){
    NpcWallet::Registry wallets;
    std::vector<Goal> goals;for(unsigned i=0;i<6;++i)goals.push_back({{i<3?NpcWallet::Venue::Poker2:NpcWallet::Venue::Baccarat2,i/3,i%3},{float(i)*2.f,0,4}});
    std::array<glm::vec3,10> starts{};for(unsigned i=0;i<10;++i)starts[i]={float(i)*1.2f,0,0};
    std::map<unsigned,NpcWallet::Lease> leases;std::array<unsigned,6> chairs{};unsigned queries=0,peak=0,claims=0,returns=0;
    bool blocked=false;unsigned blockedActor=0;
    auto idx=[](Seat s){return s.table*3+s.stool;};
    Adapter adapter{
        [&](glm::vec3,glm::vec3 b)->std::optional<NpcActivities::Path>{++queries;return NpcActivities::Path{b};},
        [&](glm::vec3 a,glm::vec3 b){return glm::distance(a,b)<=.15f;},
        [&](NpcWallet::Key who,Seat s){return chairs[idx(s)]==0&&wallets.available(who);},
        [&](NpcWallet::Key who,Seat s,glm::vec3 feet){const auto n=idx(s);if(chairs[n]||glm::distance(feet,goals[n].approach)>.01f)return false;
            auto lease=wallets.acquire(who,s.venue);if(!lease)return false;chairs[n]=who.id;leases[who.id]=*lease;++claims;assert(wallets.adjust(*lease,-10));return true;},
        [&](NpcWallet::Key who,Seat){return !blocked||who.id!=blockedActor;},
        [&](NpcWallet::Key who,Seat s){auto lease=leases.at(who.id);assert(chairs[idx(s)]==who.id);assert(wallets.adjust(lease,11));assert(wallets.release(lease));leases.erase(who.id);chairs[idx(s)]=0;++returns;return true;},
        [&](NpcWallet::Key who){for(auto& chair:chairs)if(chair==who.id)chair=0;return true;}
    };
    Roster roster({},wallets,adapter);assert(roster.configure(goals,starts));assert(roster.actors().size()==10);
    std::set<std::uint64_t> owners;for(auto& a:roster.actors()){assert(a.who.id>=101&&owners.insert(a.inventoryOwner).second);assert(wallets.balance(a.who)==1000);}
    Roster::PeerCursor p1,p2;Replica guest;unsigned sent=0;std::array<unsigned,10> observed{};
    for(unsigned frame=0;frame<1800;++frame){auto before=queries;roster.tick(.1f);assert(queries-before<=2);
        unsigned count=0;std::set<std::tuple<unsigned,unsigned,unsigned>> assigned;
        for(const auto& a:roster.actors()){if(a.goal)assert(assigned.emplace(unsigned(a.goal->seat.venue),a.goal->seat.table,a.goal->seat.stool).second);
            if(a.phase==Phase::Seated){++count;assert(wallets.active(a.who));}}
        peak=std::max(peak,count);assert(count<=6);
        auto x=roster.collect({0,0,0},float(frame)*.1f,p1),y=roster.collect({100,0,100},float(frame)*.1f,p2);
        assert(x.size()<=4&&y.size()<=4);sent+=unsigned(x.size()+y.size());for(auto v:x){++observed[v.who.id-101];guest.observe(v,true);assert(!guest.observe(v,false));}
        if(frame==200){for(const auto& a:roster.actors())if(a.phase==Phase::Seated){blockedActor=a.who.id;blocked=true;break;}assert(blockedActor);}
        if(frame==260){assert(leases.contains(blockedActor));auto prior=NpcWallet::Key{blockedActor,1};auto next=NpcWallet::Key{blockedActor,2};assert(roster.suspend(prior));assert(!roster.renew(prior,next,{0,0,0}));
            auto lease=leases.at(blockedActor);assert(wallets.adjust(lease,11)&&wallets.release(lease));leases.erase(blockedActor);++returns;const auto paid=wallets.balance(prior);assert(roster.renew(prior,next,{0,0,0}));assert(wallets.balance(next)==paid&&!wallets.balance(prior));blocked=false;}
    }
    for(auto n:observed)assert(n>30);assert(peak==6&&claims>50&&returns>40);
    assert(!guest.observe({{101,1},{0,0,0},0,Phase::Seated,Seat{NpcWallet::Venue::Bar,0,0},0},true));
    Replica security;
    const Seat uniqueSeat{NpcWallet::Venue::Poker2,0,1};
    assert(security.observe({{101,1},{0,0,0},0,Phase::Seated,uniqueSeat,1},true));
    assert(!security.observe({{102,1},{0,0,0},0,Phase::Seated,uniqueSeat,1},true));
    assert(security.observe({{101,1},{0,0,0},0,Phase::Dead,{},2},true));
    assert(!security.observe({{101,1},{0,0,0},0,Phase::Idle,{},3},true));
    assert(security.observe({{101,2},{0,0,0},0,Phase::Idle,{},1},true));
    assert(!security.observe({{101,1},{0,0,0},0,Phase::Dead,{},4},true));
    assert(security.observe({{102,1},{0,0,0},0,Phase::Seated,uniqueSeat,1},true));
    assert(guest.visible({100,0,100},10.f).empty());
    assert(guest.visible({0,0,0},100.f).size()==10);
    assert(guest.visible({0,0,0},-1.f).empty());
    std::set<float> tints;for(unsigned i=101;i<111;++i)tints.insert(grayTint(i));assert(tints.size()==10);
    unsigned sum=0;for(auto& a:roster.actors())sum+=unsigned(*wallets.balance(a.who));assert(sum==10000+returns-10*unsigned(leases.size()));
    std::cout<<"Population PASS: 10 distinct accounts, peak "<<peak<<" occupied independent seats, "<<claims<<" claims, "<<returns<<" settled, "<<queries<<" bounded path requests, "<<sent<<" bounded per-peer snapshots, escrow generation gate.\n";
}
