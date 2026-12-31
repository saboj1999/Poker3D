#pragma once
#include "HudViewport.h"
#include "TableHudFade.h"
#include "DecoHudArt.h"
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#ifdef POKER3D_SCREEN_HUD
#include <Caldera/Engine/ScreenHud.h>
#endif
#ifdef POKER3D_SCREEN_SPRITES
#include <Caldera/Engine/ScreenSprites.h>
#endif

namespace Poker3D {
// Shared physical vertical slots for the poker-only strips and showdown card.
// Preserve the same reserve even when one wide action label needs shrinkage.
namespace PokerStripLayout {
inline constexpr float actionInset=118.f, utilityInset=48.f, rowHeight=56.f, gap=12.f;
inline float scale(int width,int height) {
    return std::min({std::max(HudViewport::scale(width,height),.75f),width/1100.f,height/232.f});
}
inline float resultBottom(int width,int height) {
    return float(height)-(actionInset+rowHeight+gap)*scale(width,height);
}
}
namespace BlackjackStripLayout {
inline float scale(int width,int height) {
    return std::min({std::max(HudViewport::scale(width,height),.8f),width/900.f,height/232.f});
}
}
#ifdef POKER3D_SCREEN_HUD
using Caldera::Engine::HudAnchor;

// Coordinates are in 1080p design pixels relative to an anchor. Text cells,
// padding, and offsets scale together; small/narrow windows use tighter cells.
namespace HudStyleLayout {
inline constexpr float glyphWidth=10.f, glyphHeight=16.f;
inline constexpr float letterAdvance=14.f, spaceAdvance=12.f, lineAdvance=24.f;
inline constexpr float padX=14.f, padY=10.f;
constexpr float advance(char c,bool deco=false) {
    return deco?DecoHudArt::advance(static_cast<unsigned char>(c)):c==' '?spaceAdvance:letterAdvance;
}
constexpr float textWidth(std::string_view text,bool deco=false) {
    float w=0.f;
    for(const char c:text) w+=advance(c,deco);
    return w;
}
inline constexpr float walletBadgeWidth=264.f;
struct Box {
    float x,y,w,h,scale;
    bool operator==(const Box&) const=default;
    bool contains(float px,float py) const { return px>=x && px<x+w && py>=y && py<y+h; }
};
inline Box box(std::string_view text,HudAnchor anchor,float dx,float dy,int width,int height,float prefixWidth=0.f,bool deco=false,float minimumWidth=0.f) {
    const float viewportScale=HudViewport::scale(width,height);
    float lineWidth=0.f,longest=0.f;
    size_t rows=1;
    for(char c:text) {
        if(c=='\n') { longest=std::max(longest,lineWidth); lineWidth=0.f; ++rows; }
        else lineWidth+=advance(c,deco);
    }
    const float contentWidth=std::max(minimumWidth,2*padX+prefixWidth+std::max(longest,lineWidth));
    const float contentHeight=2*padY+glyphHeight+lineAdvance*(rows-1);
    const float scale=std::min({viewportScale,width/contentWidth,height/contentHeight});
    const float w=contentWidth*scale,h=contentHeight*scale;
    float x=dx*scale,y=dy*scale;
    if(anchor==HudAnchor::TopRight || anchor==HudAnchor::BottomRight) x+=width-w;
    if(anchor==HudAnchor::BottomLeft || anchor==HudAnchor::BottomRight) y+=height-h;
    if(anchor==HudAnchor::Center) { x+=(width-w)*.5f; y+=(height-h)*.5f; }
    return {std::clamp(x,0.f,std::max(0.f,width-w)),std::clamp(y,0.f,std::max(0.f,height-h)),w,h,scale};
}
// Waypoints use real screen pixels for a readability floor. Unlike ordinary
// HUD sizing, distance may shrink a waypoint but never below a 12px glyph.
// In an extremely narrow/tiny view, omit it instead of clipping/overlapping.
inline std::optional<Box> waypointBox(Box b,float x,float y,float distanceScale,int width,int height) {
    constexpr float minGlyphPixels=12.f, margin=4.f;
    if(width<=2*margin || height<=2*margin || !std::isfinite(b.scale) || b.scale<=0.f ||
       !std::isfinite(x)||!std::isfinite(y)||!std::isfinite(distanceScale)||distanceScale<=0.f)return {};
    const float designW=b.w/b.scale,designH=b.h/b.scale;
    if(!std::isfinite(designW)||!std::isfinite(designH)||designW<=0.f||designH<=0.f)return {};
    const float maximum=std::min((width*.5f-margin)/designW,(height-2*margin)/designH);
    const float minimum=minGlyphPixels/glyphHeight;
    if(maximum<minimum)return {};
    const float scale=std::clamp(b.scale*distanceScale,minimum,maximum);
    b={0,0,designW*scale,designH*scale,scale};
    b.x=std::clamp((x+1.f)*width*.5f-b.w*.5f,margin,width-margin-b.w);
    b.y=std::clamp((1.f-y)*height*.5f-b.h*.5f,margin,height-margin-b.h);
    return b;
}
}
#endif

// Display only: every caller still owns input and legality. All colors and
// glyphs live in a small first-party atlas; no system font ships in the game.
class NeutralHud {
public:
    enum class Tone { Normal, Muted, Emphasis, Warning };
    enum class Icon { None, Money, Chips, Tickets };
    static constexpr float iconPrefix=30.f;
    using Clock=std::function<double()>;
    explicit NeutralHud(Caldera::Engine::Engine& engine,Clock clock=[] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }):engine_(engine),clock_(std::move(clock)) {
#ifdef POKER3D_SCREEN_SPRITES
        atlas_=engine_.addTexture("hud-neutral-atlas.png");
        inventoryAtlas_=engine_.addTexture("hud-inventory-atlas.png");
        decoAtlas_=engine_.addTexture(DecoHudArt::atlas);
        decoGlyphs_=engine_.addTexture(DecoHudArt::glyphAtlas);
#endif
    }
#ifdef POKER3D_SCREEN_HUD
    enum class PanelAnchor { TopLeft, TopCenter, BottomCenter, BottomRight, BottomCenterLow, PokerActionRow, PokerUtilityRow };
    struct PanelItem {
        std::string label, key;
        Tone tone=Tone::Normal;
        float scale=1.f;
        bool operator==(const PanelItem&) const = default;
    };
    struct Panel {
        PanelAnchor anchor=PanelAnchor::TopLeft;
        std::string header;
        std::vector<PanelItem> items;
        float minimumWidth=0.f;
        bool separated=false;
        bool stacked=false; // opt-in vertical status rows; existing panels unchanged
        bool roomy=false; // explicit Blackjack-only text spacing
        bool operator==(const Panel&) const = default;
    };
    void setPanel(std::string key,Panel p) {
        if(p.items.empty()) {remove(key);return;}
#ifdef POKER3D_SCREEN_SPRITES
        if(decoReady()){
            for(auto& line:lines_) if(line.key==key) {
                if(line.panel==p)return;
                line.panel=std::move(p);dirty_=true;return;
            }
            lines_.push_back({std::move(key),{},HudAnchor::TopLeft,0.f,0.f,Tone::Normal,Icon::None,0,4,std::move(p)});
            dirty_=true;return;
        }
#endif
        // Older SDK/asset builds still receive identical setting and hints.
        auto text=p.header;
        if(!text.empty())text+='\n';
        for(const auto& item:p.items){
            if(!item.key.empty())text+=item.key+" ";
            text+=item.label; text+=p.stacked?"\n":"  ";
        }
        const auto anchor=p.anchor==PanelAnchor::TopLeft?HudAnchor::TopLeft:
            p.anchor==PanelAnchor::BottomRight?HudAnchor::BottomRight:HudAnchor::Center;
        const auto x=p.anchor==PanelAnchor::TopLeft?28.f:p.anchor==PanelAnchor::BottomRight?-28.f:0.f;
        const auto y=p.anchor==PanelAnchor::TopLeft?50.f:p.anchor==PanelAnchor::BottomRight?-28.f:
            p.anchor==PanelAnchor::BottomCenter?414.f:p.anchor==PanelAnchor::BottomCenterLow?480.f:
            p.anchor==PanelAnchor::PokerActionRow?392.f:p.anchor==PanelAnchor::PokerUtilityRow?462.f:-450.f;
        set(std::move(key),std::move(text),anchor,x,y);
    }
    // Opt-in only: wallet, health, hotbar and required input remain independent.
    void setPassive(std::string key,std::string text,HudAnchor anchor,float x,float y,
                    std::string semantic,bool required=false,Tone tone=Tone::Normal,double lifetime=TableHudFade::holdSeconds+TableHudFade::fadeSeconds) {
        if(text.empty()) {remove(key);return;}
        set(key,std::move(text),anchor,x,y,tone);
        auto& fade=fades_[key];
        fade.state.observe(std::move(semantic),clock_());
        fade.required=required;
        fade.lifetime=lifetime;
    }
    void set(std::string key,std::string text,HudAnchor anchor,float x,float y,Tone tone=Tone::Normal,Icon icon=Icon::None) {
        if(text.empty()) { remove(key); return; }
#ifdef POKER3D_SCREEN_SPRITES
        if(atlas_!=INVALID_ID || decoReady()) {
            for(auto& line:lines_) if(line.key==key) {
                if(!line.panel && line.text==text && line.anchor==anchor && line.x==x && line.y==y && line.tone==tone && line.icon==icon) return;
                line.text=std::move(text); line.anchor=anchor; line.x=x; line.y=y; line.tone=tone; line.icon=icon; line.panel.reset();
                dirty_=true; return;
            }
            lines_.push_back({std::move(key),std::move(text),anchor,x,y,tone,icon,0});
            dirty_=true; return;
        }
#endif
        engine_.screenHud().set(std::move(key),{std::move(text),anchor,x,y});
    }
    // Opt-in only, used by the regular Craps play view. Larger glyphs and
    // real corner inset; ordinary HUD/trackers retain their exact prior layout.
    void setGameText(std::string key,std::string text,HudAnchor anchor,float x,float y,float fontScale) {
        set(key,std::move(text),anchor,x,y);
#ifdef POKER3D_SCREEN_SPRITES
        for(auto& line:lines_)if(line.key==key&&line.gameFontScale!=fontScale){line.gameFontScale=fontScale;dirty_=true;break;}
#else
        (void)fontScale;
#endif
    }
    // Explicit pixel box for the independently measured Rules controls.
    // Only Rules uses this; the ordinary shared HUD retains its original layout.
    void setRuleBox(std::string key,std::string text,HudStyleLayout::Box box,Tone tone,bool centered=false) {
        set(key,std::move(text),HudAnchor::Center,0,0,tone);
#ifdef POKER3D_SCREEN_SPRITES
        for(auto& line:lines_) if(line.key==key && (line.ruleBox!=box||line.trackerCentered!=centered)){line.ruleBox=box;line.trackerCentered=centered;dirty_=true;break;}
#endif
    }
    // Opt-in contextual prompt arbitration, evaluated at draw time after
    // all actual gameplay eligibility setters for this frame have run.
    // Other HUDs remain unchanged unless a present owner opts in.
    void setContextualPriority(std::string key,bool ownsAction,std::vector<std::string> contenders) {
#ifdef POKER3D_SCREEN_SPRITES
        ContextPriority next{std::move(key),ownsAction,std::move(contenders)};
        if(contextPriority_!=next){contextPriority_=std::move(next);dirty_=true;}
#else
        (void)key;(void)ownsAction;(void)contenders;
#endif
    }
    bool rulesPointerReady() const {
#ifdef POKER3D_SCREEN_SPRITES
        return atlas_!=INVALID_ID || decoReady();
#else
        return false;
#endif
    }
    // Tracker-only stable panel width and centered rows. Never changes
    // ordinary wallet, action, interaction, or waypoint HUD presentation.
    void setTracker(std::string key,std::string text,HudAnchor anchor,float x,float y,Tone tone=Tone::Normal) {
        set(key,std::move(text),anchor,x,y,tone);
#ifdef POKER3D_SCREEN_SPRITES
        for(auto& line:lines_)if(line.key==key&&!line.trackerCentered){line.trackerCentered=true;dirty_=true;break;}
#endif
    }
#ifdef POKER3D_SCREEN_SPRITES
    struct Waypoint {float x{},y{},scale{};unsigned coverage{};bool operator==(const Waypoint&) const = default;};
    void setWaypoint(std::string key,std::string text,Waypoint anchor,Tone tone) {
        if(atlas_==INVALID_ID && !decoReady()) return;
        set(key,std::move(text),HudAnchor::Center,0.f,0.f,tone);
        for(auto& line:lines_) if(line.key==key && line.waypoint!=anchor) {
            line.waypoint=anchor;dirty_=true;break;
        }
    }
#endif
    void clearFade(std::string_view key) {
        if(!fades_.erase(std::string(key))) return;
#ifdef POKER3D_SCREEN_SPRITES
        dirty_=true;
#endif
    }
    void remove(std::string_view key) {
        fades_.erase(std::string(key));
#ifdef POKER3D_SCREEN_SPRITES
        for(auto i=lines_.begin();i!=lines_.end();++i) if(i->key==key) {
            eraseSprites(*i); lines_.erase(i); if(contextPriority_)dirty_=true; return;
        }
#endif
        engine_.screenHud().remove(key);
    }
#endif
    bool usesDecoTypography() const {
#ifdef POKER3D_SCREEN_SPRITES
        return decoReady();
#else
        return false;
#endif
    }
    void draw(int width,int height,bool visible=true,bool waypoints=false) {
        const double now=clock_();
        for(auto& [key,fade]:fades_) {
            const float coverage=fade.state.coverage(now,fade.required,fade.lifetime);
            // Four coverage steps; the SDK has no per-sprite alpha.
            const unsigned step=static_cast<unsigned>(std::ceil(coverage*4.f));
            if(step!=fade.step) {
                fade.step=step;
#ifdef POKER3D_SCREEN_SPRITES
                dirty_=true;
#endif
            }
#ifdef POKER3D_SCREEN_HUD
            if(step==0) engine_.screenHud().remove(key);
#endif
        }
#ifdef POKER3D_SCREEN_SPRITES
        if((atlas_==INVALID_ID && !decoReady()) || width<=0 || height<=0) return;
        if(!dirty_ && width_==width && height_==height && visible_==visible && waypoints_==waypoints) return;
        width_=width; height_=height; visible_=visible; waypoints_=waypoints; dirty_=false;
        using namespace HudStyleLayout;
        // Actual E-prefixed labels only: a missing/empty/ineligible hint, or
        // non-action status, cannot suppress the owner. Resolve before draw
        // even if another gameplay branch publishes a prompt later this frame.
        const auto contender=[&](const Line& l){return contextPriority_&&
            std::find(contextPriority_->contenders.begin(),contextPriority_->contenders.end(),l.key)!=contextPriority_->contenders.end()&&
            (l.text.starts_with("E:")||l.text.starts_with("E "));};
        const bool ownerPresent=contextPriority_&&std::any_of(lines_.begin(),lines_.end(),[&](const Line& l){return l.key==contextPriority_->key;});
        const bool contenderPresent=ownerPresent&&std::any_of(lines_.begin(),lines_.end(),contender);
        for(auto& line:lines_) {
            // Reinsert each label as one ordered unit: panel before its glyphs.
            eraseSprites(line);
            if(!visible || (line.waypoint && !waypoints)) continue;
            if(contenderPresent && ((contextPriority_->ownsAction&&contender(line))||
                (!contextPriority_->ownsAction&&line.key==contextPriority_->key)))continue;
            const auto fade=fades_.find(line.key);
            line.coverage=fade==fades_.end()?4:fade->second.step;
            // Distance coverage is for visibility/tone only. Never screen-door
            // whole letters or backing on a wayfinding label.
            if(line.waypoint) line.coverage=line.waypoint->coverage?4u:0u;
            if(!line.coverage) continue;
            if(line.panel && decoReady()){drawPanel(line,*line.panel,width,height);continue;}
            const auto prefix=line.icon==Icon::None?0.f:iconPrefix;
            auto b=HudStyleLayout::box(line.text,line.anchor,line.x,line.y,width,height,prefix,decoReady(),line.trackerCentered?328.f:(prefix>0&&decoReady()?walletBadgeWidth:0.f));
            const bool game=line.gameFontScale>0.f;
            const float font=game?line.gameFontScale:1.f;
            const float paddingX=game?24.f:padX,paddingY=game?24.f:padY;
            if(game){
                float longest=0.f,a=0.f;unsigned rows=1;
                for(char c:line.text){if(c=='\n'){longest=std::max(longest,a);a=0;++rows;}else a+=advance(c,decoReady());}
                longest=std::max(longest,a);
                const float dw=2*paddingX+longest*font,dh=2*paddingY+(glyphHeight+lineAdvance*(rows-1))*font;
                const float sc=std::min({1.f,width/1280.f,height/900.f,width/dw,height/dh});
                float xx=line.x*sc,yy=line.y*sc;
                if(line.anchor==HudAnchor::BottomLeft||line.anchor==HudAnchor::BottomRight) yy+=height-dh*sc;
                if(line.anchor==HudAnchor::TopRight||line.anchor==HudAnchor::BottomRight) xx+=width-dw*sc;
                b={std::clamp(xx,0.f,std::max(0.f,width-dw*sc)),std::clamp(yy,0.f,std::max(0.f,height-dh*sc)),dw*sc,dh*sc,sc};
            }
            if(line.ruleBox)b=*line.ruleBox;
            if(line.waypoint) {
                const auto mark=*line.waypoint;
                const auto fitted=HudStyleLayout::waypointBox(b,mark.x,mark.y,mark.scale,width,height);
                if(!fitted) continue;
                b=*fitted;
            }
            const unsigned tone=static_cast<unsigned>(line.tone);
            // Emphasis/warning atlas glyphs are dark ink intended for light
            // panels. Inventory panels stay dark: put their accent on the box,
            // and use the solid light glyph band independently of that accent.
            const bool accented=line.tone==Tone::Emphasis || line.tone==Tone::Warning;
            const unsigned glyphTone=accented?0:tone;
            const int panelCell=line.tone==Tone::Emphasis?2:line.tone==Tone::Warning?1:0;
            if(decoReady()) {
                using Tile=DecoHudArt::Tile;
                const auto tile=line.tone==Tone::Warning?Tile::Warning:line.tone==Tone::Emphasis?Tile::BtnFocus:
                    line.key=="inventory.tip"?Tile::Tooltip:Tile::Panel;
                DecoHudArt::slice(tile,b.x,b.y,b.w,b.h,b.scale,
                    [&](float x,float y,float w,float h,float u,float v,float u1,float v1) {
                        textured(line,decoAtlas_,x,y,w,h,u,v,u1,v1);
                    });
            } else if(inventoryAtlas_!=INVALID_ID)
                inventoryHudBacking(b.x,b.y,b.w,b.h,b.scale,
                    [&](float x,float y,float w,float h,float u,float v,float u1,float v1) {
                        textured(line,inventoryAtlas_,x,y,w,h,u,v,u1,v1);
                    },panelCell);
            else {
                stamp(line,96+tone,b.x,b.y,b.w,b.h);
                if(accented) {
                    // Atlas-only fallback: retain the accent as a box border,
                    // never a light fill beneath light letters.
                    const float inset=3.f*b.scale;
                    stamp(line,96,b.x+inset,b.y+inset,b.w-2*inset,b.h-2*inset);
                }
            }
            const auto y0=b.y+(line.ruleBox?22.f:paddingY)*b.scale;
            const auto x0=b.x+(line.ruleBox?24.f:paddingX)*b.scale;
            const float inkScale=b.scale*font;
            if(line.icon!=Icon::None) drawIcon(line,x0,y0,b.scale);
            auto rowX=[&](size_t start){
                if(!line.trackerCentered)return x0+prefix*b.scale;
                const auto end=line.text.find('\n',start);
                const std::string_view row(line.text.data()+start,(end==std::string::npos?line.text.size():end)-start);
                return b.x+(b.w-HudStyleLayout::textWidth(row,decoReady())*b.scale)*.5f;
            };
            float x=rowX(0),y=y0;
            for(size_t i=0;i<line.text.size();++i) {
                uint8_t c=static_cast<uint8_t>(line.text[i]);
                if(c=='\n') { x=rowX(i+1); y+=lineAdvance*inkScale; continue; }
                if(c!=' ') {
                    if(decoReady()) {
                        const auto tex=DecoHudArt::inkGlyph(c,tone);
                        textured(line,decoGlyphs_,x,y+DecoHudArt::opticalY*inkScale,DecoHudArt::inkWidth(c)*inkScale,glyphHeight*inkScale,
                                 tex.u,tex.v,tex.u1,tex.v1);
                    } else {
                        if(c=='|') c='/';
                        if(c>='a' && c<='z') c-=32;
                        if(c<32 || c>95) c='?';
                        stamp(line,c-32,x,y,glyphWidth*inkScale,glyphHeight*inkScale,glyphTone);
                    }
                }
                x+=advance(static_cast<char>(c),decoReady())*inkScale;
            }
        }
#else
        (void)width; (void)height; (void)visible; (void)waypoints;
#endif
    }
private:
    Caldera::Engine::Engine& engine_;
    Clock clock_;
    struct Fade {TableHudFade state;bool required=false; double lifetime=TableHudFade::holdSeconds+TableHudFade::fadeSeconds;unsigned step=4;};
    std::map<std::string,Fade> fades_;
#ifdef POKER3D_SCREEN_SPRITES
    struct Line { std::string key,text; HudAnchor anchor; float x,y; Tone tone; Icon icon; size_t count; unsigned coverage=4; std::optional<Panel> panel={}; std::optional<Waypoint> waypoint={}; bool trackerCentered=false; float gameFontScale=0.f; std::optional<HudStyleLayout::Box> ruleBox={}; };
    std::vector<Line> lines_;
    struct ContextPriority {std::string key;bool ownsAction;std::vector<std::string> contenders;bool operator==(const ContextPriority&) const=default;};
    std::optional<ContextPriority> contextPriority_;
    uint32_t atlas_=INVALID_ID;
    uint32_t inventoryAtlas_=INVALID_ID;
    uint32_t decoAtlas_=INVALID_ID,decoGlyphs_=INVALID_ID;
    bool decoReady() const {return decoAtlas_!=INVALID_ID && decoGlyphs_!=INVALID_ID;}
    uint32_t cashIcon_=INVALID_ID,chipsIcon_=INVALID_ID;
    bool triedCash_=false,triedChips_=false;
    int width_=0,height_=0;
    bool dirty_=true,visible_=true,waypoints_=false;
    static std::string spriteKey(const Line& line,size_t i) { return line.key+".styled."+std::to_string(i); }
    void eraseSprites(Line& line) {
        for(size_t i=0;i<line.count;++i) engine_.screenSprites().remove(spriteKey(line,i));
        line.count=0;
    }
    void drawPanel(Line& line,const Panel& p,int width,int height) {
        using Tile=DecoHudArt::Tile;
        const float pad=p.roomy?23.f:18.f,gap=p.roomy?26.f:22.f,capGap=p.roomy?11.f:8.f;
        const float capH=p.roomy?34.f:30.f;
        const bool header=!p.header.empty();
        const auto letterAdvance=[&](unsigned char c){return DecoHudArt::advance(c)+(p.roomy?(c==' '?2.5f:1.5f):0.f);};
        const auto labelWidth=[&](std::string_view text,float scale){
            float w=0.f;for(unsigned char c:text)w+=letterAdvance(c);
            return w*scale;
        };
        const auto keyWidth=[&](const PanelItem& i){return i.key.empty()?0.f:std::max(28.f,labelWidth(i.key,.94f)+(p.roomy?16.f:10.f));};
        const auto itemWidth=[&](const PanelItem& i){
            const float kw=keyWidth(i);return kw+(kw>0?capGap:0.f)+labelWidth(i.label,i.scale);
        };
        float combined=0.f;
        for(const auto& i:p.items)combined+=itemWidth(i);
        combined+=gap*static_cast<float>(p.items.size()-1);
        const bool stacked=p.stacked && header;
        float contentWidth=combined;
        if(stacked){contentWidth=0.f;for(const auto& i:p.items)contentWidth=std::max(contentWidth,itemWidth(i));}
        const float w=std::max({p.minimumWidth,2.f*pad+contentWidth,2.f*pad+labelWidth(p.header,.92f)});
        const float h=stacked?(p.roomy?94.f+34.f*static_cast<float>(p.items.size()-1):80.f+30.f*static_cast<float>(p.items.size()-1)):header?96.f:(p.anchor==PanelAnchor::TopCenter?49.f:56.f);
        const bool pokerRow=p.anchor==PanelAnchor::PokerActionRow || p.anchor==PanelAnchor::PokerUtilityRow;
        // Only poker's short, separate rows may use the spare width of a wide
        // or 720p viewport to keep text at 12 physical px when it fits.
        // Both rows share the same vertical slot scale even if one unusually
        // long label needs an extra horizontal fit.
        const float rowScale=pokerRow?(p.roomy?BlackjackStripLayout::scale(width,height):PokerStripLayout::scale(width,height)):HudViewport::scale(width,height);
        const float s=stacked?std::min({std::max(rowScale,p.roomy?.8f:.75f),float(width)*.57f/(w+28.f),float(height)*(p.roomy?.50f:.45f)/(h+50.f)}):
            std::min({rowScale,width/(w+56.f),height/(h+56.f)});
        if(s<=0.f)return;
        float x=(float(width)-w*s)*.5f,y=50.f*s;
        if(p.anchor==PanelAnchor::TopLeft)x=28.f*s;
        if(p.anchor==PanelAnchor::BottomRight){x=float(width)-(w+28.f)*s;y=float(height)-(h+28.f)*s;}
        if(p.anchor==PanelAnchor::BottomCenter)y=float(height)-(h+96.f)*s;
        if(p.anchor==PanelAnchor::BottomCenterLow)y=float(height)-(h+28.f)*s;
        // Only the two poker rows opt into these offsets; all other layouts
        // and existing panel measurements stay byte-for-byte unchanged.
        if(p.anchor==PanelAnchor::PokerActionRow)y=float(height)-PokerStripLayout::actionInset*rowScale-h*s;
        if(p.anchor==PanelAnchor::PokerUtilityRow)y=float(height)-PokerStripLayout::utilityInset*rowScale-h*s;
        const auto panelTile=[&](Tile tile,float xx,float yy,float ww,float hh){
            DecoHudArt::slice(tile,x+xx*s,y+yy*s,ww*s,hh*s,s,
                [&](float a,float b,float c,float d,float u,float v,float u1,float v1){
                    textured(line,decoAtlas_,a,b,c,d,u,v,u1,v1);
                });
        };
        const auto glyphs=[&](std::string_view text,float xx,float yy,float fontScale,Tone tone){
            for(unsigned char c:text){
                if(c!=' '){
                    auto uv=DecoHudArt::inkGlyph(c,static_cast<unsigned>(tone));
                    textured(line,decoGlyphs_,x+xx*s,y+(yy+(DecoHudArt::opticalY-8.f)*fontScale)*s,
                             DecoHudArt::inkWidth(c)*s*fontScale,16.f*s*fontScale,uv.u,uv.v,uv.u1,uv.v1);
                }
                xx+=letterAdvance(c)*fontScale;
            }
        };
        panelTile(Tile::Panel,0,0,w,h);
        if(header)glyphs(p.header,pad,p.roomy?26.f:21.f,.92f,Tone::Muted);
        float tx=p.separated?pad:(w-combined)*.5f;
        for(std::size_t n=0;n<p.items.size();++n){
            const auto& i=p.items[n];
            const float centerY=stacked?(p.roomy?64.f+34.f*float(n):57.f+30.f*float(n)):header?57.f:h*.5f;
            if(stacked)tx=pad;
            else if(p.separated && n==p.items.size()-1 && n>0)tx=w-pad-itemWidth(i);
            const float kw=keyWidth(i);
            if(kw>0.f){
                if(pokerRow) {
                    // A plain keyboard cap, not the button tile's embossed
                    // decorative highlight/underline. Both colors sample a
                    // single verified opaque texel of the existing Deco atlas.
                    // No extra texture or change to other HUD button styles.
                    const auto solid=[&](float xx,float yy,float ww,float hh,float px,float py){
                        textured(line,decoAtlas_,x+xx*s,y+yy*s,ww*s,hh*s,
                            (px+.25f)/2048.f,(py+.25f)/2048.f,(px+.75f)/2048.f,(py+.75f)/2048.f);
                    };
                    const auto shape=[&](float inset,float px,float py) {
                        const float xx=tx+inset,yy=centerY-capH*.5f+inset;
                        const float ww=kw-2*inset,hh=capH-2*inset,corner=3.f-inset;
                        solid(xx+corner,yy,ww-2*corner,hh,px,py);
                        solid(xx,yy+corner,ww,hh-2*corner,px,py);
                    };
                    shape(0.f,1418.f,863.f); // warm gold border
                    shape(1.5f,1418.f,924.f); // dark walnut face
                } else panelTile(Tile::BtnNormal,tx,centerY-capH*.5f,kw,capH);
                const float labelInk=labelWidth(i.key,.94f)-(pokerRow?(p.roomy?3.5f:2.f)*.94f:0.f);
                glyphs(i.key,tx+(kw-labelInk)*.5f,centerY,.94f,Tone::Emphasis);
                tx+=kw+capGap;
            }
            glyphs(i.label,tx,centerY,i.scale,i.tone);
            tx+=labelWidth(i.label,i.scale)+gap;
        }
    }
    void drawIcon(Line& line,float x,float y,float s) {
        if(decoReady()) {
            using Tile=DecoHudArt::Tile;
            const auto tex=DecoHudArt::uv(line.icon==Icon::Money?Tile::Cash:line.icon==Icon::Chips?Tile::Chips:Tile::Ticket);
            textured(line,decoAtlas_,x,y-3*s,22*s,22*s,tex.u,tex.v,tex.u1,tex.v1);
            return;
        }
        if(line.icon==Icon::Tickets) {
            // A tiny ticket stub uses the existing atlas palette; no extra asset.
            // The three bars leave the familiar punched edges at the middle.
            stamp(line,98,x,y+1*s,22*s,4*s);
            stamp(line,98,x+2*s,y+5*s,18*s,6*s);
            stamp(line,98,x,y+11*s,22*s,4*s);
            stamp(line,'#'-32,x+7*s,y+3*s,8*s,10*s,2);
            return;
        }
        const bool cash=line.icon==Icon::Money;
        auto& texture=cash?cashIcon_:chipsIcon_;
        auto& tried=cash?triedCash_:triedChips_;
        if(!tried) {tried=true;texture=engine_.addTexture(cash?"hud-cash.png":"hud-chips.png");}
        if(texture!=INVALID_ID)
            engine_.screenSprites().set(spriteKey(line,line.count++),
                  {texture,HudAnchor::TopLeft,x,y-3*s,22*s,22*s,0.f,0.f,1.f,1.f});
    }
    void stamp(Line& line,unsigned cell,float x,float y,float w,float h,unsigned tone=0) {
        const bool panel=cell>=96;
        const unsigned col=cell%16,row=cell/16;
        const float u=(col*12.f+(panel?5.5f:1.f))/192.f;
        const float v=(row*18.f+(panel?8.5f:1.f))/504.f+tone*.25f;
        const float du=(panel?1.f:10.f)/192.f,dv=(panel?1.f:15.f)/504.f;
        textured(line,atlas_,x,y,w,h,u,v,u+du,v+dv);
    }
    void textured(Line& line,uint32_t texture,float x,float y,float w,float h,
                  float u,float v,float u1,float v1) {
        if(line.coverage==4)
            engine_.screenSprites().set(spriteKey(line,line.count++),{texture,HudAnchor::TopLeft,x,y,w,h,u,v,u1,v1});
        else {
            // Ordered screen-door coverage, including the panel and glyphs.
            // No flashing, asset mutation, shader change or gameplay timer.
            constexpr unsigned order[]{0,2,1,3};
            for(unsigned i=0;i<line.coverage;++i) {
                const float f=order[i]*.25f;
                engine_.screenSprites().set(spriteKey(line,line.count++),
                    {texture,HudAnchor::TopLeft,x,y+h*f,w,h*.25f,u,v+(v1-v)*f,u1,v+(v1-v)*(f+.25f)});
            }
        }
    }
#endif
};
}
