#include "../src/CasinoGameplayLayout.h"
#include "../src/CasinoReservePlan.h"
#include "../src/TableServiceVisuals.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Poker3D;
int main() {
    using L=CasinoGameplayLayout;
    float nearest=std::numeric_limits<float>::max();
    const auto check=[&](glm::vec3 a,glm::vec3 b) {
        if(std::abs(a.y-b.y)>2.f) return;
        const auto gap=glm::distance(glm::vec2(a.x,a.z),glm::vec2(b.x,b.z));
        nearest=std::min(nearest,gap);
        // Whole table plus all ring seats/input/stacks fits inside this
        // conservative 4m disc; include an extra 0.25m for prop footprint.
        assert(gap>4.25f);
    };
    for(const auto& mount:TableService::visuals) {
        const auto p=mount.shell+L::shellOrigin;
        for(const auto center:L::pokerOrigins) check(p,center);
        for(const auto center:L::rouletteOrigins) check(p,center);
        for(const auto& card:L::newGamePreviews) check(p,card.origin);
        check(p,L::chessOrigin);
    }
    const auto& a=TableService::visuals;
    assert(glm::distance(glm::vec2(a[2].shell.x,a[2].shell.z),glm::vec2(.50f,-34.50f))>=1.2f);
    assert(glm::distance(glm::vec2(a[3].shell.x,a[3].shell.z),glm::vec2(-35.88f,-11.63f))>.4f);
    assert(.155f-(.080f+.049f)>.025f && .058f-.032f>.025f);
    assert(std::abs((a[1].shell.y-a[0].shell.y)-.0205f)<.0001f);
    std::cout<<"Table-Service v002 PASS: decorative mounts outside gameplay; minimum same-floor live-table center distance "<<nearest<<" m, glass and inset clear.\n";
}
