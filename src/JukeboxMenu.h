#pragma once
#include "CashierRows.h"
#include "Jukebox.h"
#include "GrandStations.h"
#include <GLFW/glfw3.h>

namespace Poker3D {
class JukeboxMenu {
    using Menu=Jukebox::Menu;
    Menu menu_;
    LocalMusic::Player<> music_;
    Jukebox::Mode mode_{};
    JukeboxRoom::Host host_;
    JukeboxRoom::Guest guest_;
    std::uint32_t applied_{};
    std::uint64_t receivedMs_{},hostCommand_{};
    bool missingMatch_{};
    unsigned menuStation_{},playingStation_{};
    static std::uint64_t nowMs() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void applyRoomState(std::span<const LocalMusic::Track> tracks,bool loaded) {
        if(mode_!=Jukebox::Mode::Guest) return;
        const auto& state=guest_.state();
        if(!state.revision || state.revision==applied_) return;
        if(state.id.empty()) {music_.stop(); playingStation_=0; missingMatch_=false; applied_=state.revision; return;}
        if(const auto item=Jukebox::localTrack(tracks,state.id)) {
            const auto elapsed=std::min<std::uint64_t>(JukeboxRoom::maxAge,
                state.elapsedMs+nowMs()-receivedMs_);
            music_.request(*item,static_cast<std::uint32_t>(elapsed));
            playingStation_=state.source;
            missingMatch_=false; applied_=state.revision; return;
        }
        if(!missingMatch_) music_.stop();
        missingMatch_=true;
        if(loaded) applied_=state.revision;
    }
    NeutralHud hud_;
    static Menu::Input input(GLFWwindow* w) {
        const auto down=[&](int k){return glfwGetKey(w,k)==GLFW_PRESS;};
        return {down(GLFW_KEY_UP),down(GLFW_KEY_DOWN),down(GLFW_KEY_ENTER),down(GLFW_KEY_ESCAPE),
                glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS,{}};
    }
    static void cursor(GLFWwindow* w,std::optional<Menu::Cursor> mode) {
        if(mode) glfwSetInputMode(w,GLFW_CURSOR,*mode==Menu::Cursor::Captured?GLFW_CURSOR_DISABLED:
                             *mode==Menu::Cursor::Hidden?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
    }
public:
    struct HiddenInput { Menu::Input keys; std::span<const LocalMusic::Track> tracks; };
    explicit JukeboxMenu(Caldera::Engine::Engine& engine) : hud_(engine) {}
    void setMode(Jukebox::Mode mode) {
        mode_=mode; host_={}; guest_={}; applied_=0; receivedMs_=0; missingMatch_=false;
        hostCommand_=0; menuStation_=playingStation_=0;
        music_.stop();
    }
    JukeboxRoom::State roomState() const {return host_.snapshot(nowMs());}
    bool acceptRoomState(std::string_view bytes) {
        if(mode_!=Jukebox::Mode::Guest || !guest_.accept(bytes)) return false;
        receivedMs_=nowMs();
        return true;
    }
    bool active() const {return menu_.panel()!=nullptr;}
    void setListener(glm::vec3 player,bool inside,bool casino=false) noexcept {
        const auto source=GrandStations::prop(casino,GrandStations::Jukebox,casino?playingStation_:0u).center();
        // In solo the booth volume represents source power. Network volume remains the
        // existing local listening control until the host protocol carries a source setting.
        const unsigned power=mode_==Jukebox::Mode::Solo ? music_.gain().percent : 100u;
        music_.setProximity(LocalMusic::proximityPercent(player.x-source.x,player.z-source.z,inside,power,mode_==Jukebox::Mode::Solo));
    }
    void hide(GLFWwindow* w) {
        music_.stop();
        cursor(w,menu_.close(input(w)).cursor);
        const HudViewport view(w);
        hud_.draw(view.width,view.height,false);
    }
    bool tick(GLFWwindow* window,bool eligible,bool aimed,bool openPressed,unsigned station=0,const HiddenInput* testInput=nullptr) {
        const auto catalog=music_.catalog();
        const auto tracks=testInput?testInput->tracks:(catalog?std::span<const LocalMusic::Track>(*catalog):std::span<const LocalMusic::Track>{});
        applyRoomState(tracks,catalog!=nullptr);
        if(mode_==Jukebox::Mode::Host && music_.finished(hostCommand_)) {
            hostCommand_=0; host_.select({},nowMs());
        }
        const HudViewport view(window);
        const bool focused=testInput || glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        auto in=testInput?testInput->keys:input(window);
        if(menu_.panel() && view.hasPointer()) {
            std::array<std::string,Menu::maxActions> text;
            std::array<std::string_view,Menu::maxActions> labels;
            const auto& actions=menu_.panel()->actions;
            const auto gain=music_.gain();
            for(std::size_t i=0;i<actions.size();++i) {
                text[i]=Jukebox::actionLabel(actions[i],gain);
                labels[i]=text[i];
            }
            double x=0,y=0; glfwGetCursorPos(window,&x,&y);
            const auto mouse=view.toFramebuffer(x,y);
            if(const auto i=BoothRows::hit({labels.data(),actions.size()},mouse.x,mouse.y,view.width,view.height))
                in.hovered=actions[*i].id;
        }
        auto result=active() && (!eligible || !focused)?menu_.close(in):menu_.update(in);
        cursor(window,result.cursor);
        if(!active() && !result.consumeGameplay && eligible && aimed && focused && openPressed) {
            const int old=glfwGetInputMode(window,GLFW_CURSOR);
            if(const auto opened=menu_.open(Jukebox::panel(tracks,mode_),old==GLFW_CURSOR_DISABLED?Menu::Cursor::Captured:
                    old==GLFW_CURSOR_HIDDEN?Menu::Cursor::Hidden:Menu::Cursor::Normal,in)) {
                menuStation_=station; result=*opened; cursor(window,result.cursor);
            }
        }
        if(result.activated==Jukebox::close) {
            result=menu_.close(in);
            cursor(window,result.cursor);
        } else if(result.activated==Jukebox::stopTrack && mode_!=Jukebox::Mode::Guest) {
            music_.stop();
            if(mode_==Jukebox::Mode::Host) {hostCommand_=0; host_.select({},nowMs());}
        } else if(result.activated==Jukebox::volume) {
            music_.cycleVolume();
        } else if(result.activated==Jukebox::mute) {
            music_.toggleMute();
        } else if(result.activated && *result.activated>=Jukebox::firstTrack) {
            const auto item=*result.activated-Jukebox::firstTrack+1;
            if(item<=tracks.size() && mode_!=Jukebox::Mode::Guest &&
               (mode_==Jukebox::Mode::Solo || (!tracks[item-1].id.empty() && host_.select(tracks[item-1].id,nowMs(),menuStation_)))) {
                playingStation_=menuStation_;
                if(!testInput) hostCommand_=music_.request(item);
            }
        }
        if(const auto* panel=menu_.panel()) {
            using Tone=NeutralHud::Tone;
            const auto row=[&](std::string id,std::string label,std::size_t i,Tone tone) {
                hud_.set(std::move(id),std::move(label),Caldera::Engine::HudAnchor::Center,0.f,BoothRows::offset(i),tone);
            };
            row("jukebox.title",panel->title,0,Tone::Emphasis);
            row("jukebox.now",missingMatch_?"Room track unavailable locally":
                Jukebox::nowPlaying(music_.status(),tracks),1,Tone::Normal);
            const auto gain=music_.gain();
            for(std::size_t i=0;i<panel->actions.size();++i) {
                const auto& action=panel->actions[i];
                row("jukebox.row."+std::to_string(i),Jukebox::actionLabel(action,gain),i+2,
                    menu_.focus()==action.id?Tone::Emphasis:Tone::Normal);
            }
            row("jukebox.status",panel->text,panel->actions.size()+2,Tone::Normal);
        }
        hud_.draw(view.width,view.height,active());
        return result.consumeGameplay;
    }
};
}
