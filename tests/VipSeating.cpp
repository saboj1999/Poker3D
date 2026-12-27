#include "CasinoInteriorStairs.h"
#include <array>
#include <cstdlib>
#include <iostream>
namespace Stair=Poker3D::CasinoInteriorStairs;
namespace Vip=Poker3D::VipSeating;
using Poker3D::CasinoGameplayLayout;
bool navigable(float x,float z) {
    const auto v=glm::vec3(x,5.44f+Stair::eyeHeight,z)+CasinoGameplayLayout::shellOrigin;
    return Stair::support(v,v).has_value();
}
int main() {
    unsigned bad=0,seats=0,boxes=0;
    for(const auto& prop:Vip::props) {
        seats+=static_cast<unsigned>(prop.seats.size());
        for(const auto& b:prop.boxes) {
            ++boxes;
            const auto q=Vip::shellBox(prop,b);
            for(float x:{q.min.x,q.max.x}) for(float z:{q.min.z,q.max.z}) {
                const glm::vec3 v{x,5.44f,z};
                if(std::abs(Stair::treadAt(x,z,5.44f)-5.44f)>.015f ||
                    Stair::wallBlocks(v,Stair::upperWalls,"upper wall",nullptr) ||
                    Stair::guardBlocks(v,5.44f,nullptr)) {
                    ++bad; std::cerr<<"Bad floor/wall corner "<<prop.model<<' '<<x<<' '<<z<<'\n';
                }
            }
            const auto center=(q.min+q.max)*.5f;
            if(navigable(center.x,center.z)) {++bad;std::cerr<<"Unexpected footprint walk-through\n";}
        }
        const auto toward=prop.faceWest?-1.35f:1.35f;
        if(!navigable(prop.origin.x+toward,prop.origin.z)) {
            ++bad;std::cerr<<"Bad front approach "<<prop.model<<'\n';
        }
    }
    for(const auto v:std::array<glm::vec2,10>{{
        {-8.55f,8.5f},{8.55f,8.5f},{0,-24.5f},{-39.08f,-12.08f},{-25.75f,-8},{25.75f,-8},
        {-45.65f,-22.f},{-45.65f,-21.3f},{-45.65f,-22.7f},{-43.8f,-22.f}}})
        if(!navigable(v.x,v.y)) {++bad;std::cerr<<"Protected approach "<<v.x<<' '<<v.y<<'\n';}
    unsigned queueSamples=0;
    for(float x=-46.17f;x<=-43.f;x+=.10f) for(float z=-23.61f;z<=-20.4f;z+=.10f) {
        ++queueSamples;
        if(Vip::blocks({x,5.44f,z},5.44f,.35f)) {
            ++bad;std::cerr<<"VIP furniture impedes Reserve cashier public queue\n";
        }
    }
    std::cout << "Reserve cashier queue unaffected: " << queueSamples << " padded samples.\n";
    if(seats!=7 || boxes!=16 || bad) return 1;
    std::cout<<"VIP PASS: 64 real proxy corners on approved v031 floor, 16 blocked centres, 3 front approaches, 10 protected stair/gallery/Reserve Cashier samples, 7 stored seat anchors.\n";
}
