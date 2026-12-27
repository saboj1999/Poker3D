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
        if constexpr(fullGuntherV059) {
            unsigned end=0;
            for(unsigned i=0;i<static_cast<unsigned>(M::Count);++i) {
                const auto m=static_cast<M>(i);const auto c=catClip(m);
                need(playableCatMotion(m)&&c.count>=2&&c.first==end,"missing or noncontiguous full motion");
                need(catFrameIndex(m,0.f)==c.first && catFrameIndex(m,1.f)==c.first+c.count-1 &&
                     catFrameIndex(m,.5f)==c.first+(c.count/2),"frame selection");
                CatFrame src{};src.motion=m;src.phase=.5f;
                CatFrame decoded;CatReplica replica;
                need(decodeCat(encodeCat(src),decoded)&&decoded.motion==m&&decoded.phase==.5f,"all35 wire roundtrip");
                replica.receive(decoded); replica.tick(.05f);
                need(replica.sample().motion==m && replica.sample().phase==.5f,"all35 guest sample");
                end+=c.count;
            }
            need(end==1596 && catClip(M::Dance).first==1024 && catClip(M::Dance).count==161,"v059 exact dance range");
            CatFrame invalid{};invalid.motion=M::Count;CatFrame dst;
            need(!decodeCat(encodeCat(invalid),dst),"sentinel motion accepted");
            invalid.motion=M::Idle;invalid.phase=-.1f;
            need(!decodeCat(encodeCat(invalid),dst),"invalid phase accepted");
            invalid.phase=1.1f;need(!decodeCat(encodeCat(invalid),dst),"invalid phase accepted");
            auto old=hello();old[3]=char(0x22);need(otherProtocol(old)&&!decodeHello(old),"release baseline peer accepted");
            old[3]=char(0x1d);need(otherProtocol(old)&&!decodeHello(old),"older baseline peer accepted");
        } else need(!playableCatMotion(M::Squat) && !playableCatMotion(M::TurnLeft) &&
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
        std::printf("Observed deterministic ordinary/rare motion IDs:");
        for(auto m:ambientClips) std::printf(" %u",static_cast<unsigned>(m));
        std::printf("\n");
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
        need(decodeCat(encodeCat(unrenderable),f)==fullGuntherV059,"unexpected turn wire validity");
        if constexpr(fullGuntherV059) {
            // Disturbance at an actual statically usable open floor point.
            glm::vec3 safe{};bool found=false;
            for(float x=-3.9f;x<=3.9f&&!found;x+=.10f) for(float z=-3.5f;z<=3.5f&&!found;z+=.10f)
                if(CatBehavior::hasMotionClearance({x,0,z},.36f)) {safe={x,0,z};found=true;}
            need(found,"no startle clearance site");
            CatBehavior startle(false);startle.position=safe;
            startle.tick(.05f,false,true);
            need(startle.motion()==M::Startle && startle.position==safe,"stationary startle failed");
            for(unsigned i=0;i<37;++i) {startle.tick(.05f,false,true);need(startle.position==safe,"startle moved pivot");}
            startle.tick(.05f,false,true);need(startle.motion()!=M::Startle,"startle restarted while disturbance held");
            CatBehavior duringHand(false);duringHand.position=safe;duringHand.tick(.05f,true,true);
            need(duringHand.motion()!=M::Startle,"startle during hand");
            CatBehavior demo(true);bool landed=false;
            for(unsigned i=0;i<200;++i) {demo.tick(.05f,false,true);if(demo.motion()==M::LandHeavy){landed=true;need(demo.position==CatBehavior::approach,"landing endpoint wrong");}}
            need(landed,"existing table descent missing heavy landing clip");
            need(CatBehavior::authoredQuarterTurn(-1.5707963f,true)==M::TurnLeft &&
                 CatBehavior::authoredQuarterTurn(1.5707963f,true)==M::TurnRight &&
                 CatBehavior::authoredQuarterTurn(-1.5707963f,false)==M::Idle &&
                 CatBehavior::authoredQuarterTurn(.3f,true)==M::Idle,"quarter-turn context");
            need(ambientClips.contains(M::TurnRight),"right turn never scheduled in route fixture");
            CatFrame a{};a.motion=M::TurnRight;a.phase=.999f;
            CatFrame b=a;b.motion=M::Eat;b.phase=0;b.yaw=1.5707963f;
            CatReplica r;r.receive(a);r.tick(.05f);r.receive(b);
            need(std::abs(r.sample().yaw-b.yaw)<.0001f,"turn root yaw applied twice on guest exit");
        }
        auto oldProtocol=hello(); oldProtocol[3]=char(0x15);
        need(otherProtocol(oldProtocol) && !decodeHello(oldProtocol),"old Steam build accepted");
        std::printf("Gunther %s PASS: %u naps at %zu spots, %u chained routes, %u rare plays (%zu clips); safe ground, tested pet/wire separately.\n",
                    fullGuntherV059?"v059 FULL":"v053 BASELINE",naps,napLocations.size(),chains,rarePlays,rareClips.size());
    } catch(const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what()); return 1;
    }
}