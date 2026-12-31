#pragma once
#include "BubblePreview.h"
#include "BubbleSolo.h"
#include "DecoHudArt.h"
#include <glm/gtc/matrix_transform.hpp>
#include <filesystem>
#include <numbers>
#include <vector>
namespace Poker3D::BubbleSoloVisual {
using Object=Caldera::Engine::CalderaObject;
using Engine=Caldera::Engine::Engine;
using Module=BubblePreview::Module;
inline glm::mat4 matrix(glm::vec3 p,float yaw=0.f){
 return glm::rotate(glm::translate(glm::mat4(1),BubblePreview::origin+p),yaw,{0,1,0});
}
inline glm::mat4 hidden(){return glm::translate(glm::mat4(1),glm::vec3(0,-1000,0));}
inline glm::mat4 dieRotation(unsigned value){
 constexpr float q=std::numbers::pi_v<float>*.5f;
 // Exact +Y top witness for module axes; see source orientation audit.
 switch(value){case 1:return glm::rotate(glm::mat4(1),q,{0,0,1});case 6:return glm::rotate(glm::mat4(1),-q,{0,0,1});
 case 2:return glm::rotate(glm::mat4(1),-q,{1,0,0});case 5:return glm::rotate(glm::mat4(1),q,{1,0,0});
 case 4:return glm::mat4(1);case 3:return glm::rotate(glm::mat4(1),2*q,{1,0,0});default:return glm::mat4(1);}
}
inline std::array<std::string,3> publicLines(const BubbleSolo::PublicView& v){
 using namespace BubbleSolo;
 std::string first=std::string(phaseLabel(v.phase));
 if(v.seconds&&(v.phase==Phase::Betting||v.phase==Phase::Shooter))first+=" "+std::to_string(v.seconds)+"S";
 std::string second=v.point?"POINT "+std::to_string(v.point):"POINT OFF";
 std::string third=v.shooter?"SHOOTER "+std::to_string(*v.shooter+1):v.phase==Phase::Rolling?"AWAIT RESULT":"NO SHOOTER";
 if(v.settledDice){first=std::to_string(v.settledDice->first)+" + "+std::to_string(v.settledDice->second)+" = "+std::to_string(v.settledDice->total());third=std::string(eventLabel(v.line));}
 return {first,second,third};
}
enum class Pick {Help,Roll};
inline std::optional<Pick> pick(unsigned seat,glm::vec3 eye,glm::vec3 direction,float range=2.f){
 if(seat>=4||glm::length(direction)<.01f)return {};
 float nearest=range;std::optional<Pick> hit;
 for(auto p:BubblePreview::placements){
  if(p.seat!=seat+1||(p.module!=Module::control_help&&p.module!=Module::control_wait))continue;
  auto inv=glm::inverse(matrix(p.local,p.yaw));glm::vec3 e=inv*glm::vec4(eye,1),d=inv*glm::vec4(glm::normalize(direction),0);
  glm::vec3 h{.071f,.008f,.022f};float lo=0.f,hi=nearest;bool ok=true;
  for(unsigned i=0;i<3;++i){if(std::abs(d[i])<1e-6f){if(std::abs(e[i])>h[i])ok=false;}
   else {float a=(-h[i]-e[i])/d[i],b=(h[i]-e[i])/d[i];if(a>b)std::swap(a,b);lo=std::max(lo,a);hi=std::min(hi,b);if(lo>hi)ok=false;}}
  if(ok&&lo<nearest){nearest=lo;hit=p.module==Module::control_help?Pick::Help:Pick::Roll;}
 }
 return hit;
}
class Visual {
 struct Display{BubblePreview::Placement p;bool board;std::optional<Object> background;std::vector<Object> glyphs;
    std::array<std::string,3> text;};
 std::vector<Display> screens_;
 std::array<std::optional<Object>,4> wait_,roll_;
 std::array<std::optional<Object>,2> dice_;
 std::array<glm::vec3,2> dieAt_{};
 std::array<glm::mat4,4> roleAt_{};
 std::array<std::uint32_t,95> glyphMeshes_{};
 std::uint32_t blank_{},atlas_{};
 Engine* engine_{};
 static std::uint32_t mesh(Engine& e,InventoryTileUv uv){
  std::vector<Caldera::Core::Vertex> v{
   {{0,0,0},{1,1,1},{0,0,1},{uv.u,uv.v1}},{{1,0,0},{1,1,1},{0,0,1},{uv.u1,uv.v1}},
   {{1,1,0},{1,1,1},{0,0,1},{uv.u1,uv.v}},{{0,1,0},{1,1,1},{0,0,1},{uv.u,uv.v}}};
  return e.addMesh(v,{0u,2u,1u,0u,3u,2u});
 }
 static glm::mat4 plane(const Display& d,float x,float y,float w,float h,float lift){
  const glm::vec3 up=d.board?glm::vec3(0,1,0):glm::vec3(0,.2378687f,-.9712973f);
  const glm::vec3 normal=d.board?glm::vec3(0,0,1):glm::vec3(0,.9712973f,.2378687f);
  const glm::vec3 center=d.board?glm::vec3(0,0,.0032f):glm::vec3(0,.00369095f,.0009039f);
  glm::mat4 local(1);local[0]=glm::vec4(w,0,0,0);local[1]=glm::vec4(up*h,0);local[2]=glm::vec4(normal,0);
  local[3]=glm::vec4(center+glm::vec3(x,0,0)+up*y+normal*lift,1);
  return matrix(d.p.local,d.p.yaw)*local;
 }
 void refresh(Display& d,const std::array<std::string,3>& rows){
  if(d.text==rows)return;
  for(auto& g:d.glyphs)g.destroy();d.glyphs.clear();d.text=rows;
  const float width=d.board?.36f:.429f,height=d.board?.157f:.142999f;
  for(unsigned row=0;row<rows.size();++row){
   float advance=0;for(char c:rows[row])advance+=DecoHudArt::advance(c);
   if(!advance)continue;
   const float scale=std::min(width*.88f/advance,height*.225f/16.f);
   float x=-advance*scale*.5f,y=height*.32f-row*height*.29f-8*scale;
   for(unsigned char c:rows[row]){
    if(c!=' '){unsigned i=(c<32||c>126?'?':c)-32;auto g=engine_->addObject(glyphMeshes_[i],atlas_);
     g.setModelMatrix(plane(d,x,y,DecoHudArt::inkWidth(c)*scale,16*scale,.0024f));d.glyphs.emplace_back(std::move(g));}
    x+=DecoHudArt::advance(c)*scale;
   }
  }
 }
public:
 template<class Collider> void load(Engine& e,Collider addCollider){
  if(!BubblePreview::available())throw std::runtime_error("Bubble neutral asset set incomplete");
  engine_=&e;
  atlas_=e.addTexture("wh-bubble-v007-live-glyphs.png");if(atlas_==INVALID_ID)throw std::runtime_error("Bubble live glyph texture missing");
  for(unsigned i=0;i<glyphMeshes_.size();++i){glyphMeshes_[i]=mesh(e,DecoHudArt::inkGlyph(i+32,0));if(glyphMeshes_[i]==INVALID_ID)throw std::runtime_error("Bubble glyph mesh failed");}
  const auto space=DecoHudArt::glyph(' ',0);const float u=(space.u+space.u1)*.5f,v=(space.v+space.v1)*.5f;
  blank_=mesh(e,{u,v,u,v});if(blank_==INVALID_ID)throw std::runtime_error("Bubble blank screen mesh failed");
  std::array<std::uint32_t,BubblePreview::modelPaths.size()> models{};models.fill(INVALID_ID);
  auto instance=[&](Module m,glm::vec3 p,float yaw){
   auto i=unsigned(m);if(models[i]==INVALID_ID)models[i]=e.loadModel(BubblePreview::modelPaths[i]);
   if(models[i]==INVALID_ID)throw std::runtime_error("Bubble required model load failed");
   auto o=e.addModel(models[i],BubblePreview::origin+p);if(!o.hasModel())throw std::runtime_error("Bubble required model placement failed");o.setModelMatrix(matrix(p,yaw));return o;
  };
  unsigned di=0;
  for(const auto& p:BubblePreview::placements){
   if(p.module==Module::dome_glass)continue; // validated open guard fallback only
   if(p.module==Module::die){dice_[di].emplace(instance(p.module,p.local,p.yaw));dieAt_[di]=p.local;dice_[di++]->setModelMatrix(hidden());continue;}
   if(p.module==Module::control_wait){const auto k=p.seat-1;roleAt_[k]=matrix(p.local,p.yaw);wait_[k].emplace(instance(p.module,p.local,p.yaw));roll_[k].emplace(instance(Module::control_roll,p.local,p.yaw));roll_[k]->setModelMatrix(hidden());continue;}
   if(p.module==Module::station_display||p.module==Module::shared_board_display){
    // Neutral default NEUTRAL module remains offline in original asset package.
    // In isolated live-play mode replace its exact surface with an opaque
    // source-emitted public glyph display; never bake private wagers to 3D.
    screens_.push_back({p,p.module==Module::shared_board_display,{},{},{}});
    auto& d=screens_.back();float w=d.board?.36f:.429f,h=d.board?.157f:.142999f;
    auto base=e.addObject(blank_,atlas_);base.setModelMatrix(plane(d,-w*.5f,-h*.5f,w,h,.0012f));d.background.emplace(std::move(base));continue;
   }
   instance(p.module,p.local,p.yaw);
  }
  for(auto b:BubblePreview::bodies)addCollider(b.center,b.half);
 }
 void update(const BubbleSolo::PublicView& v,bool legacy=false,BubbleSolo::Tick now=0){
  if(!engine_)return;auto lines=publicLines(v);if(legacy&&v.phase==BubbleSolo::Phase::Shooter)lines[0]="ROLL / AUTO "+std::to_string(v.seconds)+"S";else if(legacy&&!v.settledDice&&v.phase!=BubbleSolo::Phase::Rolling)lines[2]="DICE PARKED";for(auto& d:screens_)refresh(d,lines);
  for(unsigned i=0;i<4;++i){bool selected=v.shooter==i;if(wait_[i])wait_[i]->setModelMatrix(selected?hidden():roleAt_[i]);if(roll_[i])roll_[i]->setModelMatrix(selected?roleAt_[i]:hidden());}
  for(unsigned i=0;i<2;++i)if(dice_[i]){
   // Parked and tumbling dice are purely cosmetic; only the host reveals the settled outcome.
   const auto parked=matrix(dieAt_[i]);
   const float t=float(now%900)/900.f*6.2831853f;
   const auto spin=glm::rotate(glm::rotate(glm::mat4(1),t+float(i)*1.6f,{1,0,0}),t*2.f,{0,0,1});
   const float halfY=.0635f*(std::abs(spin[0].y)+std::abs(spin[1].y)+std::abs(spin[2].y));
   auto rollingAt=dieAt_[i];rollingAt.y=1.165f+halfY+.04f*(1.f+std::sin(t+float(i)));
   const auto cosmetic=matrix(rollingAt)*spin;
   dice_[i]->setModelMatrix(v.settledDice?parked*dieRotation(i?v.settledDice->second:v.settledDice->first):
      legacy?(v.phase==BubbleSolo::Phase::Rolling?cosmetic:parked):hidden());
  }
 }
};
}
