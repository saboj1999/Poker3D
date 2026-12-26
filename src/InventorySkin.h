#pragma once
#include "NeutralHud.h"
#include "PrizeSession.h"
#include <array>
#include <optional>

namespace Poker3D {
struct InventoryTileLayout {
    struct Rect {
        float x,y,side;
        bool operator==(const Rect&) const=default;
        bool contains(HudViewport::Point p) const {
            return side>0 && p.x>=x && p.y>=y && p.x<x+side && p.y<y+side;
        }
        Rect inset(float fraction) const {
            return {x+side*fraction,y+side*fraction,side*(1.f-2.f*fraction)};
        }
    };
    struct OverlayRect {
        float x,y,w,h;
        bool contains(HudViewport::Point p) const {
            return w>0 && h>0 && p.x>=x && p.y>=y && p.x<x+w && p.y<y+h;
        }
    };
    static constexpr OverlayRect designBackpack(std::size_t index) {
        return {26.f+114.f*static_cast<float>(index%5),112.f+86.5f*static_cast<float>(index/5),103.f,76.f};
    }
    static constexpr OverlayRect designQuick(std::size_t index) {
        return {26.f+114.f*static_cast<float>(index),666.f,103.f,64.f};
    }
    static float overlayScale(const HudViewport& vp) { return HudViewport::scale(vp.width,vp.height); }
    static float topInset(const HudViewport& vp) { return 102.f*overlayScale(vp); }
    static float rightPanelX(const HudViewport& vp) { return vp.width-648.f*overlayScale(vp); }
    static OverlayRect overlay(const HudViewport& vp,OverlayRect r) {
        const float s=overlayScale(vp);
        return {rightPanelX(vp)+r.x*s,topInset(vp)+r.y*s,r.w*s,r.h*s};
    }
    enum class Area { Backpack, Quick };
    struct Target {Area area; std::size_t index; bool operator==(const Target&) const=default;};

