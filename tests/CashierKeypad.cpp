#include "../src/CashierWire.h"
#include <cstdlib>
namespace {
void check(bool pass) {if(!pass) std::abort();}
}
int main() {
    using namespace Poker3D;
    check(CashierAmount::exactLots("137",5000,1)==137);
    check(CashierAmount::exactLots("000137",5000,1)==137);
    check(CashierAmount::exactLots("1000000",1000000,1)==1000000);
    check(!CashierAmount::exactLots("1000001",1000000,1));
    check(!CashierAmount::exactLots("999999999999",5000,1));
    check(!CashierAmount::exactLots("501",500,1));
    check(!CashierAmount::exactLots("0",5000,1));
    check(!CashierAmount::exactLots("",5000,1));
    check(!CashierAmount::exactLots("-1",5000,1));
    check(!CashierAmount::exactLots("1",0,1));
    check(!CashierAmount::exactLots("137",5000,5));
    check(CashierAmount::exactLots("135",5000,5)==27);
    for(const auto direction:{ExchangeDirection::BuyChips,ExchangeDirection::SellChips}) {
        const CashierRequest request{5,direction,*CashierAmount::exactLots("137",5000,1)};
        check(CashierWire::decodeRequest(CashierWire::encodeRequest(request))==request);
    }
}
