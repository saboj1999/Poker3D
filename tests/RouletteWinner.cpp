#include "RouletteWinner.h"
#include <cassert>
#include <iostream>
#include <set>
int main() {
    using namespace Poker3D;
    using RouletteRound::Phase;
    std::set<unsigned> unique;
    for(unsigned p=0;p<38;++p) {
        const auto z=RouletteWinner::zoneFor(Phase::Result,p);
        assert(z<RoulettePreview::zones.size() && unique.insert(z).second);
        const auto& bounds=RoulettePreview::zones[z];
        const auto label=RouletteWinner::label(p);
        assert(!label.empty() && RouletteRound::pocketIndex(label)==p);
        assert((p==0 || p==37) ? bounds.count==5 : bounds.count==4);
        for(unsigned i=0;i<bounds.count;++i) {
            const auto ring=RouletteWinner::edge(bounds,i);
            for(const auto& point:ring) assert(RoulettePreview::hit(point)==static_cast<int>(z));
            const auto interior=glm::mix(ring[2],ring[3],.5f);
            assert(glm::distance(interior,bounds.center)>.025f);
        }
        assert(RouletteWinner::zoneFor(Phase::Spinning,p)==RouletteWinner::noZone);
        assert(RouletteWinner::zoneFor(Phase::Betting,p)==RouletteWinner::noZone);
        assert(RouletteWinner::zoneFor(Phase::Idle,p)==RouletteWinner::noZone);
    }
    assert(RouletteWinner::zoneFor(Phase::Result,255)==RouletteWinner::noZone);
    assert(RouletteWinner::label(255).empty());
    std::cout<<"38 exact polygons, distinct 0/00, inset edges and result-only lifecycle passed\n";
}
