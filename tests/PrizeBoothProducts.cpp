#include "PrizeBoothProducts.h"
#include "SoloPrizes.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace P=PrizeBoothProducts;
int main(){
 static_assert(P::cards.size()+2==PrizeCatalog::saleCount);
 static_assert(P::cost(0)==2&&P::cost(1)==3&&P::cost(2)==4);
 static_assert(!P::selectedKind(P::ballCard,3)&&!P::selectedKind(P::cards.size(),0));
 unsigned cursor=0;
 for(auto k:PrizeCatalog::sales) {
   if(k==PrizeKind::BallMedium||k==PrizeKind::BallLarge)continue;
   assert(P::cards[cursor]==k);
   if(P::grouped(cursor))for(unsigned v=0;v<3;++v) assert(*P::selectedKind(cursor,v)==P::ballVariants[v]);
   else for(unsigned v=0;v<3;++v)assert(P::selectedKind(cursor,v)==k);
   ++cursor;
 }
 assert(cursor==P::cards.size());
 SoloPrizes solo;solo.applyRouletteTickets(9);
 for(unsigned v=0;v<3;++v){
   const auto k=*P::selectedKind(P::ballCard,v);
   const auto sku=PrizeCatalog::sku(k);
   const auto before=solo.tickets();
   assert(solo.buy({2*v+1,sku},false)==PrizeResult::Unavailable);
   assert(solo.tickets()==before&&!solo.inventory().owns(SoloPrizes::localPlayer,sku));
   assert(solo.buy({2*v+2,sku},true)==PrizeResult::Applied);
   assert(solo.tickets()==before-int(P::cost(v))&&solo.inventory().owns(SoloPrizes::localPlayer,sku));
 }
 assert(solo.tickets()==0);
 assert(solo.buy({10,PrizeCatalog::sku(P::ballVariants[2])},true)==PrizeResult::InsufficientTickets);
 std::cout<<"PASS: one grouped product, exact original order of other SKUs, S/M/L 2/3/4 ticket purchases, invalid variant, denied/canceled request, distinct inventory ownership\n";
}
