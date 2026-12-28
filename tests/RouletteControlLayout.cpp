#include "RouletteControlLayout.h"
#include "RouletteSelectorLayout.h"
#include "DecoHudArt.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
int main(){
    namespace R=RouletteHud;
    unsigned states=0,hits=0;float minKey=1000.f;
    for(bool menu:{false,true})for(bool wheel:{false,true})for(bool inventory:{false,true})for(bool result:{false,true})for(bool online:{false,true})for(bool open:{false,true})for(bool pending:{false,true}) {
        for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{3840,2160},std::pair{640,480},std::pair{720,1280},std::pair{3440,1440}}) {
            const auto row=R::controlDisplay(w,h,menu,wheel,inventory,result,online,open,pending);
            const auto& a=row.a;
            const auto blocked=R::controlDisplay(w,h,menu,wheel,inventory,result,online,open,pending,false);
            for(unsigned j=0;j<blocked.a.count;++j)assert(blocked.a.entries[j].primary!=R::Control::SizeUp&&blocked.a.entries[j].primary!=R::Control::MaxChip);
            const auto chooser=RouletteSelector::Layout::make(w,h);
            for(auto c:chooser.cells)for(auto status:{"","Balance limit","Low balance","Pending","Syncing","Closed"}){
                auto art=RouletteSelector::cellArt(c,chooser.s,status);
                assert(art.iconTop>=0&&art.iconTop+art.iconSize<=art.labelY-art.labelSize*.5f+.01f);
                assert(art.labelY+art.labelSize*.5f+DecoHudArt::opticalY*art.labelSize/16.f<=art.statusY-art.statusSize*.5f+DecoHudArt::opticalY*art.statusSize/16.f+.01f);
                assert(art.statusY+art.statusSize*.5f+DecoHudArt::opticalY*art.statusSize/16.f<=c.h+.01f);
            }
            if(inventory){assert(!a.count);continue;}
            const auto pick=RouletteSelector::Layout::make(w,h);const float s=row.scale;
            assert(row.x>=0 && row.x+row.w<=w+.001f && row.y+row.h<=h+.001f && pick.band.y+pick.band.h<=row.y+.001f);
            assert(s*R::keyFont>=R::minKeyPixels-.001f);
            minKey=std::min(minKey,s*R::keyFont);
            float x=row.x+a.padding*s;
            if(a.selected>0){assert(R::textUnits("Chip 5,000",18.f)<=a.selected-10.f);x+=a.selected*s;}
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
                const float cy=row.y+row.h*.5f;
                if(v.secondary!=R::Control::None) {
                    assert(R::controlHit(row,x+v.keyWidth*.5f*s,cy).action==v.primary);
                    assert(R::controlHit(row,x+(v.keyWidth+R::keyGap+v.key2Width*.5f)*s,cy).action==v.secondary);
                    assert(R::controlHit(row,x+(v.keyWidth+R::keyGap*.5f)*s,cy).action==R::Control::None);
                    hits+=3;
                } else {
                    auto hit=R::controlHit(row,x+v.width*.5f*s,cy);
                    assert(hit.consumed&&hit.action==v.primary);++hits;
                }
                assert(R::controlHit(row,x+v.width*.5f*s,row.y+.01f).action==R::Control::None);
                assert(R::controlHit(row,x+(v.width-1.f)*s,cy).action==R::Control::None);hits+=2;
                if(!open||pending||result||wheel)
                    assert(v.primary!=R::Control::MaxChip&&v.primary!=R::Control::SizeUp&&v.primary!=R::Control::Undo);
                x+=v.width*s;
            }
            assert(std::abs(x-(row.x+row.w-a.padding*s))<.01f);
            if(menu&&!wheel&&!result&&open&&!pending){assert(a.entries[0].key=="UP");assert(a.entries[0].key2==(a.compact?"DN":"DOWN"));assert(a.entries[2].key==(a.compact?"BKSP":"BACKSPACE"));}
            assert(3+36<48-15*.5f&&48+15*.5f+DecoHudArt::opticalY*15/16.f<63-10*.5f+DecoHudArt::opticalY*10/16.f);
            assert(R::controlHit(row,row.x+.01f,row.y+.01f).consumed);
            assert(!R::controlHit(row,row.x-.01f,row.y).consumed);
            assert(!R::controlHit(row,pick.band.x+1,pick.band.y+1).consumed);
            ++states;
        }
    }
    using Poker3D::RouletteSelector::maximumAffordable;
    assert(maximumAffordable(0,0u)==0&&maximumAffordable(0,4999u)==7&&maximumAffordable(0,5000u)==8);
    assert(maximumAffordable(4,std::nullopt)==4&&maximumAffordable(4,10000000u)==4);
    std::cout<<hits<<" exact action-path picks, panel padding and passive instructions fenced; PASS "<<states<<" action layout/viewport modes, min measured "<<minKey<<" physical-pixel key legends, no shrink, selector gap and centered keycaps\n";
}
