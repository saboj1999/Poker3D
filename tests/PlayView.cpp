#include "PlayView.h"
#include "CardTableLook.h"
#include "SlotCabinetLayout.h"
#include "PokerTableLayout.h"
#include <cassert>
#include <iostream>
#include <iomanip>
#include <vector>
using namespace Poker3D;
namespace V=PlayView;
namespace C=Slots::Cabinet;
struct Camera {glm::vec3 position{},forward{},right{},up{};float yaw{},pitch{};};
int main(){
    constexpr std::array ratios{2.38889f,16.f/9,4.f/3,1.f,.75f,.5625f,.5f};
    unsigned boxChecks=0,buttonChecks=0,tableChecks=0;
    C::enabled=true;
    for(unsigned id=0;id<C::instances.size();++id){
        const auto basis=V::look(C::closeupEye(id),C::closeupTarget(id));
        const auto pts=C::closeupPoints(id);
        for(float ratio:ratios){
            const float fov=C::closeupFov(id,ratio);
            assert(std::isfinite(fov)&&fov>=32&&fov<=110);
            for(auto pt:pts){
                auto p=V::project(basis,pt,fov,ratio);
                assert(std::abs(p.x)<=.821f&&std::abs(p.y)<=.731f);
                ++boxChecks;
            }
            for(unsigned b=0;b<6;++b){
                const auto& button=C::design(id).buttons[b];
                auto p=C::toWorld(id,(button.box.min+button.box.max)*.5f+button.pivot);
                auto ndc=V::project(basis,p,fov,ratio);
                auto hit=C::pickControl(id,basis.eye,V::ray(basis,ndc,fov,ratio));
                assert(hit&&*hit==b);++buttonChecks;
            }
        }
        if(id<12)std::cout<<C::design(id).name<<" 16:9 "<<std::fixed<<std::setprecision(1)<<C::closeupFov(id,16.f/9)<<" deg; 3:4 "<<C::closeupFov(id,.75f)<<" deg\n";
    }
    const std::array bjSeats{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)};
    const std::array bacSeats{glm::vec3(-1.5186f,0,.70787f),glm::vec3(-.58342f,0,1.23449f),glm::vec3(.58342f,0,1.23449f),glm::vec3(1.5186f,0,.70787f)};
    for(bool bj:{true,false})for(auto seat:bj?bjSeats:bacSeats){
        Camera cam;
        CardTableLook::overhead(cam,{0,.8f,.10f},seat,2.36f);
        auto b=V::basis(cam);
        auto pts=V::corners(V::cardBounds({},bj));
        for(float ratio:ratios){
            auto f=V::fov(b,pts,ratio,32,.80f,.60f);
            for(auto pt:pts){auto p=V::project(b,pt,f,ratio);assert(std::abs(p.x)<=.801f&&std::abs(p.y)<=.601f);++tableChecks;}
        }
    }
    for(float side:{-1.f,1.f}){
        auto b=V::look({0,1.52f,.30f*side},{0,.7844f,0});
        const auto points=V::corners(V::chessBounds({}));
        for(float ratio:ratios){
            auto f=V::fov(b,points,ratio,32,.82f,.68f);
            for(auto pt:points){auto ndc=V::project(b,pt,f,ratio);assert(std::abs(ndc.x)<=.821&&std::abs(ndc.y)<=.681);++tableChecks;}
            for(int rank=0;rank<8;++rank)for(int file=0;file<8;++file){
                glm::vec3 pt{(float(file)-3.5f)*.05f,.7844f,(3.5f-float(rank))*.05f};
                auto ndc=V::project(b,pt,f,ratio);auto d=V::ray(b,ndc,f,ratio);
                auto hit=b.eye+d*((pt.y-b.eye.y)/d.y);assert(glm::length(hit-pt)<.0001f);++tableChecks;
            }
        }
    }
    const std::array own{glm::vec3(-.905f,.75838f,.235f),glm::vec3(-.420f,.75838f,.342f),glm::vec3(.420f,.75838f,.342f),glm::vec3(.905f,.75838f,.235f)};
    const glm::vec3 board(-.062f,.75838f,-.092f);
    for(unsigned i=0;i<4;++i){
        auto seat=PokerTableLayout::localSeats[i].anchor;
        auto b=V::look(seat+glm::vec3(0,1.23f,0),V::pokerAim({},seat,own[i],board));
        for(auto p:{own[i],board}){auto ndc=V::project(b,p,64.f,4.f/3);assert(std::abs(ndc.x)<.80f&&std::abs(ndc.y)<.80f);}
    }
    std::cout<<"Play framing PASS "<<boxChecks<<" actual cabinet corners, "<<buttonChecks<<" all physical control projection roundtrips, "<<tableChecks<<" card and chess points, 4 initial poker views; 7 ratios incl 16:9 & portrait\n";
}
