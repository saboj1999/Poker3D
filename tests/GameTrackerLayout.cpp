#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "NeutralHud.h"
#include "GameTrackerLayout.h"
#include "ActiveGameMiniBoard.h"
#include "ActiveGameCards.h"
#include "PersistentGameDetails.h"
#include "PlayerMapV004.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace T=GameTrackerLayout;
using H=ActiveGamesHud;
int main(){
    Caldera::Engine::Engine e;
    NeutralHud hud(e);ActiveGameMiniBoard mini(e);assert(mini.ready());
    auto check=[](const auto& cards,int w,int h){
        for(bool deco:{false,true}){
            std::vector<HudStyleLayout::Box> boxes;
            float scale=HudViewport::scale(w,h);
            for(auto& c:cards){
                auto b=HudStyleLayout::box(c.text,Caldera::Engine::HudAnchor::TopRight,c.x,c.y,w,h,0,deco,T::panelWidth);
                assert(b.x>=-.01&&b.y>=-.01&&b.x+b.w<=w+.01&&b.y+b.h<=h+.01);
                boxes.push_back(b);
                for(unsigned r=0;r<c.art.size();++r){
                    const float y=c.boardY+r*T::cardRowReserve;
                    boxes.push_back(HudStyleLayout::box(c.art[r].label,Caldera::Engine::HudAnchor::TopRight,c.x,y,w,h,0,deco,T::panelWidth));
                    boxes.push_back({float(w)+(c.x-T::panelWidth)*scale,(y+T::cardLabelHeight)*scale,T::panelWidth*scale,T::cardPanelHeight*scale,scale});
                }
                if(c.board)boxes.push_back({float(w)+(c.x-(T::panelWidth+T::miniature)*.5f)*scale,c.boardY*scale,T::miniature*scale,T::miniature*scale,scale});
            }
            for(unsigned i=0;i<boxes.size();++i)for(unsigned j=i+1;j<boxes.size();++j){
                auto a=boxes[i],b=boxes[j];
                assert(a.x+a.w<=b.x+.02f||b.x+b.w<=a.x+.02f||a.y+a.h<=b.y+.02f||b.y+b.h<=a.y+.02f);
            }
        }
    };
    auto wrapped=T::wrap("Flop | Pot 180 | Action: Player 2 | Net +150");
    assert(wrapped.find("|\n")==std::string::npos&&wrapped.find("Net +150")!=std::string::npos);
    H h;
    PersistentGameDetails::Wagers wagers{};
    for(unsigned i=0;i<wagers.size();++i)wagers[i]=999999-i;
    h.live(H::Roulette1,8,"Roulette 1: Bet accepted | Closes in 15s\n"+PersistentGameDetails::bets(wagers));
    auto cards=T::plan(h,0,true);assert(cards.size()>1);
    std::string all;for(auto& c:cards)all+=c.text+" ";
    // Every actual zone value remains present when a single game has 50 bets.
    for(auto n:wagers)assert(all.find(std::to_string(n))!=std::string::npos);
    for(auto [w,v]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1292,515},std::pair{720,960},std::pair{3840,2160}})check(cards,w,v);
    h={};chess::Room room;assert(room.sit(1,0)&&room.sit(2,1));
    const auto& state=room.state();h.live(H::Chess,8,"Chess: Your move when you return\nBoard a8-h1: W light/B dark");
    h.chessBoard(8,{state.board,-1,-1},false);assert(h.chessBoard(1));
    cards=T::plan(h,1,true);assert(cards.size()==1&&cards[0].board);check(cards,1920,1080);
    mini.draw(*h.chessBoard(1),1920+cards[0].x-(T::panelWidth+T::miniature)*.5f,cards[0].boardY,26);
    assert(e.s.sprites.size()==96); // 64 tiles, 32 recognizable piece sprites.
    for(auto& [k,s]:e.s.sprites){assert(s.x>=0&&s.y>=0&&s.x+s.w<=1920&&s.y+s.h<=1080&&s.u>=0&&s.u1<=1&&s.v>=0&&s.v1<=1&&s.u1>s.u&&s.v1>s.v);}
    auto moved=*h.chessBoard(1);moved.cells[12]=0;moved.cells[28]=1;moved.from=12;moved.to=28;mini.draw(moved,1920+cards[0].x-(T::panelWidth+T::miniature)*.5f,cards[0].boardY,26);assert(e.s.sprites.size()==98);
    // Actual recipient side, not network slot: rotate both ranks and files.
    for(unsigned player:{1u,2u})for(bool hostBlack:{false,true}){
        chess::Room paired;assert(paired.sit(1,hostBlack?1:0)&&paired.sit(2,hostBlack?0:1));
        const auto& snapshot=paired.state();bool black=snapshot.participants[1]==player;
        assert(snapshot.participants[black?1:0]==player);
        H::ChessBoard view{snapshot.board,-1,-1,black};
        for(int f=0;f<8;++f){assert((view.cells[view.squareAt(7,f)]>0)!=black);assert((view.cells[view.squareAt(0,f)]<0)!=black);}
        assert(view.squareAt(0,0)==(black?7:56)&&view.squareAt(7,7)==(black?56:7));
        mini.draw(view,1200,200,26);assert(e.s.sprites.size()==96);
        // All twelve shape/color variants sampled according to actual signed pieces.
        unsigned index=0,pieceCount=0;std::array<bool,12> seenPieces{};
        for(int row=0;row<8;++row)for(int file=0;file<8;++file){
            ++index;const int p=view.cells[view.squareAt(row,file)];if(!p)continue;
            const auto sprite=e.s.sprites.at("active.chess.board."+std::to_string(index++));
            assert(sprite.tex==e.textures.at("hud-chess-pieces.png"));
            const unsigned col=static_cast<unsigned>(std::abs(p)-1),band=p<0?1u:0u;
            assert(std::abs(sprite.u-(col*64.f+.5f)/384.f)<.00001f);
            assert(std::abs(sprite.v-(band*64.f+.5f)/128.f)<.00001f);
            assert(sprite.w>23.f&&sprite.h>23.f);
            seenPieces[col+band*6]=true;++pieceCount;
        }
        assert(pieceCount==32&&std::all_of(seenPieces.begin(),seenPieces.end(),[](bool found){return found;}));
    }
    mini.clear();assert(e.s.sprites.empty());
    H poker; poker.live(H::Poker1,7,"Poker 1: Action: You\nYou AS KD\nBoard 2S 3D 4H 5C 6S");
    auto art=T::plan(poker,0,true,4,true);assert(art.size()==1&&art[0].art.size()==2);
    assert(art[0].text.find("AS KD")==std::string::npos&&art[0].text.find("Board")==std::string::npos);
    assert(art[0].art[0].label=="Your hand"&&art[0].art[1].label=="Board");
    const auto bj=T::separateArt("Blackjack 1: Live\nLast confirmed: You AS KD / 5H 2C\nDealer AC + ? | Net -20");
    assert(bj.rows.size()==3&&bj.rows.back().label=="Dealer + hidden"&&bj.text.find("Net -20")!=std::string::npos);
    assert(T::separateArt("You Unknown").text=="You Unknown");
    assert(T::plan(poker,0,true,4,false)[0].text.find("AS KD")!=std::string::npos);
    assert(art[0].art[0][0].rank==14&&art[0].art[0][0].suit==3);
    assert(art[0].art[0][1].rank==13&&art[0].art[0][1].suit==1);
    ActiveGameCards drawCards(e); assert(drawCards.ready());
    drawCards.begin();for(unsigned r=0;r<art[0].art.size();++r)
        drawCards.row(art[0].art[r],1920+art[0].x-T::panelWidth,art[0].boardY+r*T::cardRowReserve+T::cardLabelHeight,1.f);
    drawCards.flush(); unsigned actualCards=0;for(auto& [k,s]:e.s.sprites)if(s.tex==e.textures.at("hud-poker-card-atlas.png")){++actualCards;assert(s.w>=55.f&&s.h>=77.f);}assert(actualCards==7);
    for(auto [w,v]:{std::pair{1920,1080},std::pair{1280,720}})check(art,w,v);
    drawCards.clear();assert(e.s.sprites.empty());
    // Actual Deco renderer uses a tracker-only centered fixed-width panel.
    const std::string centered="Poker 1\nAS KD";
    hud.setTracker("fixture",centered,Caldera::Engine::HudAnchor::TopRight,-18,350);
    hud.draw(1920,1080);
    const auto box=HudStyleLayout::box(centered,Caldera::Engine::HudAnchor::TopRight,-18,350,1920,1080,0,true,T::panelWidth);
    unsigned glyphs=0;float firstX=99999;
    for(auto& [k,sp]:e.s.sprites)if(sp.tex==e.textures.at(DecoHudArt::glyphAtlas)){
        ++glyphs;if(sp.y<box.y+30)firstX=std::min(firstX,sp.x);
    }
    assert(glyphs==10);assert(std::abs(firstX-(box.x+(box.w-HudStyleLayout::textWidth("Poker 1",true))*.5f))<.01f);
    hud.remove("fixture");hud.draw(1920,1080);assert(e.s.sprites.empty());
    assert(T::artRows("Opponent AS KD").empty());
    poker.clear(H::Poker1);assert(T::plan(poker,0,true,4,true).empty());
    // Nine occupied stations with simultaneous prior results. Extreme
    // overflow uses explicit summaries rather than dropping a station.
    for(unsigned i=0;i<H::Count;++i){
        auto slot=static_cast<H::Slot>(i);
        h.finish(slot,20,"Game "+std::to_string(i)+": Exact result -1000000",2);
        h.live(slot,21,"Game "+std::to_string(i)+": Live action Player 4\nPot 1000000 | Stake 1000000\nOwn AS KD | Board 2S 3D 4H 5C 6S\n"+PersistentGameDetails::bets(wagers));
    }
    cards=T::plan(h,3,true);std::array<bool,H::Count> seen{};
    for(auto& c:cards){seen[c.slot]=true;assert(c.text.find("Details at table")!=std::string::npos);}
    for(bool s:seen)assert(s);check(cards,1920,1080);check(cards,1280,720);check(cards,720,960);
    for(unsigned i=0;i<H::Count;++i){
        auto slot=static_cast<H::Slot>(i);
        h.finish(slot,40,"Game "+std::to_string(i)+": Chips returned 4294967295 | Net -4294967295",4);
        h.live(slot,41,"Game "+std::to_string(i)+": Bet accepted 4294967295 | Closes in 4294967295s | Pot 4294967295 | Action: Player 4\n"+PersistentGameDetails::bets(wagers));
    }
    cards=T::plan(h,5,true,4,true);seen={};for(auto& c:cards)seen[c.slot]=true;for(bool s:seen)assert(s);check(cards,1920,1080);check(cards,1280,720);
    assert(h.display(H::Poker1,13.9).find("Last:")!=std::string::npos);
    assert(h.display(H::Poker1,14).find("Last:")==std::string::npos);
    h.clear(H::Poker1);assert(h.display(H::Poker1,5).empty());
    // At the supported narrow 640x400 minimum, the minimap has a larger
    // minimum scale than the general HUD. Four wide detailed columns used
    // to cover it; keep all station summaries in the remaining strip.
    H narrow;
    narrow.live(H::Roulette1,1,"Roulette 1: Bet accepted | Closes in 15s\n0 10000");
    narrow.live(H::Roulette2,1,"Roulette 2: Bet accepted | Closes in 15s\n0 10000");
    for(unsigned i=H::Poker1;i<H::Count;++i)
        narrow.live(static_cast<H::Slot>(i),1,"Game: Live action | Your turn\nStake 10000\nYou AS 2S\nBoard QC KS 10D\nAn extra line");
    for(auto [w,v]:{std::pair{640,400},std::pair{720,480},std::pair{1280,720},std::pair{1920,1080}}) {
        namespace M=PlayerMapV004;
        const auto mini=M::miniBounds(w,v);
        const auto scale=HudViewport::scale(w,v);
        const auto cols=T::columnsAvailable(w,scale,mini.x+mini.w+8.f);
        assert((w==640&&cols==3)||(w>640&&cols>=3));
        const auto fixed=T::plan(narrow,0,true,cols,true);
        check(fixed,w,v);
        std::array<bool,H::Count> found{};
        for(const auto& c:fixed){
            found[c.slot]=true;
            const auto b=HudStyleLayout::box(c.text,Caldera::Engine::HudAnchor::TopRight,c.x,c.y,w,v,0.f,true,T::panelWidth);
            assert(!M::intersects(mini,{b.x,b.y,b.w,b.h}));
        }
        for(unsigned i=H::Roulette1;i<H::Count;++i)assert(found[i]);
    }
    std::cout<<"Tracker layout: all 50 exact bets, five viewport scales, nine occupied stations with live+result, actual 64-square sprite position and last-move highlights, no overlap, explicit overflow PASS\n";
}
