#include "CasinoGameplayLayout.h"
#include "CasinoArrival.h"
#include "CasinoInteriorStairs.h"
#include "PokerTableLayout.h"
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include "WalkController.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <queue>
#include <vector>
using namespace Poker3D;
using L=CasinoGameplayLayout;
namespace R=RoulettePlacement;
namespace C=ChairCollisions;
struct Target {const char* label; glm::vec3 table; glm::vec3 seat; float retreat;bool end=false;};
int main() {
    constexpr glm::vec3 offset= L::shellOrigin;
    static_assert(L::pokerOrigins[0]==glm::vec3{0,0,0});
    std::vector<C::Box> chairs;
    std::vector<Target> targets;
    constexpr auto roulette=RouletteSeatPose::anchors;
    constexpr std::array<glm::vec3,4> blackjack {{{1.46863f,0,.38925f},{.58073f,0,1.14069f},
        {-.58073f,0,1.14069f},{-1.46863f,0,.38925f}}};
    constexpr std::array<glm::vec3,4> baccarat {{{-1.5186f,0,.70787f},{-.58342f,0,1.23449f},
        {.58342f,0,1.23449f},{1.5186f,0,.70787f}}};
    for(unsigned t=0;t<2;++t) {
        const char* p=t?"P2":"P1";const char* r=t?"R2":"R1";const char* b=t?"B2":"B1";const char* bj=t?"BJ2":"BJ1";
        for(const auto& s:PokerTableLayout::localSeats) {
            const glm::vec3 seat=L::pokerOrigins[t]+s.anchor;
            chairs.push_back(C::poker(seat));targets.push_back({p,L::pokerOrigins[t],seat,.54f});
        }
        for(unsigned i=0;i<roulette.size();++i) {
            const auto seat=R::localToWorld(roulette[i],t);const bool end=i==RouletteSeatPose::endSeat;
            chairs.push_back(C::roulette(seat,end));targets.push_back({r,L::rouletteOrigins[t],seat,.60f,end});
        }
        for(const auto a:blackjack) {
            const auto table=L::cardTableOrigin(1,t),seat=table+a;
            chairs.push_back(C::poker(seat));targets.push_back({bj,table,seat,.54f});
        }
        for(const auto a:baccarat) {
            const auto table=L::cardTableOrigin(0,t),seat=table+a;
            chairs.push_back(C::poker(seat));targets.push_back({b,table,seat,.54f});
        }
    }
    chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
    for(const auto side:{1.f,-1.f}) {
        const auto seat=L::chessOrigin+glm::vec3(0,0,.60f*side);
        chairs.push_back({seat+glm::vec3(0,.478f,.0245f*side),{.24f,.478f,.237f}});
        targets.push_back({"Chess",L::chessOrigin,seat,.57f*side});
    }
    namespace S=CasinoInteriorStairs;
    WalkController walk{L::lobbySpawn+glm::vec3(0,1.464f,0),49.f,45.f,{},L::pokerOrigins[1],L::permitsFeet};
    walk.roomSupport=S::support; walk.chairs=chairs;walk.grandStations=true;
    const auto valid=[&](glm::vec3 p) {
        const auto eye=p+glm::vec3(0,S::eyeHeight,0), support=S::support(eye,eye).value_or(glm::vec3{0});
        return std::abs(support.y-S::eyeHeight)<.02f && walk.clearGroundProps(p);
    };
    // Center each cell on the 0.20 m mask, avoiding discretization boundaries.
    constexpr int nx=490,nz=315;
    const auto cell=[&](glm::vec3 p){
        const auto s=p-offset;const auto x=int(std::floor((s.x+49.f)*5)),z=int(std::floor((s.z+45.f)*5));
        return x<0||x>=nx||z<0||z>=nz?-1:x+nx*z;
    };
    const auto world=[&](int q){return offset+glm::vec3{-48.9f+.2f*float(q%nx),0,-44.9f+.2f*float(q/nx)};};
    std::vector<int> distance(nx*nz,-1);
    std::queue<int> q;
    const auto first=cell(L::lobbySpawn); assert(first>=0 && valid(world(first)));
    distance[first]=0;q.push(first);
    while(!q.empty()){
        int at=q.front();q.pop();
        for(const int delta:{-1,1,-nx,nx}){
            if((delta==-1 && at%nx==0)||(delta==1 && at%nx==nx-1))continue;
            const int n=at+delta;
            if(n<0||n>=int(distance.size())||distance[n]>=0 || !valid(world(n)) ||
                !valid((world(n)+world(at))*.5f)) continue;
            distance[n]=distance[at]+1;q.push(n);
        }
    }
    // Check every playable chair: supported seat, physically accessible approach,
    // table line of sight, egress, and no unauthorized pose overlap.
    const auto pose=[](glm::vec3 feet,bool sitting) {
        Net::Pose p; p.x=feet.x;p.y=feet.y;p.z=feet.z;p.active=true;
        p.scene=Net::PoseScene::Interior;
        p.motion=sitting?Net::seatedPoseMotion:0u;
        return p;
    };
    const auto admit=[&](Net::Pose old,Net::Pose p,std::optional<glm::vec3> chair={}) {
        Net::Pose decoded;
        return Net::decodePose(Net::encodePose(p),decoded) &&
            CasinoArrival::admitPose(1,old,decoded,chair) &&
            C::admitsPose(chairs,CasinoArrival::coordinates(decoded),chair,
                          decoded.motion==Net::seatedPoseMotion);
    };
    unsigned tight=0;
    bool okay=true;
    for(const auto& t:targets){
        const auto soc=t.seat-offset;
        if(!EntrancePreview::walkable(EntrancePreview::Scene::Interior,soc)){std::cerr<<t.label<<" unsupported seat\n";okay=false;continue;}
        if(C::admitsPose(chairs,t.seat,{},false) || !C::admitsPose(chairs,t.seat,t.seat,true)){std::cerr<<t.label<<" missing chair clearance\n";okay=false;continue;}
        int k=-1;
        for(const float dx:{0.f,-.30f,.30f,-.45f,.45f}) {
            const auto approach=t.seat+(t.end?glm::vec3(t.retreat,0,-dx):glm::vec3(dx,0,t.retreat));
            const auto idx=cell(approach);
            if(idx>=0 && distance[idx]>=0 && walk.chairEgress(t.seat,approach,t.end) && valid(approach)) {
                const auto reach=glm::length(approach-t.seat);
                if(reach>1.25f) continue;
                // Nearest-stool selection must not choose a neighbouring physical seat.
                const auto other=std::any_of(targets.begin(),targets.end(),[&](const auto& nearby) {
                    return nearby.table==t.table && nearby.seat!=t.seat && glm::length(nearby.seat-approach)<reach;
                });
                if(!other) {k=idx;break;}
            }
        }
        if(k<0){
            std::cerr<<t.label<<" inaccessible seat at "<<soc.x<<","<<soc.z<<"\\n";okay=false;continue;
        }
        const auto stand=pose(world(k),false);
        const auto sitting=pose(t.seat,true);
        const bool hullOverlaps=!L::permitsFeet(t.seat);
        tight+=hullOverlaps?1u:0u;
        if(!admit(stand,sitting,t.seat) || admit(stand,sitting) ||
           admit(stand,sitting,t.seat+glm::vec3(.11f,0.f,0.f)) ||
           admit(stand,pose(t.seat,false),t.seat) || admit({},sitting,t.seat) ||
           !admit(sitting,stand) ||
           (hullOverlaps && CasinoArrival::admitPose(1,stand,sitting))) {
            std::cerr<<t.label<<" authoritative seat admission or exit failed\n";okay=false;
        }
        std::cout<<t.label<<" seat shell ("<<soc.x<<","<<soc.z<<") world ("<<t.seat.x<<","<<t.seat.z
                 <<") accessible ground route "<<std::fixed<<std::setprecision(1)<<distance[k]*.2f<<" m\n";
    }
    // Distinct ±X circulation branches, door approaches, rear/main stair approaches.
    for(const glm::vec3 s:std::array<glm::vec3,8>{{{-25.4f,0,4.f},{25.9f,0,-16.f},
        {-31.4f,0,-23.f},{31.4f,0,-23.f},{-31.f,0,3.f},{0,0,7.7f},{0,0,-32.f},{-38.5f,0,-9.62f}}}){
        const auto i=cell(s+offset);
        if(i<0||distance[i]<0){std::cerr<<"Gallery waypoint not in component "<<s.x<<","<<s.z<<"\n";okay=false;}
    }
    std::cout<<(okay?"PASS:":"FAIL:")<<" all "<<targets.size()<<" ground chairs, separate table hulls and routed gallery/stair access.\n";
    if(tight!=8u) {std::cerr<<"Unexpected overlapping chair count "<<tight<<"\\n";return 1;}
    return okay?0:1;
}
