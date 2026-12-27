#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>
#include "WalkController.h"
#include "CasinoGameplayLayout.h"
#include "CatClipContract.h"
namespace Poker3D {
struct CatVariety {
    static constexpr float rareChance=.08f, rareCooldownSeconds=150.f;
    static constexpr std::array rare{CatMotion::Dance,CatMotion::ArchBack,CatMotion::RollOver};
    static constexpr std::array grooming{CatMotion::LickPaw,CatMotion::WashFace,CatMotion::GroomBody};
    static constexpr std::array napSpots{2u,4u,5u,7u,8u,12u};
    static constexpr bool rareSpot(unsigned spot) {
        return spot==4 || spot==5 || spot==7 || spot==8 || spot==12;
    }
    static CatMotion pickRare(bool hand,unsigned spot,float cooldown,float roll,unsigned pick,CatMotion last) {
        if(hand || !rareSpot(spot) || cooldown>0.f || roll>=rareChance) return CatMotion::Idle;
        for(auto i=0u;i<rare.size();++i) {
            const auto selected=rare[(pick%rare.size()+i)%rare.size()];
            if(selected!=last) return selected;
        }
        return CatMotion::Idle;
    }
};
class CatBehavior {
public:
    enum class State { Idle, Roam, Up, Settle, Nap, Rise, Down, FloorSettle, FloorNap, Roll, Laugh, Turn, Activity, Seated, StandUp, Wake };
    static constexpr glm::vec3 foodRoot{-3.10f,0.f,2.10f}, waterRoot{3.05f,0.f,2.39f};
    static constexpr glm::vec3 mouseFar{-1.02f,0.f,3.12f}, mouseClose{-1.02f,0.f,3.275f};
    static constexpr glm::vec3 foodProp=foodRoot+glm::vec3(-.275f,0,0);
    static constexpr glm::vec3 waterProp=waterRoot+glm::vec3(.275f,0,0);
    static constexpr glm::vec3 mouseProp=mouseFar+glm::vec3(0,0,.445f);
    static constexpr glm::vec3 perch{.77f,.761f,-.19f}, approach{1.55f,0.f,-.86f};
    explicit CatBehavior(bool demo=false,std::uint32_t rng=0xb7419a2du):position(demo?perch:approach),state(demo?State::Nap:State::Idle),wait(demo?9.f:3.f),seed(rng) {}
    glm::vec3 position;
    State state;
    float yaw=-1.57f;
    unsigned patrolGoal() const { return lastGoal; }
    bool table() const { return state==State::Settle || state==State::Nap || (state==State::Rise && !floorRise); }
    // Interactability follows the pet cooldown, not the current animation.
    // A pet can play the avatar gesture without interrupting Gunther's clip.
    bool canPet() const { return petCooldown<=0.f; }
    glm::vec3 petPoint() const {return position+glm::vec3(0.f,state==State::Nap||state==State::FloorNap||state==State::FloorSettle||state==State::Roll||state==State::Wake?.24f:.38f,0.f);}
    bool pet() {
        if(!canPet()) return false;
        petCooldown=1.4f;
        if(state==State::Idle) {
            wait=std::max(wait,1.75f); goofy=true;
        } else if(state==State::Roam) {
            // Pause the cat, not the player. Keep its waypoint itinerary so it
            // can pick back up once the avatar finishes the short gesture.
            roamingPetPause=.86f;
        } else if(state==State::Nap || state==State::FloorNap || state==State::Seated) {
            wait=std::max(wait,3.f);
        }
        // Transitional and activity clips stay on their original timeline.
        return true;
    }
    void laugh() { laughQueued=true; }
    CatMotion motion() const {
        switch(state) {
        case State::Roam: return roamingPetPause>0.f ? CatMotion::Idle :
            running ? CatMotion::Run : goofy ? CatMotion::GoofyWalk : CatMotion::Walk;
        case State::Activity: return activity;
        case State::Turn: return fullGuntherV059 ? turnMotion : CatMotion::Idle;
        case State::Seated: return CatMotion::SeatedIdle;
        case State::StandUp: return CatMotion::StandUp;
        case State::Up: return CatMotion::HopUp;
        case State::Settle: case State::Nap: return CatMotion::Settle;
        case State::Rise: return CatMotion::Rise;
        case State::Down: return CatMotion::HopDown;
        case State::FloorSettle: return legacyFloorRest ? CatMotion::FloorNap : CatMotion::GoToSleep;
        case State::FloorNap: return legacyFloorRest ? CatMotion::FloorNap : CatMotion::Sleep;
        case State::Wake: return CatMotion::WakeUp;
        case State::Roll: return CatMotion::RollOver;
        case State::Laugh: return CatMotion::Laugh;
        default:return CatMotion::Idle;
        }
    }
    float phase() const {
        if(state==State::Nap || (state==State::FloorNap && legacyFloorRest)) return 1.f;
        const auto seconds=catClip(motion()).seconds;
        if(loopedCatMotion(motion())) {
            const float rate=state==State::Roam && roamingPetPause<=0.f && !running ?
                (goofy ? .46f/(.348f/1.5f) : .38f/(.32f/1.25f)) : 1.f;
            return std::fmod(elapsed*rate,seconds)/seconds;
        }
        return std::clamp(elapsed/duration(),0.f,1.f);
    }
    void tick(float dt,bool hand,bool disturbance) {
        dt=std::clamp(dt,0.f,.12f); elapsed+=dt; petCooldown=std::max(0.f,petCooldown-dt);
        rareCooldown=std::max(0.f,rareCooldown-dt);
        const bool newDisturbance=disturbance && !wasDisturbance;
        wasDisturbance=disturbance;
        if constexpr(fullGuntherV059) startleCooldown=std::max(0.f,startleCooldown-dt);
        if(laughQueued && (state==State::Idle || state==State::Roam)) {
            laughQueued=false;
            change(State::Laugh);
        }
        switch(state) {
        case State::Idle:
            // In-place Startle is an authored floor-normalized pose. Do not
            // interrupt an active clip, pet, hand, or blocked ground footprint.
            if constexpr(fullGuntherV059) {
                if(newDisturbance && !hand && canPet() && startleCooldown<=0.f && hasMotionClearance(position,.36f)) {
                    activity=CatMotion::Startle;startleCooldown=8.f;change(State::Activity);break;
                }
            }
            if((wait-=dt)>0.f) break;
            ++visits;
            chainRemaining=2;
            napAtGoal=visits%3==0;
            running=false;
            activity=CatMotion::Idle;
            {
                unsigned goal=ordinaryGoal();
                if(napAtGoal) {
                    const auto first=static_cast<unsigned>(random()*float(CatVariety::napSpots.size()));
                    bool picked=false;
                    for(unsigned i=0;i<CatVariety::napSpots.size();++i) {
                        const auto candidate=CatVariety::napSpots[(first+i)%CatVariety::napSpots.size()];
                        if(candidate!=lastNap && candidate!=lastGoal && plan(candidate)) {
                            goal=candidate; picked=true; break;
                        }
                    }
                    if(!picked) napAtGoal=false;
                }
                if(!napAtGoal && visits%2==1) {
                    switch(interest++%8u) {
                    case 0: activity=CatMotion::Stretch; break;
                    case 1: activity=CatMotion::Eat; goal=10; break;
                    case 2: activity=CatMotion::SitDown; break;
                    case 3: activity=CatMotion::MousePlay; goal=11; break;
                    case 4: activity=CatMotion::Drink; goal=13; break;
                    case 5: activity=CatMotion::MouseLoop; goal=15; break;
                    case 6: activity=CatMotion::MouseSwat; goal=15; break;
                    case 7: activity=CatMotion::SitDown; break;
                    }
                } else if(!napAtGoal && visits%4==2 && !goofy) {
                    running=true;
                }
                if(!napAtGoal && !plan(goal)){idle(1.25f);break;}
                lastGoal=goal;
            }
            change(State::Roam); break;

        case State::Roam: {
            if(roamingPetPause>0.f) {
                roamingPetPause=std::max(0.f,roamingPetPause-dt);
                break;
            }
            const auto d=destination-position; const float span=glm::length(d);
            if(span>.01f) yaw+=std::remainder(std::atan2(d.x,d.z)-yaw,6.2831853f)*std::min(1.f,dt*9.f);
            const float step=dt*(running ? 1.08f : goofy ? .46f : .38f);
            if(span>step) {position+=d*(step/span); break;}
            position=destination;
            if(length) {destination=sites[path[--length]];break;}
            goofy=false; running=false;
            if(napAtGoal) {
                lastNap=lastGoal;
                napAtGoal=false;
                legacyFloorRest=false;
                change(State::FloorSettle);
            } else if(activity!=CatMotion::Idle) {
                if(activity==CatMotion::Eat || activity==CatMotion::Drink ||
                   activity==CatMotion::MousePlay || activity==CatMotion::MouseSwat || activity==CatMotion::MouseLoop)
                    beginActivityTurn();
                else change(State::Activity);
            } else {
                // Only an ordinary, completed floor route can roll for a showy clip.
                // Replicas consume the authoritative motion/phase, never reroll.
                const auto rare=(!hand && rareCooldown<=0.f && CatVariety::rareSpot(lastGoal)) ?
                    CatVariety::pickRare(false,lastGoal,rareCooldown,random(),
                        static_cast<unsigned>(random()*float(CatVariety::rare.size())),lastRare) : CatMotion::Idle;
                if(rare!=CatMotion::Idle) {
                    lastRare=rare;
                    rareCooldown=CatVariety::rareCooldownSeconds;
                    if(rare==CatMotion::RollOver) {
                        legacyFloorRest=true;
                        rollAfterLying=true;
                        change(State::FloorSettle);
                    } else {
                        activity=rare;
                        change(State::Activity);
                    }
                } else if(CatVariety::rareSpot(lastGoal) && random()<.14f) {
                    activity=CatVariety::grooming[static_cast<unsigned>(random()*float(CatVariety::grooming.size()))];
                    change(State::Activity);
                } else if(chainRemaining && random()<.30f) {
                    const auto goal=ordinaryGoal();
                    if(plan(goal)) {
                        lastGoal=goal;
                        --chainRemaining;
                        running=random()<.24f;
                        // Keep locomotion phase when chaining; don't snap through Idle.
                    } else idle(2.5f);
                } else idle(2.5f+random()*5.f);
            }
            break;
        }
        case State::Turn: {
            const float target=activityYaw();
            if constexpr(fullGuntherV059) {
                if(turnMotion!=CatMotion::Idle) {
                    // The cache already contains the 90-degree root rotation.
                    // Hold world yaw until the last pose; commit only once.
                    if(phase()>=1.f) {yaw=target;turnMotion=CatMotion::Idle;change(State::Activity);}
                    break;
                }
            }
            const float d=std::remainder(target-yaw,6.2831853f);
            yaw+=std::clamp(d,-dt*7.f,dt*7.f);
            if(std::abs(d)<.03f) { yaw=target; change(State::Activity); }
            break;
        }
        case State::Activity:
            if(phase()>=1.f) {
                if(activity==CatMotion::SitDown) {wait=5.f+random()*5.f; change(State::Seated);}
                else idle(2.5f);
            }
            break;
        case State::Seated:
            if(disturbance || (wait-=dt)<=0.f) change(State::StandUp);
            break;
        case State::StandUp:
            if(phase()>=1.f) idle(1.75f);
            break;
        case State::Up: case State::Down: {
            const bool up=state==State::Up;
            const float t=phase();
            position=glm::mix(up?approach:perch,up?perch:approach,t);
            position.y+=4.f*t*(1.f-t)*(up?.48f:.19f);
            if(t>=1.f) {
                if(up) change(State::Settle);
                else {
                    if constexpr(fullGuntherV059) {
                        if(hasMotionClearance(position,.33f)) {activity=CatMotion::LandHeavy;change(State::Activity);}
                        else idle(3.5f+random()*3.f);
                    } else idle(3.5f+random()*3.f);
                }
            }
            break;
        }
        case State::Settle:
            if(phase()>=1.f) {wait=7.f+random()*12.f;change(disturbance?State::Rise:State::Nap);}
            break;
        case State::Nap:
            if(disturbance || (wait-=dt)<=0.f) change(State::Rise);
            break;
        case State::Rise:
            if(phase()>=1.f) {if(floorRise){floorRise=false;idle(2.5f);} else {yaw=std::atan2(approach.x-perch.x,approach.z-perch.z);change(State::Down);}}
            break;
        case State::FloorSettle:
            if(phase()>=1.f) {
                wait=16.f+random()*16.f;
                if(rollAfterLying) {rareCooldown=CatVariety::rareCooldownSeconds; change(State::Roll);}
                else change(disturbance ? State::Wake : State::FloorNap);
                rollAfterLying=false;
            }
            break;
        case State::FloorNap:
            if(disturbance || (wait-=dt)<=0.f) {
                if(legacyFloorRest) {change(State::Rise); floorRise=true;}
                else change(State::Wake);
            }
            break;
        case State::Wake:
            if(phase()>=1.f) idle(1.8f);
            break;
        case State::Roll:
            if(phase()>=1.f) {wait=4.f;change(State::FloorNap);}
            break;
        case State::Laugh:
            if(phase()>=1.f) idle(2.2f);
            break;
        }
    }
    float duration() const {
        if(state==State::Up) return .95f;
        if(state==State::Down) return .68f;
        if(state==State::Rise) return 1.15f;
        return catClip(motion()).seconds;
    }
private:
    static constexpr std::array<glm::vec3,16> sites{{
        approach,{2.05f,0.f,-.14f},{2.85f,0.f,-.77f},{3.65f,0.f,-1.65f},
        {2.95f,0.f,-2.55f},{1.0f,0.f,-2.60f},{-.65f,0.f,-2.77f},
        {-2.23f,0.f,-2.42f},{-3.45f,0.f,-1.45f},{-2.21f,0.f,.22f},
        foodRoot,mouseFar,{1.29f,0.f,2.60f},waterRoot,{2.66f,0.f,3.26f},mouseClose
    }};
    static constexpr unsigned count=static_cast<unsigned>(sites.size());
    std::array<std::array<bool,count>,count> links() const {
        std::array<std::array<bool,count>,count> result{};
        for(unsigned a=0;a<count;++a) for(unsigned b=a+1;b<count;++b) {
            bool clear=true;
            for(unsigned j=0;j<=40 && clear;++j)
                clear=usable(glm::mix(sites[a],sites[b],static_cast<float>(j)/40.f));
            result[a][b]=result[b][a]=clear;
        }
        return result;
    }
public:
    static CatMotion authoredQuarterTurn(float delta,bool clear) {
        if constexpr(fullGuntherV059) {
            if(clear && std::abs(std::abs(delta)-1.5707963f)<=.03f)
                return delta<0.f ? CatMotion::TurnLeft : CatMotion::TurnRight;
        }
        return CatMotion::Idle;
    }
    static bool hasMotionClearance(glm::vec3 center,float radius) {
        if(center.y!=0.f || !usable(center)) return false;
        // Cover the exported horizontal envelope conservatively with radial
        // controller clearance samples. Actual dynamic player physics still
        // requires a native playtest.
        for(unsigned i=0;i<16;++i) {
            const float a=6.2831853f*float(i)/16.f;
            if(!usable(center+glm::vec3(std::cos(a)*radius,0.f,std::sin(a)*radius))) return false;
        }
        return true;
    }
    static bool usable(glm::vec3 p) {
        if(!CasinoGameplayLayout::permitsFeet(p)) return false;
        constexpr WalkController walk{{},4.5f,4.f};
        if(!walk.usable(p)) return false;
        constexpr glm::vec2 stools[]={{-1.46f,.53f},{-.43f,.91f},{.43f,.91f},{1.46f,.53f}};
        for(auto s:stools) if(glm::length(glm::vec2(p.x,p.z)-s)<.44f) return false;
        return true;
    }
private:
    unsigned ordinaryGoal() {
        const auto goal=1u+static_cast<unsigned>(random()*float(count-1));
        return goal==lastGoal ? goal%(count-1)+1 : goal;
    }
    bool plan(unsigned goal) {
        static const auto graph=links();
        std::array<int,count> previous{};
        previous.fill(-1);
        std::array<unsigned,count> queue{};
        unsigned lo=0,hi=0,nearest=0;
        for(unsigned n=1;n<count;++n) if(glm::distance(position,sites[n])<glm::distance(position,sites[nearest])) nearest=n;
        // If an interrupted walk ended mid-edge, take the nearest reachable node.
        if(glm::distance(position,sites[nearest])>.005f) {
            float best=100.f;
            for(unsigned n=0;n<count;++n) {
                bool ok=true;
                for(unsigned j=0;j<=40 && ok;++j) ok=usable(glm::mix(position,sites[n],static_cast<float>(j)/40.f));
                const float d=glm::distance(position,sites[n]);
                if(ok && d<best){nearest=n;best=d;}
            }
            if(best>=100.f) return false;
        }
        previous[nearest]=static_cast<int>(nearest); queue[hi++]=nearest;
        while(lo<hi && previous[goal]<0) {
            const unsigned n=queue[lo++];
            for(unsigned b=0;b<count;++b) if(graph[n][b] && previous[b]<0) {
                previous[b]=static_cast<int>(n); queue[hi++]=b;
            }
        }
        if(previous[goal]<0) return false;
        unsigned cursor=goal;
        length=0;
        while(cursor!=nearest) { path[length++]=cursor; cursor=static_cast<unsigned>(previous[cursor]); }
        if(glm::distance(position,sites[nearest])>.005f || length==0) path[length++]=nearest;
        destination=sites[path[--length]];
        return true;
    }
    std::array<unsigned,count> path{};
    unsigned length=0,lastGoal=0,visits=0,interest=0;
    float elapsed=0.f,wait=0.f,petCooldown=0.f,roamingPetPause=0.f;
    unsigned lastNap=count,chainRemaining=0;
    float rareCooldown=0.f,startleCooldown=0.f;
    glm::vec3 destination=approach;

