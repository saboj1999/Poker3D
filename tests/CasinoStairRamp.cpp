#include "../src/CasinoArrival.h"
#include "../src/WalkController.h"
#include <cassert>
#include <iostream>
#include <vector>
namespace S=Poker3D::CasinoInteriorStairs;
using L=Poker3D::CasinoGameplayLayout;
using V=glm::vec2;
glm::vec3 eye(V p,float h) {return L::shellOrigin+glm::vec3(p.x,h+S::eyeHeight,p.y);}
unsigned samples=0,hostChecks=0;
float route(const char* label,std::vector<V> way,float from,float to) {
    auto prev=eye(way.front(),from);float maxDelta=0.f;
    for(unsigned j=1;j<way.size();++j) {
        const auto a=way[j-1],b=way[j];
        unsigned n=std::max(1u,unsigned(std::ceil(glm::length(b-a)/.018f)));
        for(unsigned i=1;i<=n;++i) {
            auto next=eye(glm::mix(a,b,float(i)/float(n)),0.f);
            S::Rejection reason;
            const auto result=S::supportDetailed(prev,next,&reason);
            if(!result){std::cerr<<label<<" blocked at "<<next.x-L::shellOrigin.x<<","<<next.z-L::shellOrigin.z<<" from "<<prev.y-S::eyeHeight<<" "<<(reason.reason?reason.reason:"unknown")<<" "<<reason.guard<<"\n";std::abort();}
            float h=result->y-S::eyeHeight,old=prev.y-S::eyeHeight;
            maxDelta=std::max(maxDelta,std::abs(h-old));
            if(std::abs(h-old)>.035f){std::cerr<<label<<" discontinuity "<<h-old<<" at "<<next.x-L::shellOrigin.x<<","<<next.z-L::shellOrigin.z<<"\n";std::abort();}
            const auto root=*result-glm::vec3(0,S::eyeHeight,0);
            for(unsigned motion:{0u,1u,2u,4u,5u,6u}) {
                float phase=motion==4u||motion==5u?.35f:.6f;
                float t=motion==4u?phase:motion==5u?1.f+phase:0.f;
                const auto g=S::advertisedGround(root+glm::vec3(0,.70f*t*(2.f-t),0),motion,phase);
                if(!g||std::abs(*g-h)>.001f){std::cerr<<label<<" host mismatch "<<h<<" got "<<(g?*g:-999)<<" motion "<<motion<<" at "<<root.x-L::shellOrigin.x<<","<<root.z-L::shellOrigin.z<<"\n";std::abort();}
                ++hostChecks;
            }
            assert(S::followsRaisedRoute(prev,old,*result,h));
            prev=*result;++samples;
        }
    }
    const float h=prev.y-S::eyeHeight;
    if(std::abs(h-to)>.012f){std::cerr<<label<<" final elevation "<<h<<" expected "<<to<<"\n";std::abort();}
    std::cout<<label<<" max sampled height change "<<maxDelta<<"m PASS\n";return h;
}
int main(){
    for(float sign:{-1.f,1.f}) {
        std::vector<V> path{{0,7.35f},{0,2.32f},{0,1.02f}};
        for(const auto& e:S::grandBranchEdges)path.push_back({sign*(e.ix+e.ox)*.5f,(e.iz+e.oz)*.5f});
        path.push_back({sign*8.55f,6.45f});route(sign<0?"Grand L ascent":"Grand R ascent",path,0,5.44f);
        std::reverse(path.begin(),path.end());route(sign<0?"Grand L descent":"Grand R descent",path,5.44f,0);
    }
    std::vector<V> west{{-39.3f,-9.62f},{-41,-9.62f},{-45,-9.62f},{-45,-12.08f},{-41,-12.08f},{-39.08f,-12.08f}};
    route("West switchback ascent",west,0,5.44f);std::reverse(west.begin(),west.end());route("West switchback descent",west,5.44f,0);
    // Actual 60Hz local controller, not just direct support sampler. Follow
    // exact known west route plus both grand stairs with continuous headings.
    unsigned walkSteps=0;
    const auto controllerRoute=[&](std::vector<V> path,float height,float final){
        Poker3D::WalkController walk{};walk.roomSupport=S::support;
        walk.roomNavigation=L::permitsFeet;walk.grandStations=true;
        walk.eye=eye(path.front(),height);
        for(unsigned j=1;j<path.size();++j){
            const auto target=eye(path[j],0);
            for(unsigned count=0;count<900;++count){
                const glm::vec2 d(target.x-walk.eye.x,target.z-walk.eye.z);float len=glm::length(d);
                if(len<.012f)break;
                auto before=walk.eye;
                walk.step(1.f/60.f,glm::degrees(std::atan2(d.y,d.x)),1.f,0.f,std::min(2.1f,60.f*len));
                if(glm::distance(before,walk.eye)<=.0001f){std::cerr<<"controller stopped "<<path[j].x<<","<<path[j].y<<" at "<<walk.eye.x-L::shellOrigin.x<<","<<walk.eye.z-L::shellOrigin.z<<"\n";std::abort();}
                assert(std::abs(walk.eye.y-before.y)<.045f);++walkSteps;
                assert(count<899);
            }
        }
        assert(std::abs(walk.eye.y-S::eyeHeight-final)<.015f);
    };
    // The controller has real fixture avoidance; for the curved run use the
    // exact shared-edge centerline, for west the previously used Steam route.
    std::reverse(west.begin(),west.end());controllerRoute(west,0,5.44f);std::reverse(west.begin(),west.end());controllerRoute(west,5.44f,0);
    for(float sign:{-1.f,1.f}){
        std::vector<V> path{{0,7.35f},{0,2.32f},{0,1.02f}};
        for(const auto& e:S::grandBranchEdges)path.push_back({sign*(e.ix+e.ox)*.5f,(e.iz+e.oz)*.5f});
        path.push_back({sign*8.55f,6.45f});controllerRoute(path,0,5.44f);std::reverse(path.begin(),path.end());controllerRoute(path,5.44f,0);
    }
    // The paired physical floor repair now closes the exact six old raster
    // gaps. Keep both client support and host validation consistent.
    for(float sign:{-1.f,1.f})for(unsigned q=0;q<3;++q){
        const V center{sign*(15.48f+.4f*q),-18.08f+.72f*q};
        assert(std::abs(S::surfaceAt(center.x,center.y,S::deckRows,S::deckRuns)-5.44f)<.001f);
        assert(std::abs(S::treadAt(center.x,center.y,5.44f)-5.44f)<.001f);
        assert(S::support(eye(center,5.44f),eye(center,5.44f)));
        auto root=eye(center,5.44f)-glm::vec3(0,S::eyeHeight,0);
        assert(S::advertisedGround(root,0,0));
    }
    std::cout<<walkSteps<<" actual 60Hz controller steps; six physically repaired portal positions accepted consistently by local/host PASS\n";
    // No support is created across the open stairwell or between the two west flights.
    assert(!S::followsRaisedRoute(eye({-42.f,-9.62f},1.23f),1.23f,eye({-42.f,-12.08f},4.21f),4.21f));
    assert(!S::followsRaisedRoute(eye({0,4.5f},1.22f),1.22f,eye({0,4.5f},5.44f),5.44f));
    std::cout<<samples<<" continuous samples; "<<hostChecks<<" host standing/walk/run/jump/land/crouch phase checks PASS\n";
}
