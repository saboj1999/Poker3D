#include "NeutralInputRelease.h"
#include "JumpController.h"
#include <cassert>
#include <iostream>
int main() {
    Poker3D::NeutralInputRelease inventory,jumpGate,exitGate;
    exitGate.suppress();
    assert(!exitGate.ready(true,true)); // entry E held, cannot close
    assert(exitGate.ready(true,false));
    exitGate.suppress(); // focus loss while in modal requires release on return
    assert(!exitGate.ready(false,false));
    assert(!exitGate.ready(true,true)); // E or Escape held across focus
    assert(exitGate.ready(true,false));
    assert(exitGate.ready(true,true)); // subsequent fresh E/Escape accepted
    // Inventory keys and mouse remain suppressed until all are neutral and
    // focus has returned; loss of focus alone is not a release.
    inventory.suppress();jumpGate.suppress();
    assert(!inventory.ready(true,true));
    assert(!inventory.ready(false,false));
    assert(!inventory.ready(true,true));
    assert(inventory.ready(true,false));
    assert(inventory.ready(true,true));
    Poker3D::JumpController jump;
    auto step=[&](bool focus,bool space,bool ctrl){
        jump.step(.01f,jumpGate.ready(focus,space)&&focus&&space&&!ctrl,false);
    };
    step(false,false,false);step(true,true,true);step(true,true,false);
    assert(jump.canSit());
    step(true,false,false);assert(jump.canSit());
    step(true,true,false);assert(!jump.canSit());
    std::cout<<"Pinball modal held input and focus release PASS\n";
}
