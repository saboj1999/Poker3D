#pragma once

#include <Caldera/Engine/Engine.h>
#include <GLFW/glfw3.h>
#include "NeutralHud.h"
#include "TitleV010.h"
#include "BuildVersion.h"
#include "PauseV010.h"
#include "SettingsV002.h"
#include <functional>
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Poker3D {

enum class MenuAction { None, Host, Join, Invite, Resume, LeaveToTitle, Exit, CancelPending };
struct MenuRequest {
    MenuAction action = MenuAction::None;
    std::vector<std::uint64_t> steamIds;
};

// Public-universe, individual SteamID64. SteamRoom also checks the ID against
// Steamworks and rejects the current account. No IDs are printed by this UI.
inline bool parseMenuSteamId(std::string_view input, std::uint64_t& result) {
    if (input.size() != 17 ||
        !std::all_of(input.begin(),input.end(),[](char c){return c>='0' && c<='9';}))
        return false;
    std::uint64_t candidate = 0;
    const auto [end,error] = std::from_chars(input.data(),input.data()+input.size(),candidate);
    if (error != std::errc{} || end != input.data()+input.size() ||
        (candidate >> 56) != 1 || ((candidate >> 52) & 15) != 1 ||
        ((candidate >> 32) & 0xfffff) > 4 || (candidate & 0xffffffff) == 0)
        return false;
    result = candidate;
    return true;
}

enum class MenuIdError { None, Missing, Invalid, Duplicate };
inline MenuIdError validateMenuSteamIds(const std::array<std::string,3>& fields,
                                      bool host, std::vector<std::uint64_t>& ids) {
    ids.clear();
    std::vector<std::uint64_t> validated;
    for (unsigned i = 0; i < (host ? 3u : 1u); ++i) {
        if (fields[i].empty()) continue;
        std::uint64_t id = 0;
        if (!parseMenuSteamId(fields[i],id)) return MenuIdError::Invalid;
        if (std::find(validated.begin(),validated.end(),id)!=validated.end())
            return MenuIdError::Duplicate;
        validated.push_back(id);
    }
    if (validated.empty()) return MenuIdError::Missing;
    ids=std::move(validated);
    return MenuIdError::None;
}

class PokerMenus {
    enum class Page { Closed, Title, HostForm, JoinForm, Pause, Settings };
    using HudAnchor = Caldera::Engine::HudAnchor;
    NeutralHud hud_;
#ifdef POKER3D_SCREEN_SPRITES
    TitleV010 titleV010_;
    PauseV010::View pauseV010_;
    SettingsV002::View settingsView_;
    SettingsV002::Model settingsModel_;
    std::function<SettingsV002::Snapshot()> readSettings_;
    std::function<void(const SettingsV002::Snapshot&)> applySettings_;
    Page settingsReturn_=Page::Title;
    unsigned settingsReturnRow_{};
    bool settingsDrag_=false;
    std::array<int,4> settingsSize_{};
#endif
    bool steamPending_=false;
    Page page_ = Page::Closed;
    unsigned selected_ = 0;
    bool syncInput_ = true;
    bool mouseDown_ = false;
    bool canInvite_ = false;
    std::array<bool,GLFW_KEY_LAST+1> held_{};
    std::array<std::string,3> fields_;
    std::string status_;
    static constexpr std::array<const char*,8> keys_{
        "poker.menu.heading","poker.menu.row0","poker.menu.row1","poker.menu.row2",
        "poker.menu.row3","poker.menu.row4","poker.menu.hint","poker.menu.status"
    };

    bool settingsAvailable()const{
#ifdef POKER3D_SCREEN_SPRITES
        return readSettings_&&applySettings_&&settingsView_.ready()&&titleV010_.settingsReady()&&pauseV010_.settingsReady();
#else
        return false;
#endif
    }
    bool settingsEnabled()const{return settingsAvailable()&&!steamPending_;}
#ifdef POKER3D_SCREEN_SPRITES
    void enterSettings(){
        if(!settingsEnabled())return;
        settingsReturn_=page_;settingsReturnRow_=selected_;
        settingsModel_.open(readSettings_());
        go(Page::Settings);
    }
    void settingsResult(SettingsV002::Result result){
        using R=SettingsV002::Result;
        if(result==R::Apply||result==R::ApplyBack)applySettings_(settingsModel_.draft());
        if(result==R::Back||result==R::ApplyBack){
            const auto page=settingsReturn_;const auto row=settingsReturnRow_;
            go(page);selected_=row;
        }
    }
#endif
    void go(Page page) {
#ifdef POKER3D_SCREEN_SPRITES
        titleV010_.clear();
        pauseV010_.clear();
        settingsView_.clear();settingsDrag_=false;settingsSize_={};
#endif
        for(const auto* key:keys_)hud_.remove(key);
        page_=page;
        selected_=0;
        syncInput_=true;
        status_.clear();
        fields_={};
    }
    static unsigned rows(Page page) {
        switch (page) {
        case Page::Title: return 4;
        case Page::HostForm: return 5;
        case Page::JoinForm: return 3;
        case Page::Pause: return 5;
        default: return 0;
        }
    }
    bool rowEnabled(unsigned row,bool steam) const {
        if (page_==Page::Pause && row==3) return canInvite_;
        if(page_==Page::Pause && row==PauseV010::settingsRow)return settingsEnabled();
        if (page_==Page::Title) return row==2?settingsEnabled():(row>=2||steam);
        return true;
    }
    void navigate(int delta,bool steam) {
#ifdef POKER3D_SCREEN_SPRITES
        if(page_==Page::Pause && pauseV010_.ready()) {
            const auto authored=PauseV010::settingsOrder(canInvite_,settingsEnabled());
            std::vector<unsigned> order;
            for(const auto row:authored)if(row!=PauseV010::noRow)order.push_back(row);
            const auto found=std::find(order.begin(),order.end(),selected_);
            const int n=static_cast<int>(order.size());
            const auto current=found==order.end()?0:static_cast<int>(found-order.begin());
            selected_=order[(current+delta+n)%n];
            return;
        }
#endif
        for (unsigned i=0;i<rows(page_);++i) {
            selected_=static_cast<unsigned>((static_cast<int>(selected_)+delta+
                     static_cast<int>(rows(page_)))%static_cast<int>(rows(page_)));
            if (rowEnabled(selected_,steam)) break;
        }
    }
    MenuRequest activate(bool steam) {
        switch (page_) {
        case Page::Title:
            if (selected_<=1 && !steam) {
                status_="Steam multiplayer is unavailable in this build.";
                break;
            }
            if (selected_==0) return {MenuAction::Host,{}};
            else if (selected_==1) return {MenuAction::Join,{}};
#ifdef POKER3D_SCREEN_SPRITES
            else if(selected_==2){enterSettings();break;}
#endif
            else if (selected_==3) return {MenuAction::Exit,{}};
            break;
        case Page::Pause:
            if(selected_==PauseV010::settingsRow){
#ifdef POKER3D_SCREEN_SPRITES
                enterSettings();
#endif
                break;
            }
            return {selected_==0 ? MenuAction::Resume :
                    selected_==1 ? MenuAction::LeaveToTitle :
                    selected_==2 ? MenuAction::Exit : canInvite_ ? MenuAction::Invite : MenuAction::None,{}};
        case Page::HostForm:
        case Page::JoinForm: {
            const bool host=page_==Page::HostForm;
            const unsigned submit=host ? 3u : 1u;
            if (selected_<submit) { ++selected_; break; }
            if (selected_!=submit) { go(Page::Title); break; }
            MenuRequest request;
            switch (validateMenuSteamIds(fields_,host,request.steamIds)) {
            case MenuIdError::Missing:
                status_=host ? "Enter at least one guest ID." : "Enter the host ID.";
                break;
            case MenuIdError::Invalid: status_="Use a valid 17-digit Steam ID."; break;
            case MenuIdError::Duplicate: status_="Guest IDs must be different."; break;
            case MenuIdError::None:
                request.action=host ? MenuAction::Host : MenuAction::Join;
                fields_={};
                return request;
            }
            break;
        }
        default: break;
        }
        return {};
    }
    static std::string wrap(std::string_view text,std::size_t columns) {
        std::string result;
        std::size_t count=0;
        while (!text.empty() && result.size()<256) {
            if (text.front()=='\n') {
                result+='\n'; count=0; text.remove_prefix(1); continue;
            }
            if (text.front()==' ' && !count) { text.remove_prefix(1); continue; }
            const auto word=text.find_first_of(" \n");
            const auto size=std::min(word==text.npos ? text.size() : word,columns);
            if (count && count+size>columns) {result+='\n'; count=0;}
            if (!size) {result+=' '; ++count; text.remove_prefix(1); continue;}
            result.append(text.substr(0,size)); count+=size; text.remove_prefix(size);
        }
        return result;
    }
    struct Labels {
        std::array<std::string,5> items;
        std::string heading;
        std::string hint="Arrow keys or mouse / Enter to choose";
    };
    static constexpr float rowY(unsigned i) { return -170.f+56.f*static_cast<float>(i); }
    Labels labels(bool steam) const {
        Labels out;
        auto& [items,heading,hint]=out;
        switch (page_) {
        case Page::Title:
            heading="Poker3D "+BuildVersion::label();
            items={steam ? "Host" : "Host (Steam required)",
                   steam ? "Join" : "Join (Steam required)",settingsEnabled()?"Settings":"Settings (disabled)","Exit",""};
            break;
        case Page::Pause:
            heading="Pause"; items={"Resume","Leave to title","Exit game",canInvite_ ? "Invite Steam friends" : "",settingsEnabled()?"Settings":""};
            hint="Esc to resume / Menu does not pause others";
            break;
        case Page::HostForm:
        case Page::JoinForm: {
            const bool host=page_==Page::HostForm;
            heading=host ? "Host a private room" : "Join a private room";
            for (unsigned i=0;i<(host?3u:1u);++i) {
                items[i]=(host ? "Guest "+std::to_string(i+1) : "Host")+
                         ": "+(fields_[i].empty() ? std::string("(empty)") : fields_[i]);
            }
            items[host?3:1]=host ? "Start room" : "Connect";
            items[host?4:2]="Back";
            hint="Type digits or Ctrl+V / Tab to change field";
            break;
        }
        default: break;
        }
        return out;
    }

    void draw(const HudViewport& viewport,bool steam) {
#ifdef POKER3D_SCREEN_SPRITES
        if(page_==Page::Title && titleV010_.draw(viewport,steam,steamPending_,selected_,status_,settingsEnabled())) return;
        if(page_==Page::Pause && pauseV010_.draw(viewport,canInvite_,selected_,status_,settingsEnabled())) return;
        if(page_==Page::Settings){settingsView_.draw(viewport,settingsModel_);return;}
#endif
        using T=NeutralHud::Tone;
        const auto text=labels(steam);
        const auto label=[&](unsigned i,const std::string& str,float dy,T tone) {
            hud_.set(keys_[i],str,HudAnchor::Center,0.f,dy,tone);
        };
        label(0,text.heading,-248.f,T::Emphasis);
        for(unsigned i=0;i<text.items.size();++i)
            label(i+1,text.items[i],rowY(i),!rowEnabled(i,steam)?T::Muted:
                  i==selected_?T::Emphasis:T::Normal);
        label(6,wrap(text.hint,52),rowY(rows(page_))+14.f,T::Muted);
        label(7,wrap(status_,52),rowY(rows(page_))+90.f,T::Warning);
        hud_.draw(viewport.width,viewport.height);
    }
public:
    explicit PokerMenus(Caldera::Engine::Engine& engine):hud_(engine)
#ifdef POKER3D_SCREEN_SPRITES
        ,titleV010_(engine),pauseV010_(engine),settingsView_(engine)
#endif
    {}
    void bindSettings(std::function<SettingsV002::Snapshot()> read,std::function<void(const SettingsV002::Snapshot&)> apply){
#ifdef POKER3D_SCREEN_SPRITES
        readSettings_=std::move(read);applySettings_=std::move(apply);
#else
        (void)read;(void)apply;
#endif
    }
    void openTitle(std::string status = {}) { go(Page::Title); status_=std::move(status); }
    void openPause(bool canInvite=false) { canInvite_=canInvite; go(Page::Pause); }
    void status(std::string value) { status_=std::move(value); }
    bool active() const { return page_!=Page::Closed; }
    void close() {
        go(Page::Closed);
        for (const char* key:keys_) hud_.remove(key);
    }
    // Poll first; the menu owns local input while active.
    MenuRequest tick(GLFWwindow* native,bool steamEnabled,bool steamPending=false) {
        if (!active() || !native) return {};
        if (glfwGetInputMode(native,GLFW_CURSOR)!=GLFW_CURSOR_NORMAL)
            glfwSetInputMode(native,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
        steamPending_=steamPending;
        const HudViewport viewport(native);
        const bool focused=glfwGetWindowAttrib(native,GLFW_FOCUSED)==GLFW_TRUE;
        const bool sync=syncInput_;
        syncInput_=false;
        const auto edge=[&](int key) {
            const bool down=glfwGetKey(native,key)==GLFW_PRESS;
            const bool pressed=down&&!held_[key]&&!sync&&focused;
            held_[key]=down;
            return pressed;
        };
        const bool up=edge(GLFW_KEY_UP);
        const bool down=edge(GLFW_KEY_DOWN);
        const bool tab=edge(GLFW_KEY_TAB);
#ifdef POKER3D_SCREEN_SPRITES
        const bool left=edge(GLFW_KEY_LEFT),right=edge(GLFW_KEY_RIGHT);
#endif
        const bool esc=edge(GLFW_KEY_ESCAPE);
        const bool enter=edge(GLFW_KEY_ENTER);
        const bool padEnter=edge(GLFW_KEY_KP_ENTER);
        const bool back=edge(GLFW_KEY_BACKSPACE);
        const bool clear=edge(GLFW_KEY_DELETE);
        const bool paste=edge(GLFW_KEY_V);
        std::array<bool,10> digits{};
        for (unsigned i=0;i<10;++i) {
            const bool top=edge(GLFW_KEY_0+static_cast<int>(i));
            const bool pad=edge(GLFW_KEY_KP_0+static_cast<int>(i));
            digits[i]=top||pad;
        }
        const bool click=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        const bool clicked=click&&!mouseDown_&&!sync&&focused;
        mouseDown_=click;
#ifdef POKER3D_SCREEN_SPRITES
        if(page_==Page::Settings) {
            using F=SettingsV002::Focus;using R=SettingsV002::Result;
            const auto l=SettingsV002::Layout::make(viewport.width,viewport.height);
            const std::array<int,4> size{viewport.width,viewport.height,viewport.logicalWidth,viewport.logicalHeight};
            const bool changedSize=size!=settingsSize_;settingsSize_=size;
            if(!focused||!click||changedSize||sync||esc||settingsModel_.modal())settingsDrag_=false;
            auto result=R::None;
            if(esc)result=settingsModel_.back();
            else if(focused&&!sync){
                if(tab){
                    const bool shift=glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS||
                                     glfwGetKey(native,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
                    settingsModel_.navigate(shift?-1:1);
                }else if(up||down){
                    const auto fc=settingsModel_.focus();
                    if(SettingsV002::Model::categoryFocus(fc))settingsModel_.categoryStep(up?-1:1);
                    else settingsModel_.navigate(up?-1:1);
                }else if(left||right)settingsModel_.sliderArrow(left?-1:1);
                if(click&&viewport.hasPointer()&&!changedSize){
                    double x=0,y=0;glfwGetCursorPos(native,&x,&y);
                    const auto point=viewport.toFramebuffer(x,y);
                    if(clicked){
                        const auto hit=l.hit(settingsModel_,point.x,point.y);
                        if(hit==F::Volume){settingsModel_.focusOnly(hit);settingsDrag_=true;}
                        else result=settingsModel_.select(hit);
                    }
                    if(settingsDrag_)settingsModel_.slider(l.slider(point.x));
                }else if(enter||padEnter)result=settingsModel_.activate();
            }
            settingsResult(result);
            if(viewport.valid())draw(viewport,steamEnabled);
            return {};
        }
#endif
        if (page_==Page::Title && !rowEnabled(selected_,steamEnabled)) navigate(1,steamEnabled);

        MenuRequest request;
        if (esc) {
            if (page_==Page::Pause) request.action=MenuAction::Resume;
            else if (page_==Page::HostForm || page_==Page::JoinForm) go(Page::Title);
            else if (page_==Page::Title && steamPending_) request.action=MenuAction::CancelPending;
        } else {
            if (up) navigate(-1,steamEnabled);
            if (down || tab) {
                const bool shift=glfwGetKey(native,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS ||
                                 glfwGetKey(native,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
                navigate(tab&&shift ? -1 : 1,steamEnabled);
            }
            const bool editing=(page_==Page::HostForm && selected_<3) ||
                               (page_==Page::JoinForm && selected_==0);
            if (editing) {
                auto& field=fields_[selected_];
                if (clear) { field.clear(); status_.clear(); }
                if (back && !field.empty()) { field.pop_back(); status_.clear(); }
                const bool ctrl=glfwGetKey(native,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS ||
                                glfwGetKey(native,GLFW_KEY_RIGHT_CONTROL)==GLFW_PRESS;
                if (paste && ctrl) {
                    const char* clip=glfwGetClipboardString(native);
                    std::string_view candidate=clip ? std::string_view(clip) : std::string_view{};
                    while (!candidate.empty() && std::string_view(" \r\n\t").find(candidate.front())!=std::string_view::npos)
                        candidate.remove_prefix(1);
                    while (!candidate.empty() && std::string_view(" \r\n\t").find(candidate.back())!=std::string_view::npos)
                        candidate.remove_suffix(1);
                    std::uint64_t ignored=0;
                    if (parseMenuSteamId(candidate,ignored)) { field=candidate; status_.clear(); }
                    else status_="Clipboard needs one Steam ID.";
                }
                for (unsigned i=0;i<10;++i) if (digits[i] && field.size()<17) {
                    field.push_back(static_cast<char>('0'+i));
                    status_.clear();
                }
            }
            if (clicked && viewport.hasPointer()) {
                double x=0,y=0;
                glfwGetCursorPos(native,&x,&y);
                const auto mouse=viewport.toFramebuffer(x,y);
                const auto text=labels(steamEnabled);
                for(unsigned row=0;row<rows(page_);++row) {
                    bool inside=HudStyleLayout::box(text.items[row],HudAnchor::Center,0.f,rowY(row),
                                                    viewport.width,viewport.height).contains(mouse.x,mouse.y);
#ifdef POKER3D_SCREEN_SPRITES
                    if(page_==Page::Title && titleV010_.ready())
                        inside=TitleV010::hit(row,viewport.width,viewport.height,mouse.x,mouse.y);
                    if(page_==Page::Pause && pauseV010_.ready())
                        inside=PauseV010::Layout::make(viewport.width,viewport.height,canInvite_,settingsEnabled()).hit(mouse.x,mouse.y)==row;
#endif
                    if(!rowEnabled(row,steamEnabled) || !inside) continue;
                    selected_=row;
                    const bool editRow=(page_==Page::HostForm && selected_<3) ||
                                       (page_==Page::JoinForm && selected_==0);
                    if (!editRow) request=activate(steamEnabled);
                    break;
                }
            } else if (enter||padEnter) request=activate(steamEnabled);
        }
        if (viewport.valid()) draw(viewport,steamEnabled);
        return request;
    }
};

} // namespace Poker3D