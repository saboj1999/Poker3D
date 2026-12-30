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
#include "WalletHud.h"
#include "TableRulesHud.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
using namespace Poker3D;namespace S=BlackjackStake;namespace B=BlackjackHud;
struct Rect{float x=1e9f,y=1e9f,r=-1e9f,b=-1e9f;bool overlap(Rect a)const{return x<a.r&&r>a.x&&y<a.b&&b>a.y;}};
int main(int argc,char**argv){BlackjackTableUi ui;ui.seated=true;ui.clock.seated(0,ui.round);int chips=1000;auto press=[&](int key,bool shift=false){ui.poll([&](int k){return k==key||(shift&&k==GLFW_KEY_LEFT_SHIFT);});return ui.act(chips,1,true);};auto release=[&]{ui.poll([](int){return false;});ui.act(chips,1,true);};assert(!press(GLFW_KEY_UP)&&ui.wager==50&&chips==1000);assert(!press(GLFW_KEY_UP)&&ui.wager==50);release();assert(!press(GLFW_KEY_UP,true)&&ui.wager==100);release();assert(!press(GLFW_KEY_DOWN,true)&&ui.wager==50);release();assert(!press(GLFW_KEY_END)&&ui.wager==1000&&chips==1000);release();assert(press(GLFW_KEY_D)&&ui.clock.pending()==1000&&chips==0);release();assert(!press(GLFW_KEY_DOWN)&&ui.wager==1000&&chips==0);unsigned count=0;float minGlyph=1.e6f;
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{640,480},std::pair{1292,515},std::pair{2560,1080},std::pair{3840,2160},std::pair{1024,768}})for(bool online:{false,true})for(auto [wanted,funds]:{std::pair{1000,1000},std::pair{500,499},std::pair{10,sharedChipLimit-5},std::pair{500,1}}){Caldera::Engine::Engine e;NeutralHud hud(e),rulesHud(e);LocalWallet local;WalletHud wallet(hud,local);wallet.refreshBalances(5000,funds,100,true);BlackjackTableUi x;x.seated=true;x.wager=wanted;x.clock.seated(0,x.round);if(!online)x.hud(hud,false,funds,false,0,true);else{std::vector<NeutralHud::PanelItem> controls,summary,utils;const int cap=BlackjackRound::maxInitialStake(funds);summary.push_back(B::line(cap<BlackjackRound::minBet?(funds<BlackjackRound::minBet?"Not enough chips":"Chip balance limit"):"Ready to bet",{},NeutralHud::Tone::Emphasis,1.25f));if(cap>=BlackjackStake::defaultBet)B::stakeControls(controls,S::clamp(wanted,funds),cap,"D",true);else controls.push_back(B::line("Not enough chips"));B::seatControls(utils,false,false,false);hud.setPanel("blackjack.utilities",B::utilities(std::move(utils)));hud.setPanel("blackjack.status",B::status(std::move(summary)));hud.setPanel("blackjack.controls",B::controls(std::move(controls)));}hud.draw(w,h); GLFWwindow win{w,h};HudViewport vp(&win);TableRules::Controller ctrl;TableRules::Input input{};input.seat=TableRules::Seat{TableRules::Game::Blackjack,0,0};input.focus=true;input.neutral=true;assert(!ctrl.update(input).consume);TableRules::draw(rulesHud,ctrl,vp,true);
 std::map<std::string,Rect> groups;std::vector<Caldera::Engine::Sprite> glyphs;for(const auto&[k,s]:e.s.sprites){assert(s.x>=-.02f&&s.y>=-.02f&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);auto&g=groups[k.substr(0,k.find(".styled."))];g.x=std::min(g.x,s.x);g.y=std::min(g.y,s.y);g.r=std::max(g.r,s.x+s.w);g.b=std::max(g.b,s.y+s.h);if(s.tex==e.textures.at(DecoHudArt::glyphAtlas)){glyphs.push_back(s);if(k.starts_with("blackjack."))minGlyph=std::min(minGlyph,s.h);}}
 for(auto &[name,g]:groups)for(auto&[name2,b]:groups)if(name!=name2){if(g.overlap(b)){std::cerr<<w<<"x"<<h<<" overlap "<<name<<" "<<name2<<"\n";assert(false);}}
 for(unsigned i=0;i<glyphs.size();++i)for(unsigned j=0;j<i;++j){auto a=glyphs[i],b=glyphs[j];float dx=std::min(a.x+a.w,b.x+b.w)-std::max(a.x,b.x),dy=std::min(a.y+a.h,b.y+b.h)-std::max(a.y,b.y);if(dx>.06&&dy>.06){std::cerr<<w<<"x"<<h<<" glyph collision\n";assert(false);}}
 if(argc>1){std::ofstream out(std::string(argv[1])+"/"+(online?"online":"solo")+"-"+std::to_string(funds)+"-"+std::to_string(w)+".tsv");for(auto&[k,s]:e.s.sprites){std::string tex;for(auto [n,id]:e.textures)if(id==s.tex)tex=n;out<<k<<'\t'<<tex<<'\t'<<s.x<<'\t'<<s.y<<'\t'<<s.w<<'\t'<<s.h<<'\t'<<s.u<<'\t'<<s.v<<'\t'<<s.u1<<'\t'<<s.v1<<'\n';}}input.f7=true;input.neutral=false;assert(ctrl.update(input).consume&&ctrl.open());hud.draw(w,h,false);TableRules::draw(rulesHud,ctrl,vp,true);for(auto&[key,v]:e.s.sprites)assert(!key.starts_with("blackjack."));input.f7=false;input.escape=true;assert(ctrl.update(input).consume&&!ctrl.open());input.escape=false;assert(ctrl.update(input).consume);input.neutral=true;assert(ctrl.update(input).consume&&!ctrl.update(input).consume);++count;}
 assert(minGlyph>=9.5f);std::cout<<"Minimum Blackjack glyph height "<<minGlyph<<" px; "<<count<<" actual solo/online 1000-chip selection HUD layouts (8 viewport sizes × 4 balances × 2 modes); affordable preset cycling, max, no preview debit, pending lock, Rules modal hides UI and fences held keys, no glyph or panel overlap PASS\n";}
