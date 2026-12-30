#include "BubbleMultiPresentation.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace V=BubbleMultiPresentation;namespace P=BubbleMultiPlacement;
using V::Id;using V::Role;
int main(){
 unsigned picks=0,displays=0,top=0,pairs=0,glyphCount=0;
 for(auto& f:V::faces){
    const auto eye=P::stand(f.machine,f.station)+glm::vec3(0,1.464f,0),origin=P::origin(f.machine);
    for(auto [u,v]:{std::pair{.5f,.5f},std::pair{.175f,.175f},std::pair{.825f,.175f},std::pair{.175f,.825f},std::pair{.825f,.825f}}){
      auto target=origin+f.at(u,v);auto hit=V::faceHit(f,eye,target-eye);
      assert(hit&&hit->role==f.role&&std::abs(hit->u-u)<.001f&&std::abs(hit->v-v)<.001f);
      assert(!V::faceHit(f,target-f.normal*.1f,f.normal));
      if(f.role!=Role::Display){
        auto exact=V::pick(f.machine,f.station,eye,target-eye);
        assert(exact&&exact->role==f.role);++picks;
      }else ++displays;
    }
    if(f.role==Role::Display)for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
      BubbleSolo::PublicView r{BubbleSolo::Phase::Result,6,{},0,CrapsRound::Dice{std::uint8_t(a),std::uint8_t(b)},BubbleSolo::LineEvent::PointRetained,9};
      auto g=V::glyphs(f,r);assert(!g.empty());
      for(auto& c:g){assert(c.u0>=.08f-.001f&&c.u1<=.92f+.001f&&c.v0>=.14f&&c.v1<=.90f);
        auto dir=(c.tl+c.br)*.5f-eye;auto p=V::faceHit(f,eye,dir);assert(p);++glyphCount;
      }
    }
 }
 constexpr std::array<glm::vec3,6> axes{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
 for(auto& d:V::dice)for(unsigned i=0;i<6;++i){
    auto r=V::rotationFor(d,d.values[i]);assert(r);
    auto y=glm::vec3(*r*glm::vec4(axes[i],0));assert(glm::distance(y,glm::vec3(0,1,0))<.0001f);
    assert(std::abs(d.sample.y-d.settled.y-.006f)<.00002f);++top;
 }
 for(auto id:{Id::Crown,Id::Personal})for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
    BubbleSolo::PublicView v{BubbleSolo::Phase::Rolling,0,{},0,CrapsRound::Dice{std::uint8_t(a),std::uint8_t(b)},BubbleSolo::LineEvent::None,1};
    assert(!V::settledDie(id,0,v)&&!V::settledDie(id,1,v)&&V::publicLines(v)[0]=="ROLLING");
    v.phase=BubbleSolo::Phase::Result;v.line=BubbleSolo::LineEvent::ComeoutDecision;
    assert(V::settledDie(id,0,v)&&V::settledDie(id,1,v)&&V::publicLines(v)[0]==std::to_string(a)+" + "+std::to_string(b)+" = "+std::to_string(a+b));
    ++pairs;
 }
 assert(V::exactSizesPresent());
 std::cout<<picks<<" exact key face picks, "<<displays<<" display probes, "<<glyphCount<<" source glyph bounds, "<<top<<" die-axis witnesses and "<<pairs<<" distinct two-die phase/result pairs; "<<V::assetPins.size()<<" exact size paths present PASS\n";
}
