#include "CatWire.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <tuple>
using namespace Poker3D;
using namespace Poker3D::Net;
int main() {
    const auto need=[](bool ok,const char* why) {if(!ok) throw std::runtime_error(why);};
    try {
        using S=CatBehavior::State;
        using M=CatMotion;
        need(!playableCatMotion(M::Squat) && !playableCatMotion(M::TurnLeft) &&
             !playableCatMotion(M::LandHeavy),"dormant clips allocated");
        need(CatVariety::pickRare(true,4,0,0,0,M::Idle)==M::Idle &&
             CatVariety::pickRare(false,2,0,0,0,M::Idle)==M::Idle &&
             CatVariety::pickRare(false,4,1,0,0,M::Idle)==M::Idle &&
             CatVariety::pickRare(false,4,0,.2f,0,M::Idle)==M::Idle,"rare policy bypass");
        need(CatVariety::pickRare(false,4,0,0,0,M::Idle)==M::Dance &&
             CatVariety::pickRare(false,4,0,0,0,M::Dance)!=M::Dance,"rare fallback or repeat");
        unsigned naps=0, chains=0, rarePlays=0;
        std::set<std::tuple<float,float>> napLocations;
        std::set<M> rareClips, ambientClips;
        for(unsigned seed:{1u,19u,9835u}) {
            CatBehavior cat(false,seed);
            CatReplica guest;
            M past=M::Idle,lastRare=M::Idle;
            S pastState=cat.state;
            unsigned priorGoal=cat.patrolGoal(), sleepFrames=0;
            float clock=0.f,lastRareAt=-1000.f;
            glm::vec3 currentNap{};
            for(unsigned frame=0;frame<90000;++frame) {
                constexpr float step=.05f;
                const bool hand=frame%1000<150;
                cat.tick(step,hand,false); clock+=step;
                const auto f=catFrame(cat);
                CatFrame echo;
                need(decodeCat(encodeCat(f),echo) && echo.motion==f.motion,"host wire roundtrip");
                guest.receive(echo);
                guest.tick(step);
                need(guest.sample().motion==f.motion,"guest did not play host clip");
                need(CatBehavior::usable(f.pos) && f.pos.y==0.f,"patrol left safe ground");
                if(cat.state==S::Roam && pastState==S::Roam && priorGoal!=cat.patrolGoal()) ++chains;
                if(f.motion==M::Sleep) {
                    if(past!=M::Sleep) {
                        need(past==M::GoToSleep,"nap missing transition");
                        currentNap=f.pos;
                        ++naps;
                        napLocations.emplace(f.pos.x,f.pos.z);
                    }
                    need(f.pos==currentNap,"sleep drifts");
                    ++sleepFrames;
                } else if(past==M::Sleep) {
                    need(f.motion==M::WakeUp && sleepFrames*step>=15.95f && sleepFrames*step<=32.05f,
                         "nap length or wake transition wrong");
                    sleepFrames=0;
                }
                if(f.motion==M::SeatedIdle) need(past==M::SitDown || past==M::SeatedIdle,"sit transition");
                if(f.motion==M::StandUp) need(past==M::SeatedIdle || past==M::StandUp,"stand transition");
                const auto target=[&](glm::vec3 p,float d) {
                    return glm::distance(f.pos+glm::vec3(std::sin(f.yaw),0.f,std::cos(f.yaw))*d,p)<.001f;
                };
                if(f.motion==M::Eat) need(target(CatBehavior::foodProp,.275f),"food alignment");
                if(f.motion==M::Drink) need(target(CatBehavior::waterProp,.275f),"water alignment");
                if(f.motion==M::MousePlay) need(target(CatBehavior::mouseProp,.445f),"mouse play alignment");
                if(f.motion==M::MouseSwat || f.motion==M::MouseLoop)
                    need(target(CatBehavior::mouseProp,.29f),"mouse contact alignment");
                need(f.motion!=M::Laugh,"unprompted laugh");
                ambientClips.insert(f.motion);
                if(f.motion!=past && std::find(CatVariety::rare.begin(),CatVariety::rare.end(),f.motion)!=CatVariety::rare.end()) {
                    need(f.motion!=lastRare && clock-lastRareAt>=149.9f,"rare repeat/cooldown");
                    ++rarePlays; rareClips.insert(f.motion); lastRare=f.motion; lastRareAt=clock;
                }
                past=f.motion; pastState=cat.state; priorGoal=cat.patrolGoal();
            }
        }
        need(naps>=6 && napLocations.size()>=3 && chains>=5,"not enough patrol/nap variety");
        need(rarePlays>=3 && rareClips.size()==3,"rare motions not exercised");
        for(auto m:{M::Walk,M::Run,M::Eat,M::Drink,M::MousePlay,M::MouseLoop,M::MouseSwat,
                     M::Stretch,M::LickPaw,M::WashFace,M::GroomBody})
            need(ambientClips.contains(m),"missing ordinary motion");
        CatBehavior badBeat;
        badBeat.laugh(); badBeat.tick(.05f,false,false);
        need(badBeat.motion()==M::Laugh,"bad-beat laugh event missing");
        auto unrenderable=catFrame(badBeat);
        unrenderable.motion=M::TurnRight;
        CatFrame f;
        need(!decodeCat(encodeCat(unrenderable),f),"dormant motion reached guest renderer");
        auto oldProtocol=hello(); oldProtocol[3]=char(0x15);
        need(otherProtocol(oldProtocol) && !decodeHello(oldProtocol),"old Steam build accepted");
        std::printf("Gunther v053 PASS: %u naps at %zu spots, %u chained routes, %u rare plays (%zu clips); safe ground, tested pet/wire separately.\n",
                    naps,napLocations.size(),chains,rarePlays,rareClips.size());
    } catch(const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what()); return 1;
    }
}
