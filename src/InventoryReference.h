#pragma once
#include "InventorySkin.h"
#include "PokerResultUi.h"
#include <optional>
#include <string>
#include <vector>

namespace Poker3D {
struct InventoryBalances {
    std::optional<int> money, chips;
    std::optional<unsigned> tickets;
    bool presentationHidden=false;
    // No inventory item or ledger operation receives this masked copy.
    InventoryBalances forPresentation(bool hide)const {
        auto visible=*this;
        visible.presentationHidden=hide;
        if(hide){visible.chips.reset();visible.tickets.reset();}
        return visible;
    }
};
struct InventoryVitals {
    int health=100, stamina=100;
};
class InventoryReference {
    using Layout=InventoryTileLayout;
    using Rect=Layout::Rect;
    struct Stamp {
        uint32_t texture;
        float x,y,w,h;
        InventoryTileUv uv;
        bool operator==(const Stamp& rhs) const {
            return texture==rhs.texture && x==rhs.x && y==rhs.y && w==rhs.w && h==rhs.h &&
                uv.u==rhs.uv.u && uv.v==rhs.uv.v && uv.u1==rhs.uv.u1 && uv.v1==rhs.uv.v1;
        }
    };
    Caldera::Engine::Engine& engine_;
    uint32_t skin_,glyphs_,deco_,prizes_,cards_;
    std::vector<Stamp> shown_,desired_;
    const std::string prefix_;
    float scale_=1.f, ox_=0.f, oy_=0.f;
    std::string key(std::size_t i) const { return prefix_+std::to_string(i); }
    void stamp(uint32_t texture,float x,float y,float w,float h,InventoryTileUv uv) {
        if(texture!=INVALID_ID && w>0 && h>0)
            desired_.push_back({texture,ox_+x*scale_,oy_+y*scale_,w*scale_,h*scale_,uv});
    }
    static constexpr InventoryTileUv tile(int n) {
        const float x=(n%4)*64.f, y=(n/4)*64.f;
        return {(x+.5f)/256.f,(y+.5f)/128.f,(x+63.5f)/256.f,(y+63.5f)/128.f};
    }
    void box(int n,float x,float y,float w,float h) {
        const auto uv=tile(n);
        const float edge=20.f;
        const float d=std::min({edge,w*.5f,h*.5f});
        const float xs[]{x,x+d,x+w-d,x+w},ys[]{y,y+d,y+h-d,y+h};
        const float us[]{uv.u,uv.u+edge/256.f,uv.u1-edge/256.f,uv.u1};
        const float vs[]{uv.v,uv.v+edge/128.f,uv.v1-edge/128.f,uv.v1};
        for(int j=0;j<3;++j) for(int i=0;i<3;++i)
            stamp(skin_,xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j],{us[i],vs[j],us[i+1],vs[j+1]});
    }
    void fill(int n,float x,float y,float w,float h) {
        const auto t=tile(n);
        stamp(skin_,x,y,w,h,{t.u+.07f,t.v+.14f,t.u+.17f,t.v+.37f});
    }
    void bar(int n,float x,float y,float w) {
        const float cap=std::min(4.f,w*.5f);
        fill(n,x+cap,y,w-2*cap,7);
        fill(n,x,y+2,cap,3);
        fill(n,x+w-cap,y+2,cap,3);
        fill(n,x+cap*.5f,y+1,cap*.5f,5);
        fill(n,x+w-cap,y+1,cap*.5f,5);
    }
    void label(std::string_view str,float x,float y,float size,int tone=0,bool right=false) {
        const float s=size/16.f;
        if(right) {
            for(unsigned char c:str) x-=s*DecoHudArt::advance(c);
            x+=2*s;
        }
        for(unsigned char c:str) {
            if(c!=' ') stamp(glyphs_,x,y-4*s,DecoHudArt::inkWidth(c)*s,size,DecoHudArt::inkGlyph(c,tone));
            x+=s*DecoHudArt::advance(c);
        }
    }
    void fitLabel(std::string_view text,float x,float y,float preferred,float maxWidth,int tone=0,bool right=false) {
        float units=0.f;
        for(unsigned char c:text)units+=DecoHudArt::advance(c)/16.f;
        const float size=units>0.f?std::min(preferred,maxWidth/units):preferred;
        label(text,x,y,size,tone,right);
    }
    void card(Card c,float x,float y,float w,float h,bool used=false) {
        box(used?2:1,x-3,y-3,w+6,h+6);
        if(!PokerResultUi::known(c)){label("--",x+w*.22f,y+h*.38f,16,1);return;}
        if(cards_!=INVALID_ID){
            const float u=(c.rank-2)*152.f,v=c.suit*212.f;
            stamp(cards_,x,y,w,h,{(u+1.5f)/2048.f,(v+1.5f)/1024.f,(u+150.5f)/2048.f,(v+210.5f)/1024.f});
        } else {
            constexpr std::array ranks{"2","3","4","5","6","7","8","9","10","J","Q","K","A"};
            constexpr std::array suits{"C","D","H","S"};
            label(std::string(ranks[c.rank-2])+suits[c.suit],x+5,y+h*.30f,14,0);
        }
        if(used)label("USED",x+3,y+h+6,12,2);
    }
    static std::string action(const PokerResultUi::Context& c) {
        if(c.actor<0)return "Waiting";
        return c.actor==c.local?"Action: You":"Action: Player "+std::to_string(c.actor+1);
    }
    void drawGameContext(const PokerResultUi::Context& c,InventoryVitals vitals) {
        box(0,0,0,550,808);label("Poker table",24,30,32);
        label(c.stateKnown?PokerResultUi::streetName(c.street):"Awaiting table state",24,73,17,2);
        label(c.street==Street::Complete?"Hand complete":action(c),526,73,17,0,true);
        const auto* own=c.local>=0&&c.local<4?&c.players[c.local]:nullptr;
        label("POT",24,108,14,2);label("COMMITTED",194,108,14,2);label("TO CALL",366,108,14,2);
        fitLabel(c.stateKnown?std::to_string(c.pot):"--",24,130,28,150);
        fitLabel(own&&own->committed?std::to_string(*own->committed):"--",194,130,28,150);
        fitLabel(c.toCall?std::to_string(*c.toCall):"--",366,130,28,160);
        fill(5,24,173,502,1);
        label("YOUR HAND",24,190,15,2);
        const auto best=PokerResultUi::visibleRank(c,c.own);
        bool highlight=false;
        if(c.street==Street::Complete)for(const auto& a:PokerResultUi::awards(c))
            if(a.player==c.local&&a.contested&&a.best.used==best.used)highlight=true;
        for(unsigned i=0;i<2;++i)card(c.own[i],27+i*72.f,222,58,81,highlight&&(best.used&(1u<<i)));
        const auto rank=PokerResultUi::rankName(best.score);
        if(!rank.empty())label(rank,200,237,22);
        if(own&&c.street==Street::Complete){
            if(own->committed){const int net=own->payout-*own->committed;label("Net "+std::string(net>=0?"+":"")+std::to_string(net),200,272,19,net>0?2:0);}
            label("Paid "+std::to_string(own->payout),200,299,16,1);
        }
        label("COMMUNITY CARDS",24,336,15,2);
        for(unsigned i=0;i<5;++i)card(i<c.boardCount?c.board[i]:Card{},27+i*94.f,366,70,98,highlight&&(best.used&(1u<<(i+2))));
        fill(5,24,491,502,1);label("PLAYER",24,510,15,2);label("COMMITTED",320,510,12,1,true);label("STATUS",526,510,12,1,true);
        for(unsigned i=0;i<4;++i){
            const auto& p=c.players[i];const float y=544+i*43.f;
            label(i==static_cast<unsigned>(c.local)?"You":"Player "+std::to_string(i+1),24,y,19);
            fitLabel(p.committed?std::to_string(*p.committed):"--",320,y,19,160,0,true);
            const std::string status=!c.stateKnown?"Unknown":p.inHand?(p.folded?"Folded":c.street==Street::Complete?(p.payout>0?"Paid":"Complete"):c.actor==static_cast<int>(i)?"Acting":"Waiting"):p.occupied?"Seated":"Empty";
            label(status,526,y,17,1,true);
        }
        fill(5,24,723,502,1);
        label(c.countdown?"Next hand in "+std::to_string(c.countdown)+"s":"I / Esc  Close inventory",24,740,16,1);
        label("Health "+std::to_string(vitals.health)+"  /  Stamina "+std::to_string(vitals.stamina),24,778,16,1);
    }
    static std::string number(std::optional<long long> n) {
        if(!n) return "--";
        auto v=std::to_string(*n);
        for(int i=static_cast<int>(v.size())-3;i>(v[0]=='-'?1:0);i-=3) v.insert(i,1,',');
        return v;
    }
    void icon(const PrizeDefinition* item,float x,float y,float size) {
        if(!item) return;
        using Tile=DecoHudArt::Tile;
        const int slot=PrizeIconArt::cell(item->sku);
        if(slot>=0 && prizes_!=INVALID_ID)
            stamp(prizes_,x,y,size,size,PrizeIconArt::uv(slot));
        else
            stamp(deco_,x,y,size,size,DecoHudArt::uv(item->sku=="rubber-duck"?Tile::Duck:Tile::Cube));
    }
    void flush() {
        for(std::size_t i=0;i<desired_.size();++i)
            if(i>=shown_.size() || !(shown_[i]==desired_[i])) {
                const auto& p=desired_[i];
                engine_.screenSprites().set(key(i),{p.texture,HudAnchor::TopLeft,p.x,p.y,p.w,p.h,
                    p.uv.u,p.uv.v,p.uv.u1,p.uv.v1});
            }
        for(std::size_t i=desired_.size();i<shown_.size();++i) engine_.screenSprites().remove(key(i));
        shown_.swap(desired_);
        desired_.clear();
    }

public:
    explicit InventoryReference(Caldera::Engine::Engine& engine,std::string prefix="inventory.reference.")
        :engine_(engine),skin_(engine.addTexture("hud-inventory-reference.png")),
         glyphs_(engine.addTexture(DecoHudArt::glyphAtlas)),deco_(engine.addTexture(DecoHudArt::atlas)),
         prizes_(engine.addTexture(PrizeIconArt::texture.data())),cards_(engine.addTexture("hud-poker-card-atlas.png")),prefix_(std::move(prefix)) {}
    bool ready() const { return skin_!=INVALID_ID && glyphs_!=INVALID_ID && deco_!=INVALID_ID; }
    void clear() { if(!shown_.empty()) flush(); }

