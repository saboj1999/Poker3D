#include "../src/Jukebox.h"
#include <cassert>
#include <sstream>
#include <iostream>
int main(){
    using namespace Poker3D;
    using namespace JukeboxRoom;
    std::istringstream input("solo\tC:\\local\\a.wav\nshared-1\tRoom Track\tC:\\local\\b.wav\nshared-1\tDuplicate\tC:\\local\\c.wav\n../path\tInvalid\tC:\\local\\d.wav\n");
    const auto list=LocalMusic::readCatalog(input,[](const auto&){return true;});
    assert(list.size()==2 && list[0].id.empty() && list[1].id=="shared-1");
    assert(!Jukebox::localTrack(list,"not-local") && Jukebox::localTrack(list,"shared-1")==2u);
    auto hostMenu=Jukebox::panel(list,Jukebox::Mode::Host);
    assert(hostMenu.actions[0].id==Jukebox::firstTrack+1 && hostMenu.actions[1].id==Jukebox::stopTrack);
    const auto guestMenu=Jukebox::panel(list,Jukebox::Mode::Guest);
    assert(guestMenu.actions.size()==3 && guestMenu.actions.front().id==Jukebox::volume);
    Host host;
    Guest guest,late;
    assert(!host.select("C:\\local\\b.wav",1000));
    assert(host.select("shared-1",1000));
    const auto initial=encode(host.snapshot(1010));
    assert(guest.accept(initial) && guest.state().elapsedMs==10 && guest.state().id=="shared-1");
    assert(initial.size()==14+guest.state().id.size() && initial.find("local")==std::string::npos);
    assert(late.accept(encode(host.snapshot(4150))) && late.state().elapsedMs==3150);
    assert(!guest.accept(initial) && !guest.accept(initial+"!"));
    assert(host.select({},5000));
    assert(guest.accept(encode(host.snapshot(5001))) && guest.state().id.empty() && guest.state().elapsedMs==0);
    assert(!guest.accept(initial));
    assert(host.select("east-test",5100,1));
    assert(guest.accept(encode(host.snapshot(5400,1))) && guest.state(1).source==1);
    assert(guest.state(1).id=="east-test" && guest.state(0).id.empty());
    late={}; assert(!late.state().revision && late.state().id.empty());
    std::cout<<"PASS: host-only track/stop controls, explicit local mapping, metadata validation, stale/late join/stop/reset.\n";
}
