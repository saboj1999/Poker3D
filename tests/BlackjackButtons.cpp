#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#define GLFW_KEY_UP 265
#define GLFW_KEY_DOWN 264
#define GLFW_KEY_END 269
#define GLFW_KEY_LEFT_SHIFT 340
#define GLFW_KEY_RIGHT_SHIFT 344
#define GLFW_KEY_N 78
#define GLFW_KEY_H 72
#define GLFW_KEY_S 83
#define GLFW_KEY_D 68
#define GLFW_KEY_P 80
#include "BlackjackTableUi.h"
#include "TableRulesHud.h"
#include "WalletHud.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <map>
using namespace Poker3D;namespace B=BlackjackButtons;
struct Rect{float l=1e9f,t=1e9f,r=-1e9f,b=-1e9f;bool overlaps(Rect a)const{return std::min(r,a.r)-std::max(l,a.l)>.05f&&std::min(b,a.b)-std::max(t,a.t)>.05f;}};
int main(int argc,char**argv){
 assert(B::fallbackBetText(true,500,"x")==" | D: Deal 500 | Up/Dn: value, End: max");assert(B::fallbackBetText(false,500,"Not enough chips")==" | Not enough chips");
 B::KeyboardFence k;assert(k.update(true,false));assert(!k.update(false,false));assert(!k.update(true,false));assert(!k.update(true,true));assert(k.update(true,false));
 B::Pointer p;assert(!p.update(true,true,true));assert(!p.update(true,true,true));assert(!p.update(false,true,true));assert(p.update(true,true,true));assert(!p.update(true,true,false));assert(!p.update(true,true,true));assert(!p.update(false,true,true));assert(p.update(true,true,true));
 BlackjackTableUi ui;ui.seated=true;ui.clock.seated(0,ui.round);int chips=1000;
 ui.poll([](int key){return key==GLFW_KEY_D;});assert(ui.act(chips,1,true));assert(chips==990&&ui.clock.pending()==10);
 ui.poll([](int key){return key==GLFW_KEY_D;});assert(!ui.act(chips,2,true));assert(chips==990);
 auto deck=BlackjackRound::shuffled(31);auto pos=deck.begin();for(auto c:std::initializer_list<Card>{{5,0},{10,0},{6,0},{6,1},{10,1}}){auto found=std::find(pos,deck.end(),c);assert(found!=deck.end());std::iter_swap(pos++,found);}
 assert(ui.clock.tick(BlackjackSoloClock::bettingMs,chips,ui.round,[&]{return deck;}).dealt);assert(ui.round.phase()==BlackjackRound::Phase::Playing&&ui.round.legal(BlackjackRound::Move::Double,chips));ui.poll([](int key){return key==GLFW_KEY_D;});assert(!ui.act(chips,15001,true)&&chips==990);ui.poll([](int){return false;});assert(!ui.act(chips,15002,true));ui.poll([](int key){return key==GLFW_KEY_D;});assert(ui.act(chips,15003,true));
 BlackjackTableUi click;click.seated=true;click.clock.seated(0,click.round);int money=1000;
 assert(!click.act(money,1,true,B::Action::Raise,true)&&click.wager==50);
 assert(!click.act(money,1,true,B::Action::Preset200,true)&&click.wager==200&&money==1000);assert(!click.act(money,1,true,B::Action::Preset500,true)&&click.wager==500&&money==1000);
 assert(!click.act(money,1,true,B::Action::Preset1000,true)&&click.wager==1000&&money==1000);assert(click.act(money,1,true,B::Action::Deal,true)&&money==0&&click.clock.pending()==1000);
 assert(!click.act(money,2,true,B::Action::Deal,true)&&money==0);
 BlackjackTableUi broke;broke.seated=true;broke.clock.seated(0,broke.round);int nine=9;
 assert(!broke.act(nine,1,true,B::Action::Preset10,true)&&broke.wager==0&&nine==9);
 assert(!broke.act(nine,1,true,B::Action::Deal,true)&&nine==9&&!broke.clock.pending());
 B::State seen{false,true,0,100,500},current{false,true,0,100,199};assert(!current.matches(B::Action::Preset200,seen)&&current.matches(B::Action::Preset100,seen));

 auto earlier=B::State{false,true,0,200,500};auto now=B::State{false,true,0,198,498};assert(!now.matches(B::Action::Deal,earlier)&&now.matches(B::Action::Raise,earlier));assert(!B::State{}.matches(B::Action::Deal,earlier));auto oldHand=B::State{true,false,15,10,500,1};auto nextHand=oldHand;nextHand.beat=2;assert(!nextHand.matches(B::Action::Hit,oldHand));
 // The shared paced presentation contract applies equally to physical clicks and hotkeys.
 BlackjackTableUi gated;gated.seated=true;int balance=1000;
 assert(gated.round.start(500,balance,deck));auto playing=gated.buttonState(balance,true,true);
 assert(playing.playing&&playing.enabled(B::Action::Double));auto hidden=gated.buttonState(balance,true,false);
 assert(!hidden.playing&&!hidden.betting&&!hidden.matches(B::Action::Double,playing));
 assert(!gated.act(balance,15000,true,B::Action::Double,true,false)&&balance==500&&gated.round.hand(0).size==2);
 gated.poll([](int key){return key==GLFW_KEY_D;});assert(!gated.act(balance,15001,true,{},false,false));
 gated.poll([](int key){return key==GLFW_KEY_D;});assert(!gated.act(balance,18000,true,{},false,true)&&balance==500);
 gated.poll([](int){return false;});assert(gated.act(balance,18001,true,B::Action::Double,true,true));
 assert(gated.round.phase()==BlackjackRound::Phase::Result);const int receipt=balance;
 assert(!gated.buttonState(balance,true,false).betting);assert(!gated.act(balance,18002,true,B::Action::Deal,true,false)&&balance==receipt);
 assert(!gated.act(balance,18003,true,B::Action::Preset10,true,false)&&balance==receipt);
 assert(gated.buttonState(balance,true,true).betting);
 unsigned count=0;float minGlyph=1e9f;
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{640,480},std::pair{1292,515},std::pair{2560,1080},std::pair{800,600},std::pair{1024,768}}){
  for(unsigned phase=0;phase<7;++phase){
   Caldera::Engine::Engine e;NeutralHud hud(e),rulesHud(e),buttons(e);B::PresetArt art(e);LocalWallet local;WalletHud wallet(hud,local);
   BlackjackTableUi x;x.seated=true;x.wager=phase==1?1000:10;x.clock.seated(0,x.round);
   int balance=phase==5?199:phase==6?9:1000;
   if(phase>=2&&phase<5){auto cards=BlackjackRound::shuffled(17);auto cursor=cards.begin();for(auto c:std::initializer_list<Card>{{5,0},{10,0},{phase==2?5u:6u,1},{6,2},{2,0}}){auto f=std::find(cursor,cards.end(),c);assert(f!=cards.end());std::iter_swap(cursor++,f);}assert(x.round.start(10,balance,cards));if(phase==4)assert(x.round.act(BlackjackRound::Move::Hit,balance));}
   B::State state=x.buttonState(balance,true);if(phase>=2&&phase<5)assert(state.playing&&state.legal==(phase==2?15u:phase==3?7u:3u));
   wallet.refreshBalances(5000,balance,100,true);x.hud(hud,false,balance,false,0,true,true);hud.draw(w,h);
   GLFWwindow win{w,h};HudViewport vp(&win);TableRules::Controller ctrl;TableRules::Input input{};input.seat=TableRules::Seat{TableRules::Game::Blackjack,0,0};input.focus=true;input.neutral=true;ctrl.update(input);TableRules::draw(rulesHud,ctrl,vp,true);
   auto layout=B::Layout::make(state,w,h,buttons.usesDecoTypography(),TableRules::Layout::make(w,h,rulesHud.usesDecoTypography(),TableRules::Game::Blackjack,0).open,art.ready());assert(layout.visible);
   for(unsigned n=0;n<layout.count;++n){auto& b=layout.buttons[n];assert(b.box.x>=0&&b.box.y>=0&&b.box.x+b.box.w<=w&&b.box.y+b.box.h<=h);auto hit=layout.hit(b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);assert(bool(hit)==b.enabled);if(hit)assert(*hit==b.action);}
   B::draw(buttons,layout,w,h);art.draw(layout);if(state.betting){for(unsigned n=0;n<BlackjackStake::presets.size();++n){auto& b=layout.buttons[n];assert(b.amount==BlackjackStake::presets[n]);auto hit=layout.hit(b.iconBox.x+b.iconBox.w*.5f,b.iconBox.y+b.iconBox.h*.5f);assert(bool(hit)==b.enabled);unsigned expected=b.amount>=200&&b.amount<=400?unsigned(b.amount/100):1;unsigned drawn=0;for(auto&[key,sp]:e.s.sprites)if(key.starts_with("bj.preset.icon."+std::to_string(n)+".")){++drawn;const auto icon=RouletteSelector::icons[b.amount==10?2:b.amount==50?4:b.amount==500?6:b.amount==1000?7:5];assert(sp.tex==e.textures.at(icon));}assert(drawn==expected);}}
   std::map<std::string,Rect> groups;std::vector<Caldera::Engine::Sprite> glyphs;
   for(auto&[key,sp]:e.s.sprites){auto group=(key.starts_with("bj.preset.icon.")||key.starts_with("bj.preset.label."))?key.substr(0,key.rfind('.')):key.substr(0,key.find(".styled."));auto&g=groups[group];g.l=std::min(g.l,sp.x);g.t=std::min(g.t,sp.y);g.r=std::max(g.r,sp.x+sp.w);g.b=std::max(g.b,sp.y+sp.h);assert(sp.x>=-.05f&&sp.y>=-.05f&&sp.x+sp.w<=w+.05f&&sp.y+sp.h<=h+.05f);if(sp.tex==e.textures.at(DecoHudArt::glyphAtlas)){glyphs.push_back(sp);if(key.starts_with("bj.button")||key.starts_with("bj.preset.label."))minGlyph=std::min(minGlyph,sp.h);}}
   for(auto&[a,g]:groups)for(auto&[b,r]:groups)if(a!=b&&g.overlaps(r)){std::cerr<<w<<" "<<h<<" overlap "<<a<<" "<<b<<"\n";assert(false);}
   for(unsigned i=0;i<glyphs.size();++i)for(unsigned j=0;j<i;++j){auto a=glyphs[i],b=glyphs[j];assert(!(std::min(a.x+a.w,b.x+b.w)-std::max(a.x,b.x)>.06f&&std::min(a.y+a.h,b.y+b.h)-std::max(a.y,b.y)>.06f));}
   if(argc>1){std::ofstream out(std::string(argv[1])+"/buttons-"+std::to_string(phase)+"-"+std::to_string(w)+".tsv");for(auto&[key,sp]:e.s.sprites){std::string tex;for(auto [n,id]:e.textures)if(id==sp.tex)tex=n;out<<key<<'\t'<<tex<<'\t'<<sp.x<<'\t'<<sp.y<<'\t'<<sp.w<<'\t'<<sp.h<<'\t'<<sp.u<<'\t'<<sp.v<<'\t'<<sp.u1<<'\t'<<sp.v1<<'\n';}}
   B::draw(buttons,B::Layout{},w,h);art.draw(B::Layout{});for(auto&[key,sp]:e.s.sprites)assert(!key.starts_with("bj.button")&&!key.starts_with("bj.preset.icon.")&&!key.starts_with("bj.preset.label."));++count;
  }
 }
 std::cout<<count<<" actual source button layouts; minimum button glyph "<<minGlyph<<"px; actual chip/stack textures, 8 exact hitboxes, disabled controls, focus/held click, keyboard release fencing, wallet/rules overlap, and exactly-once debit PASS\n";
}
