#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <filesystem>
#include <string>
#include <string_view>
#include "JumpController.h"
namespace Poker3D::PlayerMapV004 {
enum class Floor { Ground,Reserve,Exterior,Plaza };
struct Point {float x{},y{};constexpr bool operator==(const Point&)const=default;};
struct Rect {float x{},y{},w{},h{};constexpr bool contains(Point p)const{return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;}};
inline constexpr Rect content{64,145,1150,680};
inline constexpr std::array<Rect,3> tabs{{{515,55,180,53},{707,55,180,53},{899,55,180,53}}};
inline constexpr Rect closeTab{1410,55,110,53},detailTab{1290,698,230,45};
inline constexpr std::array<const char*,4> files{{"hud-map-ground-v005.png","hud-map-reserve-v005.png","hud-map-exterior-v004.png","hud-map-plaza-v004.png"}};
inline constexpr std::array<const char*,2> slotFiles{{"hud-map-ground-slots-v005.png","hud-map-reserve-slots-v005.png"}};
inline bool assetsPresent(){for(auto file:files){std::error_code ec;if(!std::filesystem::is_regular_file(std::filesystem::path("assets/textures")/file,ec))return false;}for(auto file:slotFiles){std::error_code ec;if(!std::filesystem::is_regular_file(std::filesystem::path("assets/textures")/file,ec))return false;}std::error_code ec;return std::filesystem::is_regular_file("assets/textures/hud-map-marker-v004.png",ec);}
inline constexpr std::array<const char*,4> names{{"Ground floor","Reserve","Exterior","Plaza detail"}};
struct Layout {
 float s{},ox{},oy{};
 static Layout make(int w,int h){float s=std::max(0.f,std::min(w/1600.f,h/900.f));return {s,(w-1600*s)/2,(h-900*s)/2};}
 Rect fit(Rect r)const{return {ox+r.x*s,oy+r.y*s,r.w*s,r.h*s};}
 Point unfit(Point p)const{return s>0?Point{(p.x-ox)/s,(p.y-oy)/s}:Point{-1,-1};}
};
struct Pose { float worldX{},worldZ{},feetY{},forwardX{},forwardZ{};bool outdoor{}; bool operator==(const Pose&)const=default; };
inline bool valid(Pose p){return std::isfinite(p.worldX)&&std::isfinite(p.worldZ)&&std::isfinite(p.feetY);}
inline bool exterior(Floor f){return f==Floor::Exterior||f==Floor::Plaza;}
inline Point project(Floor f,Pose p){
 if(f==Floor::Exterior)return {content.x+575+1.18f*p.worldX,content.y+287+1.18f*(p.worldZ-4000)};
 if(f==Floor::Plaza)return {content.x+575+25*p.worldX,content.y-20+25*(p.worldZ-4000)};
 return {content.x+575+10.4f*(p.worldX-4),content.y+490+10.4f*(p.worldZ-8)};
}
inline std::optional<float> heading(Pose p){
 if(!std::isfinite(p.forwardX)||!std::isfinite(p.forwardZ)||std::hypot(p.forwardX,p.forwardZ)<.001f)return {};
 float deg=std::atan2(p.forwardX,-p.forwardZ)*180.f/3.14159265358979323846f;
 return deg<0?deg+360.f:deg;
}
// Map-only existing authenticated pose witness; no new packets, player files or account names.
struct PeerPose {unsigned slot{}; Pose pose{}; std::int64_t sequence{};};
struct PeerMarker {Pose pose{};Floor floor=Floor::Ground;std::int64_t sequence{};double refreshed{};bool operator==(const PeerMarker&)const=default;};
inline constexpr double staleSeconds=3.;
// Accepted room poses report the rendered avatar root, not controller support.
// This is the same phase/arc used by JumpController and advertisedGround;
// keep floor assignment based on support instead of the transient jump offset.
inline float supportFeetY(float rootY, unsigned motion, float phase) {
 if(motion!=4u&&motion!=5u)return rootY;
 if(!std::isfinite(rootY)||!std::isfinite(phase)||phase<0.f||phase>1.f)return rootY;
 const float t=motion==4u?phase:1.f+phase;
 return std::max(0.f,rootY-JumpController::apexHeight*t*(2.f-t));
}
// The minimap is passive HUD. Full map remains a modal grounded interaction.
struct Availability {bool mini{},full{};};
inline constexpr Availability availability(bool context,bool grounded){return {context,context&&grounded};}
inline Floor locateFloor(Floor prior,Pose p) {
 if(p.outdoor)return Floor::Exterior;
 if(exterior(prior))return p.feetY>=2.72f?Floor::Reserve:Floor::Ground;
 if(p.feetY>=2.87f)return Floor::Reserve;if(p.feetY<=2.57f)return Floor::Ground;return prior;
}
inline std::optional<Point> visibleOn(Floor viewed,Floor actual,Pose p) {
 if(!valid(p)||(p.outdoor!=exterior(viewed))||(!p.outdoor&&viewed!=actual))return {};
 const auto q=project(viewed,p);const Rect safe{content.x+24,content.y+24,content.w-48,content.h-48};
 return safe.contains(q)?std::optional<Point>{q}:std::nullopt;
}
struct Badge {Point anchor{},center{};unsigned slot{};};
inline std::array<std::optional<Badge>,4> arrangeBadges(const std::array<std::optional<Point>,4>& markers,std::optional<Point> self,Rect bounds,float spacing) {
 std::array<std::optional<Badge>,4> result{};
 for(unsigned i=0;i<markers.size();++i)if(markers[i]){
  const auto anchor=*markers[i];
  const std::array<Point,9> offsets{{{0,0},{spacing,0},{-spacing,0},{0,spacing},{0,-spacing},{spacing,spacing},{-spacing,spacing},{spacing,-spacing},{-spacing,-spacing}}};
  for(auto delta:offsets){
   const Point q{anchor.x+delta.x,anchor.y+delta.y};
   if(!bounds.contains(q)|| (self&&std::hypot(q.x-self->x,q.y-self->y)<spacing))continue;
   bool overlap=false;for(const auto& prior:result)if(prior&&std::hypot(q.x-prior->center.x,q.y-prior->center.y)<spacing)overlap=true;
   if(!overlap){result[i]=Badge{anchor,q,i};break;}
  }
 }
 return result;
}
inline constexpr Rect miniPanel{18,18,360,244},miniContent{26,49,344,176};
inline float miniScale(int w,int h){return w>=640&&h>=400?std::max(.65f,std::min(w/1600.f,h/900.f)):0.f;}
inline Layout miniLayout(int w,int h){return {miniScale(w,h),0,0};}
inline Rect miniBounds(int w,int h){return miniLayout(w,h).fit(miniPanel);}
inline bool intersects(Rect a,Rect b){return a.w>0&&a.h>0&&b.w>0&&b.h>0&&a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;}
struct MiniCrop {
 Rect source;
 static MiniCrop make(Floor floor,Pose p){
  constexpr float cropW=420,cropH=420*miniContent.h/miniContent.w;
  auto q=project(floor,p);
  return {{std::clamp(q.x-cropW*.5f,content.x,content.x+content.w-cropW),std::clamp(q.y-cropH*.5f,content.y,content.y+content.h-cropH),cropW,cropH}};
 }
 std::optional<Point> mark(Point p)const{
  if(!source.contains(p))return {};
  auto q=Point{miniContent.x+(p.x-source.x)/source.w*miniContent.w,miniContent.y+(p.y-source.y)/source.h*miniContent.h};
  if(!Rect{miniContent.x+11,miniContent.y+11,miniContent.w-22,miniContent.h-22}.contains(q))return {};
  return q;
 }
};
struct Input {bool allowed{},focused{},m{},escape{},left{},right{},detail{},click{};Point pointer{};bool miniToggle{};bool fullMapAllowed=true;};
class Model{
 bool active_=false;Floor current_=Floor::Ground,view_=Floor::Ground;
 bool mWas_=false,armed_=false,escWas_=false,leftWas_=false,rightWas_=false,detailWas_=false,clickWas_=false;
 std::optional<float> yaw_;
 std::array<std::optional<PeerMarker>,4> peers_{};
 bool mini_=true,miniWas_=false,miniArmed_=false;
 unsigned ownSlot_=0;
 double now_=0.;
public:
 bool active()const{return active_;} Floor floor()const{return current_;} Floor viewed()const{return view_;}
 std::optional<float> yaw()const{return yaw_;}
 bool miniEnabled()const{return mini_;}
 unsigned ownSlot()const{return ownSlot_;}
 const auto& peers()const{return peers_;}
 bool miniVisible(bool allowed,bool focused,int w,int h)const{return mini_&&!active_&&allowed&&focused&&miniScale(w,h)>0;}
 void updatePeers(const std::array<std::optional<PeerPose>,4>& room,unsigned own,double now) {
  if(own>=peers_.size()||!std::isfinite(now)){peers_={};ownSlot_=0;return;}
  if(ownSlot_!=own){peers_={};ownSlot_=own;}
  for(unsigned i=0;i<peers_.size();++i){
   const auto& incoming=room[i];auto& old=peers_[i];
   if(i==own||!incoming||incoming->slot!=i||incoming->sequence<=0||!valid(incoming->pose)){old.reset();continue;}
   if(!old||old->sequence!=incoming->sequence||old->pose!=incoming->pose){
    const auto floor=locateFloor(old?old->floor:Floor::Exterior,incoming->pose);
    old=PeerMarker{incoming->pose,floor,incoming->sequence,now};
   } // Keep unchanged sequence tombstone; peer() hides stale samples.
  }
  now_=now;
 }
 std::optional<PeerMarker> peer(unsigned slot)const {
  if(slot>=peers_.size()||!peers_[slot]||now_-peers_[slot]->refreshed>staleSeconds)return {};
  return peers_[slot];
 }
 std::optional<Point> peerMarker(unsigned slot,Floor view)const{auto p=peer(slot);return p?visibleOn(view,p->floor,p->pose):std::nullopt;}
 bool stair(Pose p)const{return !p.outdoor && p.feetY>.22f && p.feetY<5.20f;}
 void locate(Pose p){
  if(valid(p))current_=locateFloor(current_,p);
  if(auto a=heading(p))yaw_=a;
 }
 void next(int d){int i=exterior(view_)?2:static_cast<int>(view_);view_=static_cast<Floor>((i+d+3)%3);}
 std::optional<Point> marker(Pose p)const{
  return visibleOn(view_,current_,p);
 }
 bool update(Input i,Pose p){
  const bool was=active_;locate(p);
  const bool me=i.m&&!mWas_,ee=i.escape&&!escWas_,le=i.left&&!leftWas_,re=i.right&&!rightWas_,de=i.detail&&!detailWas_,ce=i.click&&!clickWas_;
  mWas_=i.m;escWas_=i.escape;leftWas_=i.left;rightWas_=i.right;detailWas_=i.detail;clickWas_=i.click;
  const bool miniEdge=i.miniToggle&&!miniWas_;miniWas_=i.miniToggle;
  if(!i.focused||!i.allowed){active_=false;armed_=false;miniArmed_=false;return was;}
  if(!i.miniToggle)miniArmed_=true;
  if(miniEdge&&miniArmed_&&!active_){mini_=!mini_;miniArmed_=false;}
  if(!i.fullMapAllowed){active_=false;armed_=false;return was;}
  if(!i.m)armed_=true;
  if(!active_){if(me&&armed_){active_=true;armed_=false;view_=current_;}return active_;}
  if(me||ee){active_=false;armed_=false;return true;}
  if(le||re)next(le?-1:1);
  if(de&&exterior(view_))view_=view_==Floor::Plaza?Floor::Exterior:Floor::Plaza;
  if(ce){for(unsigned n=0;n<tabs.size();++n)if(tabs[n].contains(i.pointer))view_=static_cast<Floor>(n);
   if(closeTab.contains(i.pointer))active_=false;
   if(detailTab.contains(i.pointer)&&exterior(view_))view_=view_==Floor::Plaza?Floor::Exterior:Floor::Plaza;}
  return true;
 }
};
}
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
#include "HudViewport.h"
#include "DecoHudArt.h"
#include <Caldera/Engine/Engine.h>
#include <Caldera/Engine/ScreenSprites.h>
namespace Poker3D::PlayerMapV004 {
class View {
 Caldera::Engine::Engine& engine_;std::uint32_t art_,glyph_,marker_;
 std::array<std::uint32_t,4> map_{};std::array<std::uint32_t,2> slots_{};Layout layout_{};unsigned count_=0,previous_=0;
 struct RosterMark {unsigned slot{};Floor floor{};std::optional<Point> position;bool operator==(const RosterMark&)const=default;};
 struct Stamp {int w,h;Floor view,current;bool stair,slotEnabled,mini;std::optional<Point> marker;std::optional<float> yaw;std::array<std::optional<RosterMark>,4> peers{};bool operator==(const Stamp&)const=default;};
 std::optional<Stamp> prior_;
 static std::string key(unsigned n){auto s=std::to_string(n);return "zz.player.map."+std::string(6-s.size(),'0')+s;}
 void raw(std::uint32_t id,Rect b,InventoryTileUv uv){if(id==INVALID_ID||b.w<=0||b.h<=0||layout_.s<=0)return;b=layout_.fit(b);engine_.screenSprites().set(key(count_++),{id,Caldera::Engine::HudAnchor::TopLeft,b.x,b.y,b.w,b.h,uv.u,uv.v,uv.u1,uv.v1});}
 void tile(Rect b,DecoHudArt::Tile t){DecoHudArt::slice(t,b.x,b.y,b.w,b.h,1.0f,[&](float x,float y,float w,float h,float u,float v,float u1,float v1){raw(art_,{x,y,w,h},{u,v,u1,v1});});}
 void text(Rect b,std::string_view str,float size=1.2f,unsigned tone=0,bool center=false){
  float advance=0;for(unsigned char c:str)advance+=DecoHudArt::advance(c);size=std::min(size,b.w/std::max(1.f,advance-2));float x=b.x+(center?(b.w-advance*size)/2:0),y=b.y+(b.h-16*size)/2+DecoHudArt::opticalY*size;
  for(unsigned char c:str){if(c!=' ')raw(glyph_,{x,y,DecoHudArt::inkWidth(c)*size,16*size},DecoHudArt::inkGlyph(c,tone));x+=DecoHudArt::advance(c)*size;}
 }
 void btn(Rect r,std::string_view title,bool selected){tile(r,selected?DecoHudArt::Tile::BtnFocus:DecoHudArt::Tile::BtnNormal);text({r.x+8,r.y,r.w-16,r.h},title,1.45f,selected?2u:0u,true);}
 void point(Point p,float size=10){raw(marker_,{p.x-size*.5f,p.y-size*.5f,size,size},{0,0,1,1});}
 std::array<std::optional<RosterMark>,4> roster(const Model& m,Floor floor) {
  std::array<std::optional<RosterMark>,4> out{};
  for(unsigned i=0;i<out.size();++i)if(auto p=m.peer(i))out[i]=RosterMark{i,p->floor,m.peerMarker(i,floor)};
  return out;
 }
 void other(Badge b,bool mini){
  const auto q=b.center;const float sz=mini?20.f:26.f;const Rect r{q.x-sz*.5f,q.y-sz*.5f,sz,sz};
  if(b.anchor!=q)for(float t:{0.f,.25f,.5f,.75f}) {
   const auto p=Point{b.anchor.x+(q.x-b.anchor.x)*t,b.anchor.y+(q.y-b.anchor.y)*t};
   tile({p.x-2,p.y-2,4,4},DecoHudArt::Tile::BtnFocus);
  }
  tile(r,DecoHudArt::Tile::BtnFocus);text(r,std::to_string(b.slot+1),mini?1.2f:1.25f,2,true);
 }
 void arrow(Point q,std::optional<float> yaw,bool mini=false){
  point(q,mini?9:10);if(!yaw)return;const float a=*yaw*3.14159265358979323846f/180;
  const float sx=std::sin(a),sy=-std::cos(a);const float k=mini?.65f:1.f;
  for(float t:{4.f,7.f,10.f,13.f,16.f})point({q.x+sx*t*k,q.y+sy*t*k},6*k);
  point({q.x+(sx*12.f-sy*5)*k,q.y+(sy*12.f+sx*5)*k},6*k);point({q.x+(sx*12.f+sy*5)*k,q.y+(sy*12.f-sx*5)*k},6*k);
 }
 void trim(){for(unsigned i=count_;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=count_;}

public:
 explicit View(Caldera::Engine::Engine& e):engine_(e),art_(e.addTexture(DecoHudArt::atlas)),glyph_(e.addTexture(DecoHudArt::glyphAtlas)),marker_(e.addTexture("hud-map-marker-v004.png")){for(unsigned i=0;i<map_.size();++i)map_[i]=e.addTexture(files[i]);for(unsigned i=0;i<slots_.size();++i)slots_[i]=e.addTexture(slotFiles[i]);}
 bool ready()const{return art_!=INVALID_ID&&glyph_!=INVALID_ID&&marker_!=INVALID_ID&&std::all_of(map_.begin(),map_.end(),[](auto id){return id!=INVALID_ID;})&&std::all_of(slots_.begin(),slots_.end(),[](auto id){return id!=INVALID_ID;});}
 void clear(){for(unsigned i=0;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=0;prior_.reset();}
 void draw(const HudViewport& v,const Model& m,Pose p,bool slotEnabled=false){
  if(!m.active()||!ready()||!v.valid()){clear();return;}
  const Stamp stamp{v.width,v.height,m.viewed(),m.floor(),m.stair(p),slotEnabled,false,m.marker(p),m.yaw(),roster(m,m.viewed())};
  if(prior_&&*prior_==stamp)return;prior_=stamp;
  layout_=Layout::make(v.width,v.height);count_=0;
  tile({35,31,1530,838},DecoHudArt::Tile::Panel);
  text({65,54,420,60},"WHITE HOUSE / MAP",2.2f,2);
  for(unsigned i=0;i<tabs.size();++i)btn(tabs[i],names[i],exterior(m.viewed())?i==2:i==static_cast<unsigned>(m.viewed()));
  btn(closeTab,"ESC Close",false);
  raw(map_[static_cast<unsigned>(m.viewed())],content,{0,0,1,1});
  if(slotEnabled&&!exterior(m.viewed()))raw(slots_[static_cast<unsigned>(m.viewed())],content,{0,0,1,1});
  text({1258,152,270,44},"YOU ARE HERE",1.85f,2);
  text({1258,201,270,38},m.stair(p)?"Stair transition":names[static_cast<unsigned>(m.floor())],1.55f);
  auto yaw=m.yaw();text({1258,243,270,32},yaw?"Facing "+std::to_string(static_cast<unsigned>(*yaw+.5f)%360)+" deg":"Heading unavailable",1.4f,1);
  if(m.viewed()!=m.floor()&&!(exterior(m.viewed())&&p.outdoor))text({1258,285,270,38},"Viewing another floor",1.35f,2);
  text({1258,327,270,33},"ROOM PLAYERS",1.65f,2);
  unsigned row=0;std::array<std::optional<Point>,4> marks{};
  for(const auto& r:stamp.peers)if(r){
   text({1258,363+29.f*row++,270,28},"P"+std::to_string(r->slot+1)+"  "+names[static_cast<unsigned>(r->floor)],1.25f);
   marks[r->slot]=r->position;
  }
  if(!row)text({1258,363,270,28},"No other current poses",1.25f,1);
  text({1258,462,270,32},"LEGEND",1.55f,2);
  const std::array<std::string_view,4> legend{{"Blue: you / heading","Gold number: other player","Cyan # : jukebox","Rose: upstairs preview"}};
  for(unsigned i=0;i<legend.size();++i)text({1258,496+30.f*i,270,27},legend[i],1.2f,0);
  if(!exterior(m.viewed()))text({1258,620,270,24},slotEnabled?"Purple: active slots":"Slots unavailable",1.1f,1);
  text({1258,642,270,38},"M / ESC  Close map",1.35f,2);
  text({1258,676,270,30},"LEFT / RIGHT  Floors",1.15f,0);
  if(exterior(m.viewed()))btn(detailTab,m.viewed()==Floor::Plaza?"City overview (P)":"Plaza detail (P)",false);
  text({1258,778,270,42},"Source atlas / current layout",1.15f,1);
  for(const auto& badge:arrangeBadges(marks,stamp.marker,{content.x+16,content.y+16,content.w-32,content.h-32},31.f))if(badge)other(*badge,false);
  if(auto q=m.marker(p))arrow(*q,yaw);
  trim();
 }
 void drawMini(const HudViewport& v,const Model& m,Pose p,bool allowed,bool focused,bool slotEnabled=false){
  if(!m.miniVisible(allowed,focused,v.width,v.height)||!ready()||!valid(p)){clear();return;}
  const auto floor=m.floor();const auto crop=MiniCrop::make(floor,p);
  const Stamp stamp{v.width,v.height,floor,floor,m.stair(p),slotEnabled,true,project(floor,p),m.yaw(),roster(m,floor)};
  if(prior_&&*prior_==stamp)return;prior_=stamp;
  layout_=miniLayout(v.width,v.height);count_=0;
  tile(miniPanel,DecoHudArt::Tile::Panel);
  text({28,20,180,26},names[static_cast<unsigned>(floor)],1.35f,2);
  text({214,20,150,26},"M map  F10 hide",1.1f,1,true);
  const auto r=crop.source;const InventoryTileUv uv{(r.x-content.x)/content.w,(r.y-content.y)/content.h,(r.x+r.w-content.x)/content.w,(r.y+r.h-content.y)/content.h};
  raw(map_[static_cast<unsigned>(floor)],miniContent,uv);
  if(slotEnabled&&!exterior(floor))raw(slots_[static_cast<unsigned>(floor)],miniContent,uv);
  unsigned count=0;std::string status;std::array<std::optional<Point>,4> marks{};
  for(const auto& peer:stamp.peers)if(peer){
   ++count;if(peer->position)marks[peer->slot]=crop.mark(*peer->position);
   if(!status.empty())status+="  ";status+="P"+std::to_string(peer->slot+1)+" "+(peer->floor==Floor::Ground?"G":peer->floor==Floor::Reserve?"R":"OUT");
  }
  std::optional<Point> own;if(auto position=visibleOn(floor,floor,p))own=crop.mark(*position);
  for(const auto& badge:arrangeBadges(marks,own,{miniContent.x+11,miniContent.y+11,miniContent.w-22,miniContent.h-22},23.f))if(badge)other(*badge,true);
  if(own)arrow(*own,m.yaw(),true);
  text({28,229,339,26},status.empty()?std::to_string(count)+" other player"+(count==1?"":"s")+" / M for full map":status,1.16f,1);
  trim();
 }
};
}
#endif
