#include "NpcNavigation.h"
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
int main(int argc,char** argv){
    assert(argc==2);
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
        auto mesh=NpcNavigation::load(argv[1]);assert(mesh&&mesh->nodeCount()>100000);
        auto corrupt=std::filesystem::path(argv[1]);corrupt+=".runtime-corrupt";
    std::filesystem::copy_file(argv[1],corrupt,std::filesystem::copy_options::overwrite_existing);
    {std::fstream f(corrupt,std::ios::in|std::ios::out|std::ios::binary);
      f.seekg(100);char v=0;f.read(&v,1);v^=1;f.seekp(100);f.write(&v,1);}
    assert(!NpcNavigation::load(corrupt));std::filesystem::remove(corrupt);
    assert(!NpcNavigation::Mesh::load(argv[1],NpcNavigation::expectedFingerprint+1));
    assert(!NpcNavigation::load(std::string(argv[1])+".missing"));
    auto navigate=NpcNavigation::provider(walk,mesh);
    auto live=[&](glm::vec3 a,glm::vec3 b){return NpcNavigation::segment(walk,a,b);};
    const auto goal=L::shellOrigin+glm::vec3{0,0,15.3f};
    const auto upper=L::shellOrigin+glm::vec3{36,5.44f,-19};
    auto raised=navigate(goal,upper);
    assert(raised&&raised->back()==upper&&raised->size()>100);
        auto down=navigate(upper,goal);assert(down&&down->back()==goal);
    unsigned stairFrames=0;
    auto replay=[&](glm::vec3 start,const Path& steps){
        auto at=start;
        for(auto to:steps){
            const auto from=at;const float d=glm::distance(from,to);
            const unsigned frames=std::max(1u,unsigned(std::ceil(d/(1.45f*.05f))));
            for(unsigned frame=1;frame<=frames;++frame){
                auto next=glm::mix(from,to,float(frame)/float(frames));
                assert(live(at,next));at=next;++stairFrames;
            }
        }
        return at;
    };
    assert(replay(goal,*raised)==upper&&replay(upper,*down)==goal);
    std::cout<<"Incremental stair movement replay "<<stairFrames<<" supported steps.\n";
    auto fallback=NpcNavigation::provider(walk,nullptr);
    assert(!fallback(goal,upper));
    std::cout<<"Native SDK cache routed lobby to upper east and back; local fallback cannot cross floors. "<<raised->size()<<" waypoints.\n";
    Roster roster;assert(roster.configure(table,navigate,clear,live,goal));
    unsigned serviceVisits=0;
    const auto serviceTarget=roster.patrons()[1].away;
    constexpr NpcActivities::Actor serviceActor{NpcActivities::ActorKind::Patron,102};
    const std::array<unsigned,1> serviceStools{2};
    auto serviceEligible=[=](auto actor){return actor==serviceActor;};
    auto serviceArrival=[&](auto actor,glm::vec3 feet){return serviceEligible(actor)&&clear(feet)&&glm::distance(feet,serviceTarget)<.02f;};
    assert(roster.registerBreakActivity({9000,true,[&](auto)->std::optional<NpcActivities::Offer>{return NpcActivities::Offer{serviceTarget};},
        serviceEligible,serviceArrival,[&](auto a,glm::vec3 feet){if(!serviceArrival(a,feet))return false;++serviceVisits;return true;},{}},serviceStools));
    assert(!roster.allSeated()&&!roster.mayDeal());
    for(const auto& p:roster.patrons()){
        assert(p.id.value>=101&&p.stool>=1&&p.stool<=3);
        assert(table.acceptsClaim(p.stool,p.approach)&&clear(p.feet));
    }
    bool left=false,back=false,walking=false; float maxAway=0;
    const auto step=[&](bool human,bool hand){
        roster.tick(.05f,human,hand);
        for(const auto& p:roster.patrons()){
            if(!p.seated())assert(clear(p.feet));
            if(p.seated())assert(p.feet==p.seat&&p.activity);
            if(p.walking())assert(p.activity);
            walking|=p.walking();left|=p.phase==Phase::Leaving;
            if(p.stool==1)maxAway=std::max(maxAway,glm::distance(p.feet,p.seat));
        }
        for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)
            assert(glm::distance(roster.patrons()[i].feet,roster.patrons()[j].feet)>.39f);
    };
    for(int i=0;i<1500;++i)step(false,false);
    assert(maxAway>5.f);
    assert(left&&walking&&serviceVisits>0);
    for(int i=0;i<2500;++i){step(true,false);back|=roster.allSeated();}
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
    Roster obstructed;
    bool blockNow=false;
    assert(obstructed.configure(table,navigate,clear,[&](glm::vec3 a,glm::vec3 b){return !blockNow&&live(a,b);}));
    obstructed.tick(.1f,true,false);
    auto before=obstructed.patrons()[0].feet;blockNow=true;
    obstructed.tick(.1f,true,false);
    assert(obstructed.patrons()[0].feet==before&&!obstructed.patrons()[0].seated());
    Roster blocked;
    assert(!blocked.configure(table,[](glm::vec3,glm::vec3)->std::optional<Path>{return {};},clear));
    assert(!blocked.allSeated());
    std::cout<<"NPC max excursion "<<maxAway<<"m. NPC practice: "<<checks<<" supported/clear checks, autonomous approach-wait-leave-return, distinct identity and path separation, "<<actions<<" legal poker actions, full ledger conservation. PASS\n";
}
