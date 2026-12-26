#include <Caldera/Engine/Engine.h>
#include "../src/WalletHud.h"
#include "../src/OnlineItemRoom.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace Poker3D;
    Caldera::Engine::Engine engine;
    NeutralHud hud(engine);
    LocalWallet model;
    WalletHud wallet(hud,model);
    using Caldera::Engine::HudSprite;
    const auto contains=[&](std::string label,float offset,int w,int h) {
        const auto expected=HudStyleLayout::box(label,HudAnchor::TopRight,-24.f,offset,w,h,NeutralHud::iconPrefix);
        bool panel=false,icon=false;
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),
            [&](const HudSprite& s,float x,float y) {
                assert(x>-.02f && y>-.02f && x+s.width<w+.02f && y+s.height<h+.02f);
                const float inset=3.f*expected.scale;
                panel |= std::abs(x-expected.x-inset)<.02f && std::abs(y-expected.y-inset)<.02f &&
                         std::abs(s.width-expected.w+2*inset)<.02f && std::abs(s.height-expected.h+2*inset)<.02f;
                icon |= std::abs(x-(expected.x+14.f*expected.scale))<.02f &&
                        std::abs(s.width-22.f*expected.scale)<.02f &&
                        y>expected.y && y+s.height<expected.y+expected.h;
            });
        return panel&&icon;
    };
    wallet.refresh(0,1000,7,true); // solo projection
    for(auto [w,h]:{std::pair{1920,1080},std::pair{1024,768}}) {
        hud.draw(w,h,true);
        assert(contains("Money 5000",120.f,w,h));
        assert(contains("Chips 1000",168.f,w,h));
        assert(contains("Tickets 7",216.f,w,h));
        hud.draw(w,h,false);
        assert(!contains("Tickets 7",216.f,w,h));
    }
    const auto receive=[](OnlineItemRoom& guest,unsigned ticks,unsigned revision) {
        RoomItemWire::Inventory s;
        s.stamp={13,revision}; s.tickets=ticks;
        const auto wire=RoomItemWire::encodeInventory(s);
        assert(!wire.empty() && guest.fromHost(wire,[](auto){}));
    };
    OnlineItemRoom guestA,guestB;
    guestA.begin(false); guestB.begin(false);
    assert(!guestA.syncedTickets() && !guestB.syncedTickets());
    wallet.refreshBalances(5000,1000,guestA.syncedTickets(),true);
    hud.draw(1280,720);
    assert(contains("Tickets --",216.f,1280,720));
    receive(guestA,0,1); receive(guestB,87,2);
    assert(guestA.syncedTickets()==0u && guestB.syncedTickets()==87u);
    receive(guestA,120,3); receive(guestA,87,2);
    wallet.refreshBalances(5000,1000,guestA.syncedTickets(),true);
    hud.draw(1280,720);
    assert(contains("Tickets 120",216.f,1280,720));
    guestA.begin(false);
    assert(!guestA.syncedTickets() && guestB.syncedTickets()==87u);
    wallet.clear();
    hud.draw(1280,720);
    assert(!contains("Tickets 120",216.f,1280,720));
    std::cout<<"PASS: actual retained sprite submission, scaled wallet icons, modal cleanup, and private online ticket snapshots with pending/zero/stale/reset handling.\n";
}
