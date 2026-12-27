#pragma once
#include "AvatarPreview.h"
#include "CapturedLook.h"
#include <iostream>

namespace Poker3D {
// Deterministic diagnostics only; a hidden GLFW window cannot acquire desktop
// focus, so inject known focus/sample state at the same route the callback uses.
struct CapturedLookNativeSmoke {
    static void run(CapturedLook& look,Caldera::Engine::Engine& engine,
                    Caldera::Core::Camera& camera,AvatarPreview& avatars) {
        auto* window=look.window_;
        camera.yaw=0.f;camera.pitch=0.f;camera.mouseSens=.1f;camera.updateVectors();
        const auto sample=[&](double x,double y,bool focused=true,bool raw=false) {
            look.syncMode();look.routeSample(x,y,focused,raw);engine.update(true);
            if(!std::isfinite(camera.yaw) || !std::isfinite(camera.pitch))
                throw std::runtime_error("Native captured look produced a non-finite camera");
        };
        const auto requireYaw=[&](float degrees){
            if(std::abs(camera.yaw-degrees)>.02f)
                throw std::runtime_error("Native camera yaw "+std::to_string(camera.yaw)+" expected "+std::to_string(degrees));
        };
        const auto mode=[&](bool capture) {
            glfwSetInputMode(window,GLFW_CURSOR,capture?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);look.syncMode();
        };
        mode(true);sample(100,100);sample(102,100);requireYaw(.2f);
        sample(7300,100);requireYaw(.2f);
        sample(7302,100);requireYaw(.4f);
        sample(8802,100);requireYaw(150.4f); // Large but genuine motion.
        sample(17802,100,true,true);requireYaw(1050.4f); // Deliberate raw motion.
        mode(false);sample(11,12);sample(500,600);requireYaw(1050.4f);
        mode(true);sample(6600,700);requireYaw(1050.4f);
        CapturedLook::focus(window,GLFW_FALSE);sample(900,500,false);requireYaw(1050.4f);
        CapturedLook::focus(window,GLFW_TRUE);sample(200,300);requireYaw(1050.4f);
        sample(202,300);requireYaw(1050.6f);
        camera.yaw=-90.f;camera.pitch=-9.f;camera.position={0.f,1.7f,3.f};camera.updateVectors();
        const float idleHeading=std::atan2(camera.forward.x,camera.forward.z);
        Net::Room peers{};
        constexpr unsigned remote=1, draws=300, naturalTurnDraws=22u;
        peers[remote]={.85f,0.f,.85f,3.13f,0.f,0,true};
        float lowestLocal=1.f,lowestRemote=1.f;
        const auto forward=[&](unsigned slot) {
            const glm::vec3 v=avatars.players[slot].parts[2].getModelMatrix()[2]; // rendered spine
            const glm::vec2 flat(v.x,v.z);
            if(!(glm::length(flat)>.25f)) throw std::runtime_error("Avatar spine has an invalid forward axis");
            return glm::normalize(flat);
        };
        for(unsigned i=0;i<draws;++i) {
            // Stable camera/body, authored idle across its loop, locomotion,
            // sit/stand and one airborne sequence. Peer yaw only crosses the seam.
            const auto motion=i<190?Motion::Idle:i<223?Motion::Walk:i<238?Motion::Run:
                i<267?Motion::Sit:i<271?Motion::Takeoff:i<278?Motion::Fall:i<285?Motion::Land:Motion::Idle;
            const auto velocity=motion==Motion::Walk?1.5f:motion==Motion::Run?3.5f:0.f;
            const float phase=float(i%7)/6.f;
            peers[remote].yaw=i%2==0?3.13f:-3.13f;
            peers[remote].motion=static_cast<std::uint8_t>(motion);
            peers[remote].phase=motion>=Motion::Takeoff?phase:0.f;
            peers[remote].active=i!=225;
            avatars.advance(1.f/60.f,false,{-0.7f,0.f,.85f},idleHeading,motion,phase,velocity,0,&peers);
            lowestLocal=std::min(lowestLocal,glm::dot(forward(0),glm::vec2(std::sin(idleHeading),std::cos(idleHeading))));
            if(peers[remote].active) lowestRemote=std::min(lowestRemote,glm::dot(forward(remote),glm::vec2(0,-1)));
            glfwPollEvents();engine.update(false);engine.draw();
        }
        if(lowestLocal<.72f || lowestRemote<.72f)
            throw std::runtime_error("Avatar turned beyond expected authored range: local "+
                std::to_string(lowestLocal)+", remote "+std::to_string(lowestRemote));
        peers[remote].yaw=1.57079633f;
        for(unsigned i=0;i<naturalTurnDraws;++i) {
            avatars.advance(1.f/60.f,false,{-0.7f,0.f,.85f},idleHeading,Motion::Idle,0.f,0.f,0,&peers);
            if(i==0 && (forward(remote).x<=.1f || forward(remote).x>=.8f))
                throw std::runtime_error("An established remote's normal 90-degree turn snapped or was swallowed");
            glfwPollEvents();engine.update(false);engine.draw();
        }
        if(forward(remote).x<.98f)
            throw std::runtime_error("An established remote's intended turn did not converge");
        std::cout<<"Native captured-look PASS: discontinuity/focus/recapture, large and raw mouse movement; "
            <<draws+naturalTurnDraws<<" hidden Vulkan draws, fixed camera in seven motions; first/rejoined replica, +/-pi seam and normal turn, "
            <<"minimum forward agreement "<<lowestLocal<<"/"<<lowestRemote<<".\n";
    }
};
}
