#include "PrizeCatalog.h"
#include <array>
#include <cassert>
#include <iostream>
using namespace Poker3D; using K=PrizeKind; using A=ItemAction;
struct Witness{K kind; const char* sku; const char* display; int tickets; A action;};
constexpr std::array<Witness,7> expected{{
 {K::Cigar,"novelty-cigar","La Medianoche Cigar",2,A::None},
 {K::FartPack,"novelty-cigarette-pack-fartbreathe","Fartbreathe Pack",2,A::Unpack},
 {K::TigerPack,"novelty-cigarette-pack-tiger","Tiger Pack",2,A::Unpack},
 {K::FartStick,"novelty-cigarette-fartbreathe","Fartbreathe Cigarette",0,A::None},
 {K::TigerStick,"novelty-cigarette-tiger","Tiger Cigarette",0,A::None},
 {K::CrackBlowPack,"novelty-cigarillo-pack-crack-blow","Crack & Blow Pack",2,A::Unpack},
 {K::CrackBlowStick,"novelty-cigarillo-crack-blow","Crack & Blow Cigarillo",0,A::None}
}};
int main(){for(const auto&w:expected){const auto*d=PrizeCatalog::get(w.kind);assert(d&&d->sku==w.sku&&d->name==w.display&&d->ticketCost==w.tickets&&d->primaryAction==w.action);assert(PrizeCatalog::kind(w.sku)==w.kind);assert(PrizeCatalog::forSale(w.kind)==(w.tickets>0));std::cout<<d->name<<'\t'<<d->ticketCost<<'\n';}
assert(PrizeCatalog::accessory(K::FartPack)==K::FartStick);assert(PrizeCatalog::accessory(K::TigerPack)==K::TigerStick);assert(PrizeCatalog::accessory(K::CrackBlowPack)==K::CrackBlowStick);assert(PrizeCatalog::trim(K::Cigar)=="novelty-cigar-band");assert(PrizeCatalog::saleCount==21);}
