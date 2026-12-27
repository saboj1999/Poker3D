
#include "../src/TableWaypoints.h"
#include <cassert>
#include <iostream>
namespace W=Poker3D::TableWaypoints;
W::View look(glm::vec3 eye,glm::vec3 point) {
    const auto f=glm::normalize(point-eye);
    const auto r=glm::normalize(glm::cross(f,{0.f,1.f,0.f}));
    return {eye,f,r,glm::cross(r,f),60.f,16.f/9.f};
}
int main() {
    constexpr glm::vec3 height(0.f,W::markerHeight,0.f);
    unsigned catalog=0, wallRejected=0, distanceEvidence=0;
    for(const auto& station:W::stations) {
        unsigned visible=0;
        for(unsigned n=0;n<32;++n) {
            const auto a=float(n)*glm::radians(360.f/32.f);
            const glm::vec3 direction(std::sin(a),0.f,std::cos(a));
            const auto foot=station.floor+3.f*direction;
            const auto v=look(foot+height,station.floor+height);
            const auto near=W::locate(v,foot,station);
            const auto distant=station.floor+12.f*direction;
            if(near) {
                ++visible;
                assert(near->scale==1.f && near->coverage==4 && std::abs(near->x)<.001f);
                assert(!W::locate(v,foot+glm::vec3(0.f,5.44f,0.f),station));
                auto reverse=v;reverse.forward=-reverse.forward;reverse.right=-reverse.right;
                assert(!W::locate(reverse,foot,station));
                if(const auto far=W::locate(look(distant+height,station.floor+height),distant,station)) {
                    assert(far->coverage<near->coverage && far->scale<near->scale);
                    ++distanceEvidence;
                }
            }
            using E=Poker3D::EntrancePreview::Scene;
            if(Poker3D::EntrancePreview::walkable(E::Interior,distant-W::Layout::shellOrigin) &&
               !W::clearLane(distant,station.floor)) {
                assert(!W::locate(look(distant+height,station.floor+height),distant,station));
                ++wallRejected;
            }
        }
        if(visible)++catalog;
        std::cout<<station.label<<": "<<visible<<" visible authored approaches\n";
    }
    assert(catalog==W::stations.size() && wallRejected && distanceEvidence);
    std::cout<<"Table waypoints CPU PASS: "<<catalog<<" stations, "<<wallRejected<<" authored wall/void-suppressed paths, "
             <<distanceEvidence<<" authored distance fade/scale pairs and upper-floor/behind-camera guard.\n";
}

