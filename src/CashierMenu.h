#pragma once
#include "InteractionBounds.h"
#include "CashierAmount.h"
#include "InventoryControls.h"
#include "RoomProps.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>
#include <array>

namespace Poker3D {
struct CashierBalances {std::optional<ExchangeResult> result; int money,chips;};
class CashierMenu {
    using Menu=Caldera::Engine::InteractionMenu;
public:
    enum : Menu::ActionId {Buy=1,Sell,Minus,Plus,Max,Confirm,Cancel};
    using Rect=InventoryControlsLayout::Rect;
    // The same design rectangles drive actual rendering and pointer dispatch.
    static Rect actionRect(Menu::ActionId id) {
        switch(id) {
            case Buy:return {-330,-102,320,48};
            case Sell:return {10,-102,320,48};
            case Minus:return {-330,4,56,48};
            case Plus:return {174,4,56,48};
            case Max:return {244,4,86,48};
            case Confirm:return {-330,208,460,56};
            default:return {148,208,182,56};
        }
    }
    static Rect sliderRect() {return {-254,16,408,24};}
    static Rect amountRect() {return {-330,-46,660,40};}
    struct TestInput {
        bool focused=true,up=false,down=false,enter=false,escape=false,pointerDown=false;
        bool minus=false,plus=false,left=false,right=false,max=false;
        bool backspace=false,erase=false;
        std::array<bool,10> digits{};
        double x=0,y=0; // framebuffer coordinates, not logical pixels
    };
private:
    Menu menu_;
    InventoryControls skin_;
    CashierAmount amount_;
    std::array<int,4> previousSize_{};
    std::uint64_t sequence_{};
    std::optional<std::uint64_t> pendingSequence_;
    std::string status_;
    std::optional<std::string> typed_;
    std::array<bool,10> oldDigits_{};
    bool oldBackspace_=false,oldErase_=false;
    bool oldMinus_=false,oldPlus_=false,oldMax_=false,oldPointer_=false;
    bool dragging_=false,blockPointer_=false,auxDrain_=false;
    static const char* message(ExchangeResult r) {
        switch(r) {
            case ExchangeResult::Applied:return "Exchange complete";
            case ExchangeResult::AlreadyApplied:return "Exchange already complete";
            case ExchangeResult::ChipsCommitted:return "Chips committed - exchange between hands";
            case ExchangeResult::Unavailable:return "Exchange unavailable - stand at cashier";
            case ExchangeResult::InsufficientMoney:return "Not enough Money";
            case ExchangeResult::InsufficientChips:return "Not enough available Chips";
            case ExchangeResult::BalanceLimit:return "Receiving balance limit reached";
            default:return "Exchange rejected - no balances changed";
        }
    }
public:
    explicit CashierMenu(Caldera::Engine::Engine& e):skin_(e,"cashier.controls.") {}
    bool active() const {return menu_.panel()!=nullptr;}
    int selectedLots() const {return amount_.lots;}
    ExchangeDirection selectedDirection() const {return amount_.direction;}
    bool pending() const {return pendingSequence_.has_value();}
    static constexpr InteractionBounds bounds() {
        const auto& prop=roomProps[0];return {prop.center(),prop.halfSize+boothAimPadding};
    }
    static bool inReach(glm::vec3 actor,float allowance=0.f) {
        const auto d=bounds().center-actor;const auto r=2.25f+allowance;return glm::dot(d,d)<=r*r;
    }
    static bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
        return bounds().aimedWithin(eye,forward,actor,2.25f,4.5f);
    }
    void acceptReceipt(std::uint64_t sequence,ExchangeResult result) {
        if(pendingSequence_==sequence) {pendingSequence_.reset();status_=message(result);}
    }
    template<class Exchange>
    bool tick(GLFWwindow* window,bool eligible,bool aimed,bool openPressed,int money,int chips,
              const CashierRules& rules,Exchange&& exchange,const TestInput* fixture=nullptr,bool activePokerHand=false) {
        const HudViewport vp(window);
        const std::array<int,4> size{vp.width,vp.height,vp.logicalWidth,vp.logicalHeight};
        const bool resized=size!=previousSize_;previousSize_=size;
        const auto key=[&](int k){return glfwGetKey(window,k)==GLFW_PRESS;};
        TestInput io;
        if(fixture) io=*fixture;
        else {
            io.focused=glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
            io.up=key(GLFW_KEY_UP);io.down=key(GLFW_KEY_DOWN);
            io.enter=key(GLFW_KEY_ENTER)||key(GLFW_KEY_KP_ENTER);io.escape=key(GLFW_KEY_ESCAPE);
            io.minus=key(GLFW_KEY_MINUS)||key(GLFW_KEY_KP_SUBTRACT);
            io.plus=key(GLFW_KEY_EQUAL)||key(GLFW_KEY_KP_ADD);
            io.left=key(GLFW_KEY_LEFT);io.right=key(GLFW_KEY_RIGHT);io.max=key(GLFW_KEY_HOME);
            for(int i=0;i<10;++i) io.digits[i]=key(GLFW_KEY_0+i)||key(GLFW_KEY_KP_0+i);
            io.backspace=key(GLFW_KEY_BACKSPACE);io.erase=key(GLFW_KEY_DELETE);
            io.pointerDown=glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
            bool backspace=false,erase=false;
        std::array<bool,10> digits{};
        double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            const auto p=vp.toFramebuffer(x,y);io.x=p.x;io.y=p.y;
        }
        const HudViewport::Point pointer{float(io.x),float(io.y)};
        const bool minus=io.minus||io.left,plus=io.plus||io.right,
            aux=minus||plus||io.max||io.backspace||io.erase||
                std::any_of(io.digits.begin(),io.digits.end(),[](bool pressed){return pressed;});
        const bool wasActive=active();
        if(active()&&(resized||!io.focused||!eligible)) {
            dragging_=false;blockPointer_=io.pointerDown;
        }
        if(!io.pointerDown) blockPointer_=false;
        Menu::Input input{io.up,io.down,io.enter,io.escape,io.pointerDown,{}};
        if(active()&&!resized&&!blockPointer_&&(fixture||vp.hasPointer())) {
            for(Menu::ActionId id=Buy;id<=Cancel;++id)
                if(InventoryControlsLayout::fit(vp,actionRect(id)).contains(pointer)) input.hovered=id;
        }
        int maximum=CashierAmount::maximum(money,chips,rules,amount_.direction);
        amount_.clamp(maximum);
        bool edited=false;
        if(wasActive&&!pending()&&eligible&&io.focused&&!resized) {
            if(io.pointerDown&&!oldPointer_&&!blockPointer_&&
               (fixture||vp.hasPointer())&&InventoryControlsLayout::fit(vp,amountRect()).contains(pointer)) {
                typed_=std::string{};edited=true;
            }
            if(io.erase&&!oldErase_) {typed_=std::string{};edited=true;}
            if(io.backspace&&!oldBackspace_) {
                if(!typed_) typed_=std::to_string(std::int64_t(amount_.lots)*rules.chipsPerLot);
                if(!typed_->empty()) typed_->pop_back();
                edited=true;
            }
            for(int i=0;i<10;++i) if(io.digits[i]&&!oldDigits_[i]) {
                if(!typed_) typed_=std::string{};
                if(typed_->size()<12) typed_->push_back(char('0'+i));
                edited=true;
            }
            if(edited) status_.clear();
        }
        const auto exact=[&](int max) {
            return typed_?CashierAmount::exactLots(*typed_,max,rules.chipsPerLot):
                amount_.lots>0?std::optional<int>(amount_.lots):std::nullopt;
        };
        if(const auto parsed=exact(maximum)) amount_.lots=*parsed;
        if(active()) {
            for(Menu::ActionId id=Buy;id<=Cancel;++id) {
                bool enabled=!pending();
                if(id==Confirm) enabled=enabled&&exact(maximum).has_value()&&!edited&&!activePokerHand;
                if(id==Minus) enabled=enabled&&amount_.lots>1;
                if(id==Plus) enabled=enabled&&amount_.lots<maximum;
                if(id==Max) enabled=enabled&&maximum>0;
                if(id==Cancel) enabled=true;
                menu_.setEnabled(id,enabled&&!resized);
            }
        }
        const auto cursor=[&](std::optional<Menu::Cursor> c) {
            if(c) glfwSetInputMode(window,GLFW_CURSOR,*c==Menu::Cursor::Captured?GLFW_CURSOR_DISABLED:
                *c==Menu::Cursor::Hidden?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
        };
        skin_.track(input,menu_.panel(),resized||!io.focused||!eligible);
        auto result=active()&&(!eligible||!io.focused)?menu_.close(input):menu_.update(input);
        cursor(result.cursor);
        if(!active()&&!result.consumeGameplay&&!auxDrain_&&eligible&&aimed&&io.focused&&openPressed) {
            if(!pending()) {status_.clear();typed_.reset();amount_.lots=cashierLotCount;amount_.clamp(maximum);}
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            auto opened=menu_.open({"Cashier","",{{Buy,"Buy Chips"},{Sell,"Sell Chips"},{Minus,"-"},{Plus,"+"},
                {Max,"Max"},{Confirm,"Confirm exchange",maximum>0&&!pending()&&!activePokerHand},{Cancel,"Cancel"}}},
                mode==GLFW_CURSOR_DISABLED?Menu::Cursor::Captured:
                mode==GLFW_CURSOR_HIDDEN?Menu::Cursor::Hidden:Menu::Cursor::Normal,input);
            if(opened) {result=*opened;cursor(result.cursor);}
        }
        if(result.activated==Cancel) {result=menu_.close(input);cursor(result.cursor);}
        else if(active()&&!pending()&&io.focused&&eligible&&!resized) {
            const auto id=result.activated.value_or(0);
            if(id==Buy||id==Sell) {
                const auto direction=id==Buy?ExchangeDirection::BuyChips:ExchangeDirection::SellChips;
                if(direction!=amount_.direction) amount_.lots=cashierLotCount;
                typed_.reset();
                amount_.direction=direction;
                maximum=CashierAmount::maximum(money,chips,rules,amount_.direction);
                amount_.clamp(maximum);status_.clear();
            }
            if(wasActive) {
                if(id==Minus||(minus&&!oldMinus_)) {typed_.reset();amount_.step(-1,maximum);}
                if(id==Plus||(plus&&!oldPlus_)) {typed_.reset();amount_.step(1,maximum);}
                if(id==Max||(io.max&&!oldMax_)) {typed_.reset();amount_.lots=maximum;}
                const auto track=InventoryControlsLayout::fit(vp,sliderRect());
                if(io.pointerDown&&!oldPointer_&&!blockPointer_&&track.contains(pointer)) dragging_=true;
                if(dragging_&&io.pointerDown&&maximum>0) {
                    typed_.reset();
                    const float fraction=std::clamp((pointer.x-track.x)/track.w,0.f,1.f);
                    amount_.lots=1+int(fraction*float(maximum-1)+.5f);
                }
            }
            // Only this action can spend. Selection, dragging and Max never submit.
            if(id==Confirm&&!edited&&!activePokerHand&&exact(maximum).has_value()) {
                typed_.reset();
                const auto request=CashierRequest{++sequence_,amount_.direction,amount_.lots};
                pendingSequence_=request.sequence;
                const auto receipt=exchange(request);
                money=receipt.money;chips=receipt.chips;
                if(receipt.result) acceptReceipt(request.sequence,*receipt.result);
                else status_="Waiting for host - no local debit";
            }
        }
        if(!io.pointerDown) dragging_=false;
        if(wasActive&&!active()) auxDrain_=aux;
        const bool drain=auxDrain_;if(!aux) auxDrain_=false;
        oldMinus_=minus;oldPlus_=plus;oldMax_=io.max;oldPointer_=io.pointerDown;
        oldDigits_=io.digits;oldBackspace_=io.backspace;oldErase_=io.erase;
        maximum=CashierAmount::maximum(money,chips,rules,amount_.direction);amount_.clamp(maximum);
        skin_.begin(vp);
        if(active()) {
            skin_.box({-360,-300,720,606});
            const bool validAmount=exact(maximum).has_value();
            const float fraction=maximum>1&&validAmount?float(amount_.lots-1)/float(maximum-1):0.f;
            skin_.slider(sliderRect(),fraction);
            skin_.label({-330,-282,660,42},"Cashier",0,1.4f);
            skin_.box({-330,-224,320,100});skin_.box({10,-224,320,100});
            skin_.label({-318,-218,296,32},"Money",1);
            skin_.label({22,-218,296,32},"Chips",1);
            skin_.label({-318,-182,296,46},std::to_string(money),0,1.5f);
            skin_.label({22,-182,296,46},std::to_string(chips),0,1.5f);
            for(const auto& a:menu_.panel()->actions) {
                const bool selected=(a.id==Buy&&amount_.direction==ExchangeDirection::BuyChips)||
                    (a.id==Sell&&amount_.direction==ExchangeDirection::SellChips);
                bool enabled=a.id==Cancel||(!pending()&&(a.id!=Confirm||(validAmount&&!activePokerHand)));
                if(a.id==Minus) enabled=enabled&&amount_.lots>1;
                if(a.id==Plus) enabled=enabled&&amount_.lots<maximum;
                if(a.id==Max) enabled=enabled&&maximum>0;
                const auto rect=actionRect(a.id);
                const bool focus=selected||menu_.focus()==a.id;
                skin_.action(rect,a.title,{enabled,focus,input.hovered==a.id,skin_.pressed(a.id),
                                          pending()&&a.id!=Cancel});
            }
            skin_.box(amountRect(),typed_?1:0);
            const auto amountText=typed_?(typed_->empty()?std::string("..."):*typed_):
                std::to_string(std::int64_t(amount_.lots)*rules.chipsPerLot);
            skin_.label(amountRect(),"Chips: "+amountText+" / Max "+
                std::to_string(std::int64_t(maximum)*rules.chipsPerLot),0,1.1f);
            skin_.box({-330,72,660,116});
            const bool buy=amount_.direction==ExchangeDirection::BuyChips;
            const auto m=std::to_string(std::int64_t(amount_.lots)*rules.moneyPerLot);
            const auto c=std::to_string(std::int64_t(amount_.lots)*rules.chipsPerLot);
            skin_.label({-318,78,636,32},validAmount?"You give "+(buy?m+" Money":c+" Chips")+"  /  You get "+(buy?c+" Chips":m+" Money"):"Enter an exact chip amount",0);
            skin_.label({-318,114,636,32},pending()?"Host confirmation pending":activePokerHand?"Finish the poker hand before exchanging":!status_.empty()?status_:
                maximum==0?"No affordable exchange":!validAmount?"Use a positive amount within the limit":"Confirm to exchange");
            skin_.label({-318,148,636,32},"Rate: "+std::to_string(rules.moneyPerLot)+" Money = "+std::to_string(rules.chipsPerLot)+" Chips",1,.85f);
            skin_.label({-330,270,660,28},"Type digits / number pad   Del: clear   Home: max   Esc: cancel",1,.95f,true);
        }
        skin_.end();
        return result.consumeGameplay||drain;
    }
};
}
