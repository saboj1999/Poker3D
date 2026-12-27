#include <cassert>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "RouletteCinematic.h"
#include "RouletteBettingPreview.h"
#include "RouletteSelectorLayout.h"

int main() {
    namespace C=Poker3D::RouletteCinematic;
    namespace R=Poker3D::RoulettePlacement;
    namespace P=Poker3D::RoulettePreview;
    C::View view;
    const C::Pose seat{{0,2,0},0,0,60};
    for(int i=0;i<20;++i) view.update(.05f,true,false);
    assert(view.canPick(false));
    unsigned checked=0;
    for(unsigned table=0;table<2;++table)
    for(const auto size: {glm::ivec4(1280,720,1280,720),glm::ivec4(960,640,960,640),
                         glm::ivec4(720,960,720,960),glm::ivec4(480,640,960,1280),
                         glm::ivec4(1920,1080,3840,2160),glm::ivec4(640,480,640,480),glm::ivec4(3440,1440,3440,1440),
                         glm::ivec4(576,1024,864,1536),glm::ivec4(540,1080,1080,2160)}) {
        const auto pose=view.compose(seat,R::localToWorld({.41f,3.05f,0},table),
                                     R::localToWorld(R::wheelMount,table),float(size.z)/size.w);
        if(size.z>=size.w*4/3) assert(std::abs(pose.fov-46.f)<.001f);
        const float yaw=glm::radians(pose.yaw),pitch=glm::radians(pose.pitch);
        const auto forward=glm::normalize(glm::vec3(std::cos(yaw)*std::cos(pitch),
            std::sin(pitch),std::sin(yaw)*std::cos(pitch)));
        const auto right=glm::normalize(glm::cross(forward,glm::vec3(0,1,0)));
        const auto up=glm::normalize(glm::cross(right,forward));
        auto projection=glm::perspective(glm::radians(pose.fov),float(size.z)/size.w,.1f,500.f);
        projection[1][1]*=-1.f;
        const auto matrix=projection*glm::lookAt(pose.position,pose.position+forward,up);
        const auto project=[&](glm::vec2 p) {
            const auto clip=matrix*glm::vec4(R::localToWorld({p.x,P::feltHeight,p.y},table),1);
            assert(clip.w>0);
            const auto ndc=glm::vec2(clip)/clip.w;
            // Every polygon corner has a safe viewport margin, not just its center.
            assert(std::abs(ndc.x)<.90f && std::abs(ndc.y)<.90f);
            return (ndc+1.f)*glm::vec2(size.x,size.y)*.5f;
        };
        const auto selector=Poker3D::RouletteSelector::Layout::make(size.z,size.w);
        assert(selector.band.y+selector.band.h<=size.w-152*selector.s);
        for(unsigned z=0;z<P::zones.size();++z) {
            const auto& zone=P::zones[z];
            for(unsigned v=0;v<zone.count;++v) {
                const auto corner=project(zone.polygon[v]);
                const auto fb=corner*glm::vec2(float(size.z)/size.x,float(size.w)/size.y);
                assert(fb.y<selector.band.y); // full felt, not just centers, above selector
                assert(!selector.band.contains(fb.x,fb.y));
                const auto nearEdge=glm::mix(zone.center,zone.polygon[v],.95f);
                assert(P::pick(project(nearEdge),{size.x,size.y},{size.z,size.w},
                    pose.position,forward,right,up,pose.fov,table)==int(z));
            }
            assert(P::pick(project(zone.center),{size.x,size.y},{size.z,size.w},
                pose.position,forward,right,up,pose.fov,table)==int(z));
            ++checked;
        }
    }
    // Fully transitioned spin orbit is independent of the new aspect input.
    for(int i=0;i<30;++i) view.update(.05f,true,true);
    const auto a=view.compose(seat,{0,3,0},{0,0,0},16.f/9.f);
    const auto b=view.compose(seat,{0,3,0},{0,0,0},.75f);
    assert(a.position==b.position && a.yaw==b.yaw && a.pitch==b.pitch && a.fov==54.f && b.fov==54.f);
    const float heading=1.20f+30.f*.05f*.44f;
    const glm::vec3 oldEye{std::cos(heading)*.66f,1.05f,std::sin(heading)*.66f};
    const auto oldAim=glm::vec3(0,.145f,0)-oldEye;
    assert(glm::distance(a.position,oldEye)<.00001f);
    assert(std::abs(a.yaw-glm::degrees(std::atan2(oldAim.z,oldAim.x)))<.0001f);
    assert(std::abs(a.pitch-glm::degrees(std::atan2(oldAim.y,.66f)))<.0001f);
    std::cout<<"PASS "<<checked<<" betting centers, all polygon corners, two tables, DPI/narrow viewports; spin unchanged\n";
}
