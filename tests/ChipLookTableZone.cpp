#include <Caldera/Engine/Caldera.h>
#include "../src/BankrollStacks.h"
#include "../src/BetChips.h"
#include "../src/CasinoGameplayLayout.h"
#include "../src/CasinoReservePlan.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Poker3D;
namespace E=Caldera::Engine;
namespace fs=std::filesystem;
static constexpr std::array<glm::vec3,4> centers{{{-.65f,.75f,.26f},{-.25f,.75f,.28f},{.25f,.75f,.28f},{.65f,.75f,.26f}}};
static constexpr std::array<float,4> yaws{};
static unsigned visibleWith(const E::Engine& e,std::string_view family) {
    unsigned n=0;
    for(const auto& o:e.objects) if(o.visible&&o.p.y>-10.f &&
        e.textures.at(o.texture).starts_with(family)) ++n;
    return n;
}
static void generateFixtures() {
    // This test uses the render-record stub and must not modify real assets.
    assert(!fs::exists("assets"));
    constexpr std::array families{"A-heritage","B-deco","C-reserve"};
    constexpr std::array colors{"ivory","red","blue","emerald","violet","charcoal"};
    for(auto family:families) for(auto color:colors) for(auto side:{"face","side"}) {
        const fs::path p=std::string("assets/textures/chip-looks/")+family+"/poker3d-chip-"+color+"-"+side+".png";
        fs::create_directories(p.parent_path());std::ofstream(p).put('x');
    }
}
static void exercise(TableVisualAnchor anchor,bool reserve) {
    E::Engine engine;
    BankrollStacks stack(engine,anchor);
    auto selected=ChipLooks::houseLooks;
    stack.refresh({100,100,0,0},centers,yaws,selected);
    assert(visibleWith(engine,"chip-looks/B-deco/")==4);
    selected={ChipLook::Reserve,ChipLook::Heritage,ChipLook::Deco,ChipLook::Deco};
    stack.refresh({100,100,0,0},centers,yaws,selected);
    assert(visibleWith(engine,reserve?"chip-looks/C-reserve/":"chip-looks/B-deco/")==2);
    assert(visibleWith(engine,"chip-looks/A-heritage/")==2);
    if(!reserve) assert(!visibleWith(engine,"chip-looks/C-reserve/"));
    BetChips toss(engine,anchor);
    toss.launch(centers[0],100,ChipLook::Reserve);
    assert(visibleWith(engine,reserve?"chip-looks/C-reserve/":"chip-looks/B-deco/")>=4);
    if(!reserve) assert(!visibleWith(engine,"chip-looks/C-reserve/"));
    toss.award(centers,{100,0,0,0},false,selected);
    for(int i=0;i<14;++i) toss.update(.05f,false);
    assert(toss.payoutAnimating());
    assert(visibleWith(engine,reserve?"chip-looks/C-reserve/":"chip-looks/B-deco/")>=4);
    if(!reserve) assert(!visibleWith(engine,"chip-looks/C-reserve/"));
    assert(selected[0]==ChipLook::Reserve); // never mutate a selection to present a table.
}
int main() {
    generateFixtures();
    for(unsigned i=0;i<CasinoGameplayLayout::pokerOrigins.size();++i) {
        const auto anchor=CasinoGameplayLayout::pokerOrigins[i];
        assert(anchor.y==0.f);
        exercise(TableVisualAnchor{anchor,true,i},false);
    }
    for(const auto& origin:CasinoGameplayLayout::rouletteOrigins) assert(origin.y==0.f);
    assert(ReservePlan::slots[0].use==ReservePlan::Use::PreviewProp);
    assert(ReservePlan::slots[4].use==ReservePlan::Use::PreviewProp);
    assert(ReservePlan::slots[9].use==ReservePlan::Use::PreviewProp);
    assert(ReservePlan::slots[10].use==ReservePlan::Use::PreviewProp);
    // Height alone is not a grant. This elevated fictional fixture still
    // renders House art; only an explicitly authored playable zone may show Reserve.
    const auto higher=ReservePlan::slots[0].shellOrigin;
    exercise(TableVisualAnchor{higher,true,0},false);
    exercise(TableVisualAnchor{higher,true,0,ChipLooks::TableZone::Reserve},true);
    std::cout<<"PASS poker bank/toss/payout: two live House stations, elevated non-Reserve fixture, explicit simulated future Reserve station; selection unchanged.\n";
}
