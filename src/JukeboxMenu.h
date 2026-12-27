#pragma once
#include "StationV010.h"
#include "Jukebox.h"
#include "JukeboxStations.h"
#include "SettingsState.h"
#include <GLFW/glfw3.h>

namespace Poker3D {
class JukeboxMenu {
    using Menu=Jukebox::Menu;
    Menu menu_;
    using Player=LocalMusic::Player<>;
    Player catalogPlayer_;
    std::span<const JukeboxStations::Station> stations_;
    std::array<std::unique_ptr<Player>,JukeboxRoom::sources> players_{};
    std::array<LocalMusic::Volume,JukeboxRoom::sources> gains_{};
    std::array<LocalMusic::StereoGain,JukeboxRoom::sources> spatial_{};
    glm::vec3 listener_{};
    Player& stream(unsigned side) {
        auto& p=players_.at(side);
        if(!p) {
            p=std::make_unique<Player>(catalogPlayer_);
            p->setSpatial(spatial_[side]);
        }
        return *p;
    }
    void stop(unsigned side) {if(auto& p=players_.at(side);p) p->stop();}
    void stopAll(){for(unsigned i=0;i<stations_.size();++i) stop(i);}
    LocalMusic::Status status(unsigned side) const {
        const auto& p=players_.at(side);
        return p?p->status():LocalMusic::Status{};
    }
    Jukebox::Mode mode_{};
    JukeboxRoom::Host host_;
    JukeboxRoom::Guest guest_;
    std::array<std::uint32_t,JukeboxRoom::sources> applied_{};
    std::array<std::uint64_t,JukeboxRoom::sources> receivedMs_{},hostCommand_{};
    std::array<bool,JukeboxRoom::sources> guestStreaming_{};
    std::array<bool,JukeboxRoom::sources> missingMatch_{};
    unsigned menuStation_{};
    static std::uint64_t nowMs() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void service() {
        const auto now=nowMs();
        if(mode_==Jukebox::Mode::Guest) {
            const auto catalog=catalogPlayer_.catalog();
            for(unsigned side=0;side<stations_.size();++side) {
                const auto& state=guest_.state(stations_[side].wireSource);
                if(!state.revision) continue;
                if(state.id.empty()) {
                    if(guestStreaming_[side]) stop(side);
                    guestStreaming_[side]=false;missingMatch_[side]=false;applied_[side]=state.revision;
                    continue;
                }
                if(!catalog) continue;
                const auto item=Jukebox::localTrack(*catalog,state.id);
                missingMatch_[side]=!item.has_value();
                const bool audible=spatial_[side].left || spatial_[side].right;
                if(!item || !audible) {
                    if(guestStreaming_[side]) stop(side);
                    guestStreaming_[side]=false;
                    continue;
                }
                if(guestStreaming_[side] && state.revision==applied_[side]) continue;
                const auto elapsed=std::min<std::uint64_t>(JukeboxRoom::maxAge,
                    state.elapsedMs+now-receivedMs_[side]);
                stream(side).request(*item,static_cast<std::uint32_t>(elapsed));
                guestStreaming_[side]=true;applied_[side]=state.revision;
            }
        } else if(mode_==Jukebox::Mode::Host) {
            for(unsigned side=0;side<stations_.size();++side)
                if(auto& p=players_[side];p && p->finished(hostCommand_[side])) {
                    hostCommand_[side]=0;host_.select({},now,stations_[side].wireSource);
                }
        }
    }
    using Rect=StationV010::Rect;
    using Tone=StationV010::Tone;
    using Align=StationV010::Align;
    using Cell=StationV010::Cell;
    StationV010::Skin skin_;
    bool sliderHeld_=false,pointerWas_=false;
    std::array<int,4> previousSize_{};
    static constexpr Rect volumeTrack{-191.f,13.f,382.f,26.f};
    static bool isTrack(const Menu::Action& a) {return a.id>=Jukebox::firstTrack && a.id<Jukebox::stopTrack;}
    static Rect actionBounds(const Menu::Action& a,unsigned trackIndex) {
        if(a.id==Jukebox::volume) return volumeTrack;
        if(a.id==Jukebox::mute) return {-191.f,45.f,236.f,40.f};
        if(a.id==Jukebox::close) return {57.f,45.f,134.f,40.f};
        if(a.id==Jukebox::stopTrack) return {91.f,149.f,100.f,30.f};
        return {-191.f,187.f+38.f*float(trackIndex),382.f,31.f};
    }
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
    explicit JukeboxMenu(Caldera::Engine::Engine& engine,bool casino=false)
        : stations_(JukeboxStations::layout(casino)),skin_(engine,"jukebox.v010.") {
        spatial_.fill({0,0});
    }
    unsigned sourceCount() const {return static_cast<unsigned>(stations_.size());}
    void setMode(Jukebox::Mode mode) {
        mode_=mode; host_={}; guest_={}; applied_={}; receivedMs_={}; missingMatch_={};
        hostCommand_={}; menuStation_=0;
        guestStreaming_={};stopAll();
    }
    JukeboxRoom::State roomState(unsigned side) const {return host_.snapshot(nowMs(),stations_[side].wireSource);}
    bool acceptRoomState(std::string_view bytes) {
        if(mode_!=Jukebox::Mode::Guest) return false;
        const auto side=JukeboxStations::acceptState(guest_,stations_,bytes);
        if(!side) return false;
        receivedMs_[*side]=nowMs();
        return true;
    }
    SettingsV002::Snapshot settingsGains() const {
        return SettingsV002::readGains(stations_.size(),[&](unsigned side)->const auto& {return gains_[side];},[&](unsigned side){return stations_[side].name;});
    }
    void applySettingsGains(const SettingsV002::Snapshot& snapshot) {
        // Single local menu/input producer; never select room tracks or send state.
        SettingsV002::applyGains(snapshot,stations_.size(),[&](unsigned side)->auto& {return gains_[side];});
    }
    bool active() const {return menu_.panel()!=nullptr;}
    void setListener(glm::vec3 eye,glm::vec3 facing,bool inside) {
        listener_=eye;
        const auto flat=glm::vec2(facing.x,facing.z);
        const auto right=glm::length(flat)>.001f?glm::normalize(glm::vec2(-flat.y,flat.x)):glm::vec2(1.f,0.f);
        for(unsigned side=0;side<stations_.size();++side) {
            const auto& station=stations_[side];
            const auto source=station.prop.center();
            const auto delta=glm::vec2(source.x-eye.x,source.z-eye.z);
            const auto distance=glm::length(delta);
            const auto pan=distance>.08f?glm::dot(delta/distance,right)*std::min(distance/2.f,1.f):0.f;
            const unsigned power=gains_[side].effective();
            const auto falloff=LocalMusic::proximityPercent(delta.x,delta.y,
                inside && JukeboxStations::sharesRoom(station,eye),power);
            spatial_[side]=LocalMusic::spatialStereo((falloff*power+50u)/100u,pan);
            if(auto& p=players_[side];p) p->setSpatial(spatial_[side]);
        }
        service(); // also while seated at another game or outside audible range
    }
    void hide(GLFWwindow* w) {
        guestStreaming_={};stopAll();
        cursor(w,menu_.close(input(w)).cursor);
        const HudViewport view(w);
        sliderHeld_=false;skin_.begin(view);skin_.end();
    }
    bool tick(GLFWwindow* window,bool eligible,bool aimed,bool openPressed,unsigned station=0,const HiddenInput* testInput=nullptr) {
        const auto catalog=catalogPlayer_.catalog();
        const auto tracks=testInput?testInput->tracks:(catalog?std::span<const LocalMusic::Track>(*catalog):std::span<const LocalMusic::Track>{});
        const HudViewport view(window);
        if(!testInput && active() && !JukeboxStations::near(stations_[menuStation_],listener_)) eligible=false;
        const bool focused=testInput || glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0;
        auto in=testInput?testInput->keys:input(window);
        const std::array<int,4> size{view.width,view.height,view.logicalWidth,view.logicalHeight};
        const bool resized=previousSize_!=size;previousSize_=size;
        const bool rawDown=in.pointerDown;
        const bool inside=eligible&&focused&&active()&&view.hasPointer()&&!resized;
        if(!inside||!rawDown||in.back) sliderHeld_=false;
        if(inside&&!testInput) {
            double x=0,y=0;glfwGetCursorPos(window,&x,&y);
            const auto mouse=view.toFramebuffer(x,y);
            unsigned trackIndex=0;
            for(const auto& a:menu_.panel()->actions) {
                const auto r=StationV010::fit(view,actionBounds(a,trackIndex));
                if(r.contains(mouse)) in.hovered=a.id;
                if(isTrack(a)) ++trackIndex;
            }
            if(rawDown&&!pointerWas_&&in.hovered==Jukebox::volume) sliderHeld_=true;
            if(sliderHeld_) {
                const auto rail=StationV010::fit(view,volumeTrack);
                const float t=std::clamp((mouse.x-rail.x)/rail.w,0.f,1.f);
                gains_[menuStation_].set(25u+5u*static_cast<unsigned>(t*15.f+.5f));
                // The rail uses direct drag. Don't also send its release to the SDK;
                // keyboard Enter on the same action still cycles approved steps.
                in.pointerDown=false;
            }
        }
        if(resized&&active()&&!testInput) in.hovered.reset();
        pointerWas_=rawDown;
        skin_.track(in,menu_.panel(),!inside);
        auto result=active() && (!eligible || !focused)?menu_.close(in):menu_.update(in);
        cursor(window,result.cursor);
        if(!active() && !result.consumeGameplay && eligible && aimed && focused && openPressed && station<stations_.size()) {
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
            stop(menuStation_);
            if(mode_==Jukebox::Mode::Host) {hostCommand_[menuStation_]=0;host_.select({},nowMs(),stations_[menuStation_].wireSource);}
        } else if(result.activated==Jukebox::volume) {
            gains_[menuStation_].cycle();
        } else if(result.activated==Jukebox::mute) {
            gains_[menuStation_].toggleMute();
        } else if(result.activated && *result.activated>=Jukebox::firstTrack) {
            const auto item=*result.activated-Jukebox::firstTrack+1;
            if(item<=tracks.size() && mode_!=Jukebox::Mode::Guest &&
               (mode_==Jukebox::Mode::Solo || (!tracks[item-1].id.empty() && host_.select(tracks[item-1].id,nowMs(),stations_[menuStation_].wireSource)))) {
                if(!testInput) hostCommand_[menuStation_]=stream(menuStation_).request(item);
            }
        }
        skin_.begin(view);
        if(const auto* panel=menu_.panel()) {
            const auto trackCount=static_cast<unsigned>(std::count_if(panel->actions.begin(),panel->actions.end(),isTrack));
            const bool showStop=std::any_of(panel->actions.begin(),panel->actions.end(),
                [](const auto& a){return a.id==Jukebox::stopTrack;});
            const float extended=showStop || trackCount?59.f+38.f*trackCount:0.f;
            skin_.box({-212.f,-161.f,432.f,305.f+extended},Cell::Shadow);
            skin_.box({-215.f,-165.f,430.f,300.f+extended},Cell::Panel);
            skin_.label({-188.f,-155.f,237.f,42.f},"Jukebox",Tone::Ivory,1.65f);
            skin_.label({63.f,-152.f,125.f,36.f},"Esc Close",Tone::Muted,.87f,Align::Right);
            skin_.label({-188.f,-103.f,376.f,29.f},"Now playing",Tone::Muted,.88f);
            auto now=missingMatch_[menuStation_]?std::string("Room track unavailable locally"):
                Jukebox::nowPlaying(status(menuStation_),tracks);
            if(mode_==Jukebox::Mode::Guest && now=="Now Playing: None")
                if(const auto item=Jukebox::localTrack(tracks,guest_.state(stations_[menuStation_].wireSource).id))
                    now=tracks[*item-1].title;
            if(now=="Now Playing: None") now="Nothing playing";
            else if(now.starts_with("Now Playing: ")) now.erase(0,13);
            skin_.label({-188.f,-74.f,376.f,32.f},now,Tone::Ivory,1.42f);
            skin_.solid({-191.f,-29.f,382.f,1.5f},Cell::Line);
            const auto gain=gains_[menuStation_].get();
            skin_.label({-189.f,-20.f,220.f,35.f},"Your volume",Tone::Muted,1.02f);
            skin_.label({99.f,-20.f,89.f,35.f},std::to_string(gain.percent)+"%",Tone::Ivory,1.12f,Align::Right);
            unsigned trackIndex=0;
            for(const auto& a:panel->actions) {
                const auto r=actionBounds(a,trackIndex);
                const bool hot=menu_.focus()==a.id||in.hovered==a.id||skin_.pressed(a.id);
                if(a.id==Jukebox::volume) skin_.slider(r,gain.percent,hot||sliderHeld_);
                else skin_.button(r,Jukebox::actionLabel(a,gain),a.enabled,hot);
                if(isTrack(a)) ++trackIndex;
            }
            std::string caption(stations_[menuStation_].name);
            if(!panel->text.empty()) caption+=" / "+panel->text;
            skin_.label({-185.f,90.f,370.f,28.f},caption,Tone::Muted,.86f,Align::Center);
            if(showStop||trackCount) {
                skin_.solid({-191.f,136.f,382.f,1.5f},Cell::Line);
                skin_.label({-188.f,149.f,270.f,30.f},"Tracks",Tone::Gold,1.04f);
            }
        }
        skin_.end();
        return result.consumeGameplay;
    }
};
}
