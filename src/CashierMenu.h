#pragma once
#include "InteractionBounds.h"
#include "CashierAmount.h"
#include "CashierSkin.h"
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
            case Buy:return {-293,-148,293,56};
            case Sell:return {0,-148,293,56};
            case Minus:return {-293,37,53,44};
            case Plus:return {150,37,51,44};
            case Max:return {212,37,81,44};
            case Confirm:return {-293,219,408,56};
            default:return {127,219,166,56};
        }
    }
    static Rect sliderRect() {return {-221,41,352,36};}
    static Rect amountRect() {return {-293,-36,586,59};}
    static Rect closeHintRect() {return {204,-292,86,38};}
    struct TestInput {
        bool focused=true,up=false,down=false,enter=false,escape=false,pointerDown=false;
        bool minus=false,plus=false,left=false,right=false,max=false;
        bool backspace=false,erase=false;
        std::array<bool,10> digits{};
        double x=0,y=0; // framebuffer coordinates, not logical pixels
    };
private:
    Menu menu_;
    CashierSkin skin_;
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
    explicit CashierMenu(Caldera::Engine::Engine& e):skin_(e) {}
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
              const CashierRules& rules,Exchange&& exchange,const TestInput* fixture=nullptr,bool activePokerHand=false,bool reserve=false) {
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
                if(InventoryControlsLayout::fit(vp,actionRect(id)).contains(pointer) ||
                   (id==Cancel&&InventoryControlsLayout::fit(vp,closeHintRect()).contains(pointer))) input.hovered=id;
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
            if(!pending()) {status_.clear();typed_.reset();amount_.lots=reserve?1:cashierLotCount;amount_.clamp(maximum);}
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            auto opened=menu_.open({reserve?"Reserve cashier":"Cashier","",{{Buy,"Buy Chips"},{Sell,"Sell Chips"},{Minus,"-"},{Plus,"+"},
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
                if(direction!=amount_.direction) amount_.lots=reserve?1:cashierLotCount;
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
            using S=CashierSkin;
            const bool buy=amount_.direction==ExchangeDirection::BuyChips;
            const bool validAmount=exact(maximum).has_value();
            const float fraction=maximum>1&&validAmount?float(amount_.lots-1)/float(maximum-1):0.f;
            const auto format=[](std::int64_t value) {
                auto str=std::to_string(value);
                const auto first=str[0]=='-'?1u:0u;
                for(auto pos=str.size();pos>first+3;) {pos-=3;str.insert(pos,1,',');}
                return str;
            };
            const auto m=format(std::int64_t(amount_.lots)*rules.moneyPerLot);
            const auto c=format(std::int64_t(amount_.lots)*rules.chipsPerLot);
            const auto maxChips=format(std::int64_t(maximum)*rules.chipsPerLot);

            skin_.shade();
            skin_.rect({-324,-315,648,630},S::Panel);
            skin_.label({-288,-294,395,42},reserve?"Reserve cashier":"Cashier",S::Bold,reserve?2.15f:2.6f);
            skin_.label(closeHintRect(),"Esc Close",input.hovered==Cancel?S::GoldInk:S::Muted,.95f,S::Right);
            skin_.rect({-293,-228,586,79},S::Balance);
            skin_.rect({-.75f,-213,1.5f,49},S::Rule,false);
            skin_.label({-271,-221,243,20},"Money",S::Muted,1.f);
            skin_.label({24,-221,245,20},"Chips",S::Muted,1.f);
            skin_.label({-269,-197,240,36},format(money),S::Bold,2.15f);
            skin_.label({25,-197,242,36},format(chips),S::BoldGold,2.15f);

            skin_.rect({-293,-92,586,2},S::Rule,false);
            for(const auto id:{Buy,Sell}) {
                const auto rect=actionRect(id);
                const bool selected=(id==Buy)==buy;
                const bool hovered=input.hovered==id;
                if(selected) skin_.rect({rect.x,-92,rect.w,3},S::Gold,false);
                else if(hovered||menu_.focus()==id) skin_.rect({rect.x,-92,rect.w,2},S::Rail,false);
                skin_.label(rect,id==Buy?"Buy chips":"Sell chips",selected?S::BoldGold:hovered?S::Cream:S::Muted,1.55f,S::Center);
            }

            skin_.label({-291,-78,260,32},"Amount",S::Muted,1.25f);
            skin_.label({10,-78,281,32},"Max "+maxChips,S::Muted,1.05f,S::Right);
            const auto field=amountRect();
            skin_.rect(field,typed_?S::Secondary:S::Field);
            const auto amountText=typed_?(typed_->empty()?std::string("..."):*typed_):c;
            skin_.label({field.x+20,field.y,400,field.h},amountText,S::Bold,2.15f);
            skin_.label({field.x+440,field.y,126,field.h},"chips",S::Muted,1.1f,S::Right);
            skin_.slider(sliderRect(),fraction);

            skin_.rect({-293,100,586,2},S::Rule,false);
            skin_.label({-291,111,260,25},"You pay",S::Muted,1.f);
            skin_.label({40,111,250,25},"You receive",S::Muted,1.f,S::Right);
            skin_.label({-291,136,270,40},validAmount?(buy?m+" Money":c+" Chips"):"-",S::Bold,1.9f);
            skin_.label({20,136,269,40},validAmount?(buy?c+" Chips":m+" Money"):"-",S::BoldGreen,1.9f,S::Right);
            skin_.label({-16,136,32,40},">",S::GoldInk,1.1f,S::Center);

            const auto status=pending()?std::string("Host confirmation pending"):
                activePokerHand?std::string("Finish the poker hand before exchanging"):!status_.empty()?status_:
                maximum==0?std::string("No affordable exchange"):
                !validAmount?std::string(reserve?"Enter a multiple of 100 within limit":"Enter an amount within the limit"):std::string{};
            skin_.label({-293,status.empty()?176.f:174.f,586,23},
                "Rate  "+std::to_string(rules.moneyPerLot)+" Money = "+std::to_string(rules.chipsPerLot)+
                (rules.chipsPerLot==1?" Chip":" Chips"),S::Muted,.95f,S::Center);
            if(!status.empty()) skin_.label({-293,194,586,22},status,S::GoldInk,.95f,S::Center);

            for(const auto& a:menu_.panel()->actions) {
                if(a.id==Buy||a.id==Sell) continue;
                bool enabled=a.id==Cancel||(!pending()&&(a.id!=Confirm||(validAmount&&!activePokerHand)));
                if(a.id==Minus) enabled=enabled&&amount_.lots>1;
                if(a.id==Plus) enabled=enabled&&amount_.lots<maximum;
                if(a.id==Max) enabled=enabled&&maximum>0;
                const bool primary=a.id==Confirm;
                const auto rect=actionRect(a.id);
                const bool focus=menu_.focus()==a.id;
                const bool hot=input.hovered==a.id||focus;
                const bool down=skin_.pressed(a.id);
                skin_.rect(rect,!enabled?S::Disabled:primary?(down?S::Pressed:S::Primary):
                    hot||down?S::Hover:S::Secondary);
                if(primary&&enabled&&hot&&!down)
                    skin_.rect({rect.x+18,rect.y+rect.h-5,rect.w-36,1.5f},S::Pressed,false);
                const auto title=primary?(pending()?std::string("Exchanging..."):
                    (buy?"Buy ":"Sell ")+c+" chips"):a.title;
                skin_.label({rect.x+5,rect.y,rect.w-10,rect.h},title,!enabled?S::Muted:
                    primary?S::BoldDark:S::Cream,primary?1.55f:1.28f,S::Center);
            }
            skin_.label({-291,282,582,26},"Type amount  /  Del clear  /  Home max",S::Muted,.95f,S::Center);
        }
        skin_.end();
        return result.consumeGameplay||drain;
    }
};
}
