#pragma once
#include "InteractionBounds.h"
#include "StationV010.h"
#include "RoomProps.h"
#include "SoloPrizes.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>

namespace Poker3D {
class PrizeBoothMenu {
    using Menu=Caldera::Engine::InteractionMenu;
    enum : Menu::ActionId {Buy=1,Close=2,Tile=10};
    Menu menu_;
    using Rect=StationV010::Rect;
    using Tone=StationV010::Tone;
    using Cell=StationV010::Cell;
    using Align=StationV010::Align;
    StationV010::Skin skin_;
    static Rect tile(std::size_t i) {return {-394.f+268.f*float(i%3),-221.f+187.f*float(i/3),252.f,175.f};}
    static constexpr Rect buy() {return {-394.f,165.f,564.f,47.f};}
    static constexpr Rect close() {return {184.f,165.f,210.f,47.f};}
    static constexpr Rect previous() {return {-394.f,227.f,142.f,37.f};}
    static constexpr Rect nextPage() {return {252.f,227.f,142.f,37.f};}
    std::uint64_t sequence_=0;
    std::size_t selected_=0;
    bool wasNext_=false,wasPrev_=false;
    bool wasPointer_=false,pageFence_=false;
    int pageCapture_=0;
    std::array<int,4> previousSize_{};
    std::string status_;
    static const char* receiptText(PrizeResult result) {
        if(result==PrizeResult::Applied) return "Added to inventory";
        if(result==PrizeResult::InsufficientTickets) return "Not enough tickets";
        if(result==PrizeResult::InventoryFull) return "Inventory full";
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
        return p.inventory().catalog()[static_cast<unsigned>(PrizeCatalog::sales[i])];
    }
public:
    explicit PrizeBoothMenu(Caldera::Engine::Engine& e):skin_(e,"prize.controls.") {}
    bool active() const {return menu_.panel()!=nullptr;}
    std::size_t page() const {return selected_/6;}
    static constexpr std::size_t pageCount=(PrizeCatalog::sales.size()+5)/6;
    static constexpr InteractionBounds bounds() {
        const auto& prop=roomProps[2];
        return {prop.center(),prop.halfSize+boothAimPadding};
    }
    static bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
        return bounds().aimedWithin(eye,forward,actor,2.25f,4.5f);
    }
    template<class Model>
    bool tick(GLFWwindow* window,Model* prizes,bool eligible,bool aimed,bool openPressed,const Menu::Input* testInput=nullptr,std::optional<HudViewport::Point> testPointer={}) {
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
        int arrowHover=0;
        if(active()&&vp.hasPointer()&&!resized) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            const auto mouse=testInput&&testPointer?*testPointer:vp.toFramebuffer(x,y);
            if(StationV010::fit(vp,previous()).contains(mouse)) arrowHover=-1;
            if(StationV010::fit(vp,nextPage()).contains(mouse)) arrowHover=1;
        }
        const auto canPage=[&](int direction) {
            return direction<0?selected_/6>0:direction>0&&selected_/6+1<pageCount;
        };
        // Presentation-only arrows leave the SDK's six tiles + Buy/Close intact.
        // Fence every arrow press (including disabled arrows), through release of
        // all controls. Disable SDK actions to cancel any pre-existing capture.
        const bool cancel=resized||!eligible||!focused||!active()||!prizes;
        if(cancel) {pageCapture_=0;if(down||wasPointer_) pageFence_=true;}
        if(!cancel&&!pageFence_&&down&&!wasPointer_&&arrowHover) {
            pageFence_=true;
            pageCapture_=canPage(arrowHover)?arrowHover:0;
        }
        if(!cancel&&pageCapture_&&!down&&wasPointer_) {
            if(arrowHover==pageCapture_&&canPage(pageCapture_)) {
                selected_=(selected_/6+pageCapture_)*6;
                status_.clear();
            }
            pageCapture_=0;
        }
        const bool fenced=pageFence_||resized;
        if(pageFence_&&!down&&!input.held()&&!next&&!prev) pageFence_=false;
        wasPointer_=down;
        if(active()&&prizes&&eligible&&focused&&!fenced&&!input.pointerDown&&((next&&!wasNext_)||(prev&&!wasPrev_))) {
            selected_=(selected_+(next?1:PrizeCatalog::sales.size()-1))%PrizeCatalog::sales.size();
            status_.clear();
        }
        wasNext_=next;wasPrev_=prev;
        const auto page=selected_/6;
        const auto enabled=[&] {
            return prizes&&!pending(*prizes)&&hasSpace(*prizes)&&prizes->tickets()>=item(*prizes,selected_).ticketCost;
        };
        if(active()) {
            if(fenced) for(const auto& action:menu_.panel()->actions) menu_.setEnabled(action.id,false);
            else {
                // Restore the tile focus before enabling action buttons after an
                // arrow fence; otherwise keyboard browsing starts from Redeem.
                for(std::size_t i=0;i<6;++i) menu_.setEnabled(Tile+static_cast<Menu::ActionId>(i),page*6+i<PrizeCatalog::sales.size());
                menu_.setEnabled(Buy,enabled());
                menu_.setEnabled(Close,true);
            }
        }
        if(active()&&vp.hasPointer()&&!resized) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            const auto mouse=testInput&&testPointer?*testPointer:vp.toFramebuffer(x,y);
            for(std::size_t i=0;i<6;++i)
                if(page*6+i<PrizeCatalog::sales.size()&&StationV010::fit(vp,tile(i)).contains(mouse))
                    input.hovered=Tile+static_cast<Menu::ActionId>(i);
            if(StationV010::fit(vp,buy()).contains(mouse)) input.hovered=Buy;
            if(StationV010::fit(vp,close()).contains(mouse)) input.hovered=Close;
        }
        const auto cursor=[&](std::optional<Menu::Cursor> mode) {
            if(mode) glfwSetInputMode(window,GLFW_CURSOR,*mode==Menu::Cursor::Captured?GLFW_CURSOR_DISABLED:
                                     *mode==Menu::Cursor::Hidden?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
        };
        skin_.track(input,menu_.panel(),fenced||!eligible||!focused);
        auto result=active()&&(!eligible||!prizes||!focused)?menu_.close(input):menu_.update(input);
        cursor(result.cursor);
        if(!active()&&!result.consumeGameplay&&prizes&&eligible&&aimed&&focused&&openPressed) {
            selected_=0;status_.clear();
            Menu::Panel panel{"Prize Booth","",{}};
            for(Menu::ActionId i=0;i<6;++i) panel.actions.push_back({Tile+i,"Select item"});
            panel.actions.push_back({Buy,"Buy",enabled()});panel.actions.push_back({Close,"Close"});
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            if(const auto opened=menu_.open(std::move(panel),mode==GLFW_CURSOR_DISABLED?Menu::Cursor::Captured:
                        mode==GLFW_CURSOR_HIDDEN?Menu::Cursor::Hidden:Menu::Cursor::Normal,input)) {
                result=*opened;cursor(result.cursor);
            }
        }
        if(result.activated==Close) {result=menu_.close(input);cursor(result.cursor);}
        if(active()&&prizes) {
            if(result.activated&&*result.activated>=Tile&&*result.activated<Tile+6) {
                const auto index=page*6+*result.activated-Tile;
                if(index<PrizeCatalog::sales.size()) {selected_=index;status_.clear();}
            }
            if(result.activated==Buy&&!fenced&&enabled()) {
                const auto bought=prizes->buy({++sequence_,item(*prizes,selected_).sku},eligible);
                status_=pending(*prizes)?"Waiting for host":receiptText(bought);
            }
            if constexpr(requires{prizes->takePurchaseResult();})
                if(const auto receipt=prizes->takePurchaseResult()) status_=receiptText(*receipt);
        }
        skin_.begin(vp);
        if(active()&&prizes) {
            skin_.box({-417.f,-302.f,842.f,615.f},Cell::Shadow);
            skin_.box({-420.f,-305.f,840.f,610.f},Cell::Panel);
            skin_.label({-390.f,-288.f,550.f,38.f},"Prize booth",Tone::Ivory,1.95f);
            skin_.label({174.f,-288.f,216.f,38.f},"Tickets "+std::to_string(prizes->tickets()),Tone::Gold,1.42f,Align::Right);
            skin_.solid({-394.f,-236.f,788.f,1.5f},Cell::Line);
            for(std::size_t i=0;i<6;++i) {
                const auto index=(selected_/6)*6+i;
                if(index>=PrizeCatalog::sales.size()) break;
                const auto r=tile(i);
                const auto id=Tile+static_cast<Menu::ActionId>(i);
                const auto& entry=item(*prizes,index);
                const bool chosen=index==selected_;
                const bool hot=menu_.focus()==id||input.hovered==id;
                skin_.box(r,chosen?Cell::Selection:hot?Cell::Hover:Cell::Card);
                const float d=chosen?86.f:78.f;
                skin_.icon({r.x+(r.w-d)*.5f,r.y+9.f+(86.f-d)*.5f,d,d},entry.sku);
                if(chosen) skin_.mark({r.x+r.w-25.f,r.y+12.f,13.f,13.f});
                skin_.label({r.x+9.f,r.y+99.f,r.w-18.f,35.f},entry.name,Tone::Ivory,chosen?1.12f:1.05f,Align::Center);
                skin_.label({r.x+9.f,r.y+135.f,r.w-18.f,28.f},std::to_string(entry.ticketCost)+" tickets",
                    chosen?Tone::Gold:Tone::Muted,.9f,Align::Center);
            }
            skin_.solid({-394.f,152.f,788.f,1.5f},Cell::Line);
            const bool waiting=pending(*prizes);
            const auto& selection=item(*prizes,selected_);
            const auto focusedAction=[&](Menu::ActionId id){return menu_.focus()==id||input.hovered==id||skin_.pressed(id);};
            skin_.button(buy(),waiting?"Waiting for host":"Redeem "+std::string(selection.name)+" - "+
                std::to_string(selection.ticketCost)+" tickets",enabled(),focusedAction(Buy),true);
            skin_.button(close(),"Close",true,focusedAction(Close));
            skin_.button(previous(),"Previous",canPage(-1),arrowHover==-1||pageCapture_==-1);
            skin_.button(nextPage(),"Next",canPage(1),arrowHover==1||pageCapture_==1);
            skin_.arrow({-386.f,238.f,13.f,13.f},false);
            skin_.arrow({365.f,238.f,13.f,13.f},true);
            skin_.label({-180.f,226.f,360.f,21.f},"Page "+std::to_string(selected_/6+1)+" of "+
                std::to_string(pageCount),Tone::Muted,.93f,Align::Center);
            skin_.label({-244.f,249.f,488.f,29.f},"Arrows browse / select    Enter activate",Tone::Muted,.78f,Align::Center);
            const std::string reason=waiting?"Waiting for host":!hasSpace(*prizes)?"Inventory full":
                prizes->tickets()<selection.ticketCost?"Not enough tickets":status_;
            skin_.label({-392.f,275.f,780.f,20.f},reason.empty()?"Adds to inventory":reason,Tone::Muted,.82f);
        }
        skin_.end();
        return result.consumeGameplay;
    }
};
}
