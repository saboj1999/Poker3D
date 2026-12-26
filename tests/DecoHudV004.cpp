#include <Caldera/Engine/ScreenSprites.h>
#include <GLFW/glfw3.h>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
inline constexpr unsigned INVALID_ID=~0u;
int fixtureW=1280,fixtureH=720;
static void query(GLFWwindow*,int* w,int* h){*w=fixtureW;*h=fixtureH;}
#define glfwGetFramebufferSize query
#define glfwGetWindowSize query
namespace Caldera::Engine {
class Engine {
    ScreenHud hud_;
    ScreenSprites sprites_;
public:
    bool deco=true;
    unsigned addTexture(const std::string& name) {
        if(name=="hud-neutral-atlas.png")return 10;
        if(name=="hud-inventory-atlas.png")return 20;
        if(name=="hud-deco-atlas-v004.png")return deco?31:INVALID_ID;
        if(name=="hud-deco-glyphs-v004.png")return deco?32:INVALID_ID;
        if(name=="hud-prize-v001-atlas.png")return 33;
        return 34;
    }
    ScreenHud& screenHud(){return hud_;}
    ScreenSprites& screenSprites(){return sprites_;}
};
}
#include "../src/InventoryControls.h"
#undef glfwGetFramebufferSize
#undef glfwGetWindowSize
using namespace Poker3D;
using D=DecoHudArt::Tile;
using S=Caldera::Engine::HudSprite;
static bool inside(const S& sprite,InventoryTileUv u) {
    return sprite.u0>=u.u && sprite.v0>=u.v && sprite.u1<=u.u1 && sprite.v1<=u.v1;
}
int main() {
    for(const auto& size:{std::pair{960,540},std::pair{1280,720},std::pair{720,960},std::pair{1920,1080}}) {
        fixtureW=size.first;fixtureH=size.second;
        const HudViewport viewport(nullptr);
        Caldera::Engine::Engine engine;
        const auto draw=[&](){
            std::vector<S> v;
            engine.screenSprites().submit(float(fixtureW),float(fixtureH),[&](const auto& sprite,float x,float y) {
                assert(x>=0&&y>=0&&x+sprite.width<=fixtureW+.02f&&y+sprite.height<=fixtureH+.02f);
                assert(sprite.u0>=0&&sprite.u1<=1&&sprite.v0>=0&&sprite.v1<=1);
                v.push_back(sprite);
            });
            return v;
        };
        double now=0;
        NeutralHud hud(engine,[&]{return now;});
        hud.set("wallet.ticket","Tickets 100",HudAnchor::TopRight,-24,216,NeutralHud::Tone::Normal,NeutralHud::Icon::Tickets);
        hud.setPassive("roulette.pot","Pot 20",HudAnchor::TopLeft,24,80,"20",false,NeutralHud::Tone::Warning);
        hud.draw(fixtureW,fixtureH);
        auto themed=draw();
        const auto ticket=DecoHudArt::uv(D::Ticket),lower=DecoHudArt::glyph('i',0),warning=DecoHudArt::uv(D::Warning);
        assert(std::any_of(themed.begin(),themed.end(),[&](const S& s){return s.textureId==31&&inside(s,ticket);}));
        assert(std::any_of(themed.begin(),themed.end(),[&](const S& s){return s.textureId==32&&inside(s,lower);}));
        assert(std::any_of(themed.begin(),themed.end(),[&](const S& s){return s.textureId==31&&inside(s,warning);}));
        now=6;hud.draw(fixtureW,fixtureH);
        assert(draw().size()<themed.size());
        hud.draw(fixtureW,fixtureH,false);assert(draw().empty());
        InventoryControls controls(engine,"test.");
        controls.begin(viewport);
        controls.action({-240,-180,220,44},"Normal",{});
        controls.action({20,-180,220,44},"Hover",{true,false,true});
        controls.action({-240,-120,220,44},"Pressed",{true,false,true,true});
        controls.action({20,-120,220,44},"Disabled",{false});
        controls.slider({-204,15,408,24},.75f);
        controls.icon({12,90,65,65},"bouncy-ball-small");
        controls.end();
        const auto widgets=draw();
        for(const auto tile:{D::BtnNormal,D::BtnHover,D::BtnPressed,D::BtnDisabled,D::Track,D::Fill,D::Thumb}) {
            const auto u=DecoHudArt::uv(tile);
            assert(std::any_of(widgets.begin(),widgets.end(),[&](const auto& s){return s.textureId==31&&inside(s,u);}));
        }
        assert(std::any_of(widgets.begin(),widgets.end(),[](const auto& s){return s.textureId==33;}));
        controls.begin(viewport);controls.end();assert(draw().empty());
    }
    std::cout<<"HUD v004 Deco CPU PASS: actual atlas/sprite UVs, wallet ticket, font, button states, slider, prize atlas, fade and resize\\n";
}
