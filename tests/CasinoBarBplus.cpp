// Run with project's normal GLM include path (no Caldera renderer needed).
#include "../src/CasinoInteriorStairs.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string_view>
using namespace Poker3D;
using L=CasinoGameplayLayout;
using namespace CasinoBars;
static bool near(float a,float b){return std::abs(a-b)<.0001f;}
static bool walk(float x,float z){return L::permitsFeet(L::shellOrigin+glm::vec3{x,0,z});}
int main(){
    assert(visuals.size()==14 && bodies.size()==11 && L::shellModules.size()==28);
    assert(near(visuals[0].local.z,-37.65f) && near(visuals[1].local.x,1.f) && near(visuals[1].local.z,-40.85f));
    assert(near(rearAssemblyRoot.z-2.45f,backbarRoot.z));
    for(unsigned i:{3u,6u}){const auto& b=bodies[i];assert(near(std::abs(b.center.x),4.635f)&&near(b.center.z,-38.055f));assert(near(b.half.x,.04f)&&near(b.half.z,.105f));assert(near(b.center.y-b.half.y,1.083f)&&near(b.center.y+b.half.y,1.1094f));}
    assert(near(visuals[3].local.z,-38.115f) && near(visuals[7].local.x,-3.3925f) && near(visuals[7].local.z,-40.51f));
    assert(near(visuals[11].local.z,-38.375f));
    assert(near(visuals[13].local.x,0.f) && near(visuals[13].local.z,0.f));
    // Rev03 removed ground satellite bars; retain Jake's upstairs Reserve only.
    for(const auto& v:visuals) assert(std::string_view(v.model)!=satellite);
    assert(near(centerpieceBackbarOrigin.x,backbarRoot.x) && near(centerpieceBackbarOrigin.z,backbarRoot.z));
    unsigned lowerCount=0; for(const auto* path:L::shellModules) if(std::string_view(path).find("lower-shell")!=std::string_view::npos){++lowerCount;assert(std::string_view(path).find("bar-niche-v004")!=std::string_view::npos);}
    assert(lowerCount==1);
    assert(walk(0,-34.8f)); // old phantom counter position should be free.
    assert(!walk(0,-37.65f) && !walk(1,-40.85f));
    assert(!walk(-4.62f,-38.50f) && !walk(4.62f,-38.50f));
    assert(!walk(1,-41.39f) && !walk(-3.71f,-41.0f) && !walk(5.71f,-41.0f));
    assert(!walk(-3.f,-41.5f)); // removed stockroom cells/occupied pocket.
    assert(walk(-4.5f,-41.5f)); // actual retained stockroom doorway and floor.
    assert(L::permitsFeet(L::lobbySpawn));
    // Explicit right-angle at the existing staff doorway, then back to the stockroom.
    constexpr glm::vec2 route[]={{5.65f,-34.3f},{5.65f,-36.2f},{8.1f,-36.2f},{8.1f,-39.18f},{5.99f,-39.18f},{0,-39.18f},{-4.5f,-39.18f},{-4.5f,-41.5f}};
    unsigned checks=0;
    auto before=L::shellOrigin+glm::vec3{route[0].x,CasinoInteriorStairs::eyeHeight,route[0].y};
    for(unsigned k=1;k<std::size(route);++k){
        auto a=route[k-1],b=route[k]; auto n=unsigned(std::ceil(glm::length(b-a)/.025f));
        for(unsigned j=0;j<=n;++j){const float t=float(j)/float(n);auto p=a+(b-a)*t;
            auto world=L::shellOrigin+glm::vec3{p.x,0,p.y};assert(walk(p.x,p.y));
            const auto supported=CasinoInteriorStairs::support(before,world);assert(supported);before=*supported;
            assert(CasinoInteriorStairs::advertisedGround(world,0,0.f).value_or(-1.f)==0.f);
            ++checks;
        }
    }
    assert(checks>=895);
    assert(!walk(6.95f,-35.0f)); // diagonal would pass through actual wall.
    std::cout<<checks<<" B+ route/controller/host-support samples PASS; old bodies free, sealed return and pocket blocked, both existing staff doors retained.\n";
}
