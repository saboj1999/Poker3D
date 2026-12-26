#pragma once
#include "LocalWallet.h"
#include <algorithm>
#include <string_view>

namespace Poker3D {
// One bounded integer protocol domain. The authority still checks actual funds,
// destination caps, direction, reach and committed stacks before any mutation.
inline constexpr int cashierMaxLots=1000000;
struct CashierAmount {
    ExchangeDirection direction=ExchangeDirection::BuyChips;
    int lots=cashierLotCount;
    static int maximum(int money,int chips,const CashierRules& r,ExchangeDirection d) {
        if(money<0 || chips<0 || money>r.maxBalance || chips>r.maxBalance ||
           r.moneyPerLot<=0 || r.chipsPerLot<=0 || r.maxBalance<=0) return 0;
        if(d==ExchangeDirection::BuyChips)
            return std::min({cashierMaxLots,money/r.moneyPerLot,(r.maxBalance-chips)/r.chipsPerLot});
        if(d==ExchangeDirection::SellChips)
            return std::min({cashierMaxLots,chips/r.chipsPerLot,(r.maxBalance-money)/r.moneyPerLot});
        return 0;
    }
    static std::optional<int> exactLots(std::string_view typed,int maximum,int chipsPerLot) {
        if(typed.empty()||chipsPerLot<=0||maximum<=0) return {};
        int value=0;
        constexpr int maxTypedChips=1000000;
        for(const char ch:typed) {
            if(ch<'0'||ch>'9'||value>(maxTypedChips-(ch-'0'))/10) return {};
            value=value*10+(ch-'0');
        }
        if(value==0||value%chipsPerLot!=0||value/chipsPerLot>maximum) return {};
        return value/chipsPerLot;
    }
    void clamp(int maximum) {lots=maximum>0?std::clamp(lots,1,maximum):0;}
    void step(int delta,int maximum) {lots=std::clamp(lots+delta,maximum>0?1:0,maximum);}
};
}
