#pragma once
#include "EntrancePreviewState.h"
#include "CasinoExteriorLayout.h"
#include "NeutralHud.h"
#include <Caldera/Engine/Caldera.h>
#include <chrono>
#include <memory>
#include <filesystem>
#include <stdexcept>
#include <thread>

namespace Poker3D::EntrancePreview {
class SceneObjects {
    struct Object {Caldera::Engine::CalderaObject visual; unsigned body=INVALID_ID;};
    Caldera::Engine::Engine& engine;
    std::vector<Object> objects;
    unsigned groundMesh,wallMesh,doorMesh,colliderMesh;
    unsigned interiorModel=INVALID_ID,exteriorModel=INVALID_ID;

    unsigned quad(glm::vec3 side,glm::vec3 up,glm::vec3 normal,glm::vec3 color,glm::vec3 offset={}) {
        if(glm::dot(glm::cross(side,up),normal)>0.f) up=-up;
        const std::vector<Caldera::Core::Vertex> v{{offset-side-up,color,normal,{0,0}},
            {offset+side-up,color,normal,{1,0}},{offset+side+up,color,normal,{1,1}},{offset-side+up,color,normal,{0,1}}};
        const auto id=engine.addMesh(v,{0,1,2,0,2,3});
        if(id==INVALID_ID) throw std::runtime_error("Entrance preview surface could not be created.");
        return id;
    }
    void surface(unsigned mesh,glm::mat4 transform) {
        auto visual=engine.addObject(mesh);
        if(!visual.hasMesh()) throw std::runtime_error("Entrance preview surface instance failed.");
        visual.setModelMatrix(transform);
        objects.push_back({std::move(visual),INVALID_ID});
    }
    void addCollider(glm::vec3 position,glm::vec3 collider) {
            auto proxy=engine.addObject(colliderMesh);
            const auto body=engine.addBody(position);
            if(!proxy.hasMesh() || body==INVALID_ID) {
                proxy.destroy();
                if(body!=INVALID_ID) engine.removeBody(body);
                throw std::runtime_error("Entrance preview collider failed.");
            }
            proxy.setPosition(position);
            proxy.setPhysicsBody(body);
            proxy.setStatic(true); proxy.setColliderHalfExtents(collider);
            objects.push_back({std::move(proxy),body});
    }
public:
    explicit SceneObjects(Caldera::Engine::Engine& e) : engine(e),
        groundMesh(quad({1,0,0},{0,0,1},{0,1,0},{.53f,.58f,.63f})),
        wallMesh(quad({1,0,0},{0,1,0},{0,0,1},{.60f,.63f,.69f})),
        doorMesh(quad({1,0,0},{0,1,0},{0,0,1},{1.f,.63f,.14f})),
        colliderMesh(quad({.01f,0,0},{0,0,.01f},{0,1,0},{0,0,0},{0,-20.f,0})) {}
    void clear() {
        for(auto it=objects.rbegin();it!=objects.rend();++it) {
            it->visual.destroy();
            if(it->body!=INVALID_ID) engine.removeBody(it->body);
        }
        objects.clear();
    }
    ~SceneObjects() {clear();}
    void replace(Scene scene,const Layout& outdoors) {
        clear();
        const auto& data=layout(scene,outdoors);
        auto& shellModel=scene==Scene::Exterior?exteriorModel:interiorModel;
        const auto matrix=[](glm::vec3 p) {return glm::translate(glm::mat4(1),p);};
        // Placeholder shell has a true static floor/walk bounds; supplied assets
        // can replace the plain visuals while keeping this explicit collision layout.
        if(data.shell && shellModel==INVALID_ID) shellModel=engine.loadModel(data.shell);
        if(data.shell) {
            if(shellModel==INVALID_ID) throw std::runtime_error("Configured preview shell could not be loaded.");
            auto placed=engine.addModel(shellModel);
            if(!placed.hasModel()) throw std::runtime_error("Configured preview shell could not be placed.");
            objects.push_back({std::move(placed),INVALID_ID});
        }
        if(data.shell) {
            // Native floor proxy beneath the visual shell; its walls are enforced by the mesh-derived walk mask.
            if(scene==Scene::Interior) addCollider({0,-.05f,-13.4f},{data.half.x,.05f,31.f});
            else {
                // Mount the static visual shell. Player collision follows the
                // measured height/aisle mask; this proxy is only the debug floor.
                addCollider(data.walkCenter+glm::vec3(0,-.055f,0),
                            {data.half.x,.05f,data.half.z});
            }
        } else {
            surface(groundMesh,glm::scale(matrix({0,0,0}),{data.half.x,1,data.half.z}));
            addCollider({0,-.05f,0},{data.half.x,.05f,data.half.z});
        }
        if(scene==Scene::Interior && !data.shell) {
            for(unsigned side=0;side<4;++side) {
                const bool across=side%2==0;
                const auto sign=side<2?-1.f:1.f;
                const glm::vec3 center{across?0.f:sign*data.half.x,1.50f,across?sign*data.half.z:0.f};
                const glm::vec3 extents=across ? glm::vec3(data.half.x,1.5f,.045f)
                    : glm::vec3(.045f,1.5f,data.half.z);
                const auto azimuth=glm::radians(float(side)*90.f);
                surface(wallMesh,glm::scale(glm::rotate(matrix(center),azimuth,{0,1,0}),
                        {across?data.half.x:data.half.z,1.5f,1}));
                addCollider(center,extents);
            }
        }
        const auto orientation=scene==Scene::Interior?glm::pi<float>():0.f;
        const auto marker=glm::scale(glm::rotate(matrix(data.doorway.center),orientation,{0,1,0}),data.doorway.half);
        if(scene==Scene::Interior || !data.shell) surface(doorMesh,marker);
    }
};

inline constexpr int enterGameplay=75;
inline int run(bool handoff=false) {
    Caldera::Core::Window window;
    Caldera::Core::Camera camera;
    auto owner=std::make_unique<Caldera::Engine::Engine>();
    auto& engine=*owner;
    window.init("Poker3D | Entrance preview",1320,850);
    engine.init(&window);
    engine.setCamera(&camera);
    engine.setAmbientLightStrength(.9f);
    const auto native=window.getWindow();
    glfwSetInputMode(native,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    int result=0;
    {
        SceneObjects objects(engine);
        Transition transition;
        const bool hasExterior=std::filesystem::is_regular_file(authoredExterior.shell);
        const Layout& outdoors=hasExterior ? authoredExterior : exterior;
        if(hasExterior) {
            engine.setAmbientLightStrength(.9f);

        }
        auto feet=layout(transition.scene(),outdoors).spawn;
        const glm::vec3 eyeOffset{0,1.52f,0};
        const auto resetView=[&] {
            const auto& data=layout(transition.scene(),outdoors);
            feet=data.spawn;
            camera.yaw=glm::degrees(std::atan2(data.initialForward.z,data.initialForward.x)); camera.pitch=-8.f;
            camera.position=feet+eyeOffset; camera.updateVectors();
            glfwSetWindowTitle(native,data.title);
        };
        objects.replace(transition.scene(),outdoors);
        resetView();
#ifdef POKER3D_SCREEN_HUD
        NeutralHud hud(engine);
#endif
        double lastX{},lastY{};
        bool hadFocus=false,captured=true,tabArmed=false;
        using Clock=std::chrono::steady_clock;
        auto last=Clock::now();
        while(!glfwWindowShouldClose(native)) {
            glfwPollEvents();
            const auto now=Clock::now();
            const auto dt=std::clamp(std::chrono::duration<float>(now-last).count(),0.f,.05f);
            last=now;
            const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
            const auto down=[&](int key) {return focused && glfwGetKey(native,key)==GLFW_PRESS;};
            if(down(GLFW_KEY_ESCAPE)) break;
            const bool tabDown=down(GLFW_KEY_TAB);
            if(!focused) tabArmed=false;
            else if(!tabDown) tabArmed=true;
            else if(tabArmed) {
                tabArmed=false;
                captured=!captured;
                glfwSetInputMode(native,GLFW_CURSOR,captured?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
                hadFocus=false;
                // Do not allow an E held across mode changes to enter a scene.
                transition.update(0.f,false,false,false);
            }
            const bool gameplay=focused && captured;
            double x{},y{}; glfwGetCursorPos(native,&x,&y);
            if(gameplay && hadFocus && !transition.busy()) {
                camera.yaw+=static_cast<float>(x-lastX)*.10f;
                camera.pitch=std::clamp(camera.pitch-static_cast<float>(y-lastY)*.10f,-85.f,85.f);
                camera.updateVectors();
                const auto forward=glm::normalize(glm::vec3(camera.forward.x,0,camera.forward.z));
                const auto right=glm::vec3(-forward.z,0,forward.x);
                auto wish=forward*float(down(GLFW_KEY_W)-down(GLFW_KEY_S))+
                          right*float(down(GLFW_KEY_D)-down(GLFW_KEY_A));
                if(glm::dot(wish,wish)>.001f) {
                    wish=glm::normalize(wish)*(2.8f*dt);
                    const auto step=[&](glm::vec3 offset) {
                        auto target=feet+offset;
                        if(!walkable(transition.scene(),target,outdoors)) return;
                        if(const auto sample=layout(transition.scene(),outdoors).ground) {
                            target.y=sample(target);
                            if(std::abs(target.y-feet.y)>.30f) return;
                        }
                        feet=target;
                    };
                    step({wish.x,0,0});
                    step({0,0,wish.z});
                }
            }
            lastX=x;lastY=y;hadFocus=gameplay;
            camera.position=feet+eyeOffset;
            const bool eligible=canEnter(transition.scene(),feet,camera.position,camera.forward,outdoors);
            if(const auto next=transition.update(dt,gameplay,down(GLFW_KEY_E),eligible)) {
                if(handoff && *next==Scene::Interior) {result=enterGameplay;break;}
                objects.replace(*next,outdoors);
                resetView();
                hadFocus=false; // Poll a fresh mouse baseline after the teleport.
            }
            engine.setAmbientLightStrength(.90f*(1.f-transition.shade()*.92f));
            engine.update(false);
#ifdef POKER3D_SCREEN_HUD
            int width{},height{}; glfwGetFramebufferSize(native,&width,&height);
            hud.set("entrance.status",transition.busy()?"Entering...":!captured ?
                "Resize the window   Tab: Capture mouse   Esc: Exit" : eligible ?
                (transition.scene()==Scene::Exterior ? "E: Enter casino   Tab: Release mouse" :
                                                       "E: Return outside   Tab: Release mouse") :
                "WASD: Move   Mouse: Look   Tab: Release mouse   Esc: Exit",HudAnchor::BottomLeft,24.f,-24.f);
            hud.draw(width,height);
#endif
            CasinoExteriorBounds::applyViewRange(engine,transition.scene()==Scene::Exterior);
            engine.draw();
            std::this_thread::sleep_until(now+std::chrono::milliseconds(8));
        }
    }
    engine.destroy();
    return result;
}
}
