#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PlayerMapV004.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::PlayerMapV004;
int main(){
 Model m;Pose g{4,8,0,0,-1,false};Input i{true,true};
 assert(!m.update(i,g));i.m=true;assert(m.update(i,g)&&m.active()&&m.floor()==Floor::Ground);
 auto q=m.marker(g);assert(q&&q->x==639&&q->y==635&&m.yaw()==0);
 assert(m.update(i,g)&&m.active());i.m=false;m.update(i,g);i.right=true;m.update(i,g);assert(m.viewed()==Floor::Reserve&&!m.marker(g));
 i.right=false;m.update(i,g);i.left=true;m.update(i,g);assert(m.marker(g));i.left=false;
 Pose r=g;r.feetY=5.44f;r.forwardX=1;r.forwardZ=0;
 m.update(i,r);assert(m.floor()==Floor::Reserve&&!m.marker(r)&&m.yaw()==90);
 i.right=true;m.update(i,r);assert(m.marker(r));i.right=false;r.feetY=2.7f;m.update(i,r);assert(m.floor()==Floor::Reserve&&m.stair(r));
 r.feetY=2.5f;m.update(i,r);assert(m.floor()==Floor::Ground);
 i.escape=true;assert(m.update(i,r)&&!m.active());assert(!m.update(i,r));i.escape=false;
 i.allowed=false;i.m=true;assert(!m.update(i,r));i.allowed=true;assert(!m.update(i,r));i.m=false;m.update(i,r);i.m=true;assert(m.update(i,r));
 i.focused=false;assert(m.update(i,r)&&!m.active());i.focused=true;assert(!m.update(i,r));i.m=false;m.update(i,r);
 Pose outside{0,4022,0,0,1,true};i.m=true;assert(m.update(i,outside)&&m.floor()==Floor::Exterior&&m.viewed()==Floor::Exterior&&m.yaw()==180&&m.marker(outside));
 i.m=false;i.detail=true;m.update(i,outside);assert(m.viewed()==Floor::Plaza&&m.marker(outside));
 outside.worldX=400;assert(!m.marker(outside));outside.worldX=0;
 i.detail=false;i.click=true;i.pointer={600,70};m.update(i,outside);assert(m.viewed()==Floor::Ground&&!m.marker(outside));
 i.click=false;m.update(i,outside);i.click=true;i.pointer={970,75};m.update(i,outside);assert(m.viewed()==Floor::Exterior);
 Caldera::Engine::Engine e;View v(e);assert(v.ready());GLFWwindow w;
 for(auto [x,y]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
  w.w=x;w.h=y;w.lw=x;w.lh=y;Poker3D::HudViewport viewport(&w);v.draw(viewport,m,outside);assert(!e.screenSprites().sprites.empty());
  for(auto& [key,s]:e.screenSprites().sprites){assert(s.w>0&&s.h>0&&s.x>=0&&s.y>=0&&s.x+s.w<=x+.01f&&s.y+s.h<=y+.01f);}
 }
 i.click=false;m.update(i,outside);i.click=true;i.pointer={600,70};m.update(i,outside);
 w.w=1920;w.h=1080;w.lw=1920;w.lh=1080;Poker3D::HudViewport vv(&w);
 const auto slotTex=e.addTexture(slotFiles[0]);v.draw(vv,m,outside,false);for(const auto& [k,s]:e.screenSprites().sprites)assert(s.tex!=slotTex);
 v.draw(vv,m,outside,true);bool overlay=false;for(const auto& [k,s]:e.screenSprites().sprites)overlay|=s.tex==slotTex;assert(overlay);
 v.clear();assert(e.screenSprites().sprites.empty());Caldera::Engine::Engine missing;missing.missing=files[0];View no(missing);assert(!no.ready());
 std::cout<<"Map source PASS: coordinate/facing, hysteresis, 4 tabs, actual other floor visibility, modal/held/focus discard, 6 viewport sprite bounds.\n";
}
