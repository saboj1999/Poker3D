#pragma once
#include "InventoryReference.h"
#include "SoloPrizes.h"
#include "NeutralInputRelease.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <chrono>

namespace Poker3D {
class InventoryMenu {
    using Menu=Caldera::Engine::InteractionMenu;
    using Area=InventoryTileLayout::Area;
    using Target=InventoryTileLayout::Target;
    static constexpr Menu::ActionId closeId=1;
    static constexpr auto local=SoloPrizes::localPlayer;
    struct Drag {Target source; std::optional<PrizeSession::InstanceId> id;};
    Menu menu_;
    using Clock=std::chrono::steady_clock;
    std::optional<PrizeSession::InstanceId> tooltipItem_;
    Clock::time_point hoveredSince_{};
    NeutralHud panel_,bar_;
    InventorySkin skin_;
    InventoryReference reference_,compactStats_;
    InventoryVitals stats_;
    std::optional<PokerResultUi::Context> poker_;
    bool pokerSeated_=false;
    InventoryBalances balances_;
    std::array<bool,PrizeSession::slotCount> wasSlot_{};
    std::array<bool,4> wasArrow_{};
    std::array<int,4> previousSize_{};
    std::size_t selectedCell_{};
    std::optional<Drag> drag_;
    bool wasI_=false,wasClick_=false,compactStatsVisible_=false;
    NeutralInputRelease modalRelease_;

    template<class Model>
    static std::optional<PrizeSession::InstanceId> instance(const Model& p,Target t) {
        return t.area==Area::Backpack?p.instanceId(local,t.index):p.hotbarId(local,t.index);
    }
    template<class Model>
    static const PrizeDefinition* item(const Model& p,Target t) {
        return t.area==Area::Backpack?p.carried(local,t.index):p.slotted(local,t.index);
    }

    template<class Model>
    void drop(Model& p,Drag drag,Target destination) {
        const auto source=drag.source;
        if(instance(p,source)!=drag.id) return;
        if(source==destination) {
            if(source.area==Area::Backpack) selectedCell_=source.index;
            else p.selectSlot(local,source.index);
            return;
        }
        if(!drag.id) return;
        const auto loc=[](Target t) {
            return PrizeSession::Location{t.area==Area::Backpack?PrizeSession::Region::Backpack:
                                           PrizeSession::Region::Hotbar,t.index};
        };
        if(p.move(local,loc(source),loc(destination)) && destination.area==Area::Backpack)
            selectedCell_=destination.index;
    }
public:
    struct Result {bool consumeGameplay{}; ItemAction primaryAction=ItemAction::None;};
    struct FixtureInput {bool inventory{},escape{},left{};};
    explicit InventoryMenu(Caldera::Engine::Engine& engine):panel_(engine),bar_(engine),skin_(engine),reference_(engine),compactStats_(engine,"inventory.poker-stats.") {}
    void setStats(InventoryVitals stats,InventoryBalances balances,bool hideGameBalances=false) {
        stats_=stats;balances_=balances.forPresentation(hideGameBalances);
    }
    void setPokerContext(bool seated,std::optional<PokerResultUi::Context> context){
        pokerSeated_=seated;poker_=PokerResultUi::inventoryContext(seated,std::move(context));
    }
    bool statsVisible() const {return active() && reference_.ready();}
    bool drawCompactStats(const HudViewport& vp,bool enabled) {
        compactStatsVisible_=enabled && !active() && vp.valid() && compactStats_.ready();
        if(compactStatsVisible_)compactStats_.drawCompactStats(vp,stats_,balances_);
        else compactStats_.clear();
        return compactStatsVisible_;
    }
    bool compactStatsVisible() const {return compactStatsVisible_;}
    bool active() const {return menu_.panel()!=nullptr;}
    static constexpr float closeY=266.f;
    void hide(GLFWwindow* window) {
        const HudViewport vp(window);
        compactStatsVisible_=false;compactStats_.clear();
        reference_.clear(); skin_.clear(); drag_.reset(); tooltipItem_.reset();
        bar_.draw(vp.width,vp.height,false);
        panel_.draw(vp.width,vp.height,false);
    }

    void suspendInput(GLFWwindow* window) {
        modalRelease_.suppress();
        hide(window);
    }

