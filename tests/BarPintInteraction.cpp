#include "BarPintInteraction.h"
#include "CasinoBarStock.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace BarPint;
Actor actor(float x,float z,float y=0) {
    Actor a;const auto p=Layout::shellOrigin+glm::vec3{x,y,z};
    a.pose.x=p.x;a.pose.y=p.y;a.pose.z=p.z;a.pose.active=true;a.pose.scene=Net::PoseScene::Interior;
    a.standing=a.emptyOtherHand=a.interactionAllowed=true;return a;
}
glm::vec3 aim(Actor a,glm::vec3 target) {
    return glm::normalize(target-glm::vec3{a.pose.x,a.pose.y+CasinoInteriorStairs::eyeHeight,a.pose.z});
}
int main() {
    // Exact current existing pint and branded tap mount; the visual and reach geometry must never diverge.
    assert(glm::distance(glassShell,glm::vec3(.5f,1.204f,-37.35f))<.00001f);
    assert(std::string_view(CasinoBars::mainBarFinishes[0].id)=="main-bar-bank-A");
    assert(glm::distance(CasinoBars::mainBarFinishes[0].local,CasinoBars::visuals[11].local)<.00001f);
    auto front=actor(.5f,-36.2f), rear=actor(-2.95f,-39.18f);
    auto g=aim(front,glassWorld+glm::vec3{0,.075f,0}),t=aim(rear,tapWorld);
    assert(reach(front,g,Action::PickUp));assert(reach(rear,t,Action::Fill));
    assert(!reach(front,aim(front,tapWorld),Action::Fill));
    unsigned guestSamples=0;for(int x=-460;x<=460;x+=10)for(int z=-3648;z<=-3500;z+=4){auto guest=actor(x/100.f,z/100.f);if(!standingInterior(guest))continue;assert(!reach(guest,aim(guest,tapWorld),Action::Fill));++guestSamples;}assert(guestSamples>1000);
    assert(!reach(rear,aim(rear,glassWorld),Action::Return));
    assert(!reach(front,-g,Action::PickUp));assert(!reach(rear,-t,Action::Fill));
    // Exact existing door route, both walk and host advertised support.
    constexpr glm::vec2 route[]={{.5f,-36.2f},{5.65f,-36.2f},{8.1f,-36.2f},{8.1f,-39.18f},{5.99f,-39.18f},{-2.95f,-39.18f}};
    unsigned checked=0;auto prev=Layout::shellOrigin+glm::vec3{route[0].x,CasinoInteriorStairs::eyeHeight,route[0].y};
    for(unsigned k=1;k<std::size(route);++k){
        auto a=route[k-1],b=route[k];auto n=unsigned(std::ceil(glm::length(b-a)/.025f));
        for(unsigned j=0;j<=n;++j){auto p=a+(b-a)*(float(j)/n);
            auto root=Layout::shellOrigin+glm::vec3{p.x,0,p.y};
            assert(Layout::permitsFeet(root));auto next=CasinoInteriorStairs::support(prev,root);assert(next);prev=*next;
            assert(CasinoInteriorStairs::advertisedGround(root,0,0).value_or(-1)==0);++checked;
        }
    }
    Room room(123);assert(room.bind(0,11,1));assert(room.bind(1,22,7));assert(!room.bind(2,11,8));
    auto req=[&](unsigned slot,std::uint64_t seq,Action op,Actor a,glm::vec3 ray){
        return room.apply(slot,slot?22:11,slot?7:1,a,ray,{123,room.snapshot().revision,seq,op});
    };
    assert(present(room.snapshot(),11).restingGlass&&!present(room.snapshot(),11).heldGlass);
    assert(req(0,1,Action::PickUp,front,g)==Result::Applied);
    assert(!present(room.snapshot(),11).restingGlass&&present(room.snapshot(),11).heldGlass);
    assert(present(room.snapshot(),22).action=="Glass in use");
    assert(!present(room.snapshot(),11).filled);
    assert(req(1,1,Action::PickUp,front,g)==Result::Busy);
    assert(req(1,2,Action::Fill,rear,t)==Result::NotHolder);
    assert(req(0,2,Action::Fill,front,g)==Result::WrongPlace);
    assert(req(0,3,Action::Fill,rear,t)==Result::Applied);
    assert(present(room.snapshot(),11).filled&&present(room.snapshot(),22).filled);
    assert(present(room.snapshot(),11).action=="Drink or return glass");
    assert(req(0,3,Action::Drink,rear,t)==Result::Stale);
    assert(req(0,4,Action::Fill,rear,t)==Result::AlreadyFull);
    assert(req(1,3,Action::Drink,rear,t)==Result::NotHolder);
    assert(req(0,5,Action::Drink,rear,t)==Result::Applied);
    assert(!present(room.snapshot(),11).filled);
    assert(req(0,6,Action::Drink,rear,t)==Result::AlreadyEmpty);
    assert(req(0,7,Action::Return,rear,t)==Result::WrongPlace);
    assert(req(0,8,Action::Return,front,g)==Result::Applied);
    assert(present(room.snapshot(),11).restingGlass&&!present(room.snapshot(),22).heldGlass);
    assert(liquidBottomRadius<.029f&&liquidTopRadius<.0397f);
    assert(req(1,4,Action::PickUp,front,g)==Result::Applied);
    auto old=room.snapshot();room.disconnect(1,22,6);assert(room.snapshot()==old);
    room.disconnect(1,22,7);assert(room.snapshot().contents==Contents::RestingEmpty);
    assert(room.bind(1,22,8));assert(req(1,5,Action::PickUp,front,g)==Result::NotReady);
    assert(room.apply(1,22,8,front,g,{123,old.revision,1,Action::PickUp})==Result::Stale);
    assert(room.apply(1,22,8,front,g,{123,room.snapshot().revision,2,Action::PickUp})==Result::Applied);
    auto blocked=front;blocked.emptyOtherHand=false;room.reconcile(1,blocked);
    assert(room.snapshot().contents==Contents::RestingEmpty);
    blocked=actor(.5f,-36.2f,5.44f);assert(!reach(blocked,g,Action::PickUp));
    blocked=front;blocked.pose.scene=Net::PoseScene::Exterior;assert(!reach(blocked,g,Action::PickUp));
    blocked=front;blocked.standing=false;assert(!reach(blocked,g,Action::PickUp));
    std::cout<<guestSamples<<" guest-front tap overreach denies; "<<checked<<" route/controller/advertised host support; one glass, two peers, empty/full/return, replay/reconnect/context gates PASS\n";
}
