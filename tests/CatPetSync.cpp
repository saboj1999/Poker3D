#include "CatWire.h"
#include "WalkController.h"
#include <iostream>
#include <stdexcept>

int main() {
    using namespace Poker3D;
    using namespace Poker3D::Net;
    const auto check=[](bool result,const char* message) {
        if(!result) throw std::runtime_error(message);
    };
    try {
        CatBehavior host(false);
        const auto target=host.petPoint();
        const auto eye=target+glm::vec3(0.f,.5f,.7f);
        const auto dir=glm::normalize(target-eye);
        check(aimsAtCat(host.position,target,eye,dir,eye),"local accepted aim");
        check(!aimsAtCat(host.position,target,eye,-dir,eye),"wrong direction");
        check(!aimsAtCat(host.position,target,eye,dir,eye+glm::vec3(0,0,1)),"out of reach");
        check(catPetPress(true,true,false,true),"edge accepted");
        check(!catPetPress(true,true,true,true) && !catPetPress(true,true,false,false),
              "held E or menu/focus must not retrigger");
        const Pose player{eye.x,0,eye.z,0,0,0,true};
        const Pose distant{eye.x,0,eye.z+2,0,0,0,true};
        check(!tryPet(host,distant) && tryPet(host,player) && !tryPet(host,player),
              "host range and duplicate cooldown");

        // All AI states accept a nearby pet without interrupting one-shot
        // clips. The host still rejects duplicates, and guests receive the
        // same pettable flag through the existing snapshot format.
        using State=CatBehavior::State;
        constexpr State allStates[]={State::Idle,State::Roam,State::Up,State::Settle,
            State::Nap,State::Rise,State::Down,State::FloorSettle,State::FloorNap,
            State::Roll,State::Laugh,State::Turn,State::Activity,State::Seated,State::StandUp,State::Wake};
        for(const auto state:allStates) {
            CatBehavior cat(false);
            cat.state=state;
            const auto motion=cat.motion();
            const auto phase=cat.phase();
            CatFrame wire;
            check(decodeCat(encodeCat(catFrame(cat)),wire) && wire.pettable,
                  "guest prompt enabled in every AI state");
            check(tryPet(cat,player) && !tryPet(cat,player),"host accepts every clip once");
            check(cat.state==state && (state==State::Roam ||
                  (cat.motion()==motion && cat.phase()==phase)),"pet preserves the active clip");
            check(decodeCat(encodeCat(catFrame(cat,0,1)),wire) && !wire.pettable &&
                  wire.petter==0 && wire.petEvent==1,"guest receives pet and respects cooldown");
        }
        for(const auto jump:{State::Up,State::Down}) {
            CatBehavior baseline(false), petted(false);
            baseline.state=petted.state=jump;
            check(tryPet(petted,player),"pet during hop");
            for(unsigned i=0;i<24;++i) {
                baseline.tick(.05f,false,false);
                petted.tick(.05f,false,false);
                check(petted.state==baseline.state && petted.motion()==baseline.motion() &&
                      petted.position==baseline.position && petted.phase()==baseline.phase(),
                      "pet does not alter jump or landing trajectory");
            }
        }


        // Both actor and cat are moving. The pet request briefly parks the
        // cat on its route without parking the walking avatar or reusing E.
        CatBehavior roaming(false);
        for(unsigned i=0;i<80 && roaming.state!=CatBehavior::State::Roam;++i)
            roaming.tick(.05f,false,false);
        check(roaming.state==CatBehavior::State::Roam&&roaming.canPet(),"walking cat is pettable");
        const auto at=roaming.position;
        WalkController walking{at+glm::vec3(.62f,1.46f,0.f),4.5f,4.f};
        for(unsigned i=0;i<3;++i) walking.step(.016f,90.f,1.f,0.f,2.1f);
        const auto eyeNow=walking.eye;
        check(glm::length(walking.velocity)>.1f,"moving avatar fixture");
        const auto targetNow=roaming.petPoint();
        const bool aim=aimsAtCat(at,targetNow,eyeNow,glm::normalize(targetNow-eyeNow),eyeNow);
        check(catPetPress(aim,true,false,true),"fresh E accepted while actor is moving");
        check(tryPet(roaming,{eyeNow.x,0,eyeNow.z,0,0,1,true}),"host accepts resting or moving actor");
        check(!roaming.canPet() && !roaming.pet() && !catPetPress(aim,true,true,true),"no prompt or repeat cooldown");
        walking.step(.05f,90.f,1.f,0.f,2.1f);
        check(glm::distance(eyeNow,walking.eye)>.01f,"avatar keeps walking during pet");
        for(unsigned i=0;i<10;++i) roaming.tick(.05f,false,false);
        check(roaming.position==at && roaming.motion()==CatMotion::Idle,"cat pauses on route for pet");
        for(unsigned i=0;i<22;++i) roaming.tick(.05f,false,false);
        check(glm::distance(roaming.position,at)>.05f,"cat resumes route");
        CatReplica first,second,late;
        const auto push=[&](CatReplica& replica,CatFrame f) {
            CatFrame decoded;
            check(decodeCat(encodeCat(f),decoded),"authoritative wire round-trip");
            replica.receive(decoded);
        };
        const auto baseline=catFrame(host,0,255);
        const auto guestPet=catFrame(host,2,0);
        for(auto* r:{&first,&second}) {
            push(*r,baseline);
            check(!r->takePet(),"baseline is not historical pet");
            push(*r,guestPet);
            push(*r,guestPet);
            auto replay=r->takePet();
            check(replay && replay->petter==2 && replay->petEvent==0,"correct actor once across wrap");
            push(*r,baseline);
            push(*r,guestPet);
            check(!r->takePet(),"stale or duplicate snapshots replayed");
        }
        push(late,guestPet);
        check(!late.takePet(),"late join replay");
        const auto hostPet=catFrame(host,0,1);
        for(auto* r:{&first,&second,&late}) {
            push(*r,hostPet);
            check(r->takePet().value_or(CatFrame{}).petter==0 && !r->takePet(),"host event not delivered once");
        }
        CatReplica outside;
        outside.receive(baseline,false);
        outside.receive(guestPet,false);
        check(outside.ready && !outside.takePet(),"outdoor pose update without animating");
        outside.receive(guestPet,true);
        check(!outside.takePet(),"re-entry does not play off-scene pet");
        outside.receive(hostPet,true);
        outside.clearPetPresentation();
        outside.receive(hostPet,true);
        check(!outside.takePet(),"pending event cleared on scene change");
        outside.receive(catFrame(host,0,2),true);
        check(outside.takePet().has_value(),"new interior pet still animates");
        std::cout<<"Cat pet PASS: all AI states, unchanged hops, moving actor/cat, focus/edge, authority, two replicas, wrap, late join.\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
