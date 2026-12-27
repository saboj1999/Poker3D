#include "../src/CasinoBarStock.h"
#include <cassert>
#include <cmath>
#include <set>
#include <string_view>
#include <iostream>
using namespace Poker3D::CasinoBars;
int main(){
    std::set<std::string_view> ids,models;
    unsigned inverted=0;
    for(const auto& v:curatedStock){
        assert(ids.insert(v.id).second && models.insert(v.model).second);
        assert(std::string_view(v.model).find("batch")==std::string_view::npos);
        assert(std::isfinite(v.local.x)&&std::isfinite(v.local.y)&&std::isfinite(v.local.z));
        assert(v.local.x>-4.f && v.local.x<6.f && v.local.y>0 && v.local.y<4.1f);
        assert(v.rotation.y==0 && v.rotation.z==0);
        if(v.rotation.x!=0){assert(std::abs(v.rotation.x-3.14159265f)<.0001f);++inverted;}
    }
    assert(curatedStock.size()==67 && inverted==3);
    unsigned sliderCount=0;
    for(const auto& v:cabinetFixtures){
        assert(ids.insert(v.id).second);
        if(std::string_view(v.id).find("slider")!=std::string_view::npos)++sliderCount;
    }
    assert(cabinetFixtures.size()==7 && sliderCount==4);
    assert(mainBarFinishes.size()==10);
    for(const auto& v:mainBarFinishes) assert(ids.insert(v.id).second);
    assert(std::abs(mainBarFinishes[0].local.z+38.375f)<.0001f);
    assert(std::abs(mainBarFinishes[1].local.x-2.25f)<.0001f);
    std::cout<<"67 unique curated stock placements, 3 inverted glasses, 7 fixture instances including 4 closed sliders PASS\n";
}
