#include "BarPintInteraction.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace BarPint;
Actor actor(float x,float z,float y=0) {
    Actor a;auto p=Layout::shellOrigin+glm::vec3{x,y,z};
    a.pose.x=p.x;a.pose.y=p.y;a.pose.z=p.z;a.pose.active=true;a.pose.scene=Net::PoseScene::Interior;
    a.standing=a.emptyOtherHand=a.interactionAllowed=true;return a;
}
glm::vec3 aim(const Actor& a,glm::vec3 p){return glm::normalize(p-glm::vec3(a.pose.x,a.pose.y+CasinoInteriorStairs::eyeHeight,a.pose.z));}
int main(){
    Room room(1);assert(room.bind(0,1,1));
    Controls controls;std::uint64_t seq=0;unsigned applied=0,denied=0;
    auto front=actor(.5f,-36.2f),rear=actor(-2.95f,-39.18f);
    auto g=aim(front,glassWorld+glm::vec3(0,.075f,0)),t=aim(rear,tapWorld);
    auto poll=[&](Actor a,glm::vec3 ray,bool e=false,bool f=false,bool focused=true,bool cursor=true){
        room.reconcile(0,a);auto at=target(room.snapshot(),1,a,ray);
        bool holding=standingInterior(a)&&room.snapshot().holder==1;
        bool drink=holding&&room.snapshot().contents==Contents::HeldFull;
        auto result=controls.update(focused,e,f,cursor?at:std::nullopt,cursor&&holding,cursor&&drink);
        if(result.action){const auto r=room.apply(0,1,1,a,ray,{1,room.snapshot().revision,++seq,*result.action});if(r==Result::Applied)++applied;else {assert(r==Result::AlreadyFull);++denied;}}
        auto v=present(room.snapshot(),1);assert(v.restingGlass!=v.heldGlass);assert(!v.filled||v.heldGlass);
        return result;
    };
    // Entering with held input never picks up; target changes do not retrigger it.
    assert(!poll(front,g,true).action);poll(front,g);
    assert(prompt(room.snapshot(),1,target(room.snapshot(),1,front,g),front,g)=="E  Pick up pint");
    auto approach=actor(.5f,-35.4f);auto ag=aim(approach,glassWorld+glm::vec3(0,.075f,0));assert(!target(room.snapshot(),1,approach,ag));assert(prompt(room.snapshot(),1,{},approach,ag)=="");
    auto take=poll(front,g,true,true);assert(take.consumeE&&take.consumeF&&take.action==Action::PickUp);assert(room.snapshot().contents==Contents::HeldEmpty);
    assert(prompt(room.snapshot(),1,target(room.snapshot(),1,front,g),front,g)=="E  Return pint");
    assert(prompt(room.snapshot(),1,{},actor(5.7f,-36.2f),g)=="Empty pint   |   WH IPA tap or return");
    assert(prompt(room.snapshot(),1,{},rear,-t)=="Empty pint   |   WH IPA tap or return");
    assert(poll(rear,t,true).consumeE&&!poll(rear,t,true).action);
    poll(rear,t);assert(poll(rear,t,true).action==Action::Fill);
    assert(room.snapshot().contents==Contents::HeldFull);
    assert(prompt(room.snapshot(),1,target(room.snapshot(),1,rear,t),rear,t)=="F  Drink   |   Return at counter");
    const auto once=room.snapshot();poll(rear,t);assert(poll(rear,t,true).consumeE&&room.snapshot()==once);assert(denied==1);
    assert(poll(rear,t,true,true).action==Action::Drink);
    assert(poll(rear,t,true,true).consumeF);assert(room.snapshot().contents==Contents::HeldEmpty);
    poll(rear,t);auto empty=room.snapshot();auto extra=poll(rear,t,false,true);assert(extra.consumeF&&!extra.action&&room.snapshot()==empty);assert(poll(rear,t,false,true).consumeF);
    poll(front,g);assert(poll(front,g,true).action==Action::Return);
    assert(applied==4&&denied==1);
    poll(front,g);poll(front,g,true);poll(front,g,false,false,false);assert(!poll(rear,t,true,false,true).action);
    poll(rear,t);poll(rear,t,true);
    // A full return is legal and clears the liquid without allowing repeat pickup.
    poll(front,g);assert(prompt(room.snapshot(),1,target(room.snapshot(),1,front,g),front,g)=="E  Return pint");
    assert(poll(front,g,true).action==Action::Return);assert(room.snapshot().contents==Contents::RestingEmpty);
    assert(!poll(front,g,true).action);poll(front,g);poll(front,g,true);poll(rear,t);poll(rear,t,true);
    auto bad=rear;bad.emptyOtherHand=false;poll(bad,t,true);
    assert(room.snapshot().contents==Contents::RestingEmpty);
    poll(front,g);assert(!poll(front,g,true,false,true,false).action);poll(front,g);poll(front,g,true);assert(room.snapshot().holder==1);
    auto seated=front;seated.standing=false;poll(seated,g,true);
    assert(room.snapshot().contents==Contents::RestingEmpty);
    poll(front,g);poll(front,g,true);auto upstairs=actor(.5f,-36.2f,5.44f);poll(upstairs,g);assert(room.snapshot().contents==Contents::RestingEmpty);
    for(unsigned i=0;i<360;++i){
        auto palm=glm::translate(glm::mat4(1.f),{1.f,1.2f,2.f});
        auto model=atPalm(palm,float(i)*glm::pi<float>()/180.f);
        assert(glm::distance(glm::vec3(model*glm::vec4(0,.075f,0,1)),glm::vec3(palm[3]))<.00001f);
        assert(glm::distance(glm::vec3(model[1]),glm::vec3(0,1,0))<.00001f);
    }
    std::cout << "Solo raw E/F pickup/fill/drink/return, focus/modal/item/upper-floor release, single instance and 360 carry poses PASS\n";
}
