#pragma once
#include <algorithm>
#include <limits>
#include <stdexcept>
#if defined(POKER3D_RECOVERY_V006_HOST_DATA) || defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
#include "LocalWallet.h"
#else
#endif // isolated Recovery V006
namespace Poker3D {
// Off-table wins are spendable immediately but cannot revive an all-in.
// Until the hand completes, newly credited chips do not enter the dealt pot.
class SoloExternalPokerWallet {
    int parked_{};
public:
    int balance(int playable) const {
        if(playable<0 || parked_>(std::numeric_limits<int>::max)()-playable)
            throw std::runtime_error("Unrepresentable solo poker wallet");
        return playable+parked_;
    }
    bool canSet(int playable,int next,bool handActive,bool folded) const {
        return next>=0 && (!handActive || folded || playable==0 || next>0);
    }
    bool set(int& playable,int next,bool handActive,bool folded) {
        if(!canSet(playable,next,handActive,folded)) return false;
        if(!handActive) { playable=next;parked_=0;return true; }
        if(next<balance(playable)) playable=std::min(playable,next);
        parked_=next-playable;
        return true;
    }
#if defined(POKER3D_RECOVERY_V006_HOST_DATA) || defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
    bool creditRecoveryChips(int& playable,int amount,bool handActive,bool impossible=false) {
        if(handActive||playable<0||(impossible?amount!=5000:(amount<=0||amount>1000)))return false;
        const int current=balance(playable);
        if(current>sharedChipLimit-amount)return false;
        return set(playable,current+amount,false,false);
    }
#else
#endif // isolated Recovery V006
    void release(int& playable) {playable=balance(playable);parked_=0;}
};
}