    static Rect square(const HudViewport& vp,float x,float y,float side) {
        const float s=HudViewport::scale(vp.width,vp.height);
        return {vp.width*.5f+(x-side*.5f)*s,vp.height*.5f+(y-side*.5f)*s,side*s};
    }
    static Rect backpack(const HudViewport& vp,std::size_t index) {
        return square(vp,-236.f+118.f*static_cast<float>(index%5),-166.f+112.f*static_cast<float>(index/5),96.f);
    }
    static Rect quick(const HudViewport& vp,std::size_t index) {
        return square(vp,-180.f+90.f*static_cast<float>(index),405.f,76.f);
    }
    static std::optional<Target> hit(const HudViewport& vp,HudViewport::Point mouse,bool reference=false) {
        for(std::size_t i=0;i<PrizeSession::backpackCount;++i)
            if(reference?overlay(vp,designBackpack(i)).contains(mouse):backpack(vp,i).contains(mouse)) return Target{Area::Backpack,i};
        for(std::size_t i=0;i<PrizeSession::slotCount;++i)
            if(reference?overlay(vp,designQuick(i)).contains(mouse):quick(vp,i).contains(mouse)) return Target{Area::Quick,i};
        return {};
    }
};

// v001 atlas of canonical v005 item art. Keep the legacy nine-slice atlas unchanged.
struct PrizeIconArt {
    static constexpr std::string_view texture="hud-prize-v001-atlas.png";
    static constexpr int cell(std::string_view sku) {
        if(sku=="bouncy-ball-large") return 2;
        if(sku=="bouncy-ball-medium") return 1;
        if(sku=="bouncy-ball-small") return 0;
        if(sku=="novelty-cigar") return 11;
        if(sku=="novelty-cigar-band") return 12;
        if(sku=="novelty-cigarette-fartbreathe") return 6;
        if(sku=="novelty-cigarette-pack-fartbreathe") return 5;
        if(sku=="novelty-cigarette-pack-tiger") return 7;
        if(sku=="novelty-cigarette-tiger") return 8;
        if(sku=="novelty-confetti-popper") return 20;
        if(sku=="novelty-inert-orange-tip-toy") return 21;
        if(sku=="novelty-paper-airplane") return 19;
        if(sku=="novelty-rubber-chicken") return 13;
        if(sku=="novelty-whoopee-cushion") return 14;
        if(sku=="novelty-cigarillo-pack-crack-blow") return 9;
        if(sku=="novelty-cigarillo-crack-blow") return 10;
        if(sku=="novelty-whoopee-cushion-burgundy") return 15;
        if(sku=="novelty-whoopee-cushion-charcoal") return 16;
        if(sku=="novelty-whoopee-cushion-cream") return 17;
        if(sku=="novelty-whoopee-cushion-green") return 18;
        if(sku=="spray-paint-can") return 4;
        if(sku=="squeaky-hammer") return 3;
        return -1;
    }
    static constexpr InventoryTileUv uv(int cell) {
        const float x=128.f*float(cell%8),y=128.f*float(cell/8);
        return {(x+.5f)/1024.f,(y+.5f)/384.f,(x+127.5f)/1024.f,(y+127.5f)/384.f};
    }
};

class InventorySkin {
    using Rect=InventoryTileLayout::Rect;
    struct Stamp { Rect rect; int cell; bool operator==(const Stamp&) const=default; };
    static constexpr std::size_t count=PrizeSession::backpackCount+PrizeSession::slotCount;
    static constexpr std::size_t records=count*3+PrizeSession::slotCount+1;
    Caldera::Engine::Engine& engine_;
    uint32_t atlas_{},prizeAtlas_{},deco_{};
    std::array<std::optional<Stamp>,records> drawn_{};
    void put(std::size_t slot,std::optional<Stamp> stamp) {
        if(atlas_==INVALID_ID || drawn_[slot]==stamp) return;
        const auto key="inventory.skin."+std::to_string(slot);
        drawn_[slot]=stamp;
        if(!stamp) {engine_.screenSprites().remove(key);return;}
        const auto [r,cell]=*stamp;
        const bool prize=cell>=10&&prizeAtlas_!=INVALID_ID;
        using Tile=DecoHudArt::Tile;
        const bool deco=!prize&&deco_!=INVALID_ID && (cell<=4 || cell>=10);
        const auto tile=cell==0?Tile::Slot:cell==1?Tile::SlotSelected:cell==2?Tile::SlotHover:cell==4?Tile::Duck:Tile::Cube;
        const auto uv=prize?PrizeIconArt::uv(cell-10):deco?DecoHudArt::uv(tile):inventoryTileUv(cell>=10?3:cell);
        engine_.screenSprites().set(key,{prize?prizeAtlas_:deco?deco_:atlas_,HudAnchor::TopLeft,r.x,r.y,r.side,r.side,
            uv.u,uv.v,uv.u1,uv.v1});
    }
public:
    static int icon(std::string_view sku) {
        const int art=PrizeIconArt::cell(sku);
        return art>=0?10+art:sku=="rubber-duck"?4:3;
    }
    explicit InventorySkin(Caldera::Engine::Engine& engine):engine_(engine) {
        atlas_=engine_.addTexture("hud-inventory-atlas.png");
        prizeAtlas_=engine_.addTexture(PrizeIconArt::texture.data());
        deco_=engine_.addTexture(DecoHudArt::atlas);
    }
    void clear(){for(std::size_t i=0;i<records;++i) put(i,{});}
    template<class Model>
    void draw(const HudViewport& vp,const Model* state,PrizeSession::PlayerId player,
              bool open,std::size_t cell,std::optional<InventoryTileLayout::Target> hover,
              const PrizeDefinition* ghost,HudViewport::Point mouse) {
        if(!state || !vp.valid()) {clear();return;}
        const auto selected=state->selectedSlot(player);
        for(std::size_t i=0;i<count;++i) {
            const bool grid=i<PrizeSession::backpackCount;
            const std::size_t index=grid?i:i-PrizeSession::backpackCount;
            const auto tile=grid?InventoryTileLayout::backpack(vp,index):InventoryTileLayout::quick(vp,index);
            const bool visible=!grid||open;
            const auto* item=grid?state->carried(player,index):state->slotted(player,index);
            const auto target=InventoryTileLayout::Target{grid?InventoryTileLayout::Area::Backpack:
                                                         InventoryTileLayout::Area::Quick,index};
            const bool highlight=grid?cell==index:selected==index;
            const auto selectedCell=highlight?1:hover==target?2:0;
            put(i,visible?std::optional<Stamp>{{tile,deco_==INVALID_ID?0:selectedCell}}:std::nullopt);
            put(count+i,visible&&item?std::optional<Stamp>{{tile.inset(.14f),icon(item->sku)}}:std::nullopt);
            put(count*2+i,deco_==INVALID_ID&&visible&&(highlight||hover==target)?
                std::optional<Stamp>{{tile,highlight?1:2}}:std::nullopt);
            if(!grid) put(count*3+index,Stamp{{tile.x+tile.side*.07f,tile.y+tile.side*.07f,tile.side*.24f},
                                            static_cast<int>(5+index)});
        }
        const float size=58.f*HudViewport::scale(vp.width,vp.height);
        put(records-1,open&&ghost?std::optional<Stamp>{{{mouse.x-size*.5f,mouse.y-size*.5f,size},icon(ghost->sku)}}:std::nullopt);
    }
};
}
