#define POKER3D_SCREEN_HUD 1
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#undef near
#undef far
#endif
#include <Caldera/Engine/Caldera.h>
#include "../src/OnlineTableView.h"
#include <cassert>
#include <iostream>

using namespace Poker3D;
int main() {
    Caldera::Engine::Engine engine;
    double now=0;
    NeutralHud hud(engine,[&]{return now;});
    std::array<SeatTrigger,4> seats{};
    OnlineTableView view(engine,seats,hud,{},true,[](std::string_view){});
    Phase2::Snapshot s{};
    s.revision=1;s.handId=1;s.recipient=0;s.actor=1;
    s.street=Street::Preflop;s.pot=15;
    for(unsigned i=0;i<4;++i) {
        s.players[i].stool=static_cast<int>(i);
        s.players[i].stack=175;s.players[i].inHand=true;
    }
    const auto keys=[](int){return 0.f;};
    const auto has=[&](const char* key){return engine.screenHud().labels.contains(key);};
    const auto draw=[&]{hud.draw(1920,1080);};
    view.apply(s);view.tick(0,keys,true,true);draw();
    assert(has("online.pot") && has("online.turn"));
    now=6;
    ++s.revision;view.apply(s);draw(); // transport revision is not a semantic event
    assert(!has("online.pot") && has("online.turn")); // remote current turn stays
    s.actor=0;++s.revision;view.apply(s);draw();
    now=12;view.apply(s);draw();
    assert(!has("online.pot") && has("online.turn") && has("online.actions"));
    s.actor=-1;s.street=Street::Complete;s.players[0].payout=15;
    ++s.revision;view.apply(s);draw();
    assert(has("online.pot") && has("online.turn"));
    now=18;view.apply(s);draw();
    assert(!has("online.pot") && !has("online.turn"));
    view.tick(0,keys,false,false);draw();
    view.tick(0,keys,true,true);draw();
    assert(has("online.pot") && has("online.turn")); // stand/reseat resets
    now=24;draw();assert(!has("online.pot"));
    view.setPresentationFocused(false);draw();
    view.setPresentationFocused(true);view.apply(s);view.tick(0,keys,true,true);draw();
    assert(has("online.pot")); // table ownership switch resets
    now=30;view.apply(s);draw();assert(!has("online.pot"));
    view.tick(0,keys,false,true);draw();
    assert(has("online.pot")); // presentation/control mode switch reveals
    view.clear();draw();
    assert(!has("online.pot") && !has("online.turn") && !has("online.actions"));
    std::cout<<"PASS: actual replicated view revision dedup, remote/local turn, results, stand, focus/mode, clear\n";
}
