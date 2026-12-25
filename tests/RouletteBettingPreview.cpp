#include <cassert>
#include "RouletteBettingPreview.h"
int main(){
using namespace Poker3D::RoulettePreview;
static_assert(zones.size()==50);
for(unsigned i=0;i<zones.size();++i) assert(hit(zones[i].center)==static_cast<int>(i));
assert(zones[0].label=="00" && zones[1].label=="0");
assert(hit({-10.f,20.f})<0);
Bets b;
assert(b.place(0,10)); b.cycle(1);assert(b.place(1,10));assert(!b.place(1,10));
assert(b.total==6 && b.totals[0]==1 && b.totals[1]==5);
assert(b.undo() && b.total==1 && b.totals[1]==0);
assert(!b.place(-1,100) && !b.place(static_cast<int>(zones.size()),100));
}
