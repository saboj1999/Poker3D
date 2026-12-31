#include <Caldera/Engine/Caldera.h>
#include "PrizeBoothMenu.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Poker3D;
struct GLFWwindow {};
namespace{int w=1920,h=1080,mode=GLFW_CURSOR_DISABLED,mouse=GLFW_RELEASE;double x=0,y=0;std::array<int,5> keys{};}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int*a,int*b){*a=w;*b=h;}
void glfwGetWindowSize(GLFWwindow*,int*a,int*b){*a=w;*b=h;}
void glfwGetCursorPos(GLFWwindow*,double*a,double*b){*a=x;*b=y;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int k){return k>=GLFW_KEY_1&&k<=GLFW_KEY_5?keys[k-GLFW_KEY_1]:GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return mouse;}
}
int main(int argc,char**argv){
 unsigned checks=0;using R=StationV010::Rect;
 for(auto [width,height]:{std::pair{1920,1080},std::pair{1280,720},std::pair{800,600},std::pair{720,960},std::pair{2560,1080},std::pair{640,480}}){
  w=width;h=height;mode=GLFW_CURSOR_DISABLED;mouse=GLFW_RELEASE;Caldera::Engine::Engine engine;SoloPrizes p;p.applyRouletteTickets(100);PrizeBoothMenu booth(engine);GLFWwindow window;
  auto tick=[&](bool open=false){booth.tick(&window,&p,true,true,open);};
  auto click=[&](R design){auto r=StationV010::fit(HudViewport(&window),design);x=r.x+r.w/2;y=r.y+r.h/2;mouse=GLFW_PRESS;tick();mouse=GLFW_RELEASE;tick();};
  auto dump=[&](unsigned v){
   assert(p.tickets()==100&&booth.active());
   std::vector<Caldera::Engine::Sprite> glyphs;
   for(const auto&[key,s]:engine.s.sprites){assert(s.x>=-.02f&&s.y>=-.02f&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);if(s.tex==engine.textures.at("hud-deco-glyphs-v004.png")||s.tex==engine.textures.at("hud-station-dark-glyphs-v010.png"))glyphs.push_back(s);}
   // Measure actual glyph quads (not just nominal text regions). The font
   // uses its exact ink bounds, so distinct letters must not overlap.
   for(unsigned i=0;i<glyphs.size();++i)for(unsigned j=0;j<i;++j){const auto a=glyphs[i],b=glyphs[j];const auto ix=std::min(a.x+a.w,b.x+b.w)-std::max(a.x,b.x),iy=std::min(a.y+a.h,b.y+b.h)-std::max(a.y,b.y);if(ix>.06f&&iy>.06f){std::cerr<<w<<"x"<<h<<" glyph collision "<<a.x<<","<<a.y<<" and "<<b.x<<","<<b.y<<" separation "<<ix<<","<<iy<<"\n";assert(false);}}
   for(unsigned k=0;k<5;++k){auto hit=StationV010::fit(HudViewport(&window),R{-384.f+156.f*k,24,148,46});unsigned count=0;for(auto g:glyphs)if(hit.contains({g.x+g.w*.5f,g.y+g.h*.5f})){assert(g.x>=hit.x+2&&g.x+g.w<=hit.x+hit.w-2&&g.y>=hit.y+2&&g.y+g.h<=hit.y+hit.h-2);++count;}assert(count==PrizeBoothProducts::colorNames[k].size());}
   if(argc>1){std::ofstream out(std::string(argv[1])+"/v"+std::to_string(v)+"-"+std::to_string(w)+".tsv");for(auto&[key,s]:engine.s.sprites){std::string tex;for(auto&[name,id]:engine.textures)if(id==s.tex)tex=name;out<<key<<"\t"<<tex<<"\t"<<s.x<<"\t"<<s.y<<"\t"<<s.w<<"\t"<<s.h<<"\t"<<s.u<<"\t"<<s.v<<"\t"<<s.u1<<"\t"<<s.v1<<"\n";}}
   ++checks;
  };
  tick(true);for(unsigned page=0;page<PrizeBoothProducts::cushionCard/6;++page)click({252,227,142,37});
  const auto i=PrizeBoothProducts::cushionCard%6;const R r{-394.f+268.f*float(i%3),-221.f+187.f*float(i/3),252.f,175.f};
  click(r); // color controls appear only after explicitly selecting the cushion
  std::array<R,5> boxes;for(unsigned v=0;v<5;++v){boxes[v]=R{-384.f+156.f*v,24.f,148.f,46.f};for(unsigned u=0;u<v;++u)assert(boxes[u].x+boxes[u].w<=boxes[v].x||boxes[v].x+boxes[v].w<=boxes[u].x||boxes[u].y+boxes[u].h<=boxes[v].y||boxes[v].y+boxes[v].h<=boxes[u].y);assert(boxes[v].x>=-394&&boxes[v].x+boxes[v].w<=394&&boxes[v].y>r.y+r.h&&boxes[v].y+boxes[v].h<152);click(boxes[v]);dump(v);}
  click({184,165,210,47});assert(!booth.active()&&mode==GLFW_CURSOR_DISABLED);
 }
 std::cout<<checks<<" actual emitted Prize Booth HUD states (5 colors x 6 viewports) within viewport and no actual glyph or variant hit overlap PASS\n";
}
