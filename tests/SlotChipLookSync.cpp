#include "../src/SlotWire.h"
#include "../src/ChipLookWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace S=Slots;
int main() {
    static_assert(static_cast<unsigned>(ChipLookWire::msg)==30);
    static_assert(static_cast<unsigned>(S::Wire::intentMsg)==32);
    static_assert(static_cast<unsigned>(S::Wire::stateMsg)==33);
    // Same transport-accepted host/guest family routing and generic fallthrough
    // used by PokerSteam, with actual ChipLookWire and slot codecs.
    S::Host host;const auto g=host.connect(1);assert(g);assert(host.connect(2));
    int chips=1000, writes=0, slotIntents=0, slotStates=0, chipSnapshots=0;
    S::Replica guest;
    auto permit=[](unsigned p,unsigned m){return p==1&&m==0;};
    auto read=[&](unsigned p,S::Serial t)->std::optional<int>{return p==1&&t==g?std::optional<int>(chips):std::nullopt;};
    auto commit=[&](unsigned p,S::Serial t,int before,int after){if(p!=1||t!=g||before!=chips)return false;chips=after;++writes;return true;};
    S::Result last=S::Result::Denied;auto toHost=[&](std::string_view bytes) {
        return S::Wire::routeGuest(bytes,1,[&](unsigned p,const S::Intent& i){
            ++slotIntents;last=host.consume(p,i,0,permit,read,commit,[]{return S::Reels{S::Symbol::Cherry,S::Symbol::Cherry,S::Symbol::Cherry};});
        });
    };
    ChipLookWire::Snapshot cosmetics{{12,3},{ChipLook::Heritage,ChipLook::Deco,ChipLook::Reserve,ChipLook::Heritage},{ChipLook::Deco,7}};
    auto chipPacket=ChipLookWire::encode(cosmetics);assert(!chipPacket.empty());
    ChipLookWire::Snapshot actual;
    auto toGuest=[&](std::string_view bytes) {
        if(S::Wire::routeHost(bytes,1,[&](const S::State& s){++slotStates;assert(guest.accept(1,s));}))return true;
        if(ChipLookWire::decode(bytes,actual)){++chipSnapshots;return true;}
        return false;
    };
    assert(!S::Wire::family(chipPacket));assert(!toHost(chipPacket));assert(toGuest(chipPacket));assert(actual==cosmetics&&chipSnapshots==1);
    assert(toGuest(S::Wire::encode(host.snapshot(1,0,0).value())));
    auto claim=guest.intent(0,S::Action::Claim);assert(claim);auto claimPacket=S::Wire::encode(*claim);
    assert(toHost(claimPacket)&&last==S::Result::Applied);assert(toGuest(claimPacket));assert(slotStates==1);
    auto view=host.snapshot(1,0,0).value();auto statePacket=S::Wire::encode(view);
    assert(toHost(statePacket));assert(slotIntents==1);assert(toGuest(statePacket));assert(slotStates==2&&guest.view(0)->occupant==1);
    assert(!ChipLookWire::decode(statePacket,actual));assert(!ChipLookWire::decode(claimPacket,actual));
    auto spin=guest.intent(0,S::Action::Spin,25);assert(spin);assert(toHost(S::Wire::encode(*spin)));assert(last==S::Result::Applied&&chips==1075&&writes==1);
    host.update(S::spinMs);auto result=host.snapshot(1,0,S::spinMs).value();assert(result.hasResult);assert(toGuest(S::Wire::encode(result)));assert(guest.view(0)->gross==100);
    cosmetics.stamp.revision++;cosmetics.publicLooks[1]=ChipLook::Reserve;cosmetics.own={ChipLook::Reserve,15};
    assert(toGuest(ChipLookWire::encode(cosmetics)));assert(actual==cosmetics&&chipSnapshots==2);
    auto wrongRecipient=host.snapshot(2,0,S::spinMs);assert(wrongRecipient);assert(toGuest(S::Wire::encode(*wrongRecipient)));
    auto invalid=statePacket;invalid.pop_back();assert(toGuest(invalid));assert(slotStates==3);
    auto unknown=Net::begin(static_cast<Net::Msg>(34));assert(!toHost(unknown)&&!toGuest(unknown));
    for(unsigned old:{0x22u,0x27u,0x2Cu,0x2Au,0x2Du,0x2Fu,0x32u,0x33u,0x34u,0x35u,0x30u,0x36u,0x37u,0x38u,0x39u}){auto h=Net::hello();h[3]=char(old);assert(!Net::decodeHello(h)&&Net::otherProtocol(h));}
    assert(static_cast<unsigned char>(Net::hello()[3])==0x3A);assert(Net::decodeHello(Net::hello()));assert(!Net::decodeHello(Net::hello(!Net::slotFeatureEnabled())));
    assert(slotIntents==2&&slotStates==3&&chipSnapshots==2&&writes==1);
    std::cout<<"ChipLook Msg30 / slot intent32 / state33 exact coexistence: 2 cosmetic snapshots, 2 slot requests, 3 slot snapshots, 1 atomic credit, wrong directions/unknown/old build rejected PASS\n";
}
