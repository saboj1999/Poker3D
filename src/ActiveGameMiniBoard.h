#pragma once
#include "ActiveGamesHud.h"
#include <Caldera/Engine/ScreenSprites.h>
#include <string>
namespace Poker3D {
class ActiveGameMiniBoard {
    Caldera::Engine::Engine& engine_;
    uint32_t atlas_=INVALID_ID,pieces_=INVALID_ID;
    unsigned count_{};
    std::optional<ActiveGamesHud::ChessBoard> shown_;
    float x_{},y_{},tile_{};
    static std::string key(unsigned i){return "active.chess.board."+std::to_string(i);}
    void stamp(unsigned cell,float x,float y,float w,float h,unsigned tone=0){
        const bool panel=cell>=96;
        const float u=(cell%16*12.f+(panel?5.5f:1.f))/192.f;
        const float v=(cell/16*18.f+(panel?8.5f:1.f))/504.f+tone*.25f;
        const float du=(panel?1.f:10.f)/192.f,dv=(panel?1.f:15.f)/504.f;
        engine_.screenSprites().set(key(count_++),{atlas_,Caldera::Engine::HudAnchor::TopLeft,x,y,w,h,u,v,u+du,v+dv});
    }
public:
    explicit ActiveGameMiniBoard(Caldera::Engine::Engine& engine):engine_(engine),atlas_(engine.addTexture("hud-neutral-atlas.png")),pieces_(engine.addTexture("hud-chess-pieces.png")){}
    bool ready()const{return atlas_!=INVALID_ID&&pieces_!=INVALID_ID;}
    void clear(){
        for(unsigned i=0;i<count_;++i)engine_.screenSprites().remove(key(i));
        count_=0;shown_.reset();
    }
    ~ActiveGameMiniBoard(){clear();}
    void draw(const ActiveGamesHud::ChessBoard& board,float x,float y,float tile){
        if(!ready()||tile<=0){clear();return;}
        if(shown_==board&&x_==x&&y_==y&&tile_==tile)return;
        const auto oldCount=count_;count_=0;shown_=board;x_=x;y_=y;tile_=tile;
        for(int r=0;r<8;++r)for(int f=0;f<8;++f){
            const int sq=board.squareAt(r,f),p=board.cells[sq];const float sx=x+f*tile,sy=y+r*tile;
            const bool last=sq==board.from||sq==board.to;
            stamp(last?99:((r+f)%2?96:98),sx,sy,tile,tile);
            if(last)stamp((r+f)%2?96:98,sx+tile*.10f,sy+tile*.10f,tile*.80f,tile*.80f);
            if(!p||p<-6||p>6)continue;
            // Six recognizable piece shapes, ivory and charcoal. A contrasting
            // contour remains readable on either square, including last moves.
            const unsigned col=static_cast<unsigned>(p>0?p-1:-p-1),row=p<0?1u:0u;
            const float u=(col*64.f+.5f)/384.f,v=(row*64.f+.5f)/128.f;
            engine_.screenSprites().set(key(count_++),{pieces_,Caldera::Engine::HudAnchor::TopLeft,
                sx+tile*.035f,sy+tile*.035f,tile*.93f,tile*.93f,u,v,u+63.f/384.f,v+63.f/128.f});
        }
        for(unsigned i=count_;i<oldCount;++i)engine_.screenSprites().remove(key(i));
    }
};
}
