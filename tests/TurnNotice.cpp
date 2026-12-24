#include "TurnCue.h"
#include <chrono>
#include <iostream>
using namespace std::chrono_literals;
int main() {
    Poker3D::LocalTurnNotice alert;
    const Poker3D::LocalTurnNotice::Clock::time_point t{};
    if(alert.visible(t) || alert.observe(false,1,t)) return 1;
    if(!alert.observe(true,1,t) || !alert.visible(t)) return 2;
    if(alert.observe(true,1,t+1s) || !alert.visible(t+1999ms) || alert.visible(t+2s)) return 3;
    if(!alert.observe(true,2,t+3s) || !alert.visible(t+3s)) return 4;
    if(alert.observe(false,2,t+3100ms) || alert.visible(t+3100ms)) return 5;
    if(!alert.observe(true,2,t+3200ms) || !alert.visible(t+3200ms)) return 6;
    alert.reset();
    if(alert.visible(t+3300ms) || !alert.observe(true,2,t+3300ms)) return 7;
    std::cout << "Turn notice entry, dedup, new street, expiry, cancellation and reset passed\n";
}