    void drawCompactStats(const HudViewport& vp,InventoryVitals vitals,InventoryBalances balances) {
        if(!vp.valid() || !ready()) {clear();return;}
        scale_=Layout::overlayScale(vp);
        ox_=vp.width-312.f*scale_;
        oy_=50.f*scale_;
        box(0,0,0,284,186);
        using Tile=DecoHudArt::Tile;
        constexpr std::array icons{Tile::Cash,Tile::Chips,Tile::Ticket};
        constexpr std::array names{"Money","Chips","Tickets"};
        const std::optional<long long> amounts[]{balances.money,balances.chips,balances.tickets};
        for(unsigned i=0;i<3;++i){
            const float y=18.f+33.f*static_cast<float>(i);
            stamp(deco_,18,y,18,18,DecoHudArt::uv(icons[i]));
            label(names[i],49,y+1,18,1);
            label(i>0&&balances.presentationHidden?"Hidden":number(amounts[i]),264,y-1,23,i==1?2:0,true);
        }
        fill(5,17,111,250,2);
        for(unsigned i=0;i<2;++i) {
            const float x=18.f+129.f*static_cast<float>(i);
            const int value=std::clamp(i?vitals.stamina:vitals.health,0,100);
            label(i?"Stamina":"Health",x,129,14,1);
            label(std::to_string(value),x+117,129,14,0,true);
            bar(5,x,158,117);
            if(value) bar(i?7:6,x,158,117.f*static_cast<float>(value)/100.f);
        }
        flush();
    }

