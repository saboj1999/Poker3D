#pragma once
#include "BubbleMultiMachineWire.h"
namespace Poker3D::BubbleMultiMachine {
class ReplicaBank {
    unsigned recipient_=seats;
    std::array<Serial,ids.size()> generation_{};
    std::array<std::optional<OwnState>,ids.size()> states_{};
public:
    // Exact generations from an authenticated host-side room/session handshake.
    // Do not infer a new session from a stale state packet.
    bool begin(unsigned p,std::array<Serial,ids.size()> generation){
        if(p>=seats)return false;
        for(auto i:ids)if(!belongs(i,generation[index(i)]))return false;
        recipient_=p;generation_=generation;states_={};return true;
    }
    void reset(){recipient_=seats;generation_={};states_={};}
    bool accept(Id expected,std::string_view bytes){
        if(!validId(expected)||recipient_>=seats)return false;
        const auto i=index(expected);
        auto r=BubbleMultiMachineWire::decodeStateFor(bytes,expected,recipient_,generation_[i]);
        if(!r)return false;
        auto& prior=states_[i];const auto& next=r->state;
        if(prior){
            if(next.version.round<prior->version.round||
               next.version.revision<prior->version.revision||
               next.acknowledged<prior->acknowledged)return false;
            if(next.version.revision==prior->version.revision){
                if(next.display.seconds>prior->display.seconds||
                   (next.acknowledged==prior->acknowledged&&next.receipt!=prior->receipt))return false;
                // A clock-only or rejected-intent receipt update never changes
                // any semantic table state. Balance may update independently
                // through the shared wallet; compare every other encoded field.
                auto expected=*prior;
                expected.display.seconds=next.display.seconds;
                expected.acknowledged=next.acknowledged;
                expected.receipt=next.receipt;
                expected.balance=next.balance;
                const auto normalized=BubbleRoomWire::encodeState(expected);
                if(normalized.empty()||normalized!=BubbleRoomWire::encodeState(next))return false;
            }
        }
        prior=next;return true;
    }
    const OwnState* state(Id id)const{return validId(id)&&states_[index(id)]?&*states_[index(id)]:nullptr;}
    bool settledSnapshots()const{return std::all_of(states_.begin(),states_.end(),[](auto& s){return bool(s);});}
    // Out-of-order per-machine delivery may briefly show two seat claims.
    // Fail closed until coherent rather than routing an action to either.
    std::optional<Id> activeMachine()const{
        if(!settledSnapshots())return {};
        std::optional<Id> active;
        for(auto i:ids)if(state(i)->stand!=noStand){if(active)return {};active=i;}
        return active;
    }
    bool coherentForNewClaim()const{
        if(!settledSnapshots())return false;
        for(auto i:ids)if(state(i)->stand!=noStand)return false;
        return true; // final authority still fences unresolved cross-machine escrow.
    }
};
}
