#pragma once
#include "InteractionBounds.h"
#include "InventoryControls.h"
#include "RoomProps.h"
#include "SoloPrizes.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>

namespace Poker3D {
class PrizeBoothMenu {
    using Menu=Caldera::Engine::InteractionMenu;
    enum : Menu::ActionId {Buy=1,Close=2,Tile=10};
    Menu menu_;
    InventoryControls skin_;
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
    bool tick(GLFWwindow* window,Model* prizes,bool eligible,bool aimed,bool openPressed,const Menu::Input* testInput=nullptr) {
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
            const auto mouse=vp.toFramebuffer(x,y);
            if(InventoryControlsLayout::fit(vp,InventoryControlsLayout::prizePrevious()).contains(mouse)) arrowHover=-1;
            if(InventoryControlsLayout::fit(vp,InventoryControlsLayout::prizeNext()).contains(mouse)) arrowHover=1;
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
                menu_.setEnabled(Buy,enabled());
                menu_.setEnabled(Close,true);
                for(std::size_t i=0;i<6;++i) menu_.setEnabled(Tile+static_cast<Menu::ActionId>(i),page*6+i<PrizeCatalog::sales.size());
            }
        }
        if(active()&&vp.hasPointer()&&!resized) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            const auto mouse=vp.toFramebuffer(x,y);
            for(std::size_t i=0;i<6;++i)
                if(page*6+i<PrizeCatalog::sales.size()&&InventoryControlsLayout::fit(vp,InventoryControlsLayout::tile(i)).contains(mouse))
                    input.hovered=Tile+static_cast<Menu::ActionId>(i);
            if(InventoryControlsLayout::fit(vp,InventoryControlsLayout::buy()).contains(mouse)) input.hovered=Buy;
            if(InventoryControlsLayout::fit(vp,InventoryControlsLayout::close()).contains(mouse)) input.hovered=Close;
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
            skin_.box({-480.f,-310.f,960.f,700.f});
            skin_.label({-450.f,-284.f,550.f,52.f},"Prize Booth",2,1.4f);
            skin_.badge({130.f,-284.f,320.f,52.f},"Tickets "+std::to_string(prizes->tickets()));
            skin_.tickets({104.f,-284.f,32.f,52.f});
            skin_.label({-450.f,-228.f,900.f,40.f},"Left/Right: browse   Up/Down + Enter: select / buy",1,.8f);
            for(std::size_t i=0;i<6;++i) {
                const auto index=(selected_/6)*6+i;
                if(index>=PrizeCatalog::sales.size()) break;
                const auto r=InventoryControlsLayout::tile(i);
                const auto id=Tile+static_cast<Menu::ActionId>(i);
                const auto& entry=item(*prizes,index);
                skin_.box(r);
                if(index==selected_||menu_.focus()==id||input.hovered==id)
                    skin_.box(r,index==selected_||menu_.focus()==id?1:2);
                skin_.icon({r.x+12,r.y+12,68,68},entry.sku);
                skin_.label({r.x+84,r.y+12,r.w-96,68},index==selected_?"Selected":"Select",index==selected_?2:1,.85f,true);
                skin_.label({r.x,r.y+84,r.w,36},entry.name,0,.85f);
                skin_.tickets({r.x,r.y+120,32,32});
                skin_.label({r.x+28,r.y+120,r.w-28,32},std::to_string(entry.ticketCost)+" Tickets",0,.85f);
            }
            const bool waiting=pending(*prizes);
            const auto drawAction=[&](Menu::ActionId id,InventoryControlsLayout::Rect r,std::string title,bool on) {
                skin_.action(r,title,{on,menu_.focus()==id,input.hovered==id,
                    skin_.pressed(id)&&input.hovered==id,id==Buy&&waiting});
            };
            drawAction(Buy,InventoryControlsLayout::buy(),"Buy "+std::string(item(*prizes,selected_).name),enabled());
            drawAction(Close,InventoryControlsLayout::close(),"Close",true);
            const std::string reason=waiting?"Waiting for host":!hasSpace(*prizes)?"Inventory full":
                prizes->tickets()<item(*prizes,selected_).ticketCost?"Not enough tickets":status_;
            skin_.label({-450.f,280.f,900.f,42.f},reason.empty()?"Buying adds to inventory / equip there":reason);
            skin_.action(InventoryControlsLayout::prizePrevious(),canPage(-1)?"Previous":"First page",
                {canPage(-1),false,arrowHover==-1,pageCapture_==-1});
            skin_.action(InventoryControlsLayout::prizeNext(),canPage(1)?"Next":"Last page",
                {canPage(1),false,arrowHover==1,pageCapture_==1});
            for(const int direction:{-1,1}) if(canPage(direction)) {
                const auto r=direction<0?InventoryControlsLayout::prizePrevious():InventoryControlsLayout::prizeNext();
                skin_.chevron({r.x+r.w-26.f,r.y+(r.h-14.f)*.5f,9.f,14.f},direction>0);
            }
            skin_.label({-210.f,332.f,420.f,32.f},"Page "+std::to_string(selected_/6+1)+"/"+
                std::to_string(pageCount)+"   Esc: close",1,.85f,true);
        }
        skin_.end();
        return result.consumeGameplay;
    }
};
}
