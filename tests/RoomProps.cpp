#include "WalkController.h"
#include <iostream>
int main(){
    using namespace Poker3D;
    WalkController w{{0,1.46f,2.12f},4.5f,4.f};
    if(!w.usable(w.eye) || !w.usable({0,1.46f,-3.5f})) return 1;
    for(unsigned propIndex=0;propIndex<roomProps.size()-1;++propIndex) {
        const auto& p=roomProps[propIndex];
        const auto front=p.floorOrigin.z+p.halfSize.z;
        if(w.usable({p.floorOrigin.x,1.46f,front+.10f}) ||
           !w.usable({p.floorOrigin.x,1.46f,front+.24f}) ||
           !p.blocksCamera(p.center(),.14f) ||
           p.blocksCamera({p.center().x,p.center().y+p.halfSize.y+.15f,p.center().z},.14f)) return 2;
        w.eye={p.floorOrigin.x,1.46f,front+.8f};
        w.velocity={0,0,0};
        for(int i=0;i<100;++i) w.step(1.f/60.f,-90.f,1.f,0.f,3.8f);
        if(w.eye.z<front+.199f || w.eye.z>front+.27f) return 3;
    }
    const auto& booth=roomProps.back();
    const float front=booth.floorOrigin.x-booth.halfSize.x;
    if(w.usable({front-.10f,1.46f,booth.floorOrigin.z}) ||
       !w.usable({front-.24f,1.46f,booth.floorOrigin.z}) ||
       !booth.blocksCamera(booth.center(),.14f)) return 4;
    w.eye={front-.9f,1.46f,booth.floorOrigin.z};
    w.velocity={0,0,0};
    for(int i=0;i<100;++i) w.step(1.f/60.f,0.f,1.f,0.f,3.8f);
    if(w.eye.x>front-.199f || w.eye.x<front-.27f) return 5;
    std::cout << "All three prop boxes stop the walking controller; center aisle stays open.\n";
}
