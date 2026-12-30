#pragma once
#include "BubbleMultiMachine.h"
namespace Poker3D::BubbleMultiMachine {
// Private solo counterpart. One shared local wallet and three exact existing
// electronic Machine implementations; the outer app must also honor busy()
// for other activities before enabling this. No new native scene path.
template<class Wallet>class SoloBank {
    using Machine=BubbleSolo::Machine<Wallet>;
    std::array<Machine,ids.size()> machines_;
    Machine& m(Id i){return machines_[index(i)];}
    const Machine& m(Id i)const{return machines_[index(i)];}
    bool blocked(Id id)const {
        for(auto i:ids)if(i!=id&&m(i).busy())return true;return false;
    }
public:
    explicit SoloBank(Wallet& wallet):machines_{{Machine(wallet),Machine(wallet),Machine(wallet)}}{}
    bool busy()const{return std::any_of(ids.begin(),ids.end(),[&](Id i){return m(i).busy();});}
    bool busy(Id i)const{return validId(i)&&m(i).busy();}
    std::optional<Id> activeMachine()const{for(auto i:ids)if(m(i).active())return i;return {};}
    std::optional<BubbleSolo::PublicView> view(Id id)const{return validId(id)?std::optional{m(id).view()}:std::nullopt;}
    const CrapsSolo::Rules* state(Id id)const{return validId(id)?&m(id).state():nullptr;}
    bool enter(Id id,unsigned seat,Tick t,bool permitted){
        return validId(id)&&!blocked(id)&&seat<seatCount(id)&&m(id).enter(seat,t,permitted);
    }
    void leave(Id id,Tick t){if(validId(id))m(id).leave(t);}
    Status add(Id id,Tick t,Version v,Bet bet,unsigned n){
        return validId(id)&&!blocked(id)?m(id).add(t,v,bet,n):Status::Unavailable;
    }
    Status undo(Id id,Tick t,Version v){
        return validId(id)&&!blocked(id)?m(id).undo(t,v):Status::Unavailable;
    }
    Status remove(Id id,Tick t,Version v,Bet b){
        return validId(id)&&!blocked(id)?m(id).remove(t,v,b):Status::Unavailable;
    }
    bool shoot(Id id,unsigned seat,Tick t){return validId(id)&&!blocked(id)&&seat<seatCount(id)&&m(id).shoot(seat,t);}
    bool freePoint(Id id,Tick t){return validId(id)&&!blocked(id)&&m(id).freePoint(t);}
    template<class Draw>void tick(Tick t,Draw&& draw){for(auto i:ids)m(i).tick(t,[&]{return draw(i);});}
};
}
