#include "PokerAudioEvent.h"
#include "GameAudio.h"
#include <iostream>
using namespace Poker3D;
int main(){
    TableSoundEdge edge;
    if (tableSound(Action::Raise,false)!=TableSound::Bet ||
        tableSound(Action::Raise,true)!=TableSound::Raise ||
        tableSound(Action::Check,false)!=TableSound::Check ||
        tableSound(Action::Fold,true)!=TableSound::Fold) return 1;
    if(edge.observe(3,TableSound::Raise)!=TableSound::None ||
       edge.observe(3,TableSound::Raise)!=TableSound::None ||
       edge.observe(2,TableSound::Check)!=TableSound::None ||
       edge.observe(5,TableSound::Call)!=TableSound::Call) return 2;
    edge.reset();
    if(edge.observe(5,TableSound::Call)!=TableSound::None) return 3;
    StepSound step;
    if (!step.observe(.4f,true,false,false).empty() ||
        step.observe(.25f,true,false,false)!="step-1" ||
        !step.observe(2.f,false,false,false).empty() ||
        !step.observe(2.f,true,true,false).empty() ||
        step.observe(.85f,true,false,true)!="step-2") return 4;
#ifdef _WIN32
    for(const auto* cue : {"check","bet","raise","call","fold","deal","win","step-1","step-2",
                           "sit","stand","land","booth-open","booth-ok","booth-denied"}) {
        const auto wav=AudioDetail::readMonoWav(cue);
        if(wav.rate!=24000 || wav.pcm.empty()) return 5;
    }
    if(!AudioDetail::readMonoWav("missing").pcm.empty()) return 6;
#endif
    std::cout << "Poker sound events, footstep gating and WAV decoding passed.\n";
}
