#include "../src/SceneCollisionDebug.h"
#include <array>
#include <iostream>
#include <stdexcept>

int main() {
    namespace D=Poker3D::SceneCollisionDebug;
    unsigned perimeter=0, raised=0;
    D::contour({3,2,-2.f,4.f,.5f},[](unsigned z,auto& row) {
        row[0]=0; row[1]=0;
        if(z==1) row[2]=25;
    },[&](glm::vec3 a,glm::vec3 b,short lo,short hi) {
        if(a==b || lo==hi || a.y!=b.y) throw std::logic_error("invalid contour");
        if((lo==0 && hi==25) || (hi==0 && lo==25)) {
            if(a.x!=-1.f || b.x!=-1.f || a.z!=4.5f || b.z!=5.f || a.y!=.25f)
                throw std::logic_error("raised edge not on the true grid boundary");
            ++raised;
        } else ++perimeter;
    });
    if(perimeter!=8 || raised!=1) throw std::logic_error("contour emitted missing or shared edges");
    std::array<unsigned,3> interior{};
    unsigned outdoors=0;
    const auto valid=[](glm::vec3 a,glm::vec3 b) {
        return a!=b && std::isfinite(a.x+a.y+a.z+b.x+b.y+b.z);
    };
    D::interior([&](auto a,auto b,D::Layer layer) {
        if(!valid(a,b)) throw std::logic_error("invalid interior segment");
        ++interior.at(static_cast<unsigned>(layer));
    });
    D::exterior([&](auto a,auto b,D::Layer layer) {
        if(!valid(a,b) || layer!=D::Layer::Floor) throw std::logic_error("invalid exterior segment");
        ++outdoors;
    });
    for(unsigned count:interior) if(!count || count>100000) return 1;
    if(!outdoors || outdoors>100000) return 1;
    std::cout<<"Collision contours PASS: "<<interior[0]<<" floor, "<<interior[1]<<" raised, "
             <<interior[2]<<" barriers, "<<outdoors<<" exterior.\n";
}
