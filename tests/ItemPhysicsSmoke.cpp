#include <Caldera/Engine/Caldera.h>
#include <Caldera/Diagnostics/Diagnostics.h>
#include "../src/SoloWorldItems.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
using Engine=Caldera::Engine::Engine;
using World=Poker3D::SoloWorldItems;
void need(bool condition,const char* why) { if(!condition) throw std::runtime_error(why); }
uint32_t mesh(Engine& engine) {
    std::vector<Caldera::Core::Vertex> v{
        {{-.073f,-.073f,0.f},{1,1,1},{0,0,1},{0,0}},
        {{.073f,-.073f,0.f},{1,1,1},{0,0,1},{1,0}},
        {{0.f,.073f,0.f},{1,1,1},{0,0,1},{.5f,1}}
    };
    return engine.addMesh(v,{0,1,2});
}
void fixed(Engine& engine,uint32_t m,glm::vec3 position,glm::vec3 half) {
    auto o=engine.addObject(m);
    const auto id=engine.addBody(position);
    need(id!=INVALID_ID,"static allocation failed");
    o.setPosition(position);
    o.setPhysicsBody(id);
    o.setStatic(true);
    o.setColliderHalfExtents(half);
}
}
int main() {
    try {
        Caldera::Diagnostics::initialize("caldera.toml");
        need(glfwInit()==GLFW_TRUE,"GLFW init");
        glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        Caldera::Core::Window window;
        window.init("Physics smoke (hidden)",320,240);
        need(glfwGetWindowAttrib(window.getWindow(),GLFW_VISIBLE)==GLFW_FALSE,"window not hidden");
        Engine engine;
        engine.init(&window);
        const auto m=mesh(engine);
        need(m!=INVALID_ID,"fixture mesh");
        fixed(engine,m,{0,-.05f,0},{4.5f,.05f,4.f});
        fixed(engine,m,{0,.698f,0},{1.25f,.060f,.60f});
        fixed(engine,m,{4.55f,1.55f,0},{.05f,1.55f,4.f});
        const auto initialScene=engine.getSceneObjectCount();
        World world(engine);
        Poker3D::PrizeSession inventory(3);
        using Inv=Poker3D::PrizeSession;
        std::array<Inv::InstanceId,3> ids{};
        std::array<uint32_t,3> bodies{};
        for(unsigned p=1;p<=3;++p) {
            need(inventory.grantStarter(p)&&inventory.selectSlot(p,0),"starter");
            const auto at=p==1 ? glm::vec3(0,1.60f,0) :
                p==2 ? glm::vec3(-2,1.55f,0):glm::vec3(3.30f,1.42f,0);
            const auto direction=p==3 ? glm::vec3(1,0,0):glm::vec3(0,-1,0);
            need(world.throwHeld(inventory,p,at,direction,4.5f,4.f,m),"throw");
            const auto& e=*world.items()[p-1];
            ids[p-1]=e.transfer.id; bodies[p-1]=e.body;
            need(engine.getBodyPosition(e.body).has_value()&&!inventory.held(p),"ownership changed / native body");
        }
        bool touched[2]{},rebounds[2]{},wallNear=false,wallRebound=false;
        float low[2]{5.f,5.f},wallMax=0.f;
        constexpr float floors[]{.758f,0.f};
        std::array<glm::vec3,3> last{};
        for(unsigned tick=0;tick<228;++tick) {
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
            window.poll();
            engine.update(false);
            for(unsigned i=0;i<3;++i) {
                const auto p=engine.getBodyPosition(bodies[i]);
                need(p.has_value()&&std::isfinite(p->y),"missing body or invalid pose");
                last[i]=*p;
                if(i<2) {
                    low[i]=std::min(low[i],p->y);
                    if(p->y<floors[i]+.115f) touched[i]=true;
                    if(touched[i]&&p->y>low[i]+.055f) rebounds[i]=true;
                } else {
                    wallMax=std::max(wallMax,p->x);
                    if(p->x>4.25f) wallNear=true;
                    if(wallNear&&p->x<wallMax-.12f) wallRebound=true;
                }
            }
        }
        std::cout<<"Table y/min/final="<<low[0]<<"/"<<last[0].y<<" bounce="<<rebounds[0]
            <<"; floor "<<low[1]<<"/"<<last[1].y<<" bounce="<<rebounds[1]
            <<"; wall x/max/final="<<wallMax<<"/"<<last[2].x<<" bounce="<<wallRebound<<'\n'<<std::flush;
        need(rebounds[0]&&low[0]>.69f&&last[0].y>.75f,"table did not sustain bounce");
        need(rebounds[1]&&low[1]>-.04f&&last[1].y<.19f,"floor did not sustain bounce / settle");
        need(wallRebound&&wallMax<4.53f,"wall did not bounce");
        const auto eye=last[0]+glm::vec3(0,0,.48f);
        need(world.aim(eye,{0,0,-1},eye)==0,"aim did not follow native post-throw pose");
        need(world.pickup(0,inventory,1)==World::Pickup::Applied,"post-bounce pickup");
        need(!engine.getBodyPosition(bodies[0])&&inventory.hotbarId(1,0)==ids[0],"pickup identity/body cleanup");
        world.clear();
        need(!engine.getBodyPosition(bodies[1])&&!engine.getBodyPosition(bodies[2])&&
            engine.getSceneObjectCount()==initialScene,"room reset cleanup");
        engine.destroy();
        window.destroy();
        std::cout<<"Native inventory physics PASS (table, floor, wall, aim, stable instance and teardown).\n";
        return 0;
    } catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n'; return 1; }
}
