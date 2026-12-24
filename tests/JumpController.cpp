#include "JumpController.h"
#include <iostream>

int main() {
    using J=Poker3D::JumpController;
    J jump;
    jump.step(.01f,true,true);
    if (jump.phase() != J::Phase::Grounded) return 1;
    jump.step(.01f,true,false); // held Space while standing from seat must not cause a jump
    if (!jump.canSit()) return 2;
    jump.step(.01f,false,false);
    jump.step(.01f,true,false);
    if (jump.phase() != J::Phase::Takeoff || jump.canSit() || jump.height() <= 0.f) return 3;
    for (int i=0; i<35; ++i) jump.step(.01f,true,false);
    if (jump.phase() != J::Phase::Takeoff || jump.height() < .69f) return 4;
    jump.step(.02f,true,false);
    if (jump.phase() != J::Phase::Fall) return 5;
    for (int i=0; i<37; ++i) jump.step(.01f,true,false);
    if (jump.phase() != J::Phase::Land || jump.height() != 0.f || jump.canSit()) return 6;
    for (int i=0; i<65; ++i) jump.step(.01f,true,false);
    if (jump.phase() != J::Phase::Grounded || jump.height() != 0.f || !jump.canSit()) return 7;
    jump.step(.01f,false,false);
    jump.step(.01f,true,false);
    if (jump.phase() != J::Phase::Takeoff) return 8;
    std::cout << "Jump controller passed: seated lockout, apex, fall, landing, held-key no repeat, next jump.\n";
}
