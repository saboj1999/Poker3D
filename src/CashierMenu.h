#pragma once
#include "InteractionBounds.h"
#include "LocalWallet.h"
#include "CashierRows.h"
#include <array>
#include "RoomProps.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>

namespace Poker3D {
class CashierMenu {
    using Menu = Caldera::Engine::InteractionMenu;
    enum : Menu::ActionId { Buy = 1, Sell, Close };
    Menu menu_;
    NeutralHud hud_;
    std::uint64_t sequence_{};
    std::string status_;
    std::optional<std::uint64_t> pendingSequence_;

    static const char* message(ExchangeResult result) {
        switch (result) {
            case ExchangeResult::Applied: return "Exchange complete";
            case ExchangeResult::ChipsCommitted:
            case ExchangeResult::Unavailable: return "Exchange opens between hands";
            case ExchangeResult::InsufficientMoney: return "Not enough Money";
            case ExchangeResult::InsufficientChips: return "Not enough Chips";
            case ExchangeResult::BalanceLimit: return "Balance limit reached";
            default: return "No exchange made";
        }
    }

public:
    explicit CashierMenu(Caldera::Engine::Engine& engine): hud_(engine) {}
    bool active() const { return menu_.panel() != nullptr; }

    static constexpr InteractionBounds bounds() {
        const auto& prop=roomProps[0];
        return {prop.center(),prop.halfSize+boothAimPadding};
    }
    static bool inReach(glm::vec3 actor,float allowance=0.f) {
        const auto offset=bounds().center-actor;
        const auto reach=2.25f+allowance;
        return glm::dot(offset,offset)<=reach*reach;
    }
    void acceptReceipt(std::uint64_t sequence,ExchangeResult result) {
        if(pendingSequence_==sequence) {
            pendingSequence_.reset();
            status_=message(result);
        }
    }
    static bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
        return bounds().aimedWithin(eye,forward,actor,2.25f,4.5f);
    }

    template<class Exchange>
    bool tick(GLFWwindow* window, bool eligible, bool aimed, bool openPressed,
              int money, int chips, const CashierRules& rules, Exchange&& exchange) {
        const HudViewport viewport(window);
        const auto [width,height]=std::pair{viewport.width,viewport.height};
        const bool focused=glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        const auto down=[&](int key){return glfwGetKey(window,key)==GLFW_PRESS;};
        Menu::Input input{down(GLFW_KEY_UP),down(GLFW_KEY_DOWN),down(GLFW_KEY_ENTER),
                          down(GLFW_KEY_ESCAPE),glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,{}};
        if (active() && viewport.hasPointer()) {
            double x=0,y=0; glfwGetCursorPos(window,&x,&y);
            const auto& actions=menu_.panel()->actions;
            const std::array<std::string_view,3> labels{actions[0].title,actions[1].title,actions[2].title};
            const auto mouse=viewport.toFramebuffer(x,y);
            if(const auto hovered=CashierRows::hit(labels,mouse.x,mouse.y,width,height))
                input.hovered=actions[*hovered].id;
        }
        const auto cursorMode=[&](std::optional<Menu::Cursor> cursor) {
            if(cursor) glfwSetInputMode(window,GLFW_CURSOR,
                *cursor==Menu::Cursor::Captured ? GLFW_CURSOR_DISABLED :
                *cursor==Menu::Cursor::Hidden ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_NORMAL);
        };
        auto result=active() && (!eligible || !focused) ? menu_.close(input) : menu_.update(input);
        cursorMode(result.cursor);
        const auto moneyAmount=std::to_string(std::int64_t(cashierLotCount)*rules.moneyPerLot);
        const auto chipAmount=std::to_string(std::int64_t(cashierLotCount)*rules.chipsPerLot);
        if(!active() && !result.consumeGameplay && eligible && aimed && focused && openPressed) {
            status_.clear(); pendingSequence_.reset();
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            auto opened=menu_.open({"Cashier","",{{Buy,"Buy "+chipAmount+" Chips for "+moneyAmount+" Money"},
                                     {Sell,"Sell "+chipAmount+" Chips for "+moneyAmount+" Money"},{Close,"Close"}}},
                                   mode==GLFW_CURSOR_DISABLED ? Menu::Cursor::Captured :
                                   mode==GLFW_CURSOR_HIDDEN ? Menu::Cursor::Hidden : Menu::Cursor::Normal,input);
            if(opened) { result=*opened; cursorMode(result.cursor); }
        }
        if(result.activated && *result.activated==Close) {
            result=menu_.close(input);
            cursorMode(result.cursor);
        } else if(result.activated) {
            const auto direction=*result.activated==Buy ? ExchangeDirection::BuyChips : ExchangeDirection::SellChips;
            const auto receipt=exchange(CashierRequest{++sequence_,direction,cashierLotCount});
            if(receipt.result) {
                pendingSequence_.reset();
                status_=message(*receipt.result);
            } else {
                pendingSequence_=sequence_;
                status_="Waiting for host...";
            }
            money=receipt.money;
            chips=receipt.chips;
        }
        using Tone=NeutralHud::Tone;
        if(const auto* panel=menu_.panel()) {
            using Caldera::Engine::HudAnchor;
            const auto row=[&](std::string key,std::string text,std::size_t i,Tone tone) {
                hud_.set(std::move(key),std::move(text),HudAnchor::Center,0.f,CashierRows::offset(i),tone);
            };
            row("cashier.title","Cashier",0,Tone::Emphasis);
            row("cashier.balances","Money "+std::to_string(money)+"   Chips "+std::to_string(chips),1,Tone::Normal);
            for(std::size_t i=0;i<panel->actions.size();++i) {
                const auto& action=panel->actions[i];
                const bool selected=menu_.focus()==action.id;
                row("cashier.action."+std::to_string(i),action.title,i+2,selected?Tone::Emphasis:Tone::Normal);
            }
            if(status_.empty()) hud_.remove("cashier.status");
            else row("cashier.status",status_,5,Tone::Emphasis);
        }
        hud_.draw(width,height,active());
        return result.consumeGameplay;
    }
};

struct CashierBalances { std::optional<ExchangeResult> result; int money, chips; };
}
