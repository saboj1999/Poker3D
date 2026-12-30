#include "BarPintOnline.h"
#include <cassert>
#include <iostream>
#include <limits>
namespace BP=Poker3D::BarPint;
namespace W=Poker3D::BarPintOnline;
namespace N=Poker3D::Net;
BP::Actor actor(float x,float z,glm::vec3 target,float y=0){
    BP::Actor a;
    const auto p=BP::Layout::shellOrigin+glm::vec3{x,y,z};
    a.pose.x=p.x;a.pose.y=p.y;a.pose.z=p.z;a.pose.active=true;a.pose.scene=N::PoseScene::Interior;
    a.standing=a.emptyOtherHand=a.interactionAllowed=true;
    a.pose.yaw=std::atan2(target.x-p.x,target.z-p.z);return a;
}
glm::vec3 aim(const BP::Actor& a,glm::vec3 target){
    return glm::normalize(target-glm::vec3{a.pose.x,a.pose.y+Poker3D::CasinoInteriorStairs::eyeHeight,a.pose.z});
}
int main(){
    const auto glass=BP::glassWorld+glm::vec3{0,.075f,0};
    auto f=actor(.5f,-36.2f,glass),t=actor(-2.95f,-39.18f,BP::tapWorld);
    const auto g=aim(f,glass),d=aim(t,BP::tapWorld);
    assert(N::valid(f.pose)&&N::valid(t.pose));
    W::Host h(999);std::array<W::Replica,N::capacity> clients{};
    for(unsigned i=0;i<N::capacity;++i)assert(h.bind(i,101+i));
    assert(!h.bind(2,101));
    auto state=[&](unsigned peer){
        auto raw=W::encode(*h.frame(peer));assert(raw.size()==41);
        for(unsigned wrong=0;wrong<N::capacity;++wrong)if(wrong!=peer)assert(!W::decodeState(raw,wrong));
        auto decoded=W::decodeState(raw,peer);assert(decoded);
        assert(!W::decodeIntent(raw));assert(clients[peer].accept(*decoded,peer));return *decoded;
    };
    for(unsigned i=0;i<N::capacity;++i)state(i);
    auto act=[&](unsigned peer,BP::Action op,BP::Actor a,glm::vec3 ray,BP::Result expect){
        const auto prev=state(peer);auto intent=W::intent(prev,prev.ack+1,op,ray);auto raw=W::encode(intent);
        assert(raw.size()==50&&W::family(raw));
        const auto decoded=W::decodeIntent(raw);assert(decoded);assert(!W::decodeState(raw,peer));
        assert(h.submit(peer,101+peer,a,*decoded));assert(state(peer).result==expect);
        assert(!h.submit(peer,101+peer,a,*decoded));
        for(unsigned i=0;i<N::capacity;++i)state(i);
    };
    act(1,BP::Action::PickUp,f,g,BP::Result::Applied);
    assert(h.snapshot().holder==2&&h.snapshot().contents==BP::Contents::HeldEmpty);
    act(2,BP::Action::PickUp,f,g,BP::Result::Busy);
    const auto initial=state(1);auto stale=initial;
    stale.revision--;assert(!clients[1].accept(stale,1));
    auto tampered=initial;tampered.holder=2;assert(!clients[1].accept(tampered,1));
    auto badYaw=f;badYaw.pose.yaw+=glm::pi<float>();
    act(1,BP::Action::Return,badYaw,g,BP::Result::WrongPlace);
    act(2,BP::Action::Fill,t,d,BP::Result::NotHolder);
    auto through=f;const auto wrong=aim(through,BP::tapWorld);through.pose.yaw=std::atan2(wrong.x,wrong.z);
    act(1,BP::Action::Fill,through,wrong,BP::Result::WrongPlace);
    act(1,BP::Action::Fill,t,d,BP::Result::Applied);
    assert(clients[2].snapshot().contents==BP::Contents::HeldFull);
    act(1,BP::Action::Fill,t,d,BP::Result::AlreadyFull);
    act(2,BP::Action::Drink,t,{},BP::Result::NotHolder);
    act(1,BP::Action::Drink,t,{},BP::Result::Applied);
    act(1,BP::Action::Return,f,g,BP::Result::Applied);
    act(0,BP::Action::PickUp,f,g,BP::Result::Applied);
    auto old=state(0);h.depart(0);assert(!h.frame(0)&&h.snapshot().contents==BP::Contents::RestingEmpty);
    assert(h.bind(0,101)&&h.frame(0)->token!=old.token);clients[0].reset();state(0);
    assert(!h.submit(0,101,f,W::intent(old,old.ack+1,BP::Action::PickUp,g)));
    assert(!h.submit(0,9999,f,W::intent(state(0),1,BP::Action::PickUp,g)));
    auto guessed=W::intent(state(0),1,BP::Action::PickUp,g);guessed.token=state(1).token;
    assert(!h.submit(0,101,f,guessed));
    act(0,BP::Action::PickUp,f,g,BP::Result::Applied);
    auto modal=f;modal.interactionAllowed=false;
    act(0,BP::Action::Abandon,modal,{},BP::Result::Applied);
    act(3,BP::Action::PickUp,f,g,BP::Result::Applied);
    auto equipped=f;equipped.emptyOtherHand=false;h.reconcile(3,equipped);
    assert(h.snapshot().contents==BP::Contents::RestingEmpty);
    for(unsigned i=0;i<N::capacity;++i)state(i);
    auto raw=W::encode(W::intent(state(1),state(1).ack+1,BP::Action::PickUp,g));
    for(size_t n=0;n<raw.size();++n)assert(!W::decodeIntent(std::string_view(raw).substr(0,n)));
    raw.push_back(0);assert(!W::decodeIntent(raw));
    auto malformed=W::intent(state(1),state(1).ack+1,BP::Action::PickUp,{std::numeric_limits<float>::quiet_NaN(),0,0});
    assert(W::encode(malformed).empty());
    malformed.action=BP::Action::Abandon;malformed.aim={1,0,0};assert(W::encode(malformed).empty());
    std::cout<<"BarPintOnline 4 independent authenticated recipients, single shared glass, exact route/yaw, token/epoch/revision/sequence, duplicate/reconnect, modal and item release; malformed/foreign state rejection PASS\n";
}

