#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "TableRulesHud.h"
#include "WalletHud.h"
#include "PartyToys.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <cmath>
using namespace Poker3D;
using namespace Poker3D::TableRules;
struct Rect{float x=1e9f,y=1e9f,r=-1e9f,b=-1e9f; bool overlaps(Rect q)const{return x<q.r&&r>q.x&&y<q.b&&b>q.y;}};
int main(int argc,char**argv){
 unsigned checks=0;
 // An uncommitted held interaction must be cancelled, not released into
 // the underlying game when Rules synthesizes neutral inputs.
 {
  PartyToys::ArmInput held;
  held.update(0,true,true,true);
  assert(held.arming());
  held.update(1000,true,false,true);
  assert(!held.update(1001,false,false,false));
  assert(!held.arming());
  assert(!held.update(1002,true,false,false));
 }
 for(Game game:{Game::Poker,Game::Blackjack,Game::Baccarat,Game::Roulette,Game::Chess}){
    Controller c; Input i{};i.seat=Seat{game,1,2};i.focus=true;i.neutral=true;
    assert(!c.update(i).consume);
    i.f7=true;i.neutral=false;auto a=c.update(i);assert(a.consume&&c.open()&&a.captureCursor==false);
    i.f7=false;i.right=true;a=c.update(i);assert(a.consume&&c.page()==1);
    i.right=false;i.click=true;i.hitNext=true;a=c.update(i);assert(a.consume&&c.page()==2%pages(game).size());
    i.click=false;i.hitNext=false;c.update(i);i.click=true;i.hitClose=true;
    a=c.update(i);assert(!c.open()&&a.consume&&a.captureCursor==true);
    i.click=false;i.hitClose=false;i.neutral=false;assert(c.update(i).consume); // held other game key
    i.neutral=true;assert(c.update(i).consume);assert(!c.update(i).consume);
    i.alt=true;i.neutral=false;a=c.update(i);assert(c.pointer()&&a.consume&&a.captureCursor==false);
    i.pointerNormal=true;i.click=true;i.hitOpen=true;a=c.update(i);assert(c.open()&&a.consume);
    i.alt=false;i.click=false;i.hitOpen=false;c.update(i);i.escape=true;a=c.update(i);
    assert(!c.open()&&a.consume&&a.captureCursor==true);
    i.escape=false;i.neutral=true;c.update(i);c.update(i);
    i.pointerNormal=true;i.click=true;i.hitOpen=true;i.neutral=false;a=c.update(i);assert(c.open()&&a.captureCursor==false);
    i.click=false;i.focus=false;a=c.update(i);assert(!c.open()&&a.consume&&a.captureCursor==false);
    i.focus=true;i.neutral=true;c.update(i);c.update(i);
    i.f7=true;i.neutral=false;c.update(i);assert(c.open());i.seat.reset();i.f7=false;a=c.update(i);assert(!c.open()&&a.consume);
    for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{640,480},std::pair{1292,515},std::pair{2560,1080}}){
      GLFWwindow win{w,h};HudViewport vp(&win);Caldera::Engine::Engine e;NeutralHud h1(e),h2(e);
      LocalWallet wallet;WalletHud money(h1,wallet);money.refreshBalances(5000,1000,17,true);
      h1.setTracker("tracker.one","Prior result\nConfirmed",HudAnchor::TopRight,-18,350);
      h1.set("table.status","Table | Your turn",HudAnchor::TopLeft,22,22);
      h1.set("table.leave","Leave after hand",HudAnchor::Center,0,-470);
      Controller ctrl;Input x{};x.seat=Seat{game,0,0};x.focus=true;x.neutral=true;ctrl.update(x);
      auto render=[&](std::string name, bool modal){
        h1.draw(w,h,!modal);draw(h2,ctrl,vp,true);
        std::map<std::string,Rect> groups;
        for(const auto& [k,s]:e.s.sprites){
          assert(s.x>=-.01f&&s.y>=-.01f&&s.x+s.w<=w+.01f&&s.y+s.h<=h+.01f);
          auto& b=groups[k.substr(0,k.find(".styled."))];b.x=std::min(b.x,s.x);b.y=std::min(b.y,s.y);b.r=std::max(b.r,s.x+s.w);b.b=std::max(b.b,s.y+s.h);
        }
        const auto l=Layout::make(w,h,h2.usesDecoTypography(),game,ctrl.page());
        const float scale=HudViewport::scale(w,h), hotWidth=(53.f+66.f*4)*scale;
        Rect hot{(w-hotWidth)*.5f,h-80.f*scale,(w+hotWidth)*.5f,float(h)};
        for(const auto& [name,b]:groups)if(name.starts_with("rules.")){
         assert(!b.overlaps(hot));
         for(const auto& [other,a]:groups)if(name!=other&&b.overlaps(a)){std::cerr<<w<<"x"<<h<<" "<<name<<" overlaps "<<other<<" "<<b.x<<","<<b.y<<","<<b.r<<","<<b.b<<" vs "<<a.x<<","<<a.y<<","<<a.r<<","<<a.b<<"\n";assert(false);}
         const auto box=name=="rules.open"?l.open:name=="rules.body"?l.body:name=="rules.prev"?l.prev:name=="rules.next"?l.next:l.close;
         assert(std::abs(b.x-box.x)<.1f&&std::abs(b.y-box.y)<.1f&&std::abs(b.r-box.x-box.w)<.1f&&std::abs(b.b-box.y-box.h)<.1f);
         assert(box.contains(box.x+box.w*.5f,box.y+box.h*.5f)&&!box.contains(box.x-1,box.y));
        }
        if(argc>1){
         std::ofstream out(std::string(argv[1])+"/"+std::to_string(int(game))+"-"+name+"-"+std::to_string(w)+".tsv");
         for(const auto& [k,s]:e.s.sprites){std::string texture;for(auto [n,id]:e.textures)if(id==s.tex)texture=n;out<<k<<"\t"<<texture<<"\t"<<s.x<<"\t"<<s.y<<"\t"<<s.w<<"\t"<<s.h<<"\t"<<s.u<<"\t"<<s.v<<"\t"<<s.u1<<"\t"<<s.v1<<"\n";}
        }
        ++checks;
      };
      render("button",false);x.f7=true;x.neutral=false;ctrl.update(x);assert(ctrl.open());
      x.f7=false;for(unsigned page=0;page<pages(game).size();++page){
       render("page"+std::to_string(page),true);x.right=false;ctrl.update(x);x.right=true;ctrl.update(x);
      }
      draw(h2,ctrl,vp,false);for(auto& [k,v]:e.s.sprites)assert(!k.starts_with("rules."));
    }
 }
 std::cout<<"Table Rules PASS "<<checks<<" actual source HUD views, all game pages, clicks and keyboard, focus/held close, seat loss, no HUD overlap; modal pure local input.\n";
}