    template<class Model>
    void drawHotbar(const HudViewport& vp,const Model& state,PrizeSession::PlayerId player) {
        if(!vp.valid() || !ready()) {clear();return;}
        scale_=Layout::overlayScale(vp);
        constexpr float side=53.f, step=66.f;
        constexpr float width=side+step*(PrizeSession::slotCount-1);
        ox_=(vp.width-width*scale_)*.5f;
        oy_=vp.height-80.f*scale_;
        const auto selected=state.selectedSlot(player);
        for(std::size_t i=0;i<PrizeSession::slotCount;++i) {
            const float x=i*step;
            box(selected==i?2:4,x,0.f,side,side);
            label(std::to_string(i+1),x+7.f,8.f,13.f,selected==i?2:0);
            icon(state.slotted(player,i),x+10.f,11.f,33.f);
        }
        constexpr std::string_view hint="I Inventory";
        float hintWidth=0.f;
        for(unsigned char c:hint) hintWidth+=DecoHudArt::advance(c)*(14.f/16.f);
        label(hint,(width-hintWidth)*.5f,58.f,14.f,1);
        flush();
    }

    // Independent result overlay uses the exact existing in-game card atlas.
    void drawPokerResult(const HudViewport& vp,const PokerResultUi::Context& c,bool visible) {
        if(!visible||c.street!=Street::Complete||!vp.valid()||!ready()) {clear();return;}
        const auto result=PokerResultUi::awards(c);
        if(result.empty()){clear();return;}
        constexpr float cardWidth=820.f,rowHeight=145.f,columnGap=18.f;
        // Fit every authoritative pot-layer award above both poker control
        // strips, not over them. A multi-column grid is used only when it
        // improves physical text/card scale; no rows, amounts, or masks lost.
        const float base=Layout::overlayScale(vp);
        const auto bottom=PokerStripLayout::resultBottom(vp.width,vp.height);
        unsigned columns=1,rows=static_cast<unsigned>(result.size());
        float width=cardWidth,height=72.f+rowHeight*rows,top=110.f*base,best=0.f;
        for(unsigned c=1;c<=std::min<unsigned>(3,result.size());++c) {
            const unsigned r=(static_cast<unsigned>(result.size())+c-1)/c;
            const float w=cardWidth*c+columnGap*(c-1),h=72.f+rowHeight*r;
            // Wide grids begin below the upper-left pot and upper-right
            // wallet badges. Single-column result stays below leave strip.
            const float y=(c>1?242.f:110.f)*base;
            const float candidate=std::min({base,(vp.width-16.f*base)/w,(bottom-y)/h});
            if(candidate>best){best=candidate;columns=c;rows=r;width=w;height=h;top=y;}
        }
        if(best<=0.f){clear();return;}
        scale_=best;ox_=(vp.width-width*scale_)*.5f;oy_=top;
        box(0,0,0,width,height);
        label(c.showdown?"SHOWDOWN":"HAND COMPLETE",22,20,20,2);label("PAID "+std::to_string(c.pot),width-24,20,20,0,true);
        if(c.countdown)label("Next hand in "+std::to_string(c.countdown)+"s",22,47,15,1);
        for(unsigned j=0;j<result.size();++j){
            const auto& a=result[j];const unsigned col=j/rows,row=j%rows;
            const float x=col*(cardWidth+columnGap),y=64.f+row*rowHeight;
            const auto lines=PokerResultUi::awardLines(a);
            constexpr float lineY[]{5.f,33.f,64.f,94.f};
            for(unsigned n=0;n<lines.size();++n)
                if(!lines[n].empty())label(lines[n],x+22,y+lineY[n],PokerResultUi::awardLineSizes[n],n==2||a.contested&&n==1?2:n==3?1:0);
            if(a.contested&&a.best.score) {
                label("BOARD",x+271,y+4,12,1);label("HOLE",x+650,y+4,12,1);
                for(unsigned i=0;i<5;++i)card(c.board[i],x+274+i*61.f,y+25,49,69,a.best.used&(1u<<(i+2)));
                for(unsigned i=0;i<2;++i)card(a.hole[i],x+653+i*61.f,y+25,49,69,a.best.used&(1u<<i));
            }
            if(row+1<rows && j+1<result.size())fill(5,x+22,y+rowHeight-6,cardWidth-44,1);
        }
        for(unsigned col=1;col<columns;++col)fill(5,col*(cardWidth+columnGap)-columnGap*.5f,60,1,height-78.f);
        flush();
    }

