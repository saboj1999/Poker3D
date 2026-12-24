#include "SoloWorldItems.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
static void expect(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(1);}}
int main() {
    using Region=PrizeSession::Region;
    PrizeSession p(3);
    int tickets=12;
    const auto starter=p.grantStarter(1);
    expect(starter && p.hotbarId(1,0) && !p.instanceId(1,0),"free grant not hotbar only");
    expect(p.purchase(1,{1,"rubber-duck"},tickets,true)==PrizeResult::Applied && tickets==9 &&
           p.hotbarId(1,1) && !p.instanceId(1,0),"prize not hotbar first");
    for(unsigned i=0;i<5;++i) expect(p.grantItem(2,"test-cube").has_value(),"fill hotbar");
    expect(p.purchase(2,{1,"rubber-duck"},tickets,true)==PrizeResult::Applied && tickets==6 &&
           p.carried(2,0)->sku=="rubber-duck","full hotbar didn't move prize purchase into backpack");
    for(unsigned i=0;i<25;++i) expect(p.grantItem(3,"test-cube").has_value(),"fill all 25");
    expect(!p.grantItem(3,"test-cube") && p.purchase(3,{1,"rubber-duck"},tickets,true)==PrizeResult::InventoryFull &&
           tickets==6,"capacity charged or accepted item 26");
    const auto duck=p.hotbarId(1,1);
    expect(p.move(1,{Region::Hotbar,1},{Region::Backpack,9})&&p.instanceId(1,9)==duck&&!p.hotbarId(1,1),
           "hotbar move duplicated owner");
    expect(p.assign(1,0,9) && p.hotbarId(1,0)==duck && p.instanceId(1,9)!=duck &&
           p.selectSlot(1,0) && p.heldAction(1)==ItemAction::Squeak,"selected hotbar did not follow actual occupant");
    Caldera::Engine::Engine engine;
    SoloWorldItems world(engine);
    expect(world.throwHeld(p,1,{0.f,1.f,1.f},{1.f,0.f,0.f},4.5f,4.f,5),"throw failed");
    const auto body=world.items()[0]->body;
    expect(world.items()[0]->transfer.id==duck && world.items()[0]->transfer.revision==2 &&
           !p.hotbarId(1,0)&&!p.owns(1,"rubber-duck"),"throw didn't vacate physical hotbar");
    expect(world.pickup(0,p,3)==SoloWorldItems::Pickup::BackpackFull && world.items()[0] &&
           engine.getBodyPosition(body).has_value(),"full 25 pickup lost world item/body");
    const auto discarded=p.hotbarId(3,2);
    expect(discarded && p.remove(3,*discarded),"free hotbar cell for pickup");
    expect(world.pickup(0,p,3)==SoloWorldItems::Pickup::Applied && p.hotbarId(3,2)==duck &&
           !world.items()[0] && !engine.getBodyPosition(body),"pickup didn't fill first hotbar vacancy");
    expect(p.selectSlot(3,2)&&world.throwHeld(p,3,{0.f,1.f,1.f},{1.f,0.f,0.f},4.5f,4.f,5)&&
           world.items()[0]->transfer.revision==4,"pickup/moves changed stable identity or revision");
    expect(world.pickup(0,p,2)==SoloWorldItems::Pickup::Applied && p.instanceId(2,1)==duck,
           "pickup did not fall back to first empty backpack when hotbar full");
    std::cout<<"25 physical cells: grants/prizes/pickups hotbar-first, full denial keeps tickets/body, single owner, stable throw/pickup ID and revision PASS\n";
}
