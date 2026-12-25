#pragma once
#include "InteractionBounds.h"
#include "CashierRows.h"
#include <array>
#include "RoomProps.h"
#include "SoloPrizes.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <GLFW/glfw3.h>

namespace Poker3D {
class PrizeBoothMenu {
    using Menu = Caldera::Engine::InteractionMenu;
    enum : Menu::ActionId { Buy = 1, Equipment, Close };
    Menu menu_;
    NeutralHud hud_;
    std::uint64_t sequence_ = 0;
    std::string status_;

    static const char* receiptText(PrizeResult result) {
        if(result==PrizeResult::Applied) return "Purchased";
        if(result==PrizeResult::InsufficientTickets) return "Not enough Tickets";
        if(result==PrizeResult::InventoryFull) return "Inventory full";
        return "Purchase unavailable";
    }
public:
    explicit PrizeBoothMenu(Caldera::Engine::Engine& engine) : hud_(engine) {}
    bool active() const { return menu_.panel() != nullptr; }

    static constexpr InteractionBounds bounds() {
        const auto& prop=roomProps[2];
        return {prop.center(),prop.halfSize+boothAimPadding};
    }
    static bool looksAt(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor) {
        return bounds().aimedWithin(eye,forward,actor,2.25f,4.5f);
    }

    template<class Model>
    static std::string itemAction(const Model& prizes) {
        const auto& item=prizes.inventory().catalog().front();
        const std::string title(item.name);
        return "Buy "+title+" ("+std::to_string(item.ticketCost)+" Tickets)";
    }
    template<class Model>
    static std::string equipmentAction(const Model& prizes) {
        const auto& item=prizes.inventory().catalog().front();
        return (prizes.inventory().equipped(SoloPrizes::localPlayer)==item.sku ? "Unequip " : "Equip ")+
            std::string(item.name);
    }

    template<class Model>
    bool tick(GLFWwindow* window, Model* prizes, bool eligible, bool aimed, bool openPressed) {
        const HudViewport viewport(window);
        const auto [width,height]=std::pair{viewport.width,viewport.height};
        const bool focused=glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        const auto down=[&](int key){return glfwGetKey(window,key)==GLFW_PRESS;};
        Menu::Input input{down(GLFW_KEY_UP),down(GLFW_KEY_DOWN),down(GLFW_KEY_ENTER),
                          down(GLFW_KEY_ESCAPE),glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,{}};
        const bool owned=prizes && prizes->inventory().owns(SoloPrizes::localPlayer,prizes->inventory().catalog().front().sku);
        if(active()) menu_.setEnabled(Equipment,owned);
        if (active() && prizes && viewport.hasPointer()) {
            double x=0,y=0; glfwGetCursorPos(window,&x,&y);
            const auto mouse=viewport.toFramebuffer(x,y);
            const auto action=itemAction(*prizes);
            const auto equipment=equipmentAction(*prizes);
            const std::array<std::string_view,3> labels{action,equipment,"Close"};
            if(const auto hovered=BoothRows::hit(labels,mouse.x,mouse.y,width,height))
                input.hovered=menu_.panel()->actions[*hovered].id;
        }
        const auto cursorMode=[&](std::optional<Menu::Cursor> cursor) {
            if(cursor) glfwSetInputMode(window,GLFW_CURSOR,
                *cursor==Menu::Cursor::Captured ? GLFW_CURSOR_DISABLED :
                *cursor==Menu::Cursor::Hidden ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_NORMAL);
        };
        auto result=active() && (!eligible || !prizes || !focused) ? menu_.close(input) : menu_.update(input);
        cursorMode(result.cursor);
        if(!active() && !result.consumeGameplay && prizes && eligible && aimed && focused && openPressed) {
            status_.clear();
            const int mode=glfwGetInputMode(window,GLFW_CURSOR);
            auto opened=menu_.open({"Prize Booth","",{{Buy,"Buy"},{Equipment,"Equip",owned},{Close,"Close"}}},
                                   mode==GLFW_CURSOR_DISABLED ? Menu::Cursor::Captured :
                                   mode==GLFW_CURSOR_HIDDEN ? Menu::Cursor::Hidden : Menu::Cursor::Normal,input);
            if(opened) { result=*opened; cursorMode(result.cursor); }
        }
        if(result.activated == Close) {
            result=menu_.close(input);
            cursorMode(result.cursor);
        }
        if(prizes && active()) {
            using Caldera::Engine::HudAnchor;
            using Tone=NeutralHud::Tone;
            const auto& item=prizes->inventory().catalog().front();
            if(result.activated == Buy) {
                const auto bought=prizes->buy({++sequence_,item.sku},eligible);
                if constexpr(requires{prizes->purchasePending();})
                    status_=prizes->purchasePending()?"Waiting for host":receiptText(bought);
                else status_=receiptText(bought);
            } else if(result.activated == Equipment && owned) {
                if(prizes->inventory().equipped(SoloPrizes::localPlayer)==item.sku) { prizes->unequip(); status_="Unequipped"; }
                else if(prizes->equip(item.sku)) status_="Equipped";
            }
            if constexpr(requires{prizes->takePurchaseResult();}) {
                if(const auto result=prizes->takePurchaseResult()) status_=receiptText(*result);
            }
            const auto row=[&](const char* id,std::string label,std::size_t i,Tone tone) {
                hud_.set(id,std::move(label),HudAnchor::Center,0.f,BoothRows::offset(i),tone);
            };
            row("prize.title","Prize Booth",0,Tone::Emphasis);
            row("prize.balance","Tickets: "+std::to_string(prizes->tickets()),1,Tone::Normal);
            row("prize.item",itemAction(*prizes),2,menu_.focus()==Buy ? Tone::Emphasis : Tone::Normal);
            row("prize.equip",equipmentAction(*prizes),3,!owned?Tone::Muted:
                menu_.focus()==Equipment ? Tone::Emphasis : Tone::Normal);
            row("prize.close","Close",4,menu_.focus()==Close ? Tone::Emphasis : Tone::Normal);
            if(status_.empty()) hud_.remove("prize.status");
            else row("prize.status",status_,5,Tone::Emphasis);
        }
        hud_.draw(width,height,active());
        return result.consumeGameplay;
    }
};
}
