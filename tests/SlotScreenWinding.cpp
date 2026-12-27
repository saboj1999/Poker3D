#include "../src/SlotCabinetScreenWinding.h"
#include <cassert>
#include <iostream>
#include <cmath>
using namespace Poker3D::Slots::Cabinet::Screen;
int main(){
    unsigned regions=0,triangles=0,classic=0,video=0,reversed=0;
    auto audit=[&](Mesh m){
        ++regions;auto out=clockwiseIndices(m);assert(out.size()==m.ni);
        for(std::size_t i=0;i<m.ni;i+=3){
            const auto a=m.i[i],b=m.i[i+1],c=m.i[i+2];
            auto before=signedFacing(m.v[a],m.v[b],m.v[c]);auto after=signedFacing(m.v[out[i]],m.v[out[i+1]],m.v[out[i+2]]);
            assert(after<0);assert(std::abs(std::abs(before)-std::abs(after))<1e-9);
            assert(out[i]==a);if(before>0){++reversed;assert(out[i+1]==c&&out[i+2]==b);}else assert(out[i+1]==b&&out[i+2]==c);
            for(unsigned k=0;k<3;++k){const auto& v=m.v[out[i+k]];assert(v.u>=-1e-5&&v.u<=1+1e-5&&v.v>=-1e-5&&v.v<=1+1e-5);}
            ++triangles;
        }
    };
    for(const auto& s:sets){
        s.classic?++classic:++video;
        audit(s.base);audit(s.status);
        for(auto m:s.cash)audit(m);for(auto m:s.bet)audit(m);
        if(!s.classic)for(auto m:s.reels)audit(m);
    }
    assert(regions==199&&triangles==710&&reversed==710&&classic==3&&video==10);
    std::cout<<"Slot physical faces: 3 classics + 10 video, 199 mesh regions, 710/710 raw CCW reversed, exact UV/normals/positions retained, 710 clockwise submitted triangles PASS\n";
}
