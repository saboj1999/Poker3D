#pragma once
#include <functional>
#include "InteractionBounds.h"
#include "StationV010.h"
#include "RoomProps.h"
#include "SoloPrizes.h"
#include "PrizeBoothProducts.h"
#include "ChipLookTextures.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>

namespace Poker3D {
class PrizeBoothMenu {
    using Menu=Caldera::Engine::InteractionMenu;
    enum : Menu::ActionId {Buy=1,Close=2,Tile=10};
    static constexpr unsigned tilesPerPage=6;
    static_assert(tilesPerPage+2<=Menu::maxActions,"Prize booth tile/actions exceed Caldera menu capacity");
    enum Extra : int { Previous=-1, None=0, Next=1, FirstSize=2, LastSize=4, FirstColor=5, LastColor=9 };
    Menu menu_;
    using Rect=StationV010::Rect;
    using Tone=StationV010::Tone;
    using Cell=StationV010::Cell;
    using Align=StationV010::Align;
    StationV010::Skin skin_;
    ChipLookTextures chipArt_;
    static Rect tile(std::size_t i) {return {-394.f+268.f*float(i%3),-221.f+187.f*float(i/3),252.f,175.f};}
    static Rect variant(std::size_t i,unsigned v) {
        const auto r=tile(i);return {r.x+12.f+78.f*float(v),r.y+135.f,72.f,30.f};
    }
    // The current final regular page has one free row. Put color buttons in
    // that row rather than compressing five labels inside the selected tile.
    // If future additional cards fill it, use the compact two-row fallback.
    static constexpr bool cushionPanelRow=PrizeBoothProducts::cushionCard/tilesPerPage==
        (PrizeBoothProducts::cards.size()-1)/tilesPerPage &&
        PrizeBoothProducts::cards.size()%tilesPerPage>0 && PrizeBoothProducts::cards.size()%tilesPerPage<=3;
    static Rect colorVariant(std::size_t i,unsigned v) {
        if constexpr(cushionPanelRow)return {-384.f+156.f*float(v),24.f,148.f,46.f};
        const auto r=tile(i);return v<3?Rect{r.x+12.f+78.f*float(v),r.y+109.f,72.f,27.f}:Rect{r.x+12.f+116.f*float(v-3),r.y+139.f,111.f,27.f};
    }
    static constexpr Rect buy() {return {-394.f,165.f,564.f,47.f};}
    static constexpr Rect close() {return {184.f,165.f,210.f,47.f};}
    static constexpr Rect previous() {return {-394.f,227.f,142.f,37.f};}
    static constexpr Rect nextPage() {return {252.f,227.f,142.f,37.f};}
    std::uint64_t sequence_=0;
    std::size_t selected_=0;
    unsigned ballSize_=0,cushionColor_=0;
    bool wasNext_=false,wasPrev_=false;
    bool wasPointer_=false,extraFence_=false;
    int extraCapture_=None;
    std::array<bool,5> sizeHeld_{};
    std::array<int,4> previousSize_{};
    std::string status_;
    static const char* receiptText(PrizeResult result) {
        if(result==PrizeResult::Applied) return "Added to inventory";
        if(result==PrizeResult::Dropped) return "Dropped by the booth";
        if(result==PrizeResult::InsufficientTickets) return "Not enough tickets";
        if(result==PrizeResult::InventoryFull) return "No room to drop item";
        return "Purchase unavailable";
    }
    template<class Model> static bool pending(const Model& p) {
        if constexpr(requires{p.purchasePending();}) return p.purchasePending();
        return false;
    }
    template<class Model> static bool hasSpace(const Model& p) {
        const auto& inv=p.inventory();
        for(std::size_t i=0;i<PrizeSession::slotCount;++i)
            if(!inv.slotted(SoloPrizes::localPlayer,i)) return true;
        for(std::size_t i=0;i<PrizeSession::backpackCount;++i)
            if(!inv.carried(SoloPrizes::localPlayer,i)) return true;
        return false;
    }
    template<class Model> const PrizeDefinition& item(const Model& p,std::size_t i) const {
        return p.inventory().catalog()[static_cast<unsigned>(PrizeBoothProducts::selectedKind(i,PrizeBoothProducts::cushionGrouped(i)?cushionColor_:ballSize_).value())];
    }
public:
    explicit PrizeBoothMenu(Caldera::Engine::Engine& e):skin_(e,"prize.controls."),chipArt_(e) {}
    bool active() const {return menu_.panel()!=nullptr;}
    std::size_t page() const {return selected_/tilesPerPage;}
    static constexpr std::size_t pageCount=(PrizeBoothProducts::cards.size()+tilesPerPage-1)/tilesPerPage;
    static constexpr InteractionBounds bounds() {
        const auto& prop=roomProps[2];
        return {prop.center(),prop.halfSize+boothAimPadding};
    }
    static bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
        return bounds().aimedWithin(eye,forward,actor,2.25f,4.5f);
    }
    template<class Model>
    bool tick(GLFWwindow* window,Model* prizes,bool eligible,bool aimed,bool openPressed,const Menu::Input* testInput=nullptr,std::optional<HudViewport::Point> testPointer={},
              const std::function<bool(PrizeSession::WorldTransfer)>& drop={}) {
        const HudViewport vp(window);
        const std::array<int,4> size{vp.width,vp.height,vp.logicalWidth,vp.logicalHeight};
        const bool resized=previousSize_!=size;previousSize_=size;
        const bool focused=testInput || glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        const auto key=[&](int k){return glfwGetKey(window,k)==GLFW_PRESS;};
        Menu::Input input{key(GLFW_KEY_UP),key(GLFW_KEY_DOWN),key(GLFW_KEY_ENTER),key(GLFW_KEY_ESCAPE),
            glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,{}};
        if(testInput) input=*testInput;
        const bool next=!testInput&&key(GLFW_KEY_RIGHT),prev=!testInput&&key(GLFW_KEY_LEFT);
        const bool down=input.pointerDown;
        const std::array<bool,5> sizeKeys{!testInput&&key(GLFW_KEY_1),!testInput&&key(GLFW_KEY_2),!testInput&&key(GLFW_KEY_3),!testInput&&key(GLFW_KEY_4),!testInput&&key(GLFW_KEY_5)};
        const bool sizeKeyHeld=std::any_of(sizeKeys.begin(),sizeKeys.end(),[](bool held){return held;});
        const auto hitSize=[&](int hit){return hit>=FirstSize&&hit<=LastSize;};
        const auto hitColor=[&](int hit){return hit>=FirstColor&&hit<=LastColor;};
        std::optional<HudViewport::Point> pointer;
        if(active()&&vp.hasPointer()&&!resized) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            pointer=testInput&&testPointer?*testPointer:vp.toFramebuffer(x,y);
        }
        constexpr bool hasChipLooks=requires(Model& p,ChipLook look) {p.chipLooks();p.buyChipLook(look);p.equipChipLook(look);};
        constexpr std::size_t lookBase=pageCount*tilesPerPage;
        constexpr std::size_t totalPages=pageCount+(hasChipLooks?1:0);
        constexpr std::size_t endIndex=hasChipLooks?lookBase+ChipLooks::values.size():PrizeBoothProducts::cards.size();
        const auto entryExists=[&](std::size_t index) {
            return index<PrizeBoothProducts::cards.size() || (hasChipLooks && index>=lookBase && index<endIndex);
        };
        const auto ballPage=[&] {return selected_/tilesPerPage==PrizeBoothProducts::ballCard/tilesPerPage;};
        const auto canChooseSize=[&] {return prizes && ballPage() && !pending(*prizes);};
        // The color chooser belongs to the selected grouped card, not its page
        // or the hovered/focused tile. A neighboring product must retain its
        // own purchase target and have no invisible color hit regions.
        const auto cushionSelected=[&] {return PrizeBoothProducts::cushionGrouped(selected_);};
        const auto canChooseColor=[&] {return prizes && cushionSelected() && !pending(*prizes);};
        const auto chipPage=[&] {return hasChipLooks && selected_>=lookBase;};
        const auto lookFor=[](std::size_t index) {return static_cast<ChipLook>(index-lookBase);};
        const auto canPage=[&](int direction) {
            return direction<0?selected_/tilesPerPage>0:direction>0&&selected_/tilesPerPage+1<totalPages;
        };
        // Six tiles, Buy and Close stay in the SDK. Page arrows and size
        // controls use a single presentation-only capture. A disabled hit
        // still fences Enter and pointer until release; no fall-through.
        int extraHover=None;
        if(pointer) {
            if(StationV010::fit(vp,previous()).contains(*pointer)) extraHover=Previous;
            if(StationV010::fit(vp,nextPage()).contains(*pointer)) extraHover=Next;
            if(ballPage()) for(unsigned v=0;v<PrizeBoothProducts::ballVariants.size();++v)
                if(StationV010::fit(vp,variant(PrizeBoothProducts::ballCard%tilesPerPage,v)).contains(*pointer))
                    extraHover=FirstSize+static_cast<int>(v);
            if(cushionSelected()) for(unsigned v=0;v<PrizeBoothProducts::cushionVariants.size();++v)
                if(StationV010::fit(vp,colorVariant(PrizeBoothProducts::cushionCard%tilesPerPage,v)).contains(*pointer))
                    extraHover=FirstColor+static_cast<int>(v);
        }
        const auto extraEnabled=[&](int hit) {return hitSize(hit)?canChooseSize():hitColor(hit)?canChooseColor():canPage(hit);};
        const auto chooseSize=[&](unsigned sizeIndex) {
            selected_=PrizeBoothProducts::ballCard;
            ballSize_=sizeIndex;
            status_.clear();
        };
        const auto chooseColor=[&](unsigned colorIndex) {
            if(!canChooseColor() || colorIndex>=PrizeBoothProducts::cushionVariants.size())return;
            cushionColor_=colorIndex;status_.clear();
        };
        const bool cancel=resized||!eligible||!focused||!active()||!prizes||input.back;
        if(cancel) {
            extraCapture_=None;
            if(active()&&(down||wasPointer_||sizeKeyHeld)) extraFence_=true;
        }
        if(!cancel&&!extraFence_&&down&&!wasPointer_&&extraHover) {
            extraFence_=true;
            extraCapture_=extraEnabled(extraHover)?extraHover:None;
        }
        // Cancel a size capture as soon as a remote purchase becomes pending,
        // even if its receipt arrives before the pointer is released.
        if(extraCapture_&&!extraEnabled(extraCapture_))extraCapture_=None;
        if(!cancel&&extraCapture_&&!down&&wasPointer_) {
            if(extraHover==extraCapture_) {
                if(hitSize(extraCapture_))chooseSize(static_cast<unsigned>(extraCapture_-FirstSize));
                else if(hitColor(extraCapture_))chooseColor(static_cast<unsigned>(extraCapture_-FirstColor));
                else {selected_=(selected_/tilesPerPage+extraCapture_)*tilesPerPage;status_.clear();}
            }
            extraCapture_=None;
        }
        if(!cancel&&!extraFence_&&!down&&!wasPointer_&&PrizeBoothProducts::grouped(selected_))
            for(unsigned v=0;v<PrizeBoothProducts::variantCount(selected_);++v) if(sizeKeys[v]&&!sizeHeld_[v]) {
                extraFence_=true;
                if(PrizeBoothProducts::ballGrouped(selected_)&&canChooseSize())chooseSize(v);
                else if(PrizeBoothProducts::cushionGrouped(selected_)&&canChooseColor())chooseColor(v);
                break;
            }
        sizeHeld_=sizeKeys;
        const bool drainingExtra=extraFence_;
        const bool fenced=drainingExtra||resized;
        if(extraFence_&&!input.held()&&!next&&!prev&&!sizeKeyHeld) extraFence_=false;
        wasPointer_=down;
        if(active()&&prizes&&eligible&&focused&&!fenced&&!input.pointerDown&&((next&&!wasNext_)||(prev&&!wasPrev_))) {
            do {selected_=(selected_+(next?1:endIndex-1))%endIndex;} while(!entryExists(selected_));
            status_.clear();
        }
        wasNext_=next;wasPrev_=prev;
        const auto page=selected_/tilesPerPage;
        const auto enabled=[&] {
            if(!prizes || pending(*prizes)) return false;
            if constexpr(hasChipLooks) if(chipPage()) {
                const auto look=lookFor(selected_);
                if(!ChipLooks::availableAtMainBooth(look) || !chipArt_.ready(look) || prizes->chipLooks().active==look) return false;
                return prizes->chipLooks().has(look) ||
                    (ChipLooks::approvedCost(look) && prizes->tickets()>=*ChipLooks::approvedCost(look));
            }
            return prizes->tickets()>=item(*prizes,selected_).ticketCost;
        };
        if(active()) {
            if(fenced) for(const auto& action:menu_.panel()->actions) menu_.setEnabled(action.id,false);
            else {
                // Restore the tile focus before enabling action buttons after an
                // arrow fence; otherwise keyboard browsing starts from Redeem.
                for(std::size_t i=0;i<tilesPerPage;++i) menu_.setEnabled(Tile+static_cast<Menu::ActionId>(i),entryExists(page*tilesPerPage+i));
                menu_.setEnabled(Buy,enabled());
                menu_.setEnabled(Close,true);
            }
        }
        if(extraHover)input.hovered.reset();
        else if(pointer) {
            for(std::size_t i=0;i<tilesPerPage;++i)
                if(entryExists(page*tilesPerPage+i)&&StationV010::fit(vp,tile(i)).contains(*pointer))
                    input.hovered=Tile+static_cast<Menu::ActionId>(i);
            if(StationV010::fit(vp,buy()).contains(*pointer)) input.hovered=Buy;
            if(StationV010::fit(vp,close()).contains(*pointer)) input.hovered=Close;
        }
        const auto cursor=[&](std::optional<Menu::Cursor> mode) {
            if(mode) glfwSetInputMode(window,GLFW_CURSOR,*mode==Menu::Cursor::Captured?GLFW_CURSOR_DISABLED:
                                     *mode==Menu::Cursor::Hidden?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
        };
        skin_.track(input,menu_.panel(),fenced||!eligible||!focused);
        auto result=active()&&(!eligible||!prizes||!focused)?menu_.close(input):menu_.update(input);
        cursor(result.cursor);
        if(!active()&&!result.consumeGameplay&&prizes&&eligible&&aimed&&focused&&openPressed) {
            selected_=0;ballSize_=0;cushionColor_=0;status_.clear();
            Menu::Panel panel{"Prize Booth","",{}};
            for(Menu::ActionId i=0;i<tilesPerPage;++i) panel.actions.push_back({Tile+i,"Select item"});
            panel.actions.push_back({Buy,"Buy",enabled()});panel.actions.push_back({Close,"Close"});
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            if(const auto opened=menu_.open(std::move(panel),mode==GLFW_CURSOR_DISABLED?Menu::Cursor::Captured:
                        mode==GLFW_CURSOR_HIDDEN?Menu::Cursor::Hidden:Menu::Cursor::Normal,input)) {
                result=*opened;cursor(result.cursor);
            }
        }
        if(result.activated==Close) {result=menu_.close(input);cursor(result.cursor);}
        if(active()&&prizes) {
            if(result.activated&&*result.activated>=Tile&&*result.activated<Tile+tilesPerPage) {
                const auto index=page*tilesPerPage+*result.activated-Tile;
                if(entryExists(index)) {selected_=index;status_.clear();}
            }
            if(result.activated==Buy&&!fenced&&enabled()) {
                bool chipAction=false;
                if constexpr(hasChipLooks) if(chipPage()) {
                    chipAction=true;
                    const auto look=lookFor(selected_);
                    const bool owned=prizes->chipLooks().has(look);
                    status_=(owned?prizes->equipChipLook(look):prizes->buyChipLook(look))?
                        (owned?"Equip requested":"Unlock requested. Select again to equip."):"Chip look unavailable";
                }
                if(!chipAction) {
                const PrizeRequest request{++sequence_,item(*prizes,selected_).sku};
                const auto bought=[&] {
                    if constexpr(requires {prizes->buy(request,eligible,drop);})
                        if(drop) return prizes->buy(request,eligible,drop);
                    return prizes->buy(request,eligible);
                }();
                status_=pending(*prizes)?"Waiting for host":receiptText(bought);
                }
            }
            if constexpr(requires{prizes->takePurchaseResult();})
                if(const auto receipt=prizes->takePurchaseResult()) status_=receiptText(*receipt);
        }
        skin_.begin(vp);
        if(active()&&prizes) {
            skin_.box({-417.f,-302.f,842.f,615.f},Cell::Shadow);
            skin_.box({-420.f,-305.f,840.f,610.f},Cell::Panel);
            skin_.label({-390.f,-288.f,550.f,38.f},chipPage()?"Prize booth: Chip looks":"Prize booth",Tone::Ivory,1.95f);
            skin_.label({174.f,-288.f,216.f,38.f},"Tickets "+std::to_string(prizes->tickets()),Tone::Gold,1.42f,Align::Right);
            skin_.solid({-394.f,-236.f,788.f,1.5f},Cell::Line);
            for(std::size_t i=0;i<tilesPerPage;++i) {
                const auto index=(selected_/tilesPerPage)*tilesPerPage+i;
                if(!entryExists(index)) break;
                const auto r=tile(i);
                const auto id=Tile+static_cast<Menu::ActionId>(i);
                const bool chosen=index==selected_;
                const bool hot=menu_.focus()==id||input.hovered==id;
                skin_.box(r,chosen?Cell::Selection:hot?Cell::Hover:Cell::Card);
                const bool cushionTile=PrizeBoothProducts::cushionGrouped(index);
                const bool compactCushion=cushionTile&&!cushionPanelRow;
                const float d=compactCushion?(chosen?60.f:54.f):(chosen?86.f:78.f);
                const Rect iconRect{r.x+(r.w-d)*.5f,compactCushion?r.y+5.f+(60.f-d)*.5f:r.y+9.f+(86.f-d)*.5f,d,d};
                // A chip tile's check means actually equipped, not just browsed.
                // This keeps the disabled Reserve preview from looking claimed.
                bool marked=chosen&&!cushionTile;
                if constexpr(hasChipLooks) if(chipPage())
                    marked=prizes->chipLooks().active==lookFor(index) &&
                        ChipLooks::availableAtMainBooth(lookFor(index));
                if(marked) skin_.mark({r.x+r.w-25.f,r.y+12.f,13.f,13.f});
                if constexpr(hasChipLooks) if(chipPage()) {
                    const auto look=lookFor(index);
                    const bool available=chipArt_.ready(look);
                    skin_.texture(iconRect,chipArt_.get(look,0)[0]);
                    const auto label=ChipLooks::labels[static_cast<unsigned>(look)];
                    const std::string state=!ChipLooks::availableAtMainBooth(look) ?
                        (prizes->chipLooks().has(look)?"Owned / Reserve only":"Reserve only") :
                        !available?"Art unavailable":prizes->chipLooks().active==look?
                        (look==ChipLooks::houseDefault?"House / Equipped":"Equipped"):
                        prizes->chipLooks().has(look)?(look==ChipLooks::houseDefault?"House / Free":"Free to equip"):"10 Tickets";
                    skin_.label({r.x+9.f,r.y+99.f,r.w-18.f,35.f},label,Tone::Ivory,1.12f,Align::Center);
                    skin_.label({r.x+9.f,r.y+135.f,r.w-18.f,28.f},state,Tone::Gold,.9f,Align::Center);
                    continue;
                }
                const auto& entry=item(*prizes,index);
                skin_.icon(iconRect,entry.sku);
                if(PrizeBoothProducts::ballGrouped(index)) {
                    skin_.label({r.x+9.f,r.y+99.f,r.w-18.f,35.f},"Bouncy Ball",Tone::Ivory,1.12f,Align::Center);
                    for(unsigned v=0;v<3;++v) {
                        const auto slot=FirstSize+static_cast<int>(v);
                        const auto b=variant(i,v);
                        const bool marked=v==ballSize_;
                        skin_.button(b,std::string(PrizeBoothProducts::sizeLabels[v])+" "+std::to_string(PrizeBoothProducts::cost(v)),
                            canChooseSize(),extraHover==slot||extraCapture_==slot,marked);
                    }
                } else if(PrizeBoothProducts::cushionGrouped(index)) {
                    skin_.label(cushionPanelRow?Rect{r.x+9.f,r.y+99.f,r.w-18.f,32.f}:Rect{r.x+9.f,r.y+64.f,r.w-18.f,22.f},"Whoopee Cushion",Tone::Ivory,1.12f,Align::Center);
                    const auto caption=std::string(PrizeBoothProducts::colorNames[cushionColor_])+" / "+std::to_string(entry.ticketCost)+" tickets";
                    skin_.label(cushionPanelRow?Rect{r.x+9.f,r.y+135.f,r.w-18.f,28.f}:Rect{r.x+9.f,r.y+86.f,r.w-18.f,19.f},caption,Tone::Gold,cushionPanelRow?.95f:.79f,Align::Center);
                    if constexpr(!cushionPanelRow) if(chosen) for(unsigned v=0;v<PrizeBoothProducts::cushionVariants.size();++v){
                        const auto slot=FirstColor+static_cast<int>(v);const auto b=colorVariant(i,v);const bool marked=v==cushionColor_,enabled=canChooseColor();
                        skin_.box(b,!enabled?Cell::Disabled:marked?Cell::Gold:(extraHover==slot||extraCapture_==slot)?Cell::Hover:Cell::Button);
                        skin_.label({b.x+2.f,b.y,b.w-4.f,b.h},PrizeBoothProducts::colorNames[v],!enabled?Tone::Muted:marked?Tone::Dark:Tone::Ivory,.88f,Align::Center);
                    }
                } else {
                    skin_.label({r.x+9.f,r.y+99.f,r.w-18.f,35.f},entry.name,Tone::Ivory,chosen?1.12f:1.05f,Align::Center);
                    skin_.label({r.x+9.f,r.y+135.f,r.w-18.f,28.f},std::to_string(entry.ticketCost)+" tickets",
                        chosen?Tone::Gold:Tone::Muted,.9f,Align::Center);
                }
            }
            if constexpr(cushionPanelRow) if(cushionSelected()){
                skin_.box({-394.f,-27.f,788.f,133.f},Cell::Card);
                skin_.label({-375.f,-18.f,750.f,31.f},"Choose cushion color",Tone::Ivory,1.18f,Align::Center);
                for(unsigned v=0;v<PrizeBoothProducts::cushionVariants.size();++v){
                    const auto slot=FirstColor+static_cast<int>(v);const auto b=colorVariant(PrizeBoothProducts::cushionCard%tilesPerPage,v);
                    skin_.button(b,PrizeBoothProducts::colorNames[v],canChooseColor(),extraHover==slot||extraCapture_==slot,v==cushionColor_&&PrizeBoothProducts::cushionGrouped(selected_));
                }
                skin_.label({-374.f,77.f,748.f,22.f},"All colors: 3 tickets  |  Keys 1-5 select",Tone::Muted,.93f,Align::Center);
            }
            skin_.solid({-394.f,152.f,788.f,1.5f},Cell::Line);
            const bool waiting=pending(*prizes);
            std::string actionLabel,reason;
            if constexpr(hasChipLooks) if(chipPage()) {
                const auto look=lookFor(selected_);
                const auto title=std::string(ChipLooks::labels[static_cast<unsigned>(look)]);
                if(!ChipLooks::availableAtMainBooth(look)) {
                    actionLabel="Reserve only - unavailable";
                    reason="Upstairs play not enabled yet. No tickets charged.";
                } else {
                    actionLabel=prizes->chipLooks().active==look?"Equipped: "+title:
                        prizes->chipLooks().has(look)?"Equip "+title:"Unlock "+title+" - 10 Tickets";
                    reason=!chipArt_.ready(look)?"Chip art is not installed":!status_.empty()?status_:
                        !prizes->chipLooks().has(look)&&prizes->tickets()<10?"Not enough tickets":"Visible at your poker and roulette tables";
                }
            }
            if(actionLabel.empty()) {
                const auto& selection=item(*prizes,selected_);
                actionLabel="Redeem "+(PrizeBoothProducts::cushionGrouped(selected_)?std::string(PrizeBoothProducts::colorNames[cushionColor_])+" Cushion":std::string(selection.name))+" - "+std::to_string(selection.ticketCost)+" tickets";
                reason=waiting?"Waiting for host":!status_.empty()?status_:
                    prizes->tickets()<selection.ticketCost?"Not enough tickets":
                    !hasSpace(*prizes)?"Inventory full: prize drops by the booth":"Adds to inventory";
            }
            const auto focusedAction=[&](Menu::ActionId id){return menu_.focus()==id||input.hovered==id||skin_.pressed(id);};
            skin_.button(buy(),waiting?"Waiting for host":actionLabel,enabled(),focusedAction(Buy),true);
            skin_.button(close(),"Close",true,focusedAction(Close));
            skin_.button(previous(),"Previous",canPage(-1),extraHover==Previous||extraCapture_==Previous);
            skin_.button(nextPage(),"Next",canPage(1),extraHover==Next||extraCapture_==Next);
            skin_.arrow({-386.f,238.f,13.f,13.f},false);
            skin_.arrow({365.f,238.f,13.f,13.f},true);
            skin_.label({-180.f,226.f,360.f,21.f},"Page "+std::to_string(selected_/tilesPerPage+1)+" of "+
                std::to_string(totalPages),Tone::Muted,.93f,Align::Center);
            skin_.label({-244.f,249.f,488.f,29.f},PrizeBoothProducts::ballGrouped(selected_)?"1 / 2 / 3  Ball size    Enter activate":PrizeBoothProducts::cushionGrouped(selected_)?"1-5  Cushion color    Enter activate":"Arrows browse / select    Enter activate",Tone::Muted,.78f,Align::Center);
            skin_.label({-392.f,275.f,780.f,20.f},reason,Tone::Muted,.82f);
        }
        skin_.end();
        return result.consumeGameplay||drainingExtra;
    }
};
}
