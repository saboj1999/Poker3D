#include "../src/WorldGameLabelPolicy.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::WorldGameLabels;
int main(){
    assert(label("Poker 1",status(true),4)=="Poker 1 | ACTIVE");
    assert(label("Roulette 2",status(false,2),11)=="Roulette 2 | 2 free");
    assert(label("Blackjack 1",status(false,0),4)=="Blackjack 1 | Full");
    assert(label("Poker 1",status(true),13)=="Poker 1");
    assert(label("Baccarat 2",status(false),4)=="Baccarat 2");
    chess::RoomState c;assert(chessStatus(c,false).empty());
    c.match=1;c.revision=1;assert(chessStatus(c,true)=="1 free");
    c.phase=chess::Phase::Playing;assert(chessStatus(c,false)=="ACTIVE");
    c.phase=chess::Phase::Finished;assert(chessStatus(c,false)=="Complete");
    std::cout<<"Rev03 waypoint public status, truthful unknown states, distance title-only and Chess PASS\n";
}
