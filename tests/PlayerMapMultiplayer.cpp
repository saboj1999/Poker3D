#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PlayerMapV004.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::PlayerMapV004;
int main(){
 Model m;Pose self{4,8,0,0,-1,false};Input i{true,true};m.update(i,self);
 std::array<std::optional<PeerPose>,4> room{};
 room[0]=PeerPose{0,{4,8,0,0,-1,false},1};room[1]=PeerPose{1,{5,8,0,1,0,false},1};
 room[2]=PeerPose{2,{5,8,5.44f,0,-1,false},1};room[3]=PeerPose{3,{0,4022,0,0,1,true},1};
 m.updatePeers(room,0,0);
 assert(!m.peer(0)&&m.peer(1)&&m.peer(2)->floor==Floor::Reserve&&m.peer(3)->floor==Floor::Exterior);
 assert(m.peerMarker(1,Floor::Ground)&&!m.peerMarker(2,Floor::Ground)&&m.peerMarker(2,Floor::Reserve));
 assert(m.peerMarker(3,Floor::Exterior)&&m.peerMarker(3,Floor::Plaza));
 // Hold a remote physical location, refresh unchanged pose with a *new accepted sequence*.
 m.updatePeers(room,0,4);assert(!m.peer(1)&&!m.peer(2)&&!m.peer(3));
 m.updatePeers(room,0,5);assert(!m.peer(1)); // no resurrection on same stale seq
 room[1]->sequence=2;m.updatePeers(room,0,5.1);assert(m.peer(1));
 room[1]->pose.feetY=5.44f;room[1]->sequence=3;m.updatePeers(room,0,5.2);assert(m.peer(1)->floor==Floor::Reserve);
 room[1]->pose.feetY=2.7f;room[1]->sequence=4;m.updatePeers(room,0,5.3);assert(m.peer(1)->floor==Floor::Reserve);
 room[1]->pose.feetY=2.5f;room[1]->sequence=5;m.updatePeers(room,0,5.4);assert(m.peer(1)->floor==Floor::Ground);
 room[1].reset();m.updatePeers(room,0,5.5);assert(!m.peer(1));
 // A guest shows host and other guests, not themselves; new authority snapshot refreshes all listed poses.
 for(auto& v:room)if(v)v->sequence=20;
 m.updatePeers(room,2,6);assert(m.peer(0)&&!m.peer(2)&&m.peer(3)&&m.ownSlot()==2);
 room[1]=PeerPose{1,{4,8,0,0,-1,false},20};m.updatePeers(room,2,6.1);assert(m.peer(1));
 room[0]->pose.worldX=std::numeric_limits<float>::quiet_NaN();m.updatePeers(room,2,6.2);assert(!m.peer(0));
 // Coincident participants get separable badges with exact position anchors and bounds.
 std::array<std::optional<Point>,4> q{};q[0]=q[1]=q[3]=Point{100,100};
 auto badges=arrangeBadges(q,Point{100,100},{20,20,160,160},25.f);
 for(unsigned v:{0u,1u,3u}){assert(badges[v]&&badges[v]->anchor==*q[v]&&badges[v]->center!=*q[v]);}
 assert(badges[0]->center!=badges[1]->center&&badges[1]->center!=badges[3]->center);
 // Render mini and full, all viewports; optional minimap disabled at tiny dimensions.
 Caldera::Engine::Engine e;View view(e);GLFWwindow w;assert(view.ready());
 for(auto [width,height]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
  w.w=w.lw=width;w.h=w.lh=height;Poker3D::HudViewport vp(&w);
  view.drawMini(vp,m,self,true,true,true);assert(!e.screenSprites().sprites.empty());
  const auto mini=miniBounds(width,height);
  for(auto& [key,s]:e.screenSprites().sprites) assert(s.x>=mini.x-.01f&&s.y>=mini.y-.01f&&s.x+s.w<=mini.x+mini.w+.01f&&s.y+s.h<=mini.y+mini.h+.01f);
  assert(intersects(mini,mini)&&!intersects(mini,{float(width)-50,0,50,50}));
  view.drawMini(vp,m,self,false,true);assert(e.screenSprites().sprites.empty());
 }
 i.miniToggle=true;m.update(i,self);assert(!m.miniEnabled());i.miniToggle=false;m.update(i,self);i.miniToggle=true;m.update(i,self);assert(m.miniEnabled());
 i.miniToggle=false;i.m=true;m.update(i,self);assert(m.active()&&!m.miniVisible(true,true,1920,1080));
 w.w=w.lw=1920;w.h=w.lh=1080;Poker3D::HudViewport vp(&w);view.draw(vp,m,self,true);assert(!e.screenSprites().sprites.empty());
 i.m=false;m.update(i,self);i.escape=true;m.update(i,self);view.draw(vp,m,self,true);assert(e.screenSprites().sprites.empty());
 room={};m.updatePeers(room,0,7);for(unsigned n=0;n<4;++n)assert(!m.peer(n));
 std::cout<<"PASS map host/guest roster, stale sequence tombstone, disconnect, true ground/Reserve/exterior, co-location badges, 6 minimap bounds, F10/modal/clear and unchanged solo path\n";
}
