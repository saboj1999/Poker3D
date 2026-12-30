#include "NpcActivities.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
using namespace Poker3D::NpcActivities;
using V=glm::vec3;
int main(){
    constexpr Actor patron{ActorKind::Patron,101},human{ActorKind::Player,101},other{ActorKind::Patron,102},denied{ActorKind::Patron,999};
    unsigned serviceCalls=0,seatCalls=0,cleanups=0,pendingCleanup=0,committedCleanup=0;
    End last=End::Cancelled;
    int funds=10,inventory=0;
    bool serviceOpen=true,authorized=true,serviceSuccess=true,walkable=true,seatOpen=true,exceptional=false;
    V servicePoint{5,0,1};
    auto cleanup=[&](Actor,End why,bool committed){++cleanups;last=why;committed?++committedCleanup:++pendingCleanup;};
    auto policy=[&](Actor a){return authorized&&(a==patron||a==human||a==other);};
    auto route=[&](V,V to)->std::optional<Path>{if(!walkable)return {};return Path{to};};
    // Synthetic service only: actual service function performs atomic debit
    // and grant. Both actor types use the same function. Registry never edits
    // a real wallet or inventory and has no service-specific knowledge.
    auto purchase=[&](Actor a,V){
        ++serviceCalls;if(exceptional)throw std::runtime_error("synthetic service failure");if(!policy(a)||!serviceSuccess||funds<3)return false;
        funds-=3;++inventory;return true;
    };
    Registry r;
    assert(r.add({1,true,[&](Actor)->std::optional<Offer>{if(!seatOpen)return {};return Offer{{1,0,1},.02f,2.f,0.f};},
        policy,[](Actor,V p){return p.x>0;},[&](Actor,V){++seatCalls;return true;},cleanup}));
    assert(r.add({2,true,[&](Actor)->std::optional<Offer>{if(!serviceOpen)return {};return Offer{servicePoint,.02f,2.f,1.f};},
        policy,[](Actor,V p){return p.x>0;},purchase,cleanup}));
    assert(!r.add({2,true,{},policy,{},purchase,{}}));
    assert(!r.begin(denied,2,{0,0,0},route));
    assert(!r.begin(patron,99,{0,0,0},route));
    serviceOpen=false;assert(!r.begin(patron,2,{0,0,0},route));serviceOpen=true;
    walkable=false;assert(!r.begin(patron,2,{0,0,0},route));walkable=true;
    auto p=r.begin(patron,2,{0,0,0},route);assert(p&&funds==10&&inventory==0);
    assert(!r.begin(other,2,{0,0,0},route)); // busy
    assert(!r.begin(patron,2,{0,0,0},route));
    assert(!r.begin(patron,1,{0,0,0},route));  // single action per actor
    assert(r.arrive(p->ticket,human,servicePoint)==Result::Stale); // same number, different kind
    assert(!r.cancel(p->ticket,other));
    assert(!r.complete(p->ticket,patron));
    assert(r.arrive(p->ticket,patron,{0,0,0})==Result::NotArrived&&serviceCalls==0);
    assert(r.arrive(p->ticket,patron,servicePoint)==Result::Accepted&&funds==7&&inventory==1);
    assert(r.arrive(p->ticket,patron,servicePoint)==Result::AlreadyCommitted&&serviceCalls==1);
    assert(r.committed(p->ticket));
    assert(r.complete(p->ticket,patron)&&last==End::Completed&&committedCleanup==1);
    assert(r.arrive(p->ticket,patron,servicePoint)==Result::Stale&&!r.complete(p->ticket,patron));
    auto h=r.begin(human,2,{0,0,0},route);assert(h);
    assert(r.arrive(h->ticket,human,servicePoint)==Result::Accepted&&funds==4&&inventory==2);
    r.tick(1.1f);assert(!r.contains(h->ticket)&&last==End::Timeout);
    assert(r.arrive(h->ticket,human,servicePoint)==Result::Stale&&serviceCalls==2);
    auto cancelled=r.begin(other,2,{0,0,0},route);assert(cancelled&&r.cancel(cancelled->ticket,other));
    assert(last==End::Cancelled&&pendingCleanup==1&&funds==4);
    auto timed=r.begin(patron,2,{0,0,0},route);assert(timed);
    r.tick(2.1f);assert(last==End::Timeout&&!r.contains(timed->ticket)&&serviceCalls==2);
    auto moved=r.begin(patron,2,{0,0,0},route);assert(moved);
    servicePoint.x+=1.f;
    assert(r.arrive(moved->ticket,patron,servicePoint)==Result::Rejected&&last==End::Rejected&&serviceCalls==2);
    auto auth=r.begin(patron,2,{0,0,0},route);assert(auth);authorized=false;
    assert(r.arrive(auth->ticket,patron,servicePoint)==Result::Rejected&&serviceCalls==2);authorized=true;
    auto rejected=r.begin(patron,2,{0,0,0},route);assert(rejected);serviceSuccess=false;
    assert(r.arrive(rejected->ticket,patron,servicePoint)==Result::Rejected&&funds==4&&inventory==2);
    serviceSuccess=true;exceptional=true;
    auto exception=r.begin(patron,2,{0,0,0},route);assert(exception);
    bool threw=false;try{(void)r.arrive(exception->ticket,patron,servicePoint);}catch(const std::runtime_error&){threw=true;}
    assert(threw&&!r.contains(exception->ticket)&&r.arrive(exception->ticket,patron,servicePoint)==Result::Stale&&funds==4);
    exceptional=false;
    // Deterministic fallback to seat when service is unavailable; failed
    // replacement doesn't release the committed seat or execute a purchase.
    const std::array<ActivityId,2> order{2,1};serviceOpen=false;
    auto seat=r.select(patron,order,0,{0,0,0},route);assert(seat&&seat->ticket.activity==1);
    assert(r.arrive(seat->ticket,patron,{1,0,1})==Result::Accepted&&seatCalls==1);
    r.tick(500.f);assert(r.committed(seat->ticket)); // hand can last indefinitely
    assert(!r.begin(patron,2,{1,0,1},route,true)&&r.committed(seat->ticket));
    serviceOpen=true;walkable=false;
    assert(!r.begin(patron,2,{1,0,1},route,true)&&r.committed(seat->ticket));walkable=true;
    auto changed=r.begin(patron,2,{1,0,1},route,true);
    assert(changed&&!r.contains(seat->ticket)&&last==End::Replaced&&funds==4);
    assert(r.cancel(changed->ticket,patron)&&last==End::Cancelled);
    auto reset=r.begin(patron,1,{0,0,0},route);assert(reset);r.reset();
    assert(!r.contains(reset->ticket)&&last==End::Cancelled);
    assert(!r.begin(patron,1,{0,0,0},route));
    std::cout<<"Actor activity contract PASS: "<<cleanups<<" cleanup callbacks, "<<pendingCleanup<<" pending, "<<committedCleanup<<" committed; 2 shared synthetic purchases, no unauthorized or duplicate debit.\n";
}
