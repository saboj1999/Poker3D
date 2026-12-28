#include "PinballPlacement.h"
#include "PinballContract.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace P=Poker3D::PinballPlacement;
namespace C=Poker3D::PinballMidnight;
static void demand(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
struct Point {float x,y;};
struct Witness {float x,s,h;};
static Point project(Witness p,float aspect,float fov){
    const auto center=P::origin+glm::vec3(p.x,.94f+.13f*p.s/1.2f+p.h,.60f-p.s);
    const auto dir=glm::normalize(P::viewTarget-P::viewEye);
    const auto right=glm::normalize(glm::cross(dir,glm::vec3(0,1,0)));
    const auto up=glm::cross(right,dir);
    const auto rel=center-P::viewEye;
    const auto denom=2.f*glm::dot(dir,rel)*std::tan(glm::radians(fov)*.5f);
    demand(denom>0,"Board projection behind camera");
    return {.5f+glm::dot(rel,right)/(denom*aspect),.5f-glm::dot(rel,up)/denom};
}
int main(){
    for(const auto [w,h]:std::array{std::array{1920,1080},std::array{1320,850},
        std::array{1280,720},std::array{960,540},std::array{800,600},std::array{480,720},std::array{720,960}}){
        const auto lens=P::fitFov(w,h);
        const float aspect=float(w)/h;
        constexpr std::array bounds{Witness{-.33f,-.045f,.008f},Witness{.33f,-.045f,.008f},
            Witness{-.305f,1.2f,.02f},Witness{.305f,1.2f,.02f},Witness{0,-.04f,.0135f},
            Witness{.27f,.09f,.027f},Witness{.27f,.09f,0.f},Witness{0,1.11f,.022f}};
        const auto nose=project(bounds[0],aspect,lens);
        const auto back=project(bounds[2],aspect,lens);
        for(const auto p:bounds){
            const auto pp=project(p,aspect,lens);
            demand(pp.x>.06f&&pp.x<.94f&&pp.y>.06f&&pp.y<.95f,"Playfield/drain/shooter exceeds safe focus frame");
        }
        demand(nose.y-back.y > (aspect>=1.f?.73f:.56f),"Playfield focused framing too small");
        const auto ball1=project({-.0135f,1.11f,.0135f},aspect,lens);
        const auto ball2=project({.0135f,1.11f,.0135f},aspect,lens);
        const float pixels=(ball2.x-ball1.x)*w;
        demand(pixels>8.f,"Rear ball smaller than eight pixels");
        std::cout<<w<<"x"<<h<<": screen occupied "<<100.f*(nose.y-back.y)<<"%, deepest ball diameter "<<pixels<<"px.\n";
    }
    demand(P::fitFov(0,1080)==P::fov&&P::fitFov(1280,720)==P::fov,"Non-narrow FOV changed");
    std::cout<<"Pinball view PASS: CPU projection only; board, shooter and drain retained throughout.\n";
}
