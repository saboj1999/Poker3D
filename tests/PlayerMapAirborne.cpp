#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PlayerMapV004.h"
#include "CasinoInteriorStairs.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <limits>
namespace PM=Poker3D::PlayerMapV004;
namespace S=Poker3D::CasinoInteriorStairs;
using J=Poker3D::JumpController;
using V=glm::vec2;
using L=Poker3D::CasinoGameplayLayout;
unsigned frames=0,oldDropouts=0,routeSamples=0,peerChecks=0,oldWrongFloor=0,hostChecks=0;
unsigned motion(const J& j){switch(j.phase()){case J::Phase::Takeoff:return 4;case J::Phase::Fall:return 5;case J::Phase::Land:return 6;default:return 1;}}
PM::Input input(const J& j,bool context=true,bool focus=true){auto a=PM::availability(context,j.canSit());PM::Input i{a.mini,focus};i.fullMapAllowed=a.full;return i;}
void spriteGate(){
 for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
  for(float hz:{30.f,60.f,120.f})for(auto floor:{PM::Floor::Ground,PM::Floor::Reserve,PM::Floor::Exterior}){
   Caldera::Engine::Engine e,oldE;PM::View view(e),oldView(oldE);PM::Model m,oldM;
   GLFWwindow win;win.w=win.lw=w;win.h=win.lh=h;Poker3D::HudViewport vp(&win);
   J j;PM::Pose p{4,floor==PM::Floor::Exterior?4022.f:8.f,floor==PM::Floor::Reserve?5.44f:0.f,0,-1,floor==PM::Floor::Exterior};
   for(unsigned k=0;k<static_cast<unsigned>(2.2f*hz);++k){
    j.step(1.f/hz,k==2||k==static_cast<unsigned>(1.15f*hz),false);p.worldX+=.008f;p.worldZ+=.003f;
    auto i=input(j);assert(!m.update(i,p));assert(m.floor()==floor);
    // Before: main.cpp's shared mapAllowed included canSit().
    PM::Input oi{j.canSit(),true};oldM.update(oi,p);oldView.drawMini(vp,oldM,p,j.canSit(),true,true);
    if(!j.canSit()){assert(oldE.screenSprites().sprites.empty());++oldDropouts;}
    assert(m.miniVisible(i.allowed,true,w,h));view.drawMini(vp,m,p,i.allowed,true,true);
    assert(!e.screenSprites().sprites.empty());++frames;
    const auto r=PM::miniBounds(w,h);
    for(auto& [key,s]:e.screenSprites().sprites)assert(s.x>=r.x-.01f&&s.y>=r.y-.01f&&s.x+s.w<=r.x+r.w+.01f&&s.y+s.h<=r.y+r.h+.01f);
   }
  }
 }
}
void controls(){
 J j;PM::Model m;PM::Pose p{4,8,0,0,-1,false};
 auto i=input(j);m.update(i,p);i.m=true;assert(m.update(i,p)&&m.active());i.m=false;m.update(i,p);i.escape=true;assert(m.update(i,p)&&!m.active());
 j.step(1.f/60.f,true,false);i=input(j);i.m=true;assert(!m.update(i,p)&&!m.active());i.miniToggle=true;m.update(i,p);assert(!m.miniEnabled());i.miniToggle=false;m.update(i,p);
 // Held M cannot pop open a modal upon landing. F10 preference persists.
 for(unsigned k=0;k<70;++k){j.step(1.f/60.f,false,false);i=input(j);i.m=true;assert(!m.update(i,p)&&!m.active());assert(!m.miniEnabled());}
 assert(j.canSit());i=input(j);m.update(i,p);i.miniToggle=true;m.update(i,p);assert(m.miniEnabled());
 i.miniToggle=false;m.update(i,p);i.m=true;assert(m.update(i,p)&&m.active());i.m=false;m.update(i,p);i.focused=false;assert(m.update(i,p)&&!m.active());assert(!m.miniVisible(true,false,1920,1080));
 i.focused=true;i.allowed=false;m.update(i,p);assert(!m.miniVisible(false,true,1920,1080));i.allowed=true;m.update(i,p);assert(m.miniVisible(true,true,1920,1080));assert(!m.miniVisible(true,true,639,399));
 // If a context/modal invalidates the map while open, consume only that close frame.
 i.m=true;assert(m.update(i,p)&&m.active());i.allowed=false;assert(m.update(i,p)&&!m.active());assert(!m.update(i,p));
 // Invalid pose draw still intentionally clears.
 Caldera::Engine::Engine e;PM::View view(e);GLFWwindow win;win.w=win.lw=1920;win.h=win.lh=1080;Poker3D::HudViewport vp(&win);
 p.worldX=std::numeric_limits<float>::quiet_NaN();view.drawMini(vp,m,p,true,true,true);assert(e.screenSprites().sprites.empty());
}
glm::vec3 eye(V p,float y){return L::shellOrigin+glm::vec3(p.x,y+S::eyeHeight,p.y);}
void route(std::vector<V> way,float start,float finish){
 auto current=eye(way.front(),start);PM::Model m,old;J j;std::int64_t seq=0;unsigned transitions=0;
 PM::Pose local{current.x,current.z,start,0,-1,false};m.locate(local);auto previous=m.floor();
 std::array<std::optional<PM::PeerPose>,4> room{};room[1]=PM::PeerPose{1,local,++seq};m.updatePeers(room,0,0.);old.updatePeers(room,0,0.);
 for(unsigned n=1;n<way.size();++n){
  const auto a=way[n-1],b=way[n];unsigned count=std::max(1u,unsigned(std::ceil(glm::length(b-a)/.018f)));
  for(unsigned k=1;k<=count;++k){
   auto next=eye(glm::mix(a,b,float(k)/count),0);auto got=S::support(current,next);assert(got);current=*got;
   const float y=current.y-S::eyeHeight;
   // Authored stair support is the real source, independent of jump.
   j.step(1.f/60.f,(routeSamples%72)==0,false);
   local={current.x,current.z,y,0,-1,false};auto i=input(j);m.update(i,local);assert(m.miniVisible(i.allowed,true,1920,1080));
   if(m.floor()!=previous){++transitions;previous=m.floor();}
   const unsigned mo=motion(j);const float phase=j.progress();const float rendered=y+j.height();
   const auto host=S::advertisedGround(glm::vec3(current.x,rendered,current.z),mo,phase);
   assert(host&&std::abs(*host-y)<.001f);++hostChecks;
   auto peer=local;peer.feetY=PM::supportFeetY(rendered,mo,phase);assert(std::abs(peer.feetY-y)<.00001f);
   room[1]=PM::PeerPose{1,peer,++seq};m.updatePeers(room,0,seq/60.);
   assert(m.peer(1)&&m.peer(1)->floor==m.floor());assert(m.peerMarker(1,m.floor()));++peerChecks;
   peer.feetY=rendered;room[1]=PM::PeerPose{1,peer,seq};old.updatePeers(room,0,seq/60.);
   if(old.peer(1)->floor!=m.floor())++oldWrongFloor;
   ++routeSamples;
  }
 }
 assert(std::abs(current.y-S::eyeHeight-finish)<.012f);assert(transitions==1);
}
int main(){
 spriteGate();controls();
 for(float sign:{-1.f,1.f}){
  std::vector<V> path{{0,7.35f},{0,2.32f},{0,1.02f}};
  for(auto& e:S::grandBranchEdges)path.push_back({sign*(e.ix+e.ox)*.5f,(e.iz+e.oz)*.5f});
  path.push_back({sign*8.55f,6.45f});route(path,0,5.44f);std::reverse(path.begin(),path.end());route(path,5.44f,0);
 }
 std::vector<V> west{{-39.3f,-9.62f},{-41,-9.62f},{-45,-9.62f},{-45,-12.08f},{-41,-12.08f},{-39.08f,-12.08f}};
 route(west,0,5.44f);std::reverse(west.begin(),west.end());route(west,5.44f,0);
 assert(oldDropouts>0&&oldWrongFloor>0);
 std::cout<<"PASS actual jump controller: "<<frames<<" passive visible frames, old gate deleted every sprite on "<<oldDropouts<<" frames. Actual six stair paths: "<<routeSamples<<" support samples / "<<hostChecks<<" host witnesses / "<<peerChecks<<" peer floor markers, old jumping peer wrong floor "<<oldWrongFloor<<" frames. F10/M, focus, context/seat, stale tests and invalid poses preserved.\n";
}
