#include "../src/JukeboxStations.h"
#include "../src/LocalMusic.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace Poker3D;
    namespace W=JukeboxRoom;
    namespace S=JukeboxStations;
    W::Host host;
    W::Guest guest,late;
    constexpr std::array<unsigned,4> rooms{0,2,13,W::sources-1};
    for(const auto i:rooms){
        assert(host.snapshot(0,i).source==i && host.snapshot(0,i).id.empty());
        assert(host.select("room-"+std::to_string(i),1000+i,i));
        const auto bytes=W::encode(host.snapshot(1400,i));
        assert(bytes.size()<=14+W::maxId && guest.accept(bytes));
        assert(guest.state(i).source==i && guest.state(i).elapsedMs==400-i);
        assert(!guest.accept(bytes)); // duplicate cannot restart this or another room
    }
    for(const auto i:rooms) {
        assert(guest.state(i).id=="room-"+std::to_string(i));
        assert(late.accept(W::encode(host.snapshot(2000,i))));
        assert(late.state(i).elapsedMs==1000-i);
    }
    assert(host.select({},2100,13));
    assert(guest.accept(W::encode(host.snapshot(2200,13))));
    assert(guest.state(13).id.empty() && guest.state(0).id=="room-0" &&
           guest.state(2).id=="room-2" && guest.state(W::sources-1).id=="room-"+std::to_string(W::sources-1));
    assert(!guest.acceptSource(W::encode(host.snapshot(2300,2)),2));
    assert(!host.select("x",0,W::sources));
    assert(W::encode({2,0,"x",W::sources}).empty());
    auto invalid=W::encode(host.snapshot(2300,0));invalid[13]=static_cast<char>(0x80);
    assert(!W::decode(invalid)); // no aliased alternate tags for legacy station zero.

    constexpr std::array<unsigned,5> currentSources{1,4,5,10,12};
    const auto casino=S::layout(true),demo=S::layout(false);
    assert(casino.size()==currentSources.size() && demo.size()==1 && demo[0].wireSource==0);
    W::Host casinoHost;
    W::Guest casinoGuest,demoGuest,casinoLate;
    for(unsigned source=0;source<W::sources;++source) {
        assert(casinoHost.select("track-"+std::to_string(source),1000,source));
        const auto packet=W::encode(casinoHost.snapshot(1500,source));
        const auto found=std::find(currentSources.begin(),currentSources.end(),source);
        const auto slot=S::acceptState(casinoGuest,casino,packet);
        assert(bool(slot)==(found!=currentSources.end()));
        assert(bool(S::acceptState(demoGuest,demo,packet))==(source==0));
        if(slot) {
            assert(casino[*slot].wireSource==source && casinoGuest.state(source).id=="track-"+std::to_string(source));
            assert(!S::acceptState(casinoGuest,casino,packet)); // no restart on repeat
            assert(S::acceptState(casinoLate,casino,W::encode(casinoHost.snapshot(2000,source)))==slot);
            assert(casinoLate.state(source).elapsedMs==1000);
        } else {
            assert(!casinoGuest.state(source).revision);
        }
    }
    assert(casinoHost.select({},2100,10));
    assert(S::acceptState(casinoGuest,casino,W::encode(casinoHost.snapshot(2200,10)))==3);
    assert(casinoGuest.state(10).id.empty() && casinoGuest.state(12).id=="track-12");
    auto oldRoom=W::encode(casinoHost.snapshot(2200,12));
    oldRoom[3]=static_cast<char>(0x22);
    assert(!S::acceptState(casinoGuest,casino,oldRoom));

    constexpr auto lobby=S::at("Lobby",{0.f,0.f,0.f},{{-2.f,-3.f},{4.f,3.f}});
    constexpr auto upper=S::at("Upstairs",{0.f,5.44f,0.f},{{-2.f,-3.f},{4.f,3.f}},1.5707963f);
    const glm::vec3 lobbyEar{0.f,1.464f,1.3f},upperEar=lobbyEar+glm::vec3(0.f,5.44f,0.f);
    assert(S::sharesRoom(lobby,lobbyEar) && !S::sharesRoom(upper,lobbyEar));
    assert(S::sharesRoom(upper,upperEar) && !S::sharesRoom(lobby,upperEar));
    assert(!S::sharesRoom(lobby,{4.01f,1.464f,0.f}));
    const std::array<S::Station,2> stacked{lobby,upper};
    assert(S::aim(stacked,upperEar,glm::normalize(upper.prop.center()-upperEar),upperEar)==1u);
    assert(!S::near(upper,lobbyEar) && S::near(upper,upperEar));
    assert(S::blocksWalk(lobby,lobbyEar-glm::vec3(0.f,0.f,1.3f),.2f));
    assert(!S::blocksWalk(lobby,upperEar-glm::vec3(0.f,0.f,1.3f),.2f));
    const auto a=S::bounds(lobby),b=S::bounds(upper);
    assert(std::abs(a.half.x-b.half.z)<.001f && std::abs(a.half.z-b.half.x)<.001f);
    assert(LocalMusic::proximityPercent(16.f,0.f,true,100)>0 &&
           LocalMusic::proximityPercent(18.f,0.f,true,100)==0 &&
           LocalMusic::proximityPercent(9.f,0.f,true,25)==0 &&
           LocalMusic::proximityPercent(0.f,0.f,false)==0);
    std::array<LocalMusic::Volume,3> gain;
    gain[2].set(50);gain[0].toggleMute();
    assert(gain[0].effective()==0 && gain[1].effective()==100 && gain[2].effective()==50);
    std::cout<<"PASS: distinct room snapshots, stop/late join/signed wire limits, upstairs targeting, room-gated panning range and independent local volume.\n";
}
