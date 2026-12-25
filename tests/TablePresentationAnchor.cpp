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
namespace E=Caldera::Engine;
static std::vector<std::string> cues;
static void recordCue(std::string_view cue) {cues.emplace_back(cue);}
static bool same(glm::vec3 a,glm::vec3 b) {return glm::distance(a,b)<.00003f;}
int main() {
    const TableVisualAnchor second{{4.75f,.18f,-2.75f}};
    const std::array<SeatTrigger,4> localSeats{{
        {{-.98f,0,.73f}},{{-.45f,0,.85f}},{{.45f,0,.85f}},{{.98f,0,.73f}}
    }};
    E::Engine engineA,engineB;
    NeutralHud shared(engineA);
    OnlineTableView a(engineA,localSeats,shared,{},true,recordCue);
    OnlineTableView b(engineB,localSeats,shared,second,false,recordCue);
    assert(same(a.boardCardsPoint(),HoldemTable::boardPoint));
    assert(same(b.boardCardsPoint(),second.world(a.boardCardsPoint())));
    for(unsigned i=0;i<4;++i) assert(same(b.cardAnchor(i),second.world(a.cardAnchor(i))));

    Phase2::Snapshot s{};
    s.revision=1;s.handId=1;s.recipient=0;s.actor=0;s.street=Street::Preflop;
    s.pot=15;s.dealer=0;s.smallBlind=1;s.bigBlind=2;
    s.ownHole={Card{2,0},Card{3,0}};
    for(unsigned i=0;i<4;++i) {
        s.players[i].stool=static_cast<int>(i);
        s.players[i].stack=175;
        s.players[i].inHand=true;
    }
    auto other=s; other.pot=315;
    a.apply(s); b.apply(other);
    const auto noKeys=[](int){return 0.f;};
    a.tick(0,noKeys,true,true); b.tick(0,noKeys,true,true);
    assert(cues==std::vector<std::string>{"turn"} && !b.showTurnNotice());
    assert(engineA.screenHud().labels.at("online.pot").text=="Pot: 15");

    s.revision=2;s.soundRevision=1;s.sound=TableSound::Bet;s.street=Street::Flop;
    s.pot=40;s.boardCount=3;s.board={Card{4,0},Card{5,0},Card{6,0}};
    s.players[1].folded=true;s.committedByStool[0]=25;
    other=s;other.pot=340;
    a.apply(s);b.apply(other);
    for(unsigned i=0;i<16;++i) {a.tick(.05f,noKeys,true,true);b.tick(.05f,noKeys,true,true);}
    assert((cues==std::vector<std::string>{"turn","bet","deal","turn"}));
    assert(engineA.screenHud().labels.at("online.pot").text=="Pot: 40");
    assert(same(b.ownCardsPoint(),second.world(a.ownCardsPoint())));

    const auto& x=engineA.objects;const auto& y=engineB.objects;
    assert(x.size()==y.size());
    unsigned cards=0,chips=0,inFlight=0;
    for(std::size_t i=0;i<x.size();++i) {
        assert(x[i].visible==y[i].visible);
        if(!x[i].visible || x[i].p.y<-10.f) continue;
        const auto& texture=engineA.textures.at(x[i].texture);
        assert(texture==engineB.textures.at(y[i].texture));
        assert(same(y[i].p,second.world(x[i].p)));
        assert(std::abs(x[i].p.x-y[i].p.x)>4.f);
        if(texture.starts_with("poker3d-chip-")) {
            ++chips;
            if(x[i].p.x>.16f && x[i].p.x<.57f && std::abs(x[i].p.z)<.23f) ++inFlight;
        } else ++cards;
    }
    assert(cards==14 && chips>0 && inFlight>0); // 8 hole/muck, 3 board, 3 marking discs
    const glm::vec3 pot{.36f,.75f,-.02f};
    assert(a.chipNear(pot) && b.chipNear(second.world(pot)) && !a.chipNear(second.world(pot)) && !b.chipNear(pot));
    b.clear(); // passive clear must not remove the focused HUD
    assert(engineA.screenHud().labels.at("online.pot").text=="Pot: 40");
    a.setPresentationFocused(false); b.setPresentationFocused(true);
    b.apply(other); b.tick(0,noKeys,true,true);
    assert(engineA.screenHud().labels.at("online.pot").text=="Pot: 340");
    std::cout<<"PASS: two views translate "<<cards<<" card/marker and "<<chips
             <<" stack/toss meshes; destination and landing queries are separated; only focused HUD and cue sink run\n";
}
