#include "../src/SoloDuckImpact.h"
#include <cassert>
#include <iostream>
#include <utility>
#include <vector>
using Poker3D::SoloDuckImpact;
int main() {
    using Hit=std::pair<unsigned,bool>;
    using Avatar=SoloDuckImpact::AvatarTarget;
    std::array<Avatar,4> actors{{{{-.4f,0,0},true,true},{{0,0,0},true,true},
                               {{0,0,1},true,false},{{0,0,-1},false,true}}};
    std::vector<Hit> landed;
    const auto notify=[&](unsigned slot,bool seat){landed.emplace_back(slot,seat);};
    SoloDuckImpact atTable({-.4f,1.04f,0});
    atTable.step({.4f,1.04f,0},.073f,actors,notify);
    atTable.step({-.4f,1.04f,0},.073f,actors,notify);
    assert((landed==std::vector<Hit>{{1,true}}));
    SoloDuckImpact newThrow({-.4f,1.04f,0});
    newThrow.step({.4f,1.04f,0},.073f,actors,notify);
    assert(landed.size()==2 && landed.back()==Hit(1,true));
    SoloDuckImpact standing({-.3f,1.30f,1});
    standing.step({-.29f,1.30f,1},.073f,actors,notify);
    assert(landed.size()==3 && landed.back()==Hit(2,false));
    SoloDuckImpact floor({-.4f,.074f,0});
    floor.step({.4f,.074f,0},.073f,actors,notify);
    SoloDuckImpact teleport({-2.f,1.04f,0});
    teleport.step({2.f,1.04f,0},.073f,actors,notify);
    SoloDuckImpact inactive({-.4f,1.04f,-1});
    inactive.step({.4f,1.04f,-1},.073f,actors,notify);
    assert(landed.size()==3);
    std::cout << "Solo duck swept contacts: seated/standing, self/inactive/floor rejection, dedup/rethrow PASS\n";
}
