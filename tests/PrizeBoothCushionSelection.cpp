#include <Caldera/Engine/Caldera.h>
#include "PrizeBoothMenu.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace Poker3D;
using Rect=StationV010::Rect;
struct GLFWwindow {};
namespace {
int w=1280,h=720,mode=GLFW_CURSOR_DISABLED,button=GLFW_RELEASE,right=GLFW_RELEASE,left=GLFW_RELEASE;
double x=0,y=0;
std::array<int,5> keys{};
unsigned states=0,checks=0;
void expect(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
    ++checks;
}
Rect tile(unsigned i){return {-394.f+268.f*float(i%3),-221.f+187.f*float(i/3),252.f,175.f};}
Rect color(unsigned v){return {-384.f+156.f*v,24.f,148.f,46.f};}
constexpr Rect buy{-394,165,564,47},close{184,165,210,47},nextPage{252,227,142,37},prevPage{-394,227,142,37};
constexpr auto cushion=PrizeBoothProducts::cushionCard;
constexpr auto pack=cushion+1, chicken=cushion-1;
static_assert(PrizeBoothProducts::cards[pack]==PrizeKind::CrackBlowPack);
static_assert(PrizeBoothProducts::cards[chicken]==PrizeKind::Chicken);
static_assert(cushion/6==pack/6&&cushion/6==chicken/6);
}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int*a,int*b){*a=w;*b=h;}
void glfwGetWindowSize(GLFWwindow*,int*a,int*b){*a=w;*b=h;}
void glfwGetCursorPos(GLFWwindow*,double*a,double*b){*a=x;*b=y;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int k){
    if(k>=GLFW_KEY_1&&k<=GLFW_KEY_5)return keys[k-GLFW_KEY_1];
    if(k==GLFW_KEY_RIGHT)return right;
    if(k==GLFW_KEY_LEFT)return left;
    return GLFW_RELEASE;
}
int glfwGetMouseButton(GLFWwindow*,int){return button;}
}
struct DeferredPrizes:SoloPrizes {
    bool waiting=false; unsigned requests=0; std::string lastSku;
    bool purchasePending() const{return waiting;}
    PrizeResult buy(PrizeRequest request,bool){++requests;lastSku=request.sku;waiting=true;return PrizeResult::Unavailable;}
};

