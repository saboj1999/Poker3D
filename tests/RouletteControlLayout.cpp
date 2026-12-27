#include "RouletteControlLayout.h"
#include "RouletteSelectorLayout.h"
#include "DecoHudArt.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
int main(){
    namespace R=RouletteHud;
    unsigned states=0;float minKey=1000.f;
    for(bool menu:{false,true})for(bool wheel:{false,true})for(bool inventory:{false,true})for(bool result:{false,true})for(bool online:{false,true}) {
        for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{3840,2160},std::pair{640,480},std::pair{720,1280},std::pair{3440,1440}}) {
            const auto row=R::controlDisplay(w,h,menu,wheel,inventory,result,online);
            const auto& a=row.a;
            if(inventory){assert(!a.count);continue;}
            const auto pick=RouletteSelector::Layout::make(w,h);const float s=row.scale;
            assert(row.x>=0 && row.x+row.w<=w+.001f && row.y+row.h<=h+.001f && pick.band.y+pick.band.h<=row.y+.001f);
            assert(s*R::keyFont>=R::minKeyPixels-.001f);
            minKey=std::min(minKey,s*R::keyFont);
            float x=row.x+a.padding*s;
            if(menu&&!wheel){assert(R::textUnits(a.compact?"Chip 5K":"Chip 5,000",18.f)<=a.selected-10.f);x+=a.selected*s;}
            for(unsigned i=0;i<a.count;++i){
                const auto v=a.entries[i];
                assert(v.labelWidth()>0&&v.keysWidth()<v.labelStart()&&R::capHeight+2<row.h/s);
                for(auto [key,kw]:{std::pair{v.key,v.keyWidth},std::pair{v.key2,v.key2Width}})if(!key.empty()){
                    const float aw=R::textUnits(key,R::keyFont),cx=kw*.5f;
                    assert(aw<=kw-10.f+.001f);
                    assert(cx-aw*.5f>=5.f-.001f&&cx+aw*.5f<=kw-5.f+.001f);
                }
                assert(R::textUnits(v.label,R::labelFont)<=v.labelWidth()+.001f);
                assert(v.labelStart()+v.labelWidth()<=v.width-v.trailing+.001f);
                assert(x+v.width*s<=row.x+row.w-a.padding*s+.001f);
                x+=v.width*s;
            }
            assert(std::abs(x-(row.x+row.w-a.padding*s))<.01f);
            if(menu&&!wheel){assert(a.entries[0].key=="UP");assert(a.entries[0].key2==(a.compact?"DN":"DOWN"));assert(a.entries[2].key==(a.compact?"BKSP":"BACKSPACE"));}
            assert(3+36<48-15*.5f&&48+15*.5f+DecoHudArt::opticalY*15/16.f<63-10*.5f+DecoHudArt::opticalY*10/16.f);
            ++states;
        }
    }
    std::cout<<"PASS "<<states<<" action layout/viewport modes, min measured "<<minKey<<" physical-pixel key legends, no shrink, selector gap and centered keycaps\n";
}
