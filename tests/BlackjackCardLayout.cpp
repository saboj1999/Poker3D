#include "../src/BlackjackCardLayout.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace Poker3D::BlackjackCards;
struct Vec {
    float x,z;
    Vec operator+(Vec b) const {return {x+b.x,z+b.z};}
    Vec operator-(Vec b) const {return {x-b.x,z-b.z};}
    Vec operator*(float s) const {return {x*s,z*s};}
};
constexpr float dot(Vec a,Vec b){return a.x*b.x+a.z*b.z;}
struct Rect {
    Vec center,right,depth;
    float w,h;
    std::array<Vec,4> corners() const {
        const auto x=right*(w*.5f),z=depth*(h*.5f);
        return {center-x-z,center+x-z,center+x+z,center-x+z};
    }
};
Rect footprint(Pose p) {
    return {{p.x,p.z},{p.rightX,p.rightZ},{-p.rightZ,p.rightX},width,length};
}
float clearance(const Rect& a,const Rect& b) {
    float best=-100.f;
    for(auto n:{a.right,a.depth,b.right,b.depth}) {
        const auto radius=[&](const Rect& x){return .5f*(x.w*std::abs(dot(x.right,n))+x.h*std::abs(dot(x.depth,n)));};
        best=std::max(best,std::abs(dot(b.center-a.center,n))-radius(a)-radius(b));
    }
    return best;
}
int main(int argc,char**) {
    // Initial cards center precisely on each actual authored two-card midpoint.
    for(unsigned seat=0;seat<4;++seat){const auto a=player(seat,0,false,0),b=player(seat,0,false,1);assert(std::abs((a.x+b.x)-(seats[seat].first.x+seats[seat].second.x))<.00001f);assert(std::abs((a.z+b.z)-(seats[seat].first.z+seats[seat].second.z))<.00001f);}
    assert(std::abs(dealer(0).x+dealer(1).x)<.00001f);
    // All sixteen possible per-seat split combinations, maximum hits, and
    // dealer occupancy. The same exact targets are used in solo and online.
    const Rect tray{{0.f,-.29f},{1.f,0.f},{0.f,1.f},.61f,.155f};
    for(unsigned mask=0;mask<16;++mask) {
        std::vector<Rect> all;
        for(unsigned seat=0;seat<seats.size();++seat) {
            const bool split=(mask&(1u<<seat))!=0;
            for(unsigned hand=0;hand<(split?2u:1u);++hand) {
                const auto aim=playerPeek(seat,hand,split);
                const Rect view{{aim.x,aim.z},{aim.rightX,aim.rightZ},{-aim.rightZ,aim.rightX},
                    peekHeight*.62f,peekHeight*.62f};
                for(unsigned i=0;i<columns*rows;++i) {
                    const auto f=footprint(player(seat,hand,split,i));
                    for(auto c:f.corners()) {
                        auto relative=c-view.center;
                        assert(std::abs(dot(relative,view.right))<=view.w*.5f);
                        assert(std::abs(dot(relative,view.depth))<=view.h*.5f);
                    }
                    all.push_back(f);
                }
            }
        }
        for(unsigned i=0;i<columns*rows;++i) {
            const auto f=footprint(dealer(i));
            assert(clearance(f,tray)>.006f);
            all.push_back(f);
        }
        // All four printed wager rings: both stack footprints remain outside
        // the complete 12-card split occupancy and dealer row.
        for(unsigned seat=0;seat<4;++seat)for(unsigned h=0;h<2;++h){
            const auto at=wagerPoint(seat,h);const auto dir=seats[seat].right;
            const Rect chip{{at.x,at.z},{dir.x,dir.z},{-dir.z,dir.x},.039f,.039f};
            for(const auto& c:all)assert(clearance(chip,c)>.002f);
            if(h){const auto first=wagerPoint(seat,0);const Rect a{{first.x,first.z},chip.right,chip.depth,.039f,.039f};assert(clearance(a,chip)>.005f);}
        }
        for(std::size_t i=0;i<all.size();++i) {
            for(auto c:all[i].corners()) {
                assert(c.x>=-1.17f&&c.x<=1.17f&&c.z>=-.40f&&c.z<=.705f);
                if(argc>1) std::cout<<c.x<<" "<<c.z<<"\n";
            }
            for(std::size_t j=0;j<i;++j) assert(clearance(all[i],all[j])>.004f);
        }
    }
    if(argc==1)std::cout<<"Blackjack layout: 16 split combinations, all 12 cards/hand + dealer, non-overlap, tray and peek clearance PASS\n";
}
