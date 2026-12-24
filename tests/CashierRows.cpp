#include <Caldera/Engine/Engine.h>
#include "../src/CashierRows.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <array>
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
using Caldera::Engine::HudAnchor;
using Caldera::Engine::HudSprite;
using Caldera::Engine::InteractionMenu;

static void check(bool ok,const char* label) {
    if(!ok) { std::cerr<<label<<'\n'; std::exit(1); }
}

int main() {
    const std::array<std::string_view,6> labels{"Cashier","Money 5000   Chips 1000",
        "Buy 100 Chips for 100 Money","Sell 100 Chips for 100 Money","Close","Exchange opens between hands"};
    const auto actions=std::span(labels).subspan(2,3);
    Caldera::Engine::Engine engine;
    NeutralHud hud(engine);
    for(std::size_t i=0;i<labels.size();++i)
        hud.set("cashier.test."+std::to_string(i),std::string(labels[i]),HudAnchor::Center,0.f,CashierRows::offset(i));
    for(auto [w,h]:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{1320,850}}) {
        std::array<HudStyleLayout::Box,6> rows{};
        for(std::size_t i=0;i<rows.size();++i) {
            const auto b=rows[i]=CashierRows::bounds(labels[i],i,w,h);
            check(b.x>=0 && b.x+b.w<=w && b.y>=0 && b.y+b.h<=h,"panel clipped");
            check(std::abs(b.x+b.w/2.f-w/2.f)<.02f,"row no longer horizontally centered");
            if(i) check(rows[i-1].y+rows[i-1].h<b.y,"rows touch or overlap");
        }
        const float center=(rows.front().y+rows.back().y+rows.back().h)/2.f;
        check(std::abs(center-h/2.f)<=4.1f,"modal group no longer vertically centered");
        std::array<int,6> spriteCounts{};
        hud.draw(w,h);
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),
            [&](const HudSprite& sprite,float x,float y) {
                int owners=0;
                for(std::size_t i=0;i<rows.size();++i) {
                    const auto b=rows[i];
                    constexpr float epsilon=.02f;
                    if(x>=b.x-epsilon && x+sprite.width<=b.x+b.w+epsilon &&
                       y>=b.y-epsilon && y+sprite.height<=b.y+b.h+epsilon) {
                        ++owners; ++spriteCounts[i];
                    }
                }
                check(owners==1,"submitted panel/glyph outside its single measured row");
            });
        for(int count:spriteCounts) check(count>1,"panel or glyphs missing");
        InteractionMenu menu;
        check(menu.open({"Cashier","",{{11,std::string(actions[0])},{22,std::string(actions[1])},
               {33,std::string(actions[2])}}},InteractionMenu::Cursor::Captured,{}).has_value(),"menu open");
        for(std::size_t i=0;i<actions.size();++i) {
            const auto b=rows[i+2];
            const auto target=CashierRows::hit(actions,b.x+b.w/2,b.y+b.h/2,w,h);
            check(target && target==i,"row center selects wrong action");
            check(!CashierRows::hit(actions,b.x-2,b.y+b.h/2,w,h),"outside backing is clickable");
            const auto gapY=(b.y+b.h+rows[i+3].y)/2;
            check(!CashierRows::hit(actions,b.x+b.w/2,gapY,w,h),"gap is clickable");
            InteractionMenu::Input input{};
            input.hovered=menu.panel()->actions[*target].id;
            input.pointerDown=true;
            check(!menu.update(input).activated,"pointer down fired early");
            input.pointerDown=false;
            const auto result=menu.update(input);
            check(result.activated && *result.activated==11*(i+1),"CAL-123 pointer activated wrong action");
        }
        InteractionMenu::Input back{};
        back.back=true;
        const auto result=menu.update(back);
        check(result.cursor==InteractionMenu::Cursor::Captured && result.consumeGameplay,"cursor not restored");
    }
    std::cout<<"Cashier 720p, 1080p, 4K and windowed: actual HUD sprite rows, pointer actions, gaps and cursor restore PASS\n";
}