    template<class Model>
    Result tick(GLFWwindow* window,Model* prizes,bool allowed,Clock::time_point now=Clock::now(),
                bool allowClosedGameplay=true,std::optional<FixtureInput> fixture={}) {
        const HudViewport vp(window);
        const std::array<int,4> size{vp.width,vp.height,vp.logicalWidth,vp.logicalHeight};
        const bool resized=previousSize_!=size;
        previousSize_=size;
        const bool focused=fixture || glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        const auto key=[&](int k){
            if(fixture) return k==GLFW_KEY_I?fixture->inventory:k==GLFW_KEY_ESCAPE&&fixture->escape;
            return glfwGetKey(window,k)==GLFW_PRESS;
        };
        const bool openKey=key(GLFW_KEY_I);
        const bool click=fixture?fixture->left:glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        bool held=openKey||click;
        constexpr std::array<int,4> arrows{GLFW_KEY_LEFT,GLFW_KEY_RIGHT,GLFW_KEY_UP,GLFW_KEY_DOWN};
        for(int k:arrows)held|=key(k);
        for(std::size_t i=0;i<PrizeSession::slotCount;++i)held|=key(GLFW_KEY_1+static_cast<int>(i));
        const bool ready=modalRelease_.ready(focused,held);
        const bool eligible=prizes&&allowed&&focused&&ready;
        const bool toggle=focused&&ready&&openKey&&!wasI_;
        wasI_=openKey;
        const bool pressed=click&&!wasClick_,released=!click&&wasClick_;
        wasClick_=click;
        Menu::Input input{false,false,false,key(GLFW_KEY_ESCAPE),click,{}};
        HudViewport::Point mouse{};
        const bool wasOpen=active();
        if(wasOpen&&eligible&&vp.hasPointer()) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            mouse=vp.toFramebuffer(x,y);
            const bool closeHit=reference_.ready()
                ? InventoryTileLayout::overlay(vp,{505,22,84,36}).contains(mouse)
                : HudStyleLayout::box("Close",HudAnchor::Center,0.f,closeY,vp.width,vp.height).contains(mouse.x,mouse.y);
            if(!resized && closeHit) input.hovered=closeId;
        }
        if(resized||!eligible||toggle||input.back) drag_.reset();
        const auto cursor=[&](std::optional<Menu::Cursor> mode) {
            if(mode) glfwSetInputMode(window,GLFW_CURSOR,*mode==Menu::Cursor::Captured?GLFW_CURSOR_DISABLED:
                                      *mode==Menu::Cursor::Hidden?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
        };
        auto update=wasOpen&&(!eligible||toggle)?menu_.close(input):menu_.update(input);
        cursor(update.cursor);
        if(!wasOpen && !update.consumeGameplay && eligible && toggle) {
            const auto mode=glfwGetInputMode(window,GLFW_CURSOR);
            if(const auto opened=menu_.open({"Inventory","",{{closeId,"Close"}}},
                        mode==GLFW_CURSOR_DISABLED?Menu::Cursor::Captured:
                        mode==GLFW_CURSOR_HIDDEN?Menu::Cursor::Hidden:Menu::Cursor::Normal,input)) {
                update=*opened;
                cursor(update.cursor);
            }
        }
        if(update.activated==closeId) {update=menu_.close(input);cursor(update.cursor);}
        const auto hover=wasOpen&&active()&&eligible&&vp.hasPointer()?
            InventoryTileLayout::hit(vp,mouse,reference_.ready()):std::nullopt;
        if(active()&&eligible&&!resized&&wasOpen) {
            auto& state=prizes->itemAuthority();
            if(pressed&&hover) drag_=Drag{*hover,instance(state,*hover)};
            if(released) {
                if(hover&&drag_) drop(state,*drag_,*hover);
                drag_.reset();
            }
        } else drag_.reset();

        constexpr std::array<int,4> offsets{-1,1,-5,5};
        for(std::size_t i=0;i<arrows.size();++i) {
            const bool held=key(arrows[i]);
            if(eligible&&active()&&held&&!wasArrow_[i])
                selectedCell_=static_cast<std::size_t>(std::clamp(static_cast<int>(selectedCell_)+offsets[i],0,
                    static_cast<int>(PrizeSession::backpackCount-1)));
            wasArrow_[i]=held;
        }
        for(std::size_t i=0;i<PrizeSession::slotCount;++i) {
            const bool held=key(GLFW_KEY_1+static_cast<int>(i));
            if(eligible&&held&&!wasSlot_[i]) {
                if(active()) prizes->assign(i,selectedCell_);
                else if(allowClosedGameplay&&!update.consumeGameplay) prizes->selectSlot(i);
            }
            wasSlot_[i]=held;
        }

        const auto hoveredItem=hover&&!click&&!resized&&!toggle&&!input.back
            ? instance(prizes->inventory(),*hover):std::nullopt;
        if(hoveredItem!=tooltipItem_) {
            tooltipItem_=hoveredItem;
            hoveredSince_=now;
        }
        const bool tooltipReady=hoveredItem && now-hoveredSince_>=std::chrono::seconds(1);

        using Tone=NeutralHud::Tone;
        const PrizeDefinition* ghost=nullptr;
        const bool referenceVisible=eligible && statsVisible();
        if(referenceVisible) {
            const auto& state=prizes->inventory();
            if(drag_ && drag_->id && drag_->id==instance(state,drag_->source)) ghost=item(state,drag_->source);
            reference_.draw(vp,state,local,selectedCell_,hover,tooltipReady?item(state,*hover):nullptr,
                            ghost,mouse,stats_,balances_,poker_?&*poker_:nullptr);
            skin_.clear();
            bar_.draw(vp.width,vp.height,false);
            panel_.draw(vp.width,vp.height,false);
        } else if(prizes && reference_.ready() && !active()) {
            if(!PokerResultUi::explorationHotbar(pokerSeated_)) reference_.clear();
            else reference_.drawHotbar(vp,prizes->inventory(),local);
            skin_.clear();
            bar_.draw(vp.width,vp.height,false);
            panel_.draw(vp.width,vp.height,false);
        } else {
        reference_.clear();
        if(prizes) {
            bar_.set("inventory.help",prizes->inventory().held(local)?"I: Inventory   G: Throw":"I: Inventory",
                     HudAnchor::Center,0.f,478.f,Tone::Muted);
            if(active()) {
                panel_.set("inventory.title","Backpack",HudAnchor::Center,0.f,-327.f,Tone::Emphasis);
                panel_.set("inventory.help","Drag: Move / Swap   1-5: Swap selected cell",HudAnchor::Center,0.f,-270.f,Tone::Muted);
                panel_.set("inventory.close","Close",HudAnchor::Center,0.f,closeY,Tone::Emphasis);
                const auto& state=prizes->inventory();
                if(drag_&&drag_->id && drag_->id==instance(state,drag_->source)) ghost=item(state,drag_->source);
                if(const auto* tip=tooltipReady&&!ghost?item(state,*hover):nullptr) {
                    const float scale=HudViewport::scale(vp.width,vp.height);
                    const auto b=HudStyleLayout::box(tip->name,HudAnchor::TopLeft,0.f,0.f,vp.width,vp.height);
                    const float right=mouse.x+14.f*scale,below=mouse.y+18.f*scale;
                    const float px=right+b.w<=vp.width?right:std::max(0.f,mouse.x-14.f*scale-b.w);
                    const float py=below+b.h<=vp.height?below:std::max(0.f,mouse.y-14.f*scale-b.h);
                    panel_.set("inventory.tip",std::string(tip->name),HudAnchor::TopLeft,px/b.scale,py/b.scale,Tone::Emphasis);
                } else panel_.remove("inventory.tip");
            }
        }
        if(pokerSeated_ && !active())skin_.clear();
        else skin_.draw(vp,prizes?&prizes->inventory():nullptr,local,eligible&&active(),selectedCell_,hover,ghost,mouse);
        bar_.draw(vp.width,vp.height,prizes!=nullptr && PokerResultUi::explorationHotbar(pokerSeated_));
        panel_.draw(vp.width,vp.height,eligible&&active());
        }
        return {update.consumeGameplay,eligible&&allowClosedGameplay&&!update.consumeGameplay&&pressed
                ? prizes->inventory().heldAction(local):ItemAction::None};
    }
};
}
