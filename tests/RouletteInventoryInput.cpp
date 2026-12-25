#include "RouletteInventoryInput.h"
#include <cassert>
#include <iostream>
using Poker3D::RouletteInventoryInput::ownsTableInput;
int main() {
    bool wasClick=false;
    int placed=0;
    const auto frame=[&](bool wasOpen,bool open,bool consumed,bool click) {
        if(ownsTableInput(wasOpen,open,consumed) && click && !wasClick) ++placed;
        wasClick=click; // mirrors rouletteWasMouse updating even while blocked
    };
    frame(false,false,false,true); // place an initial wager
    frame(false,true,true,false); // open inventory
    frame(true,true,true,true); // drag
    frame(true,false,true,true); // close with a click
    frame(false,false,false,true); // held on next frame
    frame(false,false,false,false); // release over felt
    assert(placed==1);
    frame(false,false,false,true); // only fresh new click bets again
    assert(placed==2 && !ownsTableInput(true,false,false) &&
           !ownsTableInput(false,false,true));
    std::cout<<"Roulette inventory input: overlay and closing frame swallow clicks; fresh click resumes.\n";
}
