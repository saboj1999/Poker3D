#pragma once
#include "PrizeModelRegistry.h"
#include "CosmeticPropSamples.inl"
#include <Caldera/Engine/Caldera.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <iostream>
#include <stdexcept>
#include <string>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace Poker3D::CosmeticProps {
enum class Prop { HouseSeven, Vesper };
enum class Motion { Accent, Flourish };
using Clock=std::chrono::steady_clock;
inline glm::mat4 sample(Prop prop,Motion motion,float age) {
    const bool first=prop==Prop::HouseSeven;
    const bool accent=motion==Motion::Accent;
    const float fps=first?60.f:30.f;
    const float (*frames)[7]=first
        ? (accent?houseAccent:houseFlourish)
        : (accent?vesperAccent:vesperFlourish);
    const unsigned last=first?(accent?20u:72u):(accent?15u:48u);
    if(!std::isfinite(age) || age<=0.f || age>=float(last)/fps) return glm::mat4(1.f);
    const float cursor=std::min(age*fps,float(last));
    const auto i=static_cast<unsigned>(cursor);
    const auto j=std::min(i+1,last);
    const float t=cursor-float(i);
    const auto& a=frames[i];const auto& b=frames[j];
    const auto d=glm::mix(glm::vec3(a[0],a[1],a[2]),glm::vec3(b[0],b[1],b[2]),t);
    const auto rotation=[](const float (&row)[7]) {return glm::normalize(glm::quat(row[6],row[3],row[4],row[5]));};
    return glm::translate(glm::mat4(1.f),d)*glm::mat4_cast(glm::normalize(glm::slerp(rotation(a),rotation(b),t)));
}
inline glm::mat4 vesperDetail(glm::mat4 shell,Motion motion,float age) {
    const bool accent=motion==Motion::Accent;
    const unsigned end=accent?15u:48u;
    const float* angles=accent?vesperAccentDetail:vesperFlourishDetail;
    if(!std::isfinite(age) || age<=0.f || age>=float(end)/30.f) return shell;
    const float cursor=std::min(age*30.f,float(end));
    const auto i=static_cast<unsigned>(cursor),j=std::min(i+1,end);
    const float turn=glm::mix(angles[i],angles[j],cursor-float(i));
    const glm::vec3 pivot{0.f,.1018756f,-.02771288f};
    return glm::translate(glm::rotate(glm::translate(shell,pivot),glm::radians(turn),{0.f,0.f,1.f}),-pivot);
}
inline glm::mat4 heldAccent(glm::mat4 palm,Clock::time_point started) {
    if(started==Clock::time_point{}) return palm;
    return palm*sample(Prop::HouseSeven,Motion::Accent,std::chrono::duration<float>(Clock::now()-started).count());
}

