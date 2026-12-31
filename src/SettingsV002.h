#pragma once
#include "SettingsState.h"
#include "HudViewport.h"
#include "DecoHudArt.h"
#ifdef POKER3D_SCREEN_SPRITES
#include <Caldera/Engine/ScreenSprites.h>
#include <Caldera/Engine/Engine.h>
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#endif
namespace Poker3D::SettingsV002 {
struct Rect {
    float x{},y{},w{},h{};
    constexpr bool contains(float px,float py)const{return w>0&&h>0&&px>=x&&py>=y&&px<x+w&&py<y+h;}
};
struct Layout {
    float s{},ox{},oy{};
    static Layout make(int w,int h){
        const float s=std::max(0.f,std::min(static_cast<float>(w)/1600.f,static_cast<float>(h)/900.f));
        return {s,(w-1600.f*s)*.5f,(h-900.f*s)*.5f};
    }
    constexpr Rect fit(Rect r)const{return {ox+r.x*s,oy+r.y*s,r.w*s,r.h*s};}
    constexpr bool compact()const{return s<.65f;}
    static constexpr Rect bounds(Focus f){
        if(f>=Focus::Display&&f<=Focus::Accessibility)return {124,196+66.f*static_cast<float>(f),225,52};
        switch(f){
        case Focus::Previous:return {1253,304,100,45};
        case Focus::Next:return {1365,304,111,45};
        case Focus::Volume:return {1200,401,275,45};
        case Focus::Mute:return {1326,498,150,45};
        case Focus::Back:return {1050,778,108,45};
        case Focus::Reset:return {1172,778,126,45};
        case Focus::Apply:return {1312,778,164,45};
        case Focus::Cancel:return {575,494,145,58};
        case Focus::Discard:return {735,494,145,58};
        case Focus::ApplyBack:return {895,494,150,58};
        default:return {};
        }
    }
    Focus hit(const Model& model,float x,float y)const{
        if(s<=0)return Focus::None;
        for(const auto f:model.order()) if(fit(bounds(f)).contains(x,y))return f;
        return Focus::None;
    }
    unsigned slider(float x)const{
        if(s<=0)return 100;
        const float t=std::clamp((x-ox)/s-1209.f,0.f,176.f)/176.f;
        return quantize(25u+static_cast<unsigned>(75.f*t+.5f));
    }
};

#ifdef POKER3D_SCREEN_SPRITES
class View {
    using Anchor=Caldera::Engine::HudAnchor;
    using Tile=DecoHudArt::Tile;
    Caldera::Engine::Engine& engine_;
    decltype(std::declval<Caldera::Engine::Engine&>().addTexture("")) atlas_,glyphs_;
    unsigned count_=0,previous_=0;
    Layout l_{};
    static std::string key(unsigned i){
        const auto n=std::to_string(i);
        return "zz.settings.v002."+std::string(n.size()<5?5-n.size():0,'0')+n;
    }
    void raw(decltype(atlas_) tex,Rect b,InventoryTileUv uv){
        if(!ready()||b.w<=0||b.h<=0)return;
        b=l_.fit(b); engine_.screenSprites().set(key(count_++),{tex,Anchor::TopLeft,b.x,b.y,b.w,b.h,uv.u,uv.v,uv.u1,uv.v1});
    }
    void frame(Rect b,Tile tile){
        DecoHudArt::slice(tile,b.x,b.y,b.w,b.h,1.f,[&](float x,float y,float w,float h,float u,float v,float u1,float v1){
            raw(atlas_,{x,y,w,h},{u,v,u1,v1});
        });
    }
    // Same authored glyph metrics as the other Deco overlays; only ASCII source glyphs.
    void label(Rect b,std::string_view str,float size=1.f,unsigned tone=0,bool center=false,bool right=false){
        float advance=0;for(const unsigned char c:str)advance+=DecoHudArt::advance(c);
        const auto ink=std::max(1.f,advance-2.f);
        size=std::min({size,b.w/ink,b.h/17.f});
        if(size<=0)return;
        float x=b.x+(center?(b.w-ink*size)*.5f:right?b.w-ink*size:0.f);
        const float y=b.y+(b.h-16.f*size)*.5f+DecoHudArt::opticalY*size;
        for(const unsigned char c:str){
            if(c!=' ')raw(glyphs_,{x,y,DecoHudArt::inkWidth(c)*size,16.f*size},DecoHudArt::inkGlyph(c,tone));
            x+=DecoHudArt::advance(c)*size;
        }
    }
    void button(const Model& m,Focus f,std::string_view text,bool active=false){
        const auto b=Layout::bounds(f);const bool usable=m.enabled(f);
        const auto tile=!usable?Tile::BtnDisabled:m.focus()==f?Tile::BtnFocus:active?Tile::BtnPressed:Tile::BtnNormal;
        frame(b,tile);
        const float inset=l_.compact()?4.f:7.f;
        label({b.x+inset,b.y,b.w-2*inset,b.h},text,l_.compact()?1.9f:1.35f,usable?active||m.focus()==f?2u:0u:1u,true);
    }
    void rule(float x,float y,float w) {raw(atlas_,{x,y,w,2},DecoHudArt::uv(Tile::Track));}
    void row(unsigned i,std::string_view title,std::string_view sub) {
        const float y=280+i*97.f;
        rule(402,y,1074);
        label({402,y+11,765,38},title,l_.compact()?2.f:1.5f);
        if(!l_.compact())label({402,y+49,780,28},sub,1.f,1);
    }
    void field(unsigned i,std::string_view value){
        const auto b=l_.compact()?Rect{1248.f,302+i*97.f,228.f,45.f}:Rect{1304.f,302+i*97.f,172.f,45.f};
        frame(b,Tile::BtnDisabled);label({b.x+6,b.y,b.w-12,b.h},value,l_.compact()?1.9f:1.15f,1,true);
    }
    void subheading(std::string_view text,float fullSize=1.1f) {
        label({402,l_.compact()?238.f:240.f,1060,l_.compact()?34.f:30.f},text,l_.compact()?1.9f:fullSize,1);
    }
    static constexpr std::string_view focusName(Focus f) {
        constexpr std::array<std::string_view,15> names{"Display","Audio","Controls","Access","Prev","Next","Volume","Mute","Back","Reset","Apply","Cancel","Discard","Apply back","None"};
        return names[static_cast<unsigned>(f)];
    }
    void focusWitness(const Model& m) {
        // A textual witness supplements the unchanged themed focus outline;
        // selected category and keyboard focus can differ.
        if(l_.compact()) {
            label({124,460,225,34},"FOCUS",1.9f,2);
            label({124,498,225,34},focusName(m.focus()),1.9f,0);
        } else {
            label({124,460,225,36},std::string("Focus: ")+std::string(focusName(m.focus())),1.2f,2);
        }
    }
    void controls(){
        constexpr std::array<std::string_view,10> actions{"Move","Sprint","Jump","Crouch","Interact / sit","Inventory","Throw held item","Change camera","Pause / close menu","Remapping (future)"};
        constexpr std::array<std::string_view,10> keys{"W A S D","SHIFT","SPACE","CTRL","E","I","G","V","ESC","Locked"};
        for(unsigned i=0;i<actions.size();++i){
            const float x=402+552.f*float(i%2),y=278+78.f*float(i/2);
            rule(x,y,522);
            const auto action=l_.compact()&&i==8?std::string_view{"Pause / back"}:l_.compact()&&i==9?std::string_view{"Remap keys"}:actions[i];
            label({x,y+7,321,47},action,l_.compact()?1.9f:1.35f);
            frame({x+339,y+14,183,40},i==9?Tile::BtnDisabled:Tile::BtnNormal);
            label({x+346,y+14,169,40},keys[i],l_.compact()?1.9f:1.3f,i==9?1u:0u,true);
        }
    }
public:
    explicit View(Caldera::Engine::Engine& e):engine_(e),atlas_(e.addTexture(DecoHudArt::atlas)),glyphs_(e.addTexture(DecoHudArt::glyphAtlas)){}
    bool ready()const{return atlas_!=INVALID_ID&&glyphs_!=INVALID_ID;}
    void clear(){for(unsigned i=0;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=count_=0;}
    bool draw(const HudViewport& viewport,const Model& m){
        if(!ready()||!viewport.valid()){clear();return false;}
        l_=Layout::make(viewport.width,viewport.height);count_=0;
        frame({90,65,1420,770},Tile::Panel);
        label({124,l_.compact()?77.f:89.f,850,l_.compact()?34.f:24.f},"WHITE HOUSE / POKER3D",l_.compact()?1.9f:1.1f,2);
        label({124,114,920,49},"Settings",2.35f);
        label({1144,115,332,40},"LOCAL SESSION",l_.compact()?1.9f:1.25f,2,false,true);
        rule(124,170,1352);
        button(m,Focus::Display,"Display",m.category()==Category::Display);
        button(m,Focus::Audio,"Audio",m.category()==Category::Audio);
        button(m,Focus::Controls,"Controls",m.category()==Category::Controls);
        button(m,Focus::Accessibility,l_.compact()?"Access":"Accessibility",m.category()==Category::Accessibility);
        focusWitness(m);
        if(!l_.compact()){
            label({130,507,216,29},"Local settings",1.2f);
            label({130,542,216,24},"Jukebox controls",.95f,1);
            label({130,568,216,24},"Local session only",.95f,1);
            label({130,594,216,24},"No device changes",.95f,1);
            label({130,620,216,24},"No host changes",.95f,1);
            label({130,646,216,24},"Other options: locked",.95f,2);
        }
        switch(m.category()){
        case Category::Audio:{
            label({402,194,1060,47},"Audio",2.f);
            subheading(l_.compact()?"Local jukebox session":"Only your current local jukebox session",1.15f);
            const auto station=m.count()?std::to_string(m.station()+1)+" / "+std::to_string(m.count())+"  "+m.gain().name:"No cabinet available";
            row(0,"Jukebox cabinet",station);
            // On small screens never hide which actual cabinet is being changed.
            if(l_.compact())label({402,328,810,34},station,1.9f,1);
            button(m,Focus::Previous,"Prev");button(m,Focus::Next,"Next");
            row(1,l_.compact()?"Jukebox volume: "+std::to_string(m.gain().volume)+"%":"Jukebox volume","25-100%, five-point steps; default 100%.");
            const auto vb=Layout::bounds(Focus::Volume);
            if(m.focus()==Focus::Volume)frame(vb,Tile::BtnFocus);
            const float trackX=1209,trackW=176,cy=423,t=float(m.gain().volume-25)/75.f;
            raw(atlas_,{trackX,cy-4,trackW,8},DecoHudArt::uv(Tile::Track));
            if(t>0)raw(atlas_,{trackX,cy-4,trackW*t,8},DecoHudArt::uv(Tile::Fill));
            raw(atlas_,{trackX+trackW*t-11,cy-11,22,22},DecoHudArt::uv(Tile::Thumb));
            if(!l_.compact())label({1390,405,86,35},std::to_string(m.gain().volume)+"%",1.2f,0,true);
            row(2,"Mute jukebox","Mute retains the selected cabinet's saved session gain.");
            button(m,Focus::Mute,m.gain().muted?"Muted":l_.compact()?"On":"Audible",m.gain().muted);
            row(3,"Sound effects / turn cue","Existing launch mute flags only; live mixer not wired.");
            field(3,l_.compact()?"Launch":"Launch only");
            label({402,l_.compact()?677.f:682.f,1073,l_.compact()?34.f:29.f},std::to_string(m.gain().muted?0:m.gain().volume)+(l_.compact()?"% effective. Local sound only.":"% effective. Online: local sound only."),l_.compact()?1.9f:1.1f,2);
            if(!l_.compact())label({402,713,1073,23},"Cabinet gain also changes range. Shared track selection is unchanged.",1.f,1);
            break;}
        case Category::Display:
            label({402,194,1060,47},"Display",2.f);
            subheading(l_.compact()?"Reference only. Not wired.":"Reference only. Device settings not wired.");
            row(0,"Current window","Current framebuffer size, read from the actual window.");
            field(0,std::to_string(viewport.width)+"x"+std::to_string(viewport.height));
            row(1,"Display mode","Windowed / borderless / fullscreen requires matched engine support.");field(1,"Future");
            row(2,"Resolution","Monitor mode list and safe confirm/revert not wired.");field(2,"Future");
            row(3,"VSync / frame cap","No player control implemented.");field(3,"Future");
            label({402,693,1073,38},"No device settings are changed here.",l_.compact()?1.9f:1.2f,2);break;
        case Category::Controls:
            label({402,194,1060,47},"Controls",2.f);
            subheading(l_.compact()?"Fixed keys. No rebinding.":"Confirmed fixed bindings. Rebinding is not implemented.");
            controls();
            label({402,693,1073,38},l_.compact()?"See each game for its controls.":"Table-specific prompts remain at each game.",l_.compact()?1.9f:1.15f,2);break;
        case Category::Accessibility:
            label({402,194,1060,47},"Accessibility",2.f);
            subheading(l_.compact()?"Future features. Not active.":"Future features. Locked until implemented.");
            row(0,"Interface scale","Proposed HUD / menu multiplier.");field(0,"Future");
            row(1,"Text size","Proposed readable labels.");field(1,"Future");
            row(2,"High contrast","Proposed color setting.");field(2,"Future");
            row(3,"Reduced motion","Decoration transitions only, not game timing.");field(3,"Future");
            label({402,693,1073,38},l_.compact()?"No accessibility toggles active.":"No accessibility toggles are active in this build.",l_.compact()?1.9f:1.15f,2);break;
        }
        rule(124,760,1352);
        label({134,778,884,43},l_.compact()?"TAB focus  ENTER select  ESC back":"TAB focus  ARROWS move/adjust  ENTER select  ESC back",l_.compact()?1.9f:1.1f,1);
        button(m,Focus::Back,"Back");button(m,Focus::Reset,l_.compact()?"Reset":"Reset Audio");button(m,Focus::Apply,"Apply");
        if(m.dirty())label({820,l_.compact()?724.f:729.f,656,l_.compact()?34.f:31.f},"Changes staged",l_.compact()?1.9f:1.f,2,false,true);
        if(m.modal()){
            frame({520,320,560,260},Tile::Panel);
            label({550,339,500,49},"Unsaved changes",2.f);
            label({550,396,500,54},"Apply, discard or return.",l_.compact()?1.9f:1.4f,1);
            button(m,Focus::Cancel,"Cancel");button(m,Focus::Discard,"Discard");button(m,Focus::ApplyBack,l_.compact()?"Apply":"Apply & Back");
        }
        for(unsigned i=count_;i<previous_;++i)engine_.screenSprites().remove(key(i));previous_=count_;
        return true;
    }
};
#endif
}
