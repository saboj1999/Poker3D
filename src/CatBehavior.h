#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>
#include "WalkController.h"
namespace Poker3D {
enum class CatMotion { Idle,Walk,Settle,Rise,HopUp,HopDown,Laugh,GoofyWalk,Startle,HopMedium,FloorNap,RollOver,
                       Run,Stretch,SitDown,SeatedIdle,StandUp,MousePlay,MouseSwat,MouseLoop,Eat,Drink,Squat,Count };
struct CatClip { unsigned first,count; float seconds; };
inline constexpr CatClip catClips[]={
#include "../assets/models/room-cat/CatClips.inl"
};
static_assert(std::size(catClips)==static_cast<unsigned>(CatMotion::Count));
inline constexpr bool loopedCatMotion(CatMotion m) {
    return m==CatMotion::Idle || m==CatMotion::Walk || m==CatMotion::GoofyWalk ||
           m==CatMotion::Run || m==CatMotion::SeatedIdle;
}
inline constexpr auto catClip(CatMotion m) {return catClips[static_cast<unsigned>(m)];}
class CatBehavior {
public:
    enum class State { Idle, Roam, Up, Settle, Nap, Rise, Down, FloorSettle, FloorNap, Roll, Laugh, Turn, Activity, Seated, StandUp };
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
    bool table() const { return state==State::Settle || state==State::Nap || (state==State::Rise && !floorRise); }
    bool canPet() const {
        return petCooldown<=0.f && (state==State::Idle || state==State::Roam ||
            state==State::Nap || state==State::FloorNap || state==State::Seated);
    }
    glm::vec3 petPoint() const {return position+glm::vec3(0.f,state==State::Nap||state==State::FloorNap?.24f:.38f,0.f);}
    bool pet() {
        if(!canPet()) return false;
        petCooldown=1.4f;
        if(state==State::Idle) {
            if(++pets%3==0) { rollAfterLying=true; change(State::FloorSettle); }
            else { wait=std::max(wait,1.75f); goofy=true; }
        } else if(state==State::Roam) {
            // Pause the cat, not the player. Keep its waypoint itinerary so it
            // can pick back up once the avatar finishes the short gesture.
            roamingPetPause=.86f;
        } else wait=std::max(wait,3.f);
        return true;
    }
    void laugh() { laughQueued=true; }
    CatMotion motion() const {
        switch(state) {
        case State::Roam: return roamingPetPause>0.f ? CatMotion::Idle :
            running ? CatMotion::Run : goofy ? CatMotion::GoofyWalk : CatMotion::Walk;
        case State::Activity: return activity;
        case State::Seated: return CatMotion::SeatedIdle;
        case State::StandUp: return CatMotion::StandUp;
        case State::Up: return CatMotion::HopUp;
        case State::Settle: case State::Nap: return CatMotion::Settle;
        case State::Rise: return CatMotion::Rise;
        case State::Down: return CatMotion::HopDown;
        case State::FloorSettle: case State::FloorNap: return CatMotion::FloorNap;
        case State::Roll: return CatMotion::RollOver;
        case State::Laugh: return CatMotion::Laugh;
        default:return CatMotion::Idle;
        }
    }
    float phase() const {
        if(state==State::Nap || state==State::FloorNap) return 1.f;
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
        if(laughQueued && (state==State::Idle || state==State::Roam)) {
            laughQueued=false;
            change(State::Laugh);
        }
        switch(state) {
        case State::Idle:
            if((wait-=dt)>0.f) break;
            ++visits;
            wantsPerch=!hand && visits%4==0;
            running=false;
            activity=CatMotion::Idle;
            {
                unsigned goal=wantsPerch?0u:1u+static_cast<unsigned>(random()*float(count-1));
                if(!wantsPerch && visits%2==1) {
                    // Alternate ordinary roaming with distinct, repeatable visits.
                    switch(interest++%9u) {
                    case 0: activity=CatMotion::Stretch; break;
                    case 1: activity=CatMotion::Eat; goal=10; break;
                    case 2: activity=CatMotion::SitDown; break;
                    case 3: activity=CatMotion::MousePlay; goal=11; break;
                    case 4: activity=CatMotion::Drink; goal=13; break;
                    case 5: activity=CatMotion::Squat; goal=14; break;
                    case 6: activity=CatMotion::MouseSwat; goal=15; break;
                    case 7: activity=CatMotion::SitDown; break;
                    case 8: activity=CatMotion::MouseLoop; goal=15; break;
                    }
                } else if(!wantsPerch && visits%4==2 && !goofy) {
                    running=true;
                }
                if(goal==lastGoal && goal!=0 && activity==CatMotion::Idle) goal=goal%(count-1)+1;
                if(!plan(goal)){idle(1.25f);break;}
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
            if(wantsPerch && !hand) {yaw=std::atan2(perch.x-approach.x,perch.z-approach.z);change(State::Up);}
            else if(activity!=CatMotion::Idle) {
                if(activity==CatMotion::Eat || activity==CatMotion::Drink ||
                   activity==CatMotion::MousePlay || activity==CatMotion::MouseSwat || activity==CatMotion::MouseLoop)
                    change(State::Turn);
                else change(State::Activity);
            } else if(random()<.29f) change(State::FloorSettle);
            else idle(2.5f+random()*5.f);
            break;
        }
        case State::Turn: {
            const float target=activity==CatMotion::Eat ? -1.5707963f : activity==CatMotion::Drink ? 1.5707963f : 0.f;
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
                else idle(3.5f+random()*3.f);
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
            if(phase()>=1.f) {wait=5.f+random()*8.f;change(rollAfterLying ? State::Roll : State::FloorNap);rollAfterLying=false;}
            break;
        case State::FloorNap:
            if(disturbance || (wait-=dt)<=0.f) {change(State::Rise); floorRise=true;}
            break;
        case State::Roll:
            if(phase()>=1.f) {wait=2.5f;change(State::FloorNap);}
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
    static bool usable(glm::vec3 p) {
        constexpr WalkController walk{{},4.5f,4.f};
        if(!walk.usable(p)) return false;
        constexpr glm::vec2 stools[]={{-1.46f,.53f},{-.43f,.91f},{.43f,.91f},{1.46f,.53f}};
        for(auto s:stools) if(glm::length(glm::vec2(p.x,p.z)-s)<.44f) return false;
        return true;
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
    unsigned pets=0;
    glm::vec3 destination=approach;

    std::uint32_t seed=0xb7419a2du;
    CatMotion activity=CatMotion::Idle;
    bool wantsPerch=false,goofy=false,floorRise=false,laughQueued=false,running=false,rollAfterLying=false;
    void change(State s) {state=s;elapsed=0.f;roamingPetPause=0.f;}
    void idle(float seconds) {change(State::Idle);wait=seconds;}
    float random() {seed=seed*1664525u+1013904223u;return float(seed>>16)/65536.f;}
};
}