inline int preview(bool hidden) {
    if(glfwInit()!=GLFW_TRUE) throw std::runtime_error("Prop preview could not initialize.");
    glfwWindowHint(GLFW_VISIBLE,hidden?GLFW_FALSE:GLFW_TRUE);
    Caldera::Core::Window window;
    window.init("Poker3D | Prop art inspector | 1 Accent / 2 Flourish / Esc Close",1000,650);
    auto* native=window.getWindow();
    if(hidden && glfwGetWindowAttrib(native,GLFW_VISIBLE))
        throw std::runtime_error("Prop smoke window was not hidden.");
    auto engine=std::make_unique<Caldera::Engine::Engine>();
    engine->init(&window);
    Caldera::Core::Camera camera;
    camera.position={0.f,.19f,.82f};camera.yaw=-90.f;camera.pitch=-8.f;camera.updateVectors();
    engine->setCamera(&camera);
    engine->addDirectionalLight(false,{0.f,2.f,1.f},{-.35f,-.65f,-1.f},{1.f,.91f,.78f});
    bool motionOneWas=false,motionTwoWas=false;
    const auto find=[&](std::string_view name) {
        const auto* spec=PrizeModels::find(name);
        if(!spec) throw std::runtime_error("Missing prop art registry entry.");
        return spec;
    };
    const auto* house=find("pistol");const auto* vesper=find("vesper");
    const auto first=engine->loadModel(house->path);
    const auto second=engine->loadModel("assets/models/prize-vesper/vesper-shell.glb");
    const auto detail=engine->loadModel("assets/models/prize-vesper/vesper-reel.glb");
    if(first==INVALID_ID || second==INVALID_ID || detail==INVALID_ID)
        throw std::runtime_error("Could not import all prize art parts.");
    auto left=engine->addModel(first),right=engine->addModel(second),trim=engine->addModel(detail);
    if(!left.hasModel() || !right.hasModel() || !trim.hasModel())
        throw std::runtime_error("Could not instantiate all prop parts.");
    const auto sceneCount=engine->getSceneObjectCount();
    const auto base=[](float x,float turn) {
        return glm::rotate(glm::translate(glm::mat4(1.f),{x,.10f,0.f}),turn,{0.f,1.f,0.f});
    };
    const auto a=base(-.20f,.94f),b=base(.20f,.94f);
    auto started=Clock::now()-std::chrono::seconds(2);
    Motion motion=Motion::Accent;
    unsigned frame=0;
    bool changedBoth=false,changedTrim=false;
    const auto present=[](const glm::mat4& palm,glm::vec3 grip,Prop prop,Motion take,float age) {
        return glm::translate(palm*sample(prop,take,age),-grip);
    };
    while(!glfwWindowShouldClose(native) && (!hidden || frame<32)) {
        window.poll();
        if(glfwGetKey(native,GLFW_KEY_ESCAPE)==GLFW_PRESS) break;
        const bool one=glfwGetKey(native,GLFW_KEY_1)==GLFW_PRESS;
        const bool two=glfwGetKey(native,GLFW_KEY_2)==GLFW_PRESS;
        if(one && !motionOneWas) {started=Clock::now();motion=Motion::Accent;}
        if(two && !motionTwoWas) {started=Clock::now();motion=Motion::Flourish;}
        motionOneWas=one;motionTwoWas=two;
        if(hidden) motion=frame<16?Motion::Accent:Motion::Flourish;
        const float age=hidden?float(frame%16)*.12f:std::chrono::duration<float>(Clock::now()-started).count();
        const auto l=present(a,house->grip,Prop::HouseSeven,motion,age);
        const auto r=present(b,vesper->grip,Prop::Vesper,motion,age);
        const auto rr=vesperDetail(r,motion,age);
        left.setModelMatrix(l);right.setModelMatrix(r);trim.setModelMatrix(rr);
        changedTrim|=glm::distance(glm::vec3(rr[0]),glm::vec3(r[0]))>.005f;
        if(hidden) {
            const glm::vec4 pivot{0.f,.1018756f,-.02771288f,1.f};
            if(glm::distance(rr*pivot,r*pivot)>.00001f)
                throw std::runtime_error("Decorative Vesper detail left its authored pivot.");
        }
        if(hidden && frame==0 && (glm::distance(glm::vec3(l*glm::vec4(house->grip,1)),glm::vec3(a[3]))>.00001f ||
                                 glm::distance(glm::vec3(r*glm::vec4(vesper->grip,1)),glm::vec3(b[3]))>.00001f))
            throw std::runtime_error("Neutral prop/model palm registration failed.");
        changedBoth|=glm::distance(glm::vec3(l*glm::vec4(house->grip,1)),glm::vec3(a[3]))>.001f &&
                     glm::distance(glm::vec3(r*glm::vec4(vesper->grip,1)),glm::vec3(b[3]))>.001f;
        engine->draw();
        ++frame;
    }
    if(hidden && (frame!=32 || !changedBoth || !changedTrim || !engine->getLastValidDrawnFrameForCurrentSurface() ||
                  engine->getSceneObjectCount()!=sceneCount))
        throw std::runtime_error("Prop draw, sampled pose change or object reuse check failed.");
    left.destroy();right.destroy();trim.destroy();engine->destroy();window.destroy();
    if(hidden) std::cout<<"Prop art PASS: two authored shells, registered palms, both visual clips and Vesper pivot, 32 hidden frames, fixed object count.\n";
    return 0;
}
}
