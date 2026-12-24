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
    enum : Menu::ActionId { Item = 1, Close };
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
        if(prizes.inventory().equipped(SoloPrizes::localPlayer)==item.sku) return "Unequip "+title;
        if(prizes.inventory().owns(SoloPrizes::localPlayer,item.sku)) return "Equip "+title;
        return "Buy "+title+" ("+std::to_string(item.ticketCost)+" Tickets)";
    }

    template<class Model>
    bool tick(GLFWwindow* window, Model* prizes, bool eligible, bool aimed, bool openPressed) {
        const HudViewport viewport(window);
        const auto [width,height]=std::pair{viewport.width,viewport.height};
        const bool focused=glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        const auto down=[&](int key){return glfwGetKey(window,key)==GLFW_PRESS;};
        Menu::Input input{down(GLFW_KEY_UP),down(GLFW_KEY_DOWN),down(GLFW_KEY_ENTER),
                          down(GLFW_KEY_ESCAPE),glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,{}};
        if (active() && prizes && viewport.hasPointer()) {
            double x=0,y=0; glfwGetCursorPos(window,&x,&y);
            const auto mouse=viewport.toFramebuffer(x,y);
            const auto action=itemAction(*prizes);
            const std::array<std::string_view,2> labels{action,"Close"};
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
            auto opened=menu_.open({"Prize Booth","",{{Item,"Prize"},{Close,"Close"}}},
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
            const auto owned=[&]{return prizes->inventory().owns(SoloPrizes::localPlayer,item.sku);};
            const auto equipped=[&]{return prizes->inventory().equipped(SoloPrizes::localPlayer)==item.sku;};
            if(result.activated == Item) {
                if(equipped()) { prizes->unequip(); status_="Unequipped"; }
                else if(owned()) { if(prizes->equip(item.sku)) status_="Equipped"; }
                else {
                    const auto bought=prizes->buy({++sequence_,item.sku},eligible);
                    if constexpr(requires{prizes->takePurchaseResult();}) status_="Waiting for host";
                    else status_=receiptText(bought);
                }
            }
            if constexpr(requires{prizes->takePurchaseResult();}) {
                if(const auto result=prizes->takePurchaseResult()) status_=receiptText(*result);
            }
            const auto row=[&](const char* id,std::string label,std::size_t i,Tone tone) {
                hud_.set(id,std::move(label),HudAnchor::Center,0.f,BoothRows::offset(i),tone);
            };
            row("prize.title","Prize Booth",0,Tone::Emphasis);
            row("prize.balance","Tickets: "+std::to_string(prizes->tickets())+
                (equipped() ? "  /  Duck equipped" : owned() ? "  /  Duck owned" : ""),1,Tone::Normal);
            row("prize.item",itemAction(*prizes),2,menu_.focus()==Item ? Tone::Emphasis : Tone::Normal);
            row("prize.close","Close",3,menu_.focus()==Close ? Tone::Emphasis : Tone::Normal);
            if(status_.empty()) hud_.remove("prize.status");
            else row("prize.status",status_,4,Tone::Emphasis);
        }
        hud_.draw(width,height,active());
        return result.consumeGameplay;
    }
};
}
