#include "PrizeBoothProducts.h"
#include "SoloPrizes.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace P=PrizeBoothProducts;
int main(){
 static_assert(P::cards.size()+6==PrizeCatalog::saleCount);
 static_assert(P::cost(0)==2&&P::cost(1)==3&&P::cost(2)==4);
 static_assert(!P::selectedKind(P::ballCard,3)&&!P::selectedKind(P::cards.size(),0));
 unsigned cursor=0;
 for(auto k:PrizeCatalog::sales) {
   if(k==PrizeKind::BallMedium||k==PrizeKind::BallLarge||(PrizeCatalog::isCushion(k)&&k!=PrizeKind::Cushion))continue;
   assert(P::cards[cursor]==k);
   if(P::ballGrouped(cursor))for(unsigned v=0;v<3;++v) assert(*P::selectedKind(cursor,v)==P::ballVariants[v]);
   else if(P::cushionGrouped(cursor))for(unsigned v=0;v<5;++v) assert(*P::selectedKind(cursor,v)==P::cushionVariants[v]);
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
 static_assert(!P::selectedKind(P::cushionCard,5));
 SoloPrizes cushions;cushions.applyRouletteTickets(15);
 for(unsigned v=0;v<5;++v){const auto k=*P::selectedKind(P::cushionCard,v);const auto sku=PrizeCatalog::sku(k);const auto before=cushions.tickets();assert(PrizeCatalog::get(k)->ticketCost==3);assert(cushions.buy({v+1,sku},true)==PrizeResult::Applied&&cushions.tickets()==before-3&&cushions.inventory().owns(SoloPrizes::localPlayer,sku));}
 assert(cushions.tickets()==0);
 std::cout<<"PASS: both grouped products, exact original order of other SKUs, S/M/L 2/3/4 ticket purchases, invalid variant, denied/canceled request, distinct inventory ownership\n";
}
