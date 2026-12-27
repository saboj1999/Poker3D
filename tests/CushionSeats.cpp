#include "../src/CushionSeats.h"
#include <cstdlib>

using namespace Poker3D;
void require(bool result) { if(!result) std::abort(); }

int main() {
    CushionSeats cushions;
    PrizeSession items{3};
    require(items.grantItem(1,"novelty-whoopee-cushion-burgundy").has_value());
    require(items.selectSlot(1,0));
    const auto selected=items.describe(1,{PrizeSession::Region::Hotbar,0}).value();
    CushionSeats::Seat seat{{CushionSeats::Game::Poker,1,1},{0,.6f,0}};
    auto occupied=seat;occupied.occupied=true;
    require(!cushions.place(occupied,{0,0,1},true,items,1,selected.id,selected.revision));
    require(!cushions.place(seat,{0,0,2},true,items,1,selected.id,selected.revision));
    require(!cushions.place(seat,{0,0,1},false,items,1,selected.id,selected.revision));
    require(!cushions.place(seat,{0,0,1},true,items,1,selected.id,selected.revision+1));
    require(cushions.place(seat,{0,0,1},true,items,1,selected.id,selected.revision));
    require(!items.held(1) && cushions.at(seat.key));
    require(!cushions.place(seat,{0,0,1},true,items,1,selected.id,selected.revision));
    const auto first=cushions.at(seat.key)->item;
    unsigned cues=0;
    auto cue=[&](const auto&) {++cues;};
    cushions.observe(seat.key,true,cue);
    cushions.observe(seat.key,true,cue);
    require(cues==1);
    require(!cushions.retrieve(seat.key,{0,0,1},true,items,2,first.id,first.revision));
    cushions.observe(seat.key,false,cue);
    cushions.observe(seat.key,true,cue);
    require(cues==2);
    cushions.observe(seat.key,false,cue);
    require(cushions.retrieve(seat.key,{0,0,1},true,items,2,first.id,first.revision));
    require(!cushions.retrieve(seat.key,{0,0,1},true,items,3,first.id,first.revision));
    require(items.describe(2,{PrizeSession::Region::Hotbar,0})->id==first.id);
}
