#include "TableFocus.h"
#include "HoldZoom.h"
#include "PokerTableLayout.h"
#include "RouletteCinematic.h"
#include "RouletteSeatPose.h"
#include "RouletteBettingPreview.h"
#include <Caldera/Core/Camera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
namespace F=TableFocus;namespace R=RoulettePlacement;namespace P=RoulettePreview;
namespace C=RouletteCinematic;
using Camera=Caldera::Core::Camera;
constexpr float base=90.f;
bool near(float a,float b){return std::abs(a-b)<.001f;}
bool same(const C::Pose&a,const C::Pose&b) {
 return glm::length(a.position-b.position)<.0001f&&std::abs(std::remainder(a.yaw-b.yaw,360.f))<.001f&&near(a.pitch,b.pitch)&&near(a.fov,b.fov);
}
void apply(Camera& cam,const C::Pose&p){cam.position=p.position;cam.yaw=p.yaw;cam.pitch=p.pitch;cam.fov=p.fov;cam.updateVectors();}
int main(){
 unsigned poker=0,roulette=0,views=0,edge=0,resize=0,returns=0;
 // Test every real seat/table and equivalent solo/host/guest view-selection
 // path. Actual shared runtime hook is checked by TableFocusEntryPoints.py.
 for(unsigned table=0;table<2;++table)for(unsigned stool=0;stool<4;++stool)for(unsigned role=0;role<3;++role){
  PokerTableLayout layout{table,CasinoGameplayLayout::pokerOrigins[table]};
  Camera cam;cam.position=layout.seat(stool).anchor+glm::vec3(0,1.464f,0);
  cam.yaw=73.f+91.f*stool;cam.pitch=-12.f-4.f*stool;cam.fov=64.f;cam.updateVectors();
  const Camera relaxed=cam;
  HoldZoom zoom;
  assert(zoom.update(true,false,base)==base);
  float lens=zoom.update(true,true,base);assert(near(lens,base*.65f));
  const auto dispatch=[&](bool third,bool peek,float f){
    if(F::pokerOverview(true,peek,third,f,base))return F::apply(cam,F::fit(F::Game::Poker,layout.origin,layout.seat(stool).anchor,16.f/9.f));
    return peek?base:f;
  };
  assert(near(dispatch(false,false,lens),base*.65f));
  zoom.scroll(true,2);lens=zoom.update(true,true,base);
  assert(near(dispatch(false,false,lens),base*.55f));
  zoom.scroll(true,-4);lens=zoom.update(true,true,base);
  assert(near(dispatch(false,false,lens),base*.75f));
  // Lens-only draw preserves the freely chosen first-person look/position.
  assert(cam.position==relaxed.position&&cam.yaw==relaxed.yaw&&cam.pitch==relaxed.pitch&&cam.forward==relaxed.forward);
  assert(near(dispatch(false,true,lens),base)); // H/K peeks own their projection.
  assert(!F::pokerOverview(false,false,true,lens,base)); // invalid seat/menu
  const auto overview=dispatch(true,false,lens);
  assert(overview<base&&cam.position!=relaxed.position&&cam.pitch<-40.f);
  cam=relaxed;
  assert(near(dispatch(false,false,zoom.update(true,false,base)),base));
  assert(cam.position==relaxed.position&&cam.yaw==relaxed.yaw&&cam.pitch==relaxed.pitch);
  ++poker;
 }
 constexpr glm::ivec4 sizes[]={
  {1920,1080,1920,1080},{1280,720,1280,720},{960,540,1920,1080},
  {640,480,640,480},{1024,768,1024,768},{1280,960,1280,960},
  {720,960,720,960},{480,640,960,1280},{3440,1440,3440,1440},
  {576,1024,864,1536},{540,1080,1080,2160},{480,1280,480,1280}};
 for(unsigned table=0;table<R::tableCount;++table)for(unsigned stool=0;stool<4;++stool)for(auto size:sizes) {
    const glm::ivec2 logical{size.x,size.y},fb{size.z,size.w};
    const auto origin=R::originAt(table),spot=origin+RouletteSeatPose::anchors[stool];
    HoldZoom zoom;assert(zoom.update(true,false,base)==base);
    const float seatFov=zoom.update(true,true,base);
    assert(near(seatFov,base*.65f));zoom.scroll(true,2);
    assert(near(zoom.update(true,true,base),base*.55f));
    const C::Pose seat{spot+glm::vec3(0,1.664f,0),RouletteSeatPose::cameraYaw(stool),-18.f,base};
    C::View v;
    const auto fitted=F::roulette(origin,spot,fb.x,fb.y);
    const C::Pose bet{fitted.basis.eye,fitted.yaw,fitted.pitch,fitted.fov};
    const auto wheel=R::localToWorld(R::wheelMount,table);
    assert(same(v.composeFitted(seat,bet,wheel),seat));
    v.update(.05f,true,false);assert(!v.canPick(false));
    for(int i=0;i<30;++i)v.update(.05f,true,false);
    assert(v.canPick(false));
    const auto view=v.composeFitted(seat,bet,wheel);assert(same(view,bet));
    assert(view.pitch<-89.f&&view.pitch>-90.f&&std::abs(view.yaw+90.f)<.002f&&view.fov<=110.f);
    // Every stool uses the same upright modal view; normal chair camera remains seat-specific.
    const auto canonical=F::roulette(origin,origin+RouletteSeatPose::anchors[0],fb.x,fb.y);
    assert(same(view,{canonical.basis.eye,canonical.yaw,canonical.pitch,canonical.fov}));
    Camera cam;apply(cam,view);
    assert(glm::length(cam.forward-fitted.basis.forward)<.0001f);
    assert(!v.matchesDrawn(table,stool,logical,fb,view));
    v.noteDrawn(true,table,stool,logical,fb,view);
    assert(v.matchesDrawn(table,stool,logical,fb,view));
    assert(!v.matchesDrawn(table,stool,logical+glm::ivec2(1,0),fb,view));
    assert(!v.matchesDrawn(table,stool,logical,fb+glm::ivec2(1,0),view));
    assert(!v.matchesDrawn(1-table,stool,logical,fb,view));
    assert(!v.matchesDrawn(table,(stool+1)%4,logical,fb,view));resize+=4;
    auto projection=glm::perspective(glm::radians(cam.fov),float(fb.x)/fb.y,.1f,500.f);
    projection[1][1]*=-1.f;
    const auto matrix=projection*cam.view();
    const auto selector=RouletteSelector::Layout::make(fb.x,fb.y);
        const auto outcome=RouletteHud::OutcomeLayout::make(fb.x,fb.y,4);
        const float topHud=std::max({.12f*fb.y,181.f*selector.s,outcome.y+outcome.h});
    for(const auto p:PlayView::corners(F::rouletteFeltBounds(origin))){
        const auto clip=matrix*glm::vec4(p,1.f);assert(clip.w>.1f);
        const auto ndc=glm::vec2(clip)/clip.w;
        assert(std::abs(ndc.x)<.926f);
        const auto pixel=(ndc+1.f)*glm::vec2(fb)*.5f;
        assert(pixel.y>=topHud&&pixel.y<selector.band.y);
    }
    const auto project=[&](glm::vec2 p){
       const auto clip=matrix*glm::vec4(R::localToWorld({p.x,P::feltHeight,p.y},table),1.f);
       assert(clip.w>.1f);
       const auto ndc=glm::vec2(clip)/clip.w;
       assert(std::abs(ndc.x)<.93f&&std::abs(ndc.y)<.93f);
       const auto framebuffer=(ndc+1.f)*glm::vec2(fb)*.5f;
       assert(framebuffer.y>=topHud&&framebuffer.y<selector.band.y);
       return (ndc+1.f)*glm::vec2(logical)*.5f;
    };
    const auto pick=[&](glm::vec2 pos){return P::pick(project(pos),logical,fb,cam.position,cam.forward,cam.right,cam.up,cam.fov,table);};
    for(unsigned z=0;z<P::zones.size();++z){
       const auto& zone=P::zones[z];assert(pick(zone.center)==int(z));++roulette;
       for(unsigned j=0;j<zone.count;++j) {
          (void)project(zone.polygon[j]);
          assert(pick(glm::mix(zone.center,zone.polygon[j],.95f))==int(z));++edge;
       }
    }
    for(int i=0;i<30;++i)v.update(.05f,true,true);
    assert(!v.canPick(true));const auto spin=v.composeFitted(seat,bet,wheel);
    assert(near(spin.fov,54.f)&&glm::distance(spin.position,wheel+glm::vec3(0,1.05f,0))<.67f);
    v.noteDrawn(false,table,stool,logical,fb,spin);
    assert(!v.matchesDrawn(table,stool,logical,fb,view));
    for(int i=0;i<30;++i)v.update(.05f,true,false);
    assert(v.canPick(false)&&same(v.composeFitted(seat,bet,wheel),bet));
    for(int i=0;i<30;++i)v.update(.05f,false,false);
    assert(!v.canPick(false)&&same(v.composeFitted(seat,bet,wheel),seat));
    ++returns;++views;
 }
 std::cout<<poker<<" poker seat/role lens and restoration cases, "<<views<<" roulette actual seat/table/viewport views, "
    <<roulette<<" centers, "<<edge<<" near-edge picks, "<<resize<<" stale-frame fences, "<<returns<<" wheel/return cases PASS\n";
}