struct Fixture {
    Caldera::Engine::Engine engine; DeferredPrizes prizes; PrizeBoothMenu booth{engine}; GLFWwindow win;
    Fixture(){mode=GLFW_CURSOR_DISABLED;button=right=left=GLFW_RELEASE;keys.fill(GLFW_RELEASE);prizes.applyRouletteTickets(100);tick(true);}
    void tick(bool open=false){booth.tick(&win,&prizes,true,true,open);}
    void move(Rect r){r=StationV010::fit(HudViewport(&win),r);x=r.x+r.w*.5;y=r.y+r.h*.5;tick();}
    void click(Rect r){move(r);button=GLFW_PRESS;tick();tick();button=GLFW_RELEASE;tick();tick();}
    void key(unsigned v){keys[v]=GLFW_PRESS;tick();keys[v]=GLFW_RELEASE;tick();tick();}
    void toCushionPage(){for(unsigned p=0;p<cushion/6;++p)click(nextPage);}
    unsigned glyphCount(unsigned i) const{
        // Actual emitted glyph quads, not an assumed visible bool.
        GLFWwindow dummy; const auto hit=StationV010::fit(HudViewport(&dummy),color(i)); unsigned n=0;
        const auto a=engine.textures.at("hud-deco-glyphs-v004.png"),b=engine.textures.at("hud-station-dark-glyphs-v010.png");
        for(const auto&[name,s]:engine.s.sprites)
            if((s.tex==a||s.tex==b)&&hit.contains({s.x+s.w*.5f,s.y+s.h*.5f}))++n;
        return n;
    }
    void row(bool expected) const{
        for(unsigned i=0;i<5;++i)expect(glyphCount(i)==(expected?PrizeBoothProducts::colorNames[i].size():0),
            expected?"selected cushion controls missing":"color picker rendered while another product is selected");
        ++states;
    }
    void request(std::string_view sku){
        const auto n=prizes.requests;click(buy);
        expect(prizes.requests==n+1&&prizes.lastSku==sku,"wrong product or duplicate request after variant/view change");
        prizes.waiting=false;tick();
    }
    void dump(const std::string& dir,const std::string& name)const{
        std::ofstream o(dir+"/"+name+"-"+std::to_string(w)+"x"+std::to_string(h)+".tsv");
        for(const auto& [k,s]:engine.s.sprites){
            std::string tex;for(const auto& [n,i]:engine.textures)if(i==s.tex)tex=n;
            o<<k<<'\t'<<tex<<'\t'<<s.x<<'\t'<<s.y<<'\t'<<s.w<<'\t'<<s.h<<'\t'<<s.u<<'\t'<<s.v<<'\t'<<s.u1<<'\t'<<s.v1<<'\n';
        }
    }
};
int main(int argc,char**argv){
    try {
        const bool observe=argc>2&&std::string(argv[2])=="observe";
        for(auto [width,height]:{std::pair{1280,720},std::pair{640,480},std::pair{1920,1080},std::pair{800,600},std::pair{720,960},std::pair{2560,1080}}){
            w=width;h=height;Fixture f;f.toCushionPage();
            f.click(tile(pack%6));f.move(tile(cushion%6)); // screenshot: pack selected, cushion hover only
            if(argc>1)f.dump(argv[1],"pack-hover");
            if(observe){std::cout<<w<<"x"<<h<<" noncushion row glyphs "<<f.glyphCount(0)<<"\n";f.click(tile(cushion%6));if(argc>1)f.dump(argv[1],"cushion");continue;}
            f.row(false);const auto noRequest=f.prizes.requests;
            for(unsigned v=0;v<5;++v){f.click(color(v));f.key(v);f.row(false);}
            expect(f.prizes.requests==noRequest,"hidden controls dispatched purchase");
            f.request(PrizeCatalog::sku(PrizeKind::CrackBlowPack));
            f.click(tile(chicken%6));f.row(false);f.move(tile(cushion%6));f.row(false);
            f.request(PrizeCatalog::sku(PrizeKind::Chicken));
            f.click(tile(cushion%6));f.row(true);if(argc>1)f.dump(argv[1],"cushion");
            for(unsigned v=0;v<5;++v){f.click(color(v));f.row(true);f.request(PrizeCatalog::sku(PrizeBoothProducts::cushionVariants[v]));}
            f.move(tile(pack%6));f.row(true); // hover never changes actual selection
            f.click(tile(pack%6));f.row(false);f.key(0);f.click(color(0));f.row(false);
            f.request(PrizeCatalog::sku(PrizeKind::CrackBlowPack));
            // Hold a color key while selecting the cushion: no new edge, no
            // automatic color change. Explicit fresh key changes it afterward.
            keys[0]=GLFW_PRESS;f.tick();f.click(tile(cushion%6));keys[0]=GLFW_RELEASE;f.tick();
            f.row(true);f.request(PrizeCatalog::sku(PrizeKind::CushionGreen));
            f.key(2);f.request(PrizeCatalog::sku(PrizeKind::CushionCharcoal));
            // Stale pointer capture cancelled on a remote pending transition,
            // even if pending clears before the pointer comes up.
            f.move(color(4));button=GLFW_PRESS;f.tick();f.prizes.waiting=true;f.tick();f.row(true);
            f.prizes.waiting=false;f.tick();button=GLFW_RELEASE;f.tick();f.tick();
            f.request(PrizeCatalog::sku(PrizeKind::CushionCharcoal));
            // Keyboard browse changes actual selection, not just focus.
            right=GLFW_PRESS;f.tick();right=GLFW_RELEASE;f.tick();f.row(false);
            left=GLFW_PRESS;f.tick();left=GLFW_RELEASE;f.tick();f.row(true);
            f.click(prevPage);f.row(false);f.click(nextPage);f.row(false); // first card, not cushion
            f.click(tile(cushion%6));f.row(true);
            f.request(PrizeCatalog::sku(PrizeKind::CushionCharcoal));
            f.click(close);expect(!f.booth.active(),"close failed");
        }
        if(!observe)std::cout<<"PASS: "<<checks<<" assertions, "<<states<<" actual emitted color-row states across 6 viewports; all 5 color requests and exact neighbor SKUs, hidden hit and key inert, hover/selection, held key and pending pointer fence, page and row retention.\n";
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
