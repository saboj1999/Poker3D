#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <filesystem>
#include <string>
#include <string_view>
namespace Poker3D::PlayerMapV004 {
enum class Floor { Ground,Reserve,Exterior,Plaza };
struct Point {float x{},y{};constexpr bool operator==(const Point&)const=default;};
struct Rect {float x{},y{},w{},h{};constexpr bool contains(Point p)const{return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;}};
inline constexpr Rect content{64,145,1150,680};
inline constexpr std::array<Rect,3> tabs{{{515,55,180,53},{707,55,180,53},{899,55,180,53}}};
inline constexpr Rect closeTab{1410,55,110,53},detailTab{1290,698,230,45};
inline constexpr std::array<const char*,4> files{{"hud-map-ground-v004.png","hud-map-reserve-v004.png","hud-map-exterior-v004.png","hud-map-plaza-v004.png"}};
inline constexpr std::array<const char*,2> slotFiles{{"hud-map-ground-slots-v004.png","hud-map-reserve-slots-v004.png"}};
inline bool assetsPresent(){for(auto file:files){std::error_code ec;if(!std::filesystem::is_regular_file(std::filesystem::path("assets/textures")/file,ec))return false;}for(auto file:slotFiles){std::error_code ec;if(!std::filesystem::is_regular_file(std::filesystem::path("assets/textures")/file,ec))return false;}std::error_code ec;return std::filesystem::is_regular_file("assets/textures/hud-map-marker-v004.png",ec);}
inline constexpr std::array<const char*,4> names{{"Ground floor","Reserve","Exterior","Plaza detail"}};
struct Layout {
 float s{},ox{},oy{};
 static Layout make(int w,int h){float s=std::max(0.f,std::min(w/1600.f,h/900.f));return {s,(w-1600*s)/2,(h-900*s)/2};}
 Rect fit(Rect r)const{return {ox+r.x*s,oy+r.y*s,r.w*s,r.h*s};}
 Point unfit(Point p)const{return s>0?Point{(p.x-ox)/s,(p.y-oy)/s}:Point{-1,-1};}
};
struct Pose { float worldX{},worldZ{},feetY{},forwardX{},forwardZ{};bool outdoor{}; };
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
struct Input {bool allowed{},focused{},m{},escape{},left{},right{},detail{},click{};Point pointer{};};
class Model{
 bool active_=false;Floor current_=Floor::Ground,view_=Floor::Ground;
 bool mWas_=false,armed_=false,escWas_=false,leftWas_=false,rightWas_=false,detailWas_=false,clickWas_=false;
 std::optional<float> yaw_;
public:
 bool active()const{return active_;} Floor floor()const{return current_;} Floor viewed()const{return view_;}
 std::optional<float> yaw()const{return yaw_;}
 bool stair(Pose p)const{return !p.outdoor && p.feetY>.22f && p.feetY<5.20f;}
 void locate(Pose p){
  if(p.outdoor)current_=Floor::Exterior;
  else if(exterior(current_))current_=p.feetY>=2.72f?Floor::Reserve:Floor::Ground;
  else if(p.feetY>=2.87f)current_=Floor::Reserve;else if(p.feetY<=2.57f)current_=Floor::Ground;
  if(auto a=heading(p))yaw_=a;
 }
 void next(int d){int i=exterior(view_)?2:static_cast<int>(view_);view_=static_cast<Floor>((i+d+3)%3);}
 std::optional<Point> marker(Pose p)const{
  if(!valid(p) || (p.outdoor!=exterior(view_)) || (!p.outdoor && view_!=current_))return {};
  auto q=project(view_,p);const Rect safe{content.x+24,content.y+24,content.w-48,content.h-48};
  if(!safe.contains(q))return {};
  return q;
 }
 bool update(Input i,Pose p){
  const bool was=active_;locate(p);
  const bool me=i.m&&!mWas_,ee=i.escape&&!escWas_,le=i.left&&!leftWas_,re=i.right&&!rightWas_,de=i.detail&&!detailWas_,ce=i.click&&!clickWas_;
  mWas_=i.m;escWas_=i.escape;leftWas_=i.left;rightWas_=i.right;detailWas_=i.detail;clickWas_=i.click;
  if(!i.focused||!i.allowed){active_=false;armed_=false;return was;}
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
 struct Stamp {int w,h;Floor view,current;bool stair,slotEnabled;std::optional<Point> marker;std::optional<float> yaw;bool operator==(const Stamp&)const=default;};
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
public:
 explicit View(Caldera::Engine::Engine& e):engine_(e),art_(e.addTexture(DecoHudArt::atlas)),glyph_(e.addTexture(DecoHudArt::glyphAtlas)),marker_(e.addTexture("hud-map-marker-v004.png")){for(unsigned i=0;i<map_.size();++i)map_[i]=e.addTexture(files[i]);for(unsigned i=0;i<slots_.size();++i)slots_[i]=e.addTexture(slotFiles[i]);}
 bool ready()const{return art_!=INVALID_ID&&glyph_!=INVALID_ID&&marker_!=INVALID_ID&&std::all_of(map_.begin(),map_.end(),[](auto id){return id!=INVALID_ID;})&&std::all_of(slots_.begin(),slots_.end(),[](auto id){return id!=INVALID_ID;});}
 void clear(){for(unsigned i=0;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=0;prior_.reset();}
 void draw(const HudViewport& v,const Model& m,Pose p,bool slotEnabled=false){
  if(!m.active()||!ready()||!v.valid()){clear();return;}
  const Stamp stamp{v.width,v.height,m.viewed(),m.floor(),m.stair(p),slotEnabled,m.marker(p),m.yaw()};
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
  text({1258,356,270,44},"LEGEND",1.85f,2);
  for(unsigned i=0;i<5;++i){
   const std::array<std::string_view,5> legend{{"Blue: you / heading","Warm: floor support","Bronze: stairs / services","Cyan number: jukebox","Rose: upstairs preview"}};
   text({1258,405+44.f*i,270,35},legend[i],1.3f,0);
  }
  if(!exterior(m.viewed()))text({1258,620,270,24},slotEnabled?"Purple: active slots":"Slots unavailable",1.1f,1);
  text({1258,642,270,38},"M / ESC  Close map",1.35f,2);
  text({1258,676,270,30},"LEFT / RIGHT  Floors",1.15f,0);
  if(exterior(m.viewed()))btn(detailTab,m.viewed()==Floor::Plaza?"City overview (P)":"Plaza detail (P)",false);
  text({1258,778,270,42},"Source atlas / current layout",1.15f,1);
  if(auto q=m.marker(p)){point(*q);if(yaw){const float a=*yaw*3.14159265358979323846f/180;const float sx=std::sin(a),sy=-std::cos(a);
   for(float t:{4.f,7.f,10.f,13.f,16.f})point({q->x+sx*t,q->y+sy*t},6);
   point({q->x+sx*12.f-sy*5,q->y+sy*12.f+sx*5},6);point({q->x+sx*12.f+sy*5,q->y+sy*12.f-sx*5},6);}}
  for(unsigned i=count_;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=count_;
 }
};
}
#endif
