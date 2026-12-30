#define POKER3D_SCREEN_HUD 1
#include <Caldera/Engine/Caldera.h>
#include <GLFW/glfw3.h>
#include "OnlineTableView.h"
#include "PokerPhase2.h"
#include "CasualTimingPolicy.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace std::chrono_literals;
using Phase2::HostTable;
static void street(HostTable& h,int board) {
    unsigned steps=0;
    while(h.snapshot(0).boardCount<board) {
        auto s=h.snapshot(0);assert(h.active()&&s.actor>=0&&++steps<40);
        assert(h.submit(s.actor,{s.revision,s.toCall?Action::Call:Action::Check,0}));
    }
}
static void finish(HostTable& h,bool fold) {
    if(!fold){auto s=h.snapshot(0);assert(s.canRaise&&h.submit(s.actor,{s.revision,Action::Raise,s.raiseToMax}));}
    unsigned steps=0;
    while(h.active()){
        auto s=h.snapshot(0);assert(s.actor>=0&&++steps<40);
        assert(h.submit(s.actor,{s.revision,fold?Action::Fold:s.toCall?Action::Call:Action::Check,0}));
    }
}
int main(){
    const std::array<SeatTrigger,4> seats{{{{-.98f,0,.73f}},{{-.45f,0,.85f}},{{.45f,0,.85f}},{{.98f,0,.73f}}}};
    const auto none=[](int){return 0.f;};
    const auto done=HostTable::Clock::time_point{}+30s;
    unsigned cases=0;
    for(unsigned peers:{2u,4u}) for(int board:{0,3,4,5}) for(bool fold:{false,true}){
        HostTable host;
        std::array<bool,4> connected{};std::array<int,4> seated{-1,-1,-1,-1};
        for(unsigned i=0;i<peers;++i){connected[i]=true;seated[i]=int(i);}
        host.sync(connected,seated);assert(host.start(0,481));street(host,board);
        auto before=host.snapshot(0);assert(before.boardCount==board);
        Caldera::Engine::Engine engine;NeutralHud hud(engine);OnlineTableView view(engine,seats,hud,{},true);
        view.apply(before);view.tick(.05f,none,true,true,true);
        finish(host,fold);auto paid=host.snapshot(0);assert(paid.street==Street::Complete&&paid.showdown!=fold);
        assert(!host.updateAutoStart(done,489,peers==4));
        const auto resultSec=CasualTiming::pokerResultSeconds(!fold,board),voteSec=CasualTiming::pokerVoteSeconds(!fold,board);
        const auto result=host.snapshot(0);assert(result.countdownSeconds==resultSec);
        view.apply(result);unsigned frames=0;
        while(!view.resultReady(result.handId)&&frames<300){view.tick(.05f,none,true,true,true);++frames;}
        assert(view.resultReady(result.handId));
        const double measured=frames*.05;
        std::cout<<peers<<" peers | "<<(fold?"fold":"showdown")<<" | prior board "<<board<<" | measured reveal "<<measured<<"s | vote "<<voteSec<<"s | auto "<<resultSec<<"s"<<std::endl;
        assert(measured<=CasualTiming::pokerRevealLeadSeconds(!fold,board)+.051);
        assert(!host.updateAutoStart(done+std::chrono::seconds(voteSec)-1ms,489,peers==4));
        auto ready=host.nextHandStatus(0,0);assert(!ready.open);
        assert(!host.updateAutoStart(done+std::chrono::seconds(voteSec),489,peers==4));
        unsigned eligible=0;
        for(unsigned p=0;p<peers;++p){auto q=host.nextHandStatus(p,0);if(q.localEligible){assert(q.open);++eligible;}}
        assert(eligible>=2&&eligible<=peers);
        assert(!host.updateAutoStart(done+std::chrono::seconds(resultSec)-1ms,489,peers==4));
        assert(host.updateAutoStart(done+std::chrono::seconds(resultSec),489,peers==4));
        assert(host.active()&&host.snapshot(0).handId==2);++cases;
    }
    assert(cases==16);
}
