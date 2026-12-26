#include <Caldera/Engine/Engine.h>
#include "../src/InventoryControls.h"
#include "../src/SoloPrizes.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace Poker3D;
    using Menu=Caldera::Engine::InteractionMenu;
    assert(glfwInit());
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
    auto* window=glfwCreateWindow(1280,720,"hidden UI geometry",nullptr,nullptr);
    assert(window);
    for(const auto dimensions:{std::pair{1280,720},std::pair{1920,1080}}) {
        glfwSetWindowSize(window,dimensions.first,dimensions.second);glfwPollEvents();
        HudViewport vp(window);
        assert(vp.valid()&&!glfwGetWindowAttrib(window,GLFW_VISIBLE));
        for(int dpi:{1,2}) {
            // Actual queried viewport plus explicit 2x framebuffer/logical ratio.
            auto scaled=vp;scaled.width*=dpi;scaled.height*=dpi;
            const auto check=[&](InventoryControlsLayout::Rect design) {
                const auto r=InventoryControlsLayout::fit(scaled,design);
                const auto p=scaled.toFramebuffer((r.x+r.w*.5f)*scaled.logicalWidth/scaled.width,
                                                 (r.y+r.h*.5f)*scaled.logicalHeight/scaled.height);
                assert(r.contains(p));
                assert(!r.contains({r.x+r.w,r.y+r.h*.5f}));
                assert(r.x>=0&&r.y>=0&&r.x+r.w<=scaled.width&&r.y+r.h<=scaled.height);
            };
            for(std::size_t i=0;i<6;++i) check(InventoryControlsLayout::tile(i));
            for(std::size_t i=0;i<3;++i) check(InventoryControlsLayout::cashier(i));
            check(InventoryControlsLayout::buy());check(InventoryControlsLayout::close());
            std::cout<<"Geometry PASS "<<scaled.width<<"x"<<scaled.height<<" logical "<<scaled.logicalWidth<<"x"<<scaled.logicalHeight<<"\n";
        }
    }
    Menu menu;Menu::Input input{};
    input.confirm=true;
    assert(menu.open({"Test","",{{1,"Buy"},{2,"Close"}}},Menu::Cursor::Hidden,input));
    assert(!menu.update(input).activated);
    menu.update({});input={};input.pointerDown=true;input.hovered=1;
    assert(!menu.update(input).activated);
    menu.setEnabled(1,false);input.pointerDown=false;
    assert(!menu.update(input).activated);
    input.back=true;const auto closed=menu.close(input);
    assert(closed.cursor==Menu::Cursor::Hidden&&closed.consumeGameplay);
    assert(menu.update(input).consumeGameplay);
    assert(menu.update({}).consumeGameplay);
    assert(!menu.update({}).consumeGameplay);
    PrizeSession prizes(3);int tickets=1000;
    assert(prizes.purchase(1,{1,"rubber-duck"},tickets,true)==PrizeResult::Applied);
    const auto balance=tickets;
    assert(prizes.purchase(1,{1,"rubber-duck"},tickets,true)==PrizeResult::AlreadyApplied&&tickets==balance);
    for(unsigned i=2;i<=25;++i) assert(prizes.purchase(1,{i,"rubber-duck"},tickets,true)==PrizeResult::Applied);
    assert(!prizes.equipped(1));
    const auto fullBalance=tickets;
    assert(prizes.purchase(1,{26,"rubber-duck"},tickets,true)==PrizeResult::InventoryFull&&tickets==fullBalance);
    assert(InventorySkin::icon("future-sku")==3&&InventorySkin::icon("rubber-duck")==4);
    glfwDestroyWindow(window);glfwTerminate();
    std::cout<<"PASS: modal held-input/disabled/cursor/drain, repeat/duplicate/full/no-autoequip, sprite fallback\n";
}