    template<class Model>
    void draw(const HudViewport& vp,const Model& state,PrizeSession::PlayerId player,
              std::size_t selected,std::optional<Layout::Target> hover,const PrizeDefinition* tip,
              const PrizeDefinition* ghost,HudViewport::Point mouse,InventoryVitals vitals,InventoryBalances balances,
              const PokerResultUi::Context* poker=nullptr) {
        if(!vp.valid() || !ready()) {clear(); return;}
        scale_=Layout::overlayScale(vp);
        ox_=32.f*scale_; oy_=Layout::topInset(vp);
        using Tile=DecoHudArt::Tile;
        if(poker)drawGameContext(*poker,vitals);
        else {
        box(0,0,18,383,413);
        label("Player stats",24,48,29);
        label("VITALS",24,88,15,2);
        fill(5,24,112,337,1);
        for(int i=0;i<2;++i) {
            const int value=std::clamp(i?vitals.stamina:vitals.health,0,100);
            const float y=134.f+i*61.f;
            label(i?"Stamina":"Health",24,y,20,1);
            label(number(value)+" / 100",359,y,20,0,true);
            bar(5,24,y+28,337);
            if(value) bar(i?7:6,24,y+28,337.f*value/100.f);
        }
        fill(5,24,260,337,1);
        label("BALANCES",24,279,15,2);
        const std::optional<long long> amounts[]{balances.money,balances.chips,balances.tickets};
        constexpr std::string_view names[]{"Money","Chips","Tickets"};
        constexpr Tile symbols[]{Tile::Cash,Tile::Chips,Tile::Ticket};
        for(int i=0;i<3;++i) {
            const float y=312.f+i*36.f;
            stamp(deco_,25,y-2,19,19,DecoHudArt::uv(symbols[i]));
            label(names[i],55,y,20,1);
            label(i>0&&balances.presentationHidden?"Hidden":number(amounts[i]),359,y-2,23,0,true);
        }
        }
        ox_=Layout::rightPanelX(vp);
        box(0,0,0,616,808);
        label("Inventory",26,31,32);
        box(1,505,22,84,36);
        label("I / Esc",525,33,14,1);
        label("BACKPACK",26,79,16,2);
        unsigned itemCount=0;
        for(std::size_t i=0;i<PrizeSession::backpackCount;++i)
            itemCount+=state.carried(player,i)!=nullptr;
        label(std::to_string(itemCount)+" / "+std::to_string(PrizeSession::backpackCount),589,79,18,1,true);
        for(std::size_t i=0;i<25;++i) {
            const auto r=Layout::designBackpack(i);
            const bool locked=i>=PrizeSession::backpackCount;
            const int style=locked?4:i==selected?2:hover==Layout::Target{Layout::Area::Backpack,i}?3:1;
            box(style,r.x,r.y,r.w,r.h);
            if(!locked) icon(state.carried(player,i),r.x+(r.w-52)*.5f,r.y+(r.h-52)*.5f,52.f);
            else label("--",r.x+r.w*.5f-7,r.y+r.h*.5f-6,14,1);
        }
        if(tip && hover && !ghost) {
            box(1,26,543,563,66);
            icon(tip,42,550,49);
            label(tip->name,104,557,21);
            label((hover->area==Layout::Area::Backpack?"Backpack / Slot ":"Quick slots / Slot ")+
                  std::to_string(hover->index+1),104,586,15,1);
        } else label("Drag an item to move or swap",26,563,17,1);
        label("QUICK SLOTS",26,636,16,2);
        label("5 slots",589,636,15,1,true);
        for(std::size_t i=0;i<PrizeSession::slotCount;++i) {
            const auto r=Layout::designQuick(i);
            const bool hi=hover==Layout::Target{Layout::Area::Quick,i};
            box(hi?3:1,r.x,r.y,r.w,r.h);
            label(std::to_string(i+1),r.x+8,r.y+10,14,1);
            icon(state.slotted(player,i),r.x+(r.w-45)*.5f,r.y+(r.h-45)*.5f,45.f);
        }
        label("Arrows  Select",26,751,15,1);
        label("1-5  Swap selected",589,751,15,1,true);
        label("Drag between backpack and quick slots.",26,777,16,1);
        if(ghost) icon(ghost,(mouse.x-ox_)/scale_-29.f,(mouse.y-oy_)/scale_-29.f,58.f);
        flush();
    }
};
}
