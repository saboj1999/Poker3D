#include "GameAudio.h"
#include "RoomItemWire.h"
#include <cassert>
#include <iostream>
#include <limits>
int main() {
    using namespace Poker3D;
    using namespace ItemAudio;
    constexpr Point ear{};
    const auto close=gains(ear,{0,0,0},0.f,duckGain);
    const auto right=gains(ear,{0,0,1},0.f,duckGain);
    const auto left=gains(ear,{0,0,-1},0.f,duckGain);
    assert(close.left==duckGain && close.right==duckGain);
    assert(right.right==close.right && right.left<right.right);
    assert(left.left==close.left && left.right<left.left);
    assert(gains(ear,{0,0,1},3.14159f,duckGain).left>right.left);
    assert(gains(ear,{0,5,0},0.f,duckGain).left<close.left);
    assert(gains(ear,{0,0,10},0.f,duckGain).right==0.f);
    assert(gains(ear,{0,std::numeric_limits<float>::quiet_NaN(),0},0.f,duckGain).left==0.f);
    assert(anchor({.5f,0,0},ear).x==.5f && anchor({-200,0,0},ear).x==0.f);
    assert(sameScene(true,true) && !sameScene(true,false) && !sameScene(false,true));
    namespace Wire=RoomItemWire;
    const Wire::Event event{{7,3},{1,2,Wire::Kind::RubberDuck},1,Wire::Effect::DuckSqueak};
    const auto encoded=Wire::encodeEvent(event);
    Wire::Event received;
    Wire::EventInbox inbox; inbox.begin(7);
    assert(Wire::decodeEvent(encoded,received) && inbox.accept(received) && !inbox.accept(received));
    // No audio-device initialization during the fixture.
    std::cout<<"Item audio: proximity, stereo orientation, scene, fallback and single event delivery passed.\n";
}
