#include "TableFocus.h"
#include "RouletteCinematic.h"
#include "RouletteSeatPose.h"
#include "RouletteBettingPreview.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
namespace F=TableFocus;namespace V=PlayView;namespace R=RoulettePlacement;namespace P=RoulettePreview;namespace C=RouletteCinematic;
struct CameraMath {
    glm::vec3 position{},forward{},right{},up{};float yaw{},pitch{},fov{};
    void updateVectors(){
        const auto Y=glm::radians(yaw),P=glm::radians(pitch);
        forward=glm::normalize(glm::vec3(std::cos(Y)*std::cos(P),std::sin(P),std::sin(Y)*std::cos(P)));
        right=glm::normalize(glm::cross(forward,glm::vec3(0,1,0)));up=glm::normalize(glm::cross(right,forward));
    }
};
bool near(float a,float b){return std::abs(a-b)<.001f;}
bool same(const C::Pose&a,const C::Pose&b){
    return glm::length(a.position-b.position)<.0001f&&std::abs(std::remainder(a.yaw-b.yaw,360.f))<.001f&&near(a.pitch,b.pitch)&&near(a.fov,b.fov);
}
int main(){
    // Actual two live roulette table origins share a translation-only placement
    // with +Z guest aisle. Four physical stools (including east-end rotated
    // seat camera); real HiDPI/viewport pairs incl exact user screenshot.
    constexpr glm::ivec4 sizes[]={
        {1905,1074,1905,1074},{1920,1080,1920,1080},{1280,720,1280,720},{960,540,1920,1080},
        {640,480,640,480},{1024,768,1024,768},{1280,960,1280,960},{720,960,720,960},
        {480,640,960,1280},{3440,1440,3440,1440},{576,1024,864,1536},{540,1080,1080,2160},
        {480,1280,480,1280},{1292,515,1292,515},{1536,864,3840,2160},{2560,1600,2560,1600}};
    unsigned views=0,corners=0,centers=0,edges=0,fences=0,transitions=0,misses=0;
    float minMargin=1e9f;
    for(unsigned table=0;table<R::tableCount;++table)for(unsigned stool=0;stool<4;++stool)for(auto sz:sizes) {
        const auto origin=R::originAt(table);const auto spot=origin+RouletteSeatPose::anchors[stool];
        glm::ivec2 logic{sz.x,sz.y},fb{sz.z,sz.w};
        const float aspect=float(fb.x)/fb.y;
        const auto fitted=F::roulette(origin,spot,fb.x,fb.y);
        const auto canonical=F::roulette(origin,origin+RouletteSeatPose::anchors[0],fb.x,fb.y);
        const C::Pose bet{fitted.basis.eye,fitted.yaw,fitted.pitch,fitted.fov};
        assert(same(bet,{canonical.basis.eye,canonical.yaw,canonical.pitch,canonical.fov}));
        assert(std::abs(bet.yaw+90.f)<.002f&&bet.pitch<-89.0f&&bet.pitch>-90.f&&bet.fov<=110.f);
        CameraMath cam;assert(F::apply(cam,fitted)==fitted.fov);
        assert(glm::length(cam.forward-fitted.basis.forward)<.0001f);
        assert(glm::length(cam.right-fitted.basis.right)<.0001f);
        assert(glm::length(cam.up-fitted.basis.up)<.0001f);
        auto project=glm::perspective(glm::radians(cam.fov),aspect,.1f,500.f);project[1][1]*=-1.f;
        const auto matrix=project*glm::lookAt(cam.position,cam.position+cam.forward,cam.up);
        const auto selector=RouletteSelector::Layout::make(fb.x,fb.y);
        const auto outcome=RouletteHud::OutcomeLayout::make(fb.x,fb.y,4);
        const float topHud=std::max({.12f*fb.y,181.f*selector.s,outcome.y+outcome.h});
        auto px=[&](glm::vec3 p){const auto clip=matrix*glm::vec4(p,1);assert(clip.w>.1f);
            const auto n=glm::vec2(clip)/clip.w;assert(std::abs(n.x)<.926f&&std::abs(n.y)<.92f);
            return (n+1.f)*glm::vec2(fb)*.5f;};
        float xmin=1e9f,xmax=-1e9f;
        // The entire physical betting envelope, no decorative outer body or
        // wheel requirement during betting. Safe top/bottom are actual UI bands.
        for(const auto p:V::corners(F::rouletteFeltBounds(origin))){
            const auto q=px(p);xmin=std::min(xmin,q.x);xmax=std::max(xmax,q.x);
            assert(q.y>=topHud&&q.y<selector.band.y);++corners;
        }
        assert(std::abs((xmin+xmax)*.5f-fb.x*.5f)<.008f*fb.x);
        // Maximize the safe axis (one of width or usable depth binds).
        float ymin=1e9f,ymax=-1e9f;
        for(auto p:V::corners(F::rouletteFeltBounds(origin))){auto q=px(p);ymin=std::min(ymin,q.y);ymax=std::max(ymax,q.y);}
        const float safeTop=topHud;
        assert((xmax-xmin)/fb.x>.905f||(ymax-ymin)/(selector.band.y-safeTop)>.91f);
        auto projectFelt=[&](glm::vec2 p){
            const auto q=px(R::localToWorld({p.x,P::feltHeight,p.y},table));
            assert(q.y>=topHud&&q.y<selector.band.y);
            assert(q.x>=.05f*fb.x&&q.x<=.95f*fb.x); // preserve existing native smoke safety
            minMargin=std::min(minMargin,selector.band.y-q.y);
            return q*glm::vec2(logic)/glm::vec2(fb);
        };
        for(unsigned z=0;z<P::zones.size();++z){
            const auto& zone=P::zones[z];
            auto pick=[&](glm::vec2 point){return P::pick(projectFelt(point),logic,fb,cam.position,cam.forward,cam.right,cam.up,cam.fov,table);};
            assert(pick(zone.center)==int(z));++centers;
            for(unsigned j=0;j<zone.count;++j){
                (void)projectFelt(zone.polygon[j]);
                assert(pick(glm::mix(zone.center,zone.polygon[j],.95f))==int(z));++edges;
                // Confirm additional interior near-edge probes, including actual straight, zero and outside zones (no split/corner target).
                assert(pick(glm::mix(zone.center,zone.polygon[j],.75f))==int(z));++edges;
            }
        }
        // Outside projected felt and on selector area never map to a bet.
        auto out=R::localToWorld({F::rouletteFeltBounds(origin).lo.x-origin.x+.005f,P::feltHeight,.02f},table);
        auto q=px(out)*glm::vec2(logic)/glm::vec2(fb);
        assert(P::pick(q,logic,fb,cam.position,cam.forward,cam.right,cam.up,cam.fov,table)==-1);++misses;
        const auto sc=selector.cells[0];const auto selectorPx=glm::vec2(sc.x+sc.w*.5f,sc.y+sc.h*.5f)*glm::vec2(logic)/glm::vec2(fb);
        assert(P::pick(selectorPx,logic,fb,cam.position,cam.forward,cam.right,cam.up,cam.fov,table)==-1);++misses;
        const C::Pose seat{spot+glm::vec3(0,1.664f,0),RouletteSeatPose::cameraYaw(stool),-18.f,90.f};
        const auto wheel=R::localToWorld(R::wheelMount,table);
        C::View cine;assert(same(cine.composeFitted(seat,bet,wheel),seat));
        cine.update(.05f,true,false);assert(!cine.canPick(false));for(int i=0;i<30;++i)cine.update(.05f,true,false);
        assert(cine.canPick(false));const auto drawn=cine.composeFitted(seat,bet,wheel);assert(same(drawn,bet));
        assert(!cine.matchesDrawn(table,stool,logic,fb,drawn));cine.noteDrawn(true,table,stool,logic,fb,drawn);
        assert(cine.matchesDrawn(table,stool,logic,fb,drawn));
        assert(!cine.matchesDrawn(table,stool,logic+glm::ivec2(1,0),fb,drawn));
        assert(!cine.matchesDrawn(table,stool,logic,fb+glm::ivec2(1,0),drawn));
        assert(!cine.matchesDrawn(1-table,stool,logic,fb,drawn));
        assert(!cine.matchesDrawn(table,(stool+1)%4,logic,fb,drawn));fences+=4;
        for(int i=0;i<30;++i)cine.update(.05f,true,true);
        assert(!cine.canPick(true));const auto spin=cine.composeFitted(seat,bet,wheel);
        assert(near(spin.fov,54.f)&&glm::distance(spin.position,wheel+glm::vec3(0,1.05f,0))<.67f);
        cine.noteDrawn(false,table,stool,logic,fb,spin);assert(!cine.matchesDrawn(table,stool,logic,fb,drawn));
        for(int i=0;i<30;++i)cine.update(.05f,true,false);assert(cine.canPick(false)&&same(cine.composeFitted(seat,bet,wheel),bet));
        for(int i=0;i<30;++i)cine.update(.05f,false,false);assert(!cine.canPick(false)&&same(cine.composeFitted(seat,bet,wheel),seat));
        ++transitions;++views;
    }
    std::cout<<views<<" actual table/seat/viewport views; "<<corners<<" felt envelope corners; "
        <<centers<<" exact center picks; "<<edges<<" edge picks; "<<misses<<" outside-felt rejects; "
        <<fences<<" stale-frame fences; "<<transitions<<" spin/return/seat restorations PASS; min bottom clearance "
        <<minMargin<<" framebuffer px\n";
}
