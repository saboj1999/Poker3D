// Actual Settings View emitted-sprite audit using existing CPU record adapter.
#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "SettingsV002.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <cstdint>
using namespace Poker3D;using namespace SettingsV002;
using Sprite=Caldera::Engine::Sprite;
static bool same(float a,float b){return std::abs(a-b)<.00001f;}
static char glyph(const Sprite& s){
 for(unsigned tone=0;tone<4;++tone)for(unsigned c=33;c<=126;++c){
  const auto u=DecoHudArt::inkGlyph(c,tone);
  if(same(s.u,u.u)&&same(s.u1,u.u1)&&same(s.v,u.v)&&same(s.v1,u.v1))return char(c);
 }assert(false);return '?';
}
static bool in(const Sprite&s,Rect r){return s.x>=r.x-.03f&&s.y>=r.y-.03f&&s.x+s.w<=r.x+r.w+.03f&&s.y+s.h<=r.y+r.h+.03f;}
static std::string read(const Caldera::Engine::Engine&)=delete;
static std::string read(Caldera::Engine::Engine& e,Rect r){
 std::vector<std::pair<float,char>> text;
 for(auto&[_,s]:e.screenSprites().sprites)if(s.tex==2&&in(s,r))text.emplace_back(s.x,glyph(s));
 std::sort(text.begin(),text.end());std::string a;for(auto [_,c]:text)a+=c;return a;
}
static std::string noSpace(std::string a){a.erase(std::remove(a.begin(),a.end(),' '),a.end());return a;}
int main(){
 Snapshot stations{{75,false,"Grand Hall and Bar Lounge"},{100,true,"Baccarat and Chess Lounge"},{25,false,"Roulette Room"},{95,true,"Reserve Bar Lounge"},{50,false,"Reserve Card Salon"}};
 constexpr std::array<std::string_view,15> names{"Display","Audio","Controls","Access","Prev","Next","Volume","Mute","Back","Reset","Apply","Cancel","Discard","Apply back","None"};
 unsigned layouts=0,focusHits=0,focusWitnesses=0,stationWitnesses=0,compact=0;
 uint64_t glyphs=0,bounds=0;float smallest=1000;
 for(auto wh:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{720,1280},std::pair{1024,768},std::pair{3840,2160}}){
  GLFWwindow w;w.w=wh.first;w.h=wh.second;w.lw=w.w/2;w.lh=w.h/2;
  const auto l=Layout::make(w.w,w.h);
  Caldera::Engine::Engine engine;View view(engine);Model m;m.open(stations);
  auto draw=[&]{
   assert(view.draw(HudViewport(&w),m));++layouts;if(l.compact())++compact;
   const auto f=m.focus();const auto name=std::string(names[unsigned(f)]);
   const Rect witness=l.fit(l.compact()?Rect{124,498,225,34}:Rect{124,460,225,36});
   assert(read(engine,witness)==noSpace(l.compact()?name:"Focus: "+name));++focusWitnesses;
   const auto target=l.fit(Layout::bounds(f));
   const auto uv=DecoHudArt::uv(DecoHudArt::Tile::BtnFocus);
   bool hasFocus=false;
   for(auto&[_,s]:engine.screenSprites().sprites){
    assert(s.w>0&&s.h>0&&in(s,{0,0,float(w.w),float(w.h)}));++bounds;
    if(s.tex==2){if(s.h<11.99f){std::cerr<<"small "<<w.w<<"x"<<w.h<<" category "<<int(m.category())<<" focus "<<int(f)<<" station "<<m.station()<<" char "<<glyph(s)<<" height "<<s.h<<" at "<<s.x<<","<<s.y<<"\n";assert(false);}smallest=std::min(smallest,s.h);++glyphs;}
    if(s.tex==1&&in(s,target)&&s.u>=uv.u-.00001f&&s.u1<=uv.u1+.00001f&&s.v>=uv.v-.00001f&&s.v1<=uv.v1+.00001f)hasFocus=true;
   }
   assert(hasFocus);
   assert(l.hit(m,target.x+target.w*.5f,target.y+target.h*.5f)==f);++focusHits;
   if(l.compact()&&m.category()==Category::Audio&&!m.modal()){
    const auto expected=m.count()?std::to_string(m.station()+1)+"/"+std::to_string(m.count())+m.gain().name:"No cabinet available";
    assert(read(engine,l.fit({402,328,810,34}))==noSpace(expected));++stationWitnesses;
   }
  };
  auto enumerate=[&]{
   auto order=m.order();assert(!order.empty());m.focusOnly(order.front());
   for(auto f:order){assert(m.focus()==f);draw();m.navigate(1);}
   assert(m.focus()==order.front());
   for(unsigned i=0;i<order.size();++i)m.navigate(-1);
   assert(m.focus()==order.front());
  };
  for(auto cat:{Focus::Display,Focus::Controls,Focus::Accessibility}) {m.select(cat);enumerate();}
  m.select(Focus::Audio);
  for(unsigned i=0;i<stations.size();++i){enumerate();m.select(Focus::Next);}
  m.select(Focus::Mute);enumerate();m.back();assert(m.modal());enumerate();m.select(Focus::Cancel);
  m.select(Focus::Apply);assert(!m.dirty());
  m.open({});enumerate(); // disabled/missing cabinet state
  view.clear();assert(engine.screenSprites().sprites.empty());
 }
 std::cout<<layouts<<" actual Settings layouts ("<<compact<<" compact), "<<glyphs<<" glyphs >=12px, min "<<smallest
  <<", "<<bounds<<" sprite bounds, "<<focusHits<<" physical focus hits, "<<focusWitnesses<<" text focus witnesses, "<<stationWitnesses<<" compact cabinet names PASS\n";
}
