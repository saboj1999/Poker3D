#include "TurnCue.h"
int main(int argc,char**) {
    // Compile/link the output path, but never invoke it in this test.
    if(argc==99) Poker3D::playLocalTurnCue();
    Poker3D::LocalTurnEdge edge;
    if(edge.observe(false,1)) return 1;
    if(!edge.observe(true,1) || edge.observe(true,1)) return 2;
    if(!edge.observe(true,2) || edge.observe(true,2)) return 3;
    if(edge.observe(false,2) || !edge.observe(true,2)) return 4;
    edge.reset();
    if(!edge.observe(true,2) || edge.observe(true,2)) return 5;
}
