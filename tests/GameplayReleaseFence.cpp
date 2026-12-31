#include "GameplayReleaseFence.h"
#include "PokerNextHand.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace Poker3D;
// Exact common sample happens before pause handling. The menu may resume
// during that frame, but raw room input is blocked for the captured sample.
struct InputFrame {bool room=true,focus=true,pause=false;uint32_t keys=0;};
struct EdgeHarness {
    GameplayReleaseFence gate;
    uint32_t previous=0,events=0;
    uint64_t ticks=0,checks=0;
    uint32_t frame(InputFrame x,uint32_t expected){
        const bool ready=gate.sample(x.room,x.focus,x.pause,[&]{return x.keys==0;});
        const uint32_t effective=x.room&&ready?x.keys:0;
        const uint32_t fresh=effective&~previous;previous=effective;
        events|=fresh;++ticks; // host time does not depend on readiness
        assert(fresh==expected);++checks;return effective;
    }
};
int main(){
    // 16 independent common actions: E, B, Esc, N,L,H,K,J, Enter, Space,
    // stake up/down, undo, left/right mouse, movement. Test each as an edge,
    // and all masks together (keys held before and after focus/menu changes).
    constexpr unsigned actions=16;constexpr uint32_t all=(1u<<actions)-1;
    uint64_t frames=0, assertions=0;
    for(unsigned action=0;action<=actions;++action){
        const uint32_t k=action==actions?all:1u<<action;
        for(unsigned mode=0;mode<3;++mode){
            for(unsigned hold=1;hold<=25;++hold){
                EdgeHarness h;
                h.frame({},0);
                h.frame({true,true,false,k},k);
                // Key never actually released before context loss.
                auto lost=InputFrame{mode!=2,mode!=0,mode==1,k};
                h.frame(lost,0);
                for(unsigned i=0;i<hold;++i){
                    lost.keys=i%2?0:k; // fake unfocused or modal zero samples
                    h.frame(lost,0);
                }
                // Reenter room or regain focus with prior key still down.
                for(unsigned i=0;i<hold;++i)h.frame({true,true,false,k},0);
                // A different input (mouse or B) also does not release the fence.
                h.frame({true,true,false,k|4u},0);
                h.frame({true,true,false,0},0);
                h.frame({true,true,false,k},k);
                h.frame({true,true,false,k},0);
                h.frame({},0);
                h.frame({true,true,false,k},k);
                assert(h.ticks==h.checks);
                frames+=h.ticks;assertions+=h.checks+1;
            }
        }
    }
    // New input can first appear in the pause menu; it must not turn into a
    // table action on the exact frame the menu closes.
    for(unsigned action=0;action<actions;++action){
        EdgeHarness h;uint32_t k=1u<<action;
        h.frame({},0);h.frame({true,true,true,0},0);
        h.frame({true,true,true,k},0);h.frame({true,true,false,k},0);
        h.frame({true,true,false,0},0);h.frame({true,true,false,k},k);
        frames+=h.ticks;assertions+=h.checks;
    }
    // Ordinary play remains responsive; no extra release frame when active.
    EdgeHarness h;h.frame({true,true,false,1},1);
    h.frame({true,true,false,3},2);h.frame({true,true,false,6},4);
    h.frame({true,true,false,0},0);h.frame({true,true,false,all},all);
    frames+=h.ticks;assertions+=h.checks;
    // Real next-hand KeyEdge must sample raw N before applying the fence:
    // this preserves the first fresh N after a neutral focus-regain frame.
    {
        GameplayReleaseFence g;
        NextHand::KeyEdge n;
        auto frame=[&](bool focus,bool pause,bool held){
            const bool permit=g.sample(true,focus,pause,[&]{return !held;});
            return n.poll(held,focus)&&permit;
        };
        assert(!frame(true,false,false));
        assert(frame(true,false,true));
        assert(!frame(false,false,true));
        assert(!frame(false,false,false));
        assert(!frame(true,false,true));
        assert(!frame(true,false,false));
        assert(frame(true,false,true));
        assert(!frame(true,true,true));
        assert(!frame(true,false,true));
        assert(!frame(true,false,false));
        assert(frame(true,false,true));
        assertions+=11;frames+=11;
    }
    std::cout<<frames<<" common input frames, "<<assertions<<" assertions PASS; pause, focus, reconnect, chord and neutral release\n";
}
