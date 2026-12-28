#include "../src/BlackjackHud.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace Poker3D;
    assert(BlackjackHud::cardLabel({10,2})=="10H");
    assert(BlackjackHud::cardLabel({14,3})=="AS");
    assert(BlackjackHud::cardLabel({})=="?");
    assert(BlackjackHud::settlement(20,40)=="Won 20 | 40 returned");
    assert(BlackjackHud::settlement(10,0)=="Lost 10 | 0 returned");
    assert(BlackjackHud::settlement(10,10)=="Push | 10 returned");
    assert(BlackjackHud::settlement(20,30)=="Won 10 | 30 returned");
    assert(BlackjackHud::settlement(10,25)=="Won 15 | 25 returned");
    assert(BlackjackHud::outcome(10,0,23,true)=="Bust");
    assert(BlackjackHud::outcome(10,0,19,true)=="Lost");
    assert(BlackjackHud::outcome(10,10,19,true)=="Push");
    assert(BlackjackHud::outcome(10,20,19,true)=="Won");
    assert(BlackjackHud::outcome(10,0,19,false).empty());
    assert(BlackjackHud::dealerUp({14,1})=="Dealer up: Ace of diamonds");
    assert(BlackjackHud::dealerResult(21,2)=="Dealer blackjack (21)");
    assert(BlackjackHud::dealerResult(21,3)=="Dealer 21");
    assert(BlackjackHud::outcome(10,25,21,true)=="Blackjack");
    assert(BlackjackHud::settlement(20,20,true)=="Net 0 | 20 returned");
    std::cout<<"Blackjack HUD text: visible cards, net/returned distinction, split/push and no pre-settlement outcome passed.\n";
}
