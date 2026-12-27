#include "CrapsPreview.h"
#include "CasinoInteriorStairs.h"
#include "JukeboxStations.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
#include <queue>
#include <vector>
namespace P=Poker3D::CrapsPreview;
using L=Poker3D::CasinoGameplayLayout;
namespace S=Poker3D::CasinoInteriorStairs;
int main() {
    assert(!P::available([](auto){return false;}));
    assert(P::available([](auto){return true;}));
    for(const auto* model:P::models)
        assert(!P::available([&](auto path){return std::string_view(path)!=model;}));
    for(const auto* texture:P::textures)
        assert(!P::available([&](auto path){return std::string_view(path)!=texture;}));
    assert(P::origin==glm::vec3(43.4f,0.f,8.98f));
    assert(P::blocksFeet(true,P::origin) && !P::blocksFeet(false,P::origin));
    assert(!P::blocksFeet(true,P::origin+glm::vec3(0,5.44f,0)));
    assert(P::blocksCamera(true,P::origin+glm::vec3(0,1.07f,.88f),.03f));
    assert(!P::blocksCamera(true,P::origin+glm::vec3(0,1.07f,0),.03f));
    assert(!P::blocksCamera(false,P::origin+glm::vec3(0,1.07f,.88f),.03f));
    Poker3D::WalkController walk{L::lobbySpawn+glm::vec3(0,S::eyeHeight,0),49,45,{},L::pokerOrigins[1],L::permitsFeet};
    walk.roomSupport=S::support; walk.grandStations=true;
    constexpr int nx=490,nz=315;
    const auto cell=[](glm::vec3 p){
        const auto s=p-L::shellOrigin;const int ix=int(std::floor((s.x+49.f)*5)),iz=int(std::floor((s.z+45.f)*5));
        return ix>=0 && ix<nx && iz>=0 && iz<nz ? ix+nx*iz : -1;
    };
    const auto world=[](int q){return L::shellOrigin+glm::vec3{-48.9f+.2f*float(q%nx),0,-44.9f+.2f*float(q/nx)};};
    const auto valid=[&](glm::vec3 p) {
        const auto eye=p+glm::vec3(0,S::eyeHeight,0);
        const auto support=S::support(eye,eye);
        return support && std::abs(support->y-S::eyeHeight)<.02f && walk.clearGroundProps(p);
    };
    const auto survey=[&](bool preview){
        walk.crapsPreview=preview;
        std::vector<int> d(nx*nz,-1);std::queue<int> q;
        const int k=cell(L::lobbySpawn);assert(k>=0 && valid(world(k)));d[k]=0;q.push(k);
        while(!q.empty()) {
            const int i=q.front();q.pop();
            for(int j:{i-1,i+1,i-nx,i+nx}){
                if(j<0 || j>=int(d.size()) || d[j]>=0 ||
                   ((j==i-1 || j==i+1) && j/nx!=i/nx) || !valid(world(j)) ||
                   !valid((world(j)+world(i))*.5f)) continue;
                d[j]=d[i]+1;q.push(j);
            }
        }
        return d;
    };
    const auto absent=survey(false),present=survey(true);
    unsigned covered=0, disconnected=0;
    for(int i=0;i<int(absent.size());++i)
        if(absent[i]>=0 && present[i]<0) {
            if(P::blocksFeet(true,world(i))) ++covered;
            else ++disconnected;
        }
    assert(covered>50 && !disconnected);
    // Confirm the whole 0.3m body plus perimeter walk route remains over the
    // authored floor; rotate fixture axis only using Blender->game mapping.
    const auto hasRoute=[&](glm::vec3 p){const int k=cell(p);return k>=0 && present[k]>=0 && valid(p);};
    for(const auto& stand:P::stands) {
        for(unsigned i=0;i<=14;++i) {
            const auto p=P::origin+stand+glm::vec3(0,0,std::copysign(.05f*float(i),stand.z));
            assert(hasRoute(p));
            for(const auto& b:P::bodies) {
                const auto delta=glm::abs(p-b.center)-b.half;
                assert(glm::length(glm::max(glm::vec2(delta.x,delta.z),glm::vec2(0)))>=.30f);
            }
        }
    }
    for(float x:{-2.65f,2.65f}) for(float z=-1.52f;z<=1.55f;z+=.08f)
        assert(hasRoute(P::origin+glm::vec3(x,0,z)));
    for(float z:{-1.55f,1.55f}) for(float x=-2.65f;x<=2.65f;x+=.08f)
        assert(hasRoute(P::origin+glm::vec3(x,0,z)));
    for(float x=-2.70f;x<=2.705f;x+=.10f)for(float z=-1.38f;z<=1.38f;z+=.10f) {
        const auto eye=P::origin+glm::vec3(x,S::eyeHeight,z);
        assert(S::support(eye,eye));
    }
    std::cout<<"Regular Craps floor and absence PASS: "<<covered<<" preview hull cells excluded, "
             <<disconnected<<" previously reachable non-hull cells lost; both walkarounds and all five approaches preserved.\n";
}
