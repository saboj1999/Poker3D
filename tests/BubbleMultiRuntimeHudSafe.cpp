#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "BubbleMultiRuntimeStation.h"
#include "BubbleMultiRuntimeHud.h"
#include "WalletHud.h"
#include <map>
#include <iostream>
#include <cassert>
using namespace Poker3D;
namespace R=BubbleMultiRuntimeStation;namespace F=BubbleMultiFocus;namespace V=BubbleMultiPresentation;namespace H=BubbleMultiRuntimeHud;
struct Wallet {int chips=1000;struct Pr{int tickets(){return 17;}}pr;int localStack()const{return chips;}bool handActive()const{return false;}Pr& soloPrizes(){return pr;}bool applyRouletteBalance(int b,int t){assert(t==17);chips=b;return true;}};
struct Rect{float x=1e8f,y=1e8f,r=-1e8f,b=-1e8f;void add(float X,float Y,float w=0,float h=0){x=std::min(x,X);y=std::min(y,Y);r=std::max(r,X+w);b=std::max(b,Y+h);}bool contains(glm::vec2 p)const{return x<=p.x&&p.x<=r&&y<=p.y&&p.y<=b;}bool overlaps(Rect q)const{return x<q.r&&q.x<r&&y<q.b&&q.y<b;}};
int main(){
 unsigned panels=0,overlap=0,centerOverlap=0,worldTextOverlap=0,pickPass=0,modalCases=0,normalCases=0;float minimum=1000;
 for(auto id:{R::Id::Crown,R::Id::Personal})for(unsigned s=0;s<BubbleMultiMachine::seatCount(id);++s)for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{720,1280},std::pair{2560,1080}}){
  Wallet wa;R::Station<Wallet> station(wa);F::Seat seat{id,s};auto feet=F::P::stand(id,s),forward=F::P::facing(id,s);
  const F::View relaxed{PlayView::look(feet+glm::vec3(0,1.464f,0),feet+forward),64.f,float(w)/h};
  auto click=[&](CrapsSolo::Keys keys,unsigned long now=0){station.update({keys,true,true,false,{}},now,feet,forward,station.view(relaxed.ratio).value_or(relaxed),true,[](auto){return BubbleSolo::Dice{3,3};});};
  click({.enter=true});assert(station.active());click({},1);
  Caldera::Engine::Engine e;NeutralHud hud(e);LocalWallet local;WalletHud money(hud,local);
  const auto check=[&](const char* phase){
    money.refreshBalances(0,wa.chips,17,true);
    const auto view=station.view(relaxed.ratio).value();
 auto layout=H::compose(station,view,w,h,hud.usesDecoTypography());assert(layout.valid&&layout.matches(w,h)&&!layout.matches(w*2,h*2));
 H::draw(hud,layout);hud.draw(w,h);
    std::map<std::string,Rect> groups;
    for(auto& [k,s]:e.s.sprites){auto key=k.substr(0,k.find(".styled."));groups[key].add(s.x,s.y,s.w,s.h);assert(s.x>=-.02&&s.y>=-.02&&s.x+s.w<=w+.02&&s.y+s.h<=h+.02);}
    auto pix=[&](glm::vec3 v){auto ndc=PlayView::project(view.basis,v,view.lens,view.ratio);return glm::vec2((ndc.x+1)*w*.5f,(1-ndc.y)*h*.5f);};
    for(auto& face:V::faces)if(face.machine==id&&face.station==s){Rect faceRect;
      for(auto p:{face.tl,face.tr,face.bl,face.br}){auto pt=pix(F::P::origin(id)+p);faceRect.add(pt.x,pt.y);}
      auto center=pix(F::P::origin(id)+face.at(.5f,.5f));
      if(face.role!=V::Role::Display){auto ray=PlayView::ray(view.basis,{2*center.x/w-1,1-2*center.y/h},view.lens,view.ratio);auto hit=V::pick(id,s,view.basis.eye,ray);assert(hit&&hit->role==face.role);++pickPass;}
      if(layout.intentionalModal){assert(layout.blocks(center.x,center.y));continue;}
      assert(!layout.blocks(center.x,center.y));
      for(auto& [name,rect]:groups)if(rect.overlaps(faceRect)){
        ++overlap;if(rect.contains(center))++centerOverlap;
        if(face.role==V::Role::Display){for(auto& g:V::glyphs(face,*station.publicView(id))){Rect gr;for(auto p:{g.tl,g.tr,g.bl,g.br}){auto pt=pix(p);gr.add(pt.x,pt.y);}if(gr.overlaps(rect))++worldTextOverlap;}}
        if(w==640&&s==0)std::cout<<(id==R::Id::Crown?"Crown":"Personal")<<" "<<phase<<" "<<name<<" overlaps "<<int(face.role)<<" face center="<<rect.contains(center)<<" [HUD "<<rect.x<<","<<rect.y<<".."<<rect.r<<","<<rect.b<<"; Face "<<faceRect.x<<","<<faceRect.y<<".."<<faceRect.r<<","<<faceRect.b<<"]\n";
      }
    }
    if(!layout.intentionalModal){
      ++normalCases;for(auto c:layout.cards){minimum=std::min(minimum,c.box.scale*16);
        assert(c.box.scale*16>=12.f-.001f&&layout.blocks(c.box.x+c.box.w*.5f,c.box.y+c.box.h*.5f));
        auto rr=H::rect(c.box);for(auto b:H::reserves(seat,view,w,h))assert(!rr.overlaps(b));
      }
      assert(layout.cards.size()==2&&!H::rect(layout.cards[0].box).overlaps(H::rect(layout.cards[1].box)));
    }else {
      ++modalCases;assert(layout.cards.size()==4&&layout.blocks(1.f,1.f));
      for(unsigned i=1;i<4;++i){
        const auto c=layout.cards[i];minimum=std::min(minimum,c.box.scale*16);
        assert(layout.modal(c.box.x+c.box.w*.5f,c.box.y+c.box.h*.5f)==static_cast<R::ModalAction>(i));
        assert(!H::rect(c.box).overlaps(H::rect(layout.cards[0].box)));
      }
    }
    ++panels;
  };
  check("waiting");click({.pass=true},2);click({},3);check("betting");click({.rules=true},4);check("rules");
  unsigned long t=5;
  for(unsigned page=2;page<=CrapsSolo::rulePageCount;++page){click({},t++);click({.right=true},t++);assert(station.rulePage()==page);check("rules");}
  click({},t++);click({.rules=true},t++);assert(!station.rulePage());
  click({},15002);check("shooter");click({.roll=true},15003);check("rolling");
  click({},15903);check("result");click({},15903+BubbleSolo::resultMs);check("next betting");
 }
 std::cout<<panels<<" actual HUD cases; "<<pickPass<<" underlying valid physical picks; "<<overlap<<" HUD-panel/world-face overlaps; "<<centerOverlap<<" center-occluded; "<<worldTextOverlap<<" glyph overlaps; "<<normalCases<<" normal / "<<modalCases<<" intentional read-only, min glyph "<<minimum<<"px\n";
 assert(!overlap&&!centerOverlap&&!worldTextOverlap);
}
