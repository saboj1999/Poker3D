#include "LocalMusic.h"
#include "SettingsState.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
    std::array<LocalMusic::Volume,24> gains;
    const auto read=[&](unsigned count){return SettingsV002::readGains(count,[&](unsigned i)->const auto&{return gains[i];},[](unsigned i){return std::to_string(i);});};
    const auto original=read(16);assert(original.size()==16);
    auto requested=original;requested[0].volume=55;requested[0].muted=true;requested[15].volume=75;
    auto apply=[&](const auto& a){SettingsV002::applyGains(a,16,[&](unsigned i)->auto&{return gains[i];});};
    apply(requested);assert(read(16)==requested&&gains[16].get().percent==100);
    apply(requested);assert(read(16)==requested);
    apply(original);assert(read(16)==original);
    apply(SettingsV002::Snapshot{});assert(read(16)==original);
    assert(read(1).size()==1);
    std::cout<<"PASS actual LocalMusic::Volume adapter, 16 independent active stations and idempotence.\n";
}
