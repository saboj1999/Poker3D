#pragma once
#include "GameTrackerLayout.h"
#include "DecoHudArt.h"
#include <Caldera/Engine/ScreenSprites.h>
namespace Poker3D {
class ActiveGameCards {
    Caldera::Engine::Engine& engine_;
    uint32_t cards_=INVALID_ID,atlas_=INVALID_ID,deco_=INVALID_ID;
    struct Sprite {uint32_t tex{};float x{},y{},w{},h{},u{},v{},u1{},v1{};bool operator==(const Sprite&)const=default;};
    std::vector<Sprite> shown_,desired_;
    static std::string key(unsigned i){return "active.cards.art."+std::to_string(i);}
    void fill(unsigned cell,float x,float y,float w,float h){
        const float u=(cell%16*12.f+5.5f)/192.f,v=(cell/16*18.f+8.5f)/504.f;
        desired_.push_back({atlas_,x,y,w,h,u,v,u+1.f/192.f,v+1.f/504.f});
    }
public:
    explicit ActiveGameCards(Caldera::Engine::Engine& e):engine_(e),cards_(e.addTexture("hud-poker-card-atlas.png")),atlas_(e.addTexture("hud-neutral-atlas.png")),deco_(e.addTexture(DecoHudArt::atlas)){}
    bool ready()const{return cards_!=INVALID_ID&&atlas_!=INVALID_ID;}
    void begin(){desired_.clear();}
    void row(const GameTrackerLayout::CardArtRow& row,float x,float y,float scale){
        if(!ready()||row.empty()||row.size()>8||scale<=0)return;
        const float w=GameTrackerLayout::cardWidth(row.size()),h=w*212.f/152.f;
        constexpr float gap=5.f;
        const float total=w*row.size()+gap*float(row.size()-1),cx=x+(GameTrackerLayout::panelWidth-total)*scale*.5f;
        if(deco_!=INVALID_ID)DecoHudArt::slice(DecoHudArt::Tile::Panel,x,y,GameTrackerLayout::panelWidth*scale,GameTrackerLayout::cardPanelHeight*scale,scale,
            [&](float sx,float sy,float sw,float sh,float u,float v,float u1,float v1){desired_.push_back({deco_,sx,sy,sw,sh,u,v,u1,v1});});
        else fill(96,x,y,GameTrackerLayout::panelWidth*scale,GameTrackerLayout::cardPanelHeight*scale);
        for(unsigned i=0;i<row.size();++i){
            const auto c=row[i];if(c.rank<2||c.rank>14||c.suit>3)continue;
            const float xx=cx+float(i)*(w+gap)*scale,yy=y+(GameTrackerLayout::cardPanelHeight-h)*scale*.5f;
            const float u=(c.rank-2)*152.f,v=c.suit*212.f;
            desired_.push_back({cards_,xx,yy,w*scale,h*scale,(u+1.5f)/2048.f,(v+1.5f)/1024.f,(u+150.5f)/2048.f,(v+210.5f)/1024.f});
        }
    }
    void flush(){
        for(unsigned i=0;i<desired_.size();++i)if(i>=shown_.size()||!(desired_[i]==shown_[i])){
            const auto& s=desired_[i];engine_.screenSprites().set(key(i),{s.tex,Caldera::Engine::HudAnchor::TopLeft,s.x,s.y,s.w,s.h,s.u,s.v,s.u1,s.v1});
        }
        for(unsigned i=desired_.size();i<shown_.size();++i)engine_.screenSprites().remove(key(i));
        shown_.swap(desired_);desired_.clear();
    }
    void clear(){begin();flush();}
    ~ActiveGameCards(){clear();}
};
}
