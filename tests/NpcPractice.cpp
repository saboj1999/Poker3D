#include "NpcPractice.h"
#include "WalkController.h"
#include "CasinoArrival.h"
#include "Holdem.h"
#include "RouletteSeatPose.h"
#include "BaccaratPresentation.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace NpcPractice;
using L=CasinoGameplayLayout;
int main(){
    std::vector<ChairCollisions::Box> chairs;
    PokerTableLayout table{0,L::pokerOrigins[0]};
    for(const auto origin:L::pokerOrigins)for(const auto local:PokerTableLayout::localSeats)
        chairs.push_back(ChairCollisions::poker(origin+local.anchor));
    for(unsigned t=0;t<2;++t) {
        for(unsigned i=0;i<RouletteSeatPose::anchors.size();++i)
            chairs.push_back(ChairCollisions::roulette(L::rouletteOrigins[t]+RouletteSeatPose::anchors[i],i==RouletteSeatPose::endSeat));
        for(auto p:BaccaratPresentation::seats)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(0,t)+p));
        for(glm::vec3 p:{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),
                         glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)})
            chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(1,t)+p));
    }
    chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
    for(float z:{.6245f,-.6245f})chairs.push_back({L::chessOrigin+glm::vec3(0,.478f,z),{.24f,.478f,.237f}});
    WalkController walk{{0,1.464f,0},L::floorHalf.x,L::floorHalf.z};
    walk.roomNavigation=L::permitsFeet;walk.roomSupport=CasinoInteriorStairs::support;
    walk.grandStations=true;walk.chairs=chairs;walk.secondTable=L::pokerOrigins[1];
    walk.crapsPreview=walk.pinballPreview=walk.pinballOnline=walk.bubblePreview=true;
    Slots::Cabinet::enabled=true;
    unsigned checks=0;
    const auto clear=[&](glm::vec3 feet){
        ++checks;auto probe=walk;
        probe.eye=feet+glm::vec3(0,PlayerColliderDebug::standingGuide,0);
        return std::abs(feet.y)<.01f&&probe.usable(probe.eye)&&probe.supportedStep(probe.eye)&&
                    std::abs(probe.eye.y-PlayerColliderDebug::standingGuide)<.02f;
    };
    const auto navigate=[&](glm::vec3 a,glm::vec3 b){return checkedLine(a,b,clear);};
    Roster roster;assert(roster.configure(table,navigate,clear));
    assert(!roster.allSeated()&&!roster.mayDeal());
    for(const auto& p:roster.patrons()){
        assert(p.id.value>=101&&p.stool>=1&&p.stool<=3);
        assert(table.acceptsClaim(p.stool,p.approach)&&clear(p.feet));
    }
    bool left=false,back=false,walking=false;
    const auto step=[&](bool human,bool hand){
        roster.tick(.05f,human,hand);
        for(const auto& p:roster.patrons()){
            if(!p.seated())assert(clear(p.feet));
            if(p.seated())assert(p.feet==p.seat);
            walking|=p.walking();left|=p.phase==Phase::Leaving;
        }
        for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)
            assert(glm::distance(roster.patrons()[i].feet,roster.patrons()[j].feet)>.39f);
    };
    for(int i=0;i<1500;++i)step(false,false);
    assert(left&&walking);
    for(int i=0;i<150;++i){step(true,false);back|=roster.allSeated();}
    assert(back&&roster.allSeated()&&roster.mayDeal());
    // Same actual solo Hold'em engine; patrons can only join after physical
    // admission, and retain their seats even when the human walks away.
    Holdem game;assert(game.startHand(824u));
    for(unsigned i=0;i<4;++i)assert(game.players[i].hole[0].rank>0);
    int actions=0;
    while(game.inHand()){
        assert(game.actor>=0);
        for(int i=0;i<700;++i)step(false,true);
        assert(roster.allSeated());
        const auto decision=game.actor?NpcPractice::decide(game,game.actor,unsigned(actions*17)%100):NpcPractice::Decision{game.toCall()?Action::Call:Action::Check,0};
        assert(game.act(game.actor,decision.action,decision.raiseTo));
        assert(++actions<40);
    }
    int total=0;for(auto p:game.players)total+=p.stack;
    assert(total==4000&&game.street==Street::Complete);
    for(int i=0;i<1200;++i)step(false,false);
    assert(left);
    // A blocked path refuses setup; no synthetic participant silently seats.
    Roster blocked;
    assert(!blocked.configure(table,[](glm::vec3,glm::vec3)->std::optional<Path>{return {};},clear));
    assert(!blocked.allSeated());
    std::cout<<"NPC practice: "<<checks<<" supported/clear checks, autonomous approach-wait-leave-return, distinct identity and path separation, "<<actions<<" legal poker actions, full ledger conservation. PASS\n";
}