    std::uint32_t seed=0xb7419a2du;
    CatMotion activity=CatMotion::Idle,lastRare=CatMotion::Idle,turnMotion=CatMotion::Idle;
    bool goofy=false,floorRise=false,laughQueued=false,running=false,rollAfterLying=false,napAtGoal=false,legacyFloorRest=false,wasDisturbance=false;
    float activityYaw() const {
        return activity==CatMotion::Eat ? -1.5707963f : activity==CatMotion::Drink ? 1.5707963f : 0.f;
    }
    void beginActivityTurn() {
        turnMotion=CatMotion::Idle;
        if constexpr(fullGuntherV059) {
            const float delta=std::remainder(activityYaw()-yaw,6.2831853f);
            // Only use exact authored quarter-turns. Other angles use the
            // pre-existing smooth world-space alignment.
            if(std::abs(std::abs(delta)-1.5707963f)<=.03f)
                turnMotion=authoredQuarterTurn(delta,hasMotionClearance(position,.34f));
        }
        change(State::Turn);
    }
    void change(State s) {state=s;elapsed=0.f;roamingPetPause=0.f;}
    void idle(float seconds) {change(State::Idle);wait=seconds;}
    float random() {seed=seed*1664525u+1013904223u;return float(seed>>16)/65536.f;}
};
}
