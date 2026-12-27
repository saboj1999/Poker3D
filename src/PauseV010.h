#pragma once
#include "DecoHudArt.h"
#include "HudViewport.h"
#include <Caldera/Engine/Engine.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace Poker3D::PauseV010 {
inline constexpr unsigned resume=0,leave=1,exit=2,invite=3,settingsRow=4,noRow=5;
inline constexpr std::array<unsigned,4> order(bool host) {
    return host ? std::array<unsigned,4>{resume,invite,leave,exit} :
                  std::array<unsigned,4>{resume,leave,exit,noRow};
}
inline constexpr std::array<unsigned,5> settingsOrder(bool host,bool enabled) {
    return host?std::array<unsigned,5>{resume,enabled?settingsRow:noRow,invite,leave,exit}:
                std::array<unsigned,5>{resume,enabled?settingsRow:noRow,leave,exit,noRow};
}
struct Rect {
    float x{},y{},w{},h{};
    constexpr bool contains(float px,float py) const {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
struct Layout {
    float scale{};
    Rect panel{},notice{},settings{};
    std::array<Rect,5> button{}; // legacy action index, never visual index
    static Layout make(int w,int h,bool host,bool settingsEnabled=false) {
        if(w<=0 || h<=0) return {};
        Layout out;
        const auto s=out.scale=std::min(float(h)/1080.f,float(w)/640.f);
        out.panel={50.f*s,float(h)*.5f-323.f*s,504.f*s,(host?703.f:605.f)*s};
        out.notice={out.panel.x,out.panel.y+out.panel.h+27.f*s,out.panel.w,108.f*s};
        out.settings=out.at(32.f,286.f,440.f,65.f);
        if(settingsEnabled)out.button[settingsRow]=out.settings;
        const auto rows=order(host);
        for(unsigned n=0;n<rows.size();++n) if(rows[n]!=noRow)
            out.button[rows[n]]=out.at(32.f,203.f+83.f*float(n==0?0:n+1),440.f,65.f);
        return out;
    }
    Rect at(float x,float y,float w,float h) const {
        return {panel.x+x*scale,panel.y+y*scale,w*scale,h*scale};
    }
    std::optional<unsigned> hit(float x,float y) const {
        for(unsigned i=0;i<button.size();++i) if(button[i].contains(x,y)) return i;
        return {};
    }
};

class View {
public:
    explicit View(Caldera::Engine::Engine& engine):engine_(engine) {
#ifdef POKER3D_SCREEN_SPRITES
        atlas_=engine_.addTexture("hud-pause-v010.png");
        glyphs_=engine_.addTexture(DecoHudArt::glyphAtlas);
        dark_=engine_.addTexture("hud-station-dark-glyphs-v010.png");
#endif
    }
    bool ready() const noexcept {
#ifdef POKER3D_SCREEN_SPRITES
        return atlas_!=INVALID_ID;
#else
        return false;
#endif
    }
    bool settingsReady()const noexcept {
#ifdef POKER3D_SCREEN_SPRITES
        return ready()&&glyphs_!=INVALID_ID;
#else
        return false;
#endif
    }
    void clear() {
#ifdef POKER3D_SCREEN_SPRITES
        for(unsigned i=0;i<count_;++i) engine_.screenSprites().remove(key(i));
        count_=0;
#endif
    }
    // No frame/background artwork: only retained UI over the actual live scene.
    bool draw(const HudViewport& viewport,bool canInvite,unsigned selected,std::string_view status,bool settingsEnabled=false) {
#ifdef POKER3D_SCREEN_SPRITES
        if(!ready() || !viewport.valid()) {clear();return false;}
        const auto l=Layout::make(viewport.width,viewport.height,canInvite,settingsEnabled);
        if(count_ && width_==viewport.width && height_==viewport.height &&
           host_==canInvite && selected_==selected && status_==status && settingsEnabled_==settingsEnabled) return true;
        width_=viewport.width;height_=viewport.height;host_=canInvite;selected_=selected;status_=status;settingsEnabled_=settingsEnabled;
        const auto oldCount=count_;count_=0;
        slice(0,l.panel,l.scale);
        blit(l.at(32,27,440,27),{0,96,440,27});
        blit(l.at(32,71,440,57),{0,130,440,57});
        blit(l.at(32,139,440,30),{0,192,440,30});
        blit(l.at(32,173,440,1),{489,5,4,4});
        for(const auto row:order(canInvite)) {
            if(row==noRow) continue;
            const auto box=l.button[row];
            const bool hot=row==selected;
            slice(hot?2:1,box,l.scale);
            blit({box.x,box.y+12.f*l.scale,box.w,41.f*l.scale},
                 {hot?488.f:0.f,229.f+49.f*float(row),440,41});
        }
        if(settingsEnabled&&glyphs_!=INVALID_ID){
            // Use the exact same pause tile and focused text contrast as the
            // authored rows. The glyph atlas is horizontally generous; set
            // measured row label metrics, not the oversized HUD text scale.
            const bool hot=selected==settingsRow;
            slice(hot&&dark_!=INVALID_ID?2:1,l.settings,l.scale);
            stringCenter("Settings",l.settings,l.scale,hot);
        }else {
            slice(4,l.settings,l.scale);
            blit({l.settings.x,l.settings.y+12.f*l.scale,l.settings.w,41.f*l.scale},
                 {0,558,440,41});
        }
        blit(l.at(32,canInvite?657.f:571.f,440,30),{0,435,440,30});
        if(!status.empty()) {
            slice(3,l.notice,l.scale);
            const auto at=[&](float x,float y,float w,float h) {
                return Rect{l.notice.x+x*l.scale,l.notice.y+y*l.scale,w*l.scale,h*l.scale};
            };
            if(status.find("Steam Overlay is unavailable.")!=status.npos) {
                blit(at(24,14,440,34),{0,477,440,34});
                blit(at(24,51,440,30),{0,515,440,30});
            } else if(glyphs_!=INVALID_ID) {
                // Notices originate from current game/lobby state and need not
                // match a canned string. Bound to two lines/sprite budget.
                stringNotice(status,at(24,17,456,70),l.scale);
            }
        }
        for(unsigned i=count_;i<oldCount;++i) engine_.screenSprites().remove(key(i));
        return count_!=0;
#else
        (void)viewport;(void)canInvite;(void)selected;(void)status;
        return false;
#endif
    }
private:
    Caldera::Engine::Engine& engine_;
#ifdef POKER3D_SCREEN_SPRITES
    std::uint32_t atlas_=INVALID_ID,glyphs_=INVALID_ID,dark_=INVALID_ID;
    unsigned count_{};
    int width_{},height_{};
    bool host_{},settingsEnabled_{};
    unsigned selected_{noRow};
    std::string status_;
    static std::string key(unsigned i) {return "pause.v010."+std::to_string(i);}
    void emit(std::uint32_t texture,Rect b,float u,float v,float u1,float v1) {
        if(b.w<=0.f || b.h<=0.f) return;
        engine_.screenSprites().set(key(count_++),
            {texture,Caldera::Engine::HudAnchor::TopLeft,b.x,b.y,b.w,b.h,u,v,u1,v1});
    }
    void blit(Rect b,Rect px) {
        emit(atlas_,b,(px.x+.5f)/1024.f,(px.y+.5f)/640.f,
             (px.x+px.w-.5f)/1024.f,(px.y+px.h-.5f)/640.f);
    }
    void slice(unsigned tile,Rect b,float s) {
        const float edge=std::min({18.f*s,b.w*.5f,b.h*.5f});
        const float x[]{b.x,b.x+edge,b.x+b.w-edge,b.x+b.w};
        const float y[]{b.y,b.y+edge,b.y+b.h-edge,b.y+b.h};
        const float cut[]{0,18,62,80};
        for(unsigned j=0;j<3;++j) for(unsigned i=0;i<3;++i)
            blit({x[i],y[j],x[i+1]-x[i],y[j+1]-y[j]},
                 {96.f*float(tile)+cut[i],cut[j],cut[i+1]-cut[i],cut[j+1]-cut[j]});
    }
    void stringCenter(std::string_view text,Rect b,float s,bool selected) {
        float advance=0.f;
        for(unsigned char ch:text)advance+=DecoHudArt::advance(ch);
        // Match the baked Pause label's ~98 px width / ~19 px optical
        // height at 1080p; the source glyph cells are 28x35 with loose
        // horizontal advance, so independent scales correct the font metric.
        const float xSize=1.2f*s,ySize=1.6f*s;
        const bool dark=selected&&dark_!=INVALID_ID;
        float x=b.x+(b.w-(advance-2.f)*xSize)*.5f;
        const float y=b.y+(b.h-16.f*ySize)*.5f+DecoHudArt::opticalY*ySize;
        for(unsigned char ch:text){
            auto uv=DecoHudArt::inkGlyph(ch,selected&&!dark?2u:0u);
            if(dark){uv.v*=4.f;uv.v1*=4.f;}
            if(ch!=' ')emit(dark?dark_:glyphs_,{x,y,DecoHudArt::inkWidth(ch)*xSize,16.f*ySize},uv.u,uv.v,uv.u1,uv.v1);
            x+=DecoHudArt::advance(ch)*xSize;
        }
    }
    void stringNotice(std::string_view text,Rect b,float s) {
        float x=b.x,y=b.y;unsigned line=0;
        for(unsigned char ch:text.substr(0,100)) {
            if(ch=='\n' || x+DecoHudArt::advance(ch)*s>b.x+b.w) {
                if(++line==2) break;
                x=b.x;y+=23.f*s;
                if(ch==' ' || ch=='\n')continue;
            }
            if(ch!=' ') {
                const auto uv=DecoHudArt::inkGlyph(ch,3);
                emit(glyphs_,{x,y,DecoHudArt::inkWidth(ch)*s,18.f*s},uv.u,uv.v,uv.u1,uv.v1);
            }
            x+=DecoHudArt::advance(ch)*s;
        }
    }
#endif
};
} // namespace Poker3D::PauseV010
