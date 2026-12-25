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
    static std::optional<Target> hit(const HudViewport& vp,HudViewport::Point mouse) {
        for(std::size_t i=0;i<PrizeSession::backpackCount;++i)
            if(backpack(vp,i).contains(mouse)) return Target{Area::Backpack,i};
        for(std::size_t i=0;i<PrizeSession::slotCount;++i)
            if(quick(vp,i).contains(mouse)) return Target{Area::Quick,i};
        return {};
    }
};

struct InventoryTileUv {float u,v,u1,v1;};
constexpr InventoryTileUv inventoryTileUv(int cell) {
    return {(cell*64.f+.5f)/640.f,.5f/64.f,(cell*64.f+63.5f)/640.f,63.5f/64.f};
}
class InventorySkin {
    using Rect=InventoryTileLayout::Rect;
    struct Stamp { Rect rect; int cell; bool operator==(const Stamp&) const=default; };
    static constexpr std::size_t count=PrizeSession::backpackCount+PrizeSession::slotCount;
    static constexpr std::size_t records=count*3+PrizeSession::slotCount+1;
    Caldera::Engine::Engine& engine_;
    uint32_t atlas_{};
    std::array<std::optional<Stamp>,records> drawn_{};
    void put(std::size_t slot,std::optional<Stamp> stamp) {
        if(atlas_==INVALID_ID || drawn_[slot]==stamp) return;
        const auto key="inventory.skin."+std::to_string(slot);
        drawn_[slot]=stamp;
        if(!stamp) {engine_.screenSprites().remove(key);return;}
        const auto [r,cell]=*stamp;
        const auto uv=inventoryTileUv(cell);
        engine_.screenSprites().set(key,{atlas_,HudAnchor::TopLeft,r.x,r.y,r.side,r.side,
            uv.u,uv.v,uv.u1,uv.v1});
    }
    static int icon(std::string_view sku) {return sku=="rubber-duck"?4:3;}
public:
    explicit InventorySkin(Caldera::Engine::Engine& engine):engine_(engine) {
        atlas_=engine_.addTexture("hud-inventory-atlas.png");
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
            put(i,visible?std::optional<Stamp>{{tile,0}}:std::nullopt);
            put(count+i,visible&&item?std::optional<Stamp>{{tile.inset(.14f),icon(item->sku)}}:std::nullopt);
            put(count*2+i,visible&&(highlight||hover==target)?
                std::optional<Stamp>{{tile,highlight?1:2}}:std::nullopt);
            if(!grid) put(count*3+index,Stamp{{tile.x+tile.side*.07f,tile.y+tile.side*.07f,tile.side*.24f},
                                            static_cast<int>(5+index)});
        }
        const float size=58.f*HudViewport::scale(vp.width,vp.height);
        put(records-1,open&&ghost?std::optional<Stamp>{{{mouse.x-size*.5f,mouse.y-size*.5f,size},icon(ghost->sku)}}:std::nullopt);
    }
};
}
