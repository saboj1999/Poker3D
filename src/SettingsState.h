#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include <string>

namespace Poker3D::SettingsV002 {
struct Gain {
    unsigned volume=100;
    bool muted=false;
    std::string name;
    constexpr bool operator==(const Gain&) const = default;
};
using Snapshot=std::vector<Gain>;
// Local station gain only; never start a stream or touch room state.
template<class GainFor,class NameFor> Snapshot readGains(std::size_t count,GainFor gain,NameFor name) {
    Snapshot result;result.reserve(count);
    for(unsigned side=0;side<count;++side){const auto g=gain(side).get();result.push_back({g.percent,g.muted,std::string(name(side))});}
    return result;
}
template<class GainFor> void applyGains(const Snapshot& snapshot,std::size_t count,GainFor gain) {
    if(snapshot.size()!=count)return;
    for(unsigned side=0;side<count;++side){
        auto& g=gain(side);const auto& requested=snapshot[side];
        g.set(std::clamp(requested.volume,25u,100u));
        if(g.get().muted!=requested.muted)g.toggleMute();
    }
}
enum class Category {Display,Audio,Controls,Accessibility};
enum class Focus {Display,Audio,Controls,Accessibility,Previous,Next,Volume,Mute,Back,Reset,Apply,Cancel,Discard,ApplyBack,None};
enum class Result {None,Apply,Back,ApplyBack};
constexpr unsigned quantize(unsigned value) {
    return std::clamp(5u*((std::min(value,100u)+2u)/5u),25u,100u);
}
class Model {
    Snapshot original_{},draft_{};
    Category category_=Category::Audio;
    Focus focus_=Focus::Audio;
    unsigned station_=0;
    bool modal_=false;
public:
    void open(Snapshot value) {
        // Preserve the actual current value; only new slider changes snap to 5.
        for(auto& gain:value)gain.volume=std::clamp(gain.volume,25u,100u);
        original_=draft_=value; category_=Category::Audio;focus_=Focus::Audio;station_=0;modal_=false;
    }
    constexpr Category category()const{return category_;}
    constexpr Focus focus()const{return focus_;}
    constexpr unsigned station()const{return station_;}
    constexpr bool dirty()const{return draft_!=original_;}
    constexpr bool modal()const{return modal_;}
    constexpr const Snapshot& draft()const{return draft_;}
    const Gain& gain()const{static const Gain absent{100,false,"No cabinet available"};return draft_.empty()?absent:draft_[station_];}
    std::size_t count()const{return draft_.size();}
    static constexpr bool categoryFocus(Focus a){return a>=Focus::Display&&a<=Focus::Accessibility;}
    bool enabled(Focus a)const {
        if(modal_)return a==Focus::Cancel||a==Focus::Discard||a==Focus::ApplyBack;
        if(categoryFocus(a)||a==Focus::Back)return true;
        if(a==Focus::Apply)return dirty();
        return category_==Category::Audio&&((draft_.size()>1&&(a==Focus::Previous||a==Focus::Next))||(!draft_.empty()&&(a==Focus::Volume||a==Focus::Mute||a==Focus::Reset)));
    }
    std::vector<Focus> order()const {
        if(modal_)return {Focus::Cancel,Focus::Discard,Focus::ApplyBack};
        std::vector<Focus> a={Focus::Display,Focus::Audio,Focus::Controls,Focus::Accessibility};
        if(category_==Category::Audio){if(draft_.size()>1)a.insert(a.end(),{Focus::Previous,Focus::Next});if(!draft_.empty())a.insert(a.end(),{Focus::Volume,Focus::Mute});}
        a.push_back(Focus::Back);
        if(enabled(Focus::Reset))a.push_back(Focus::Reset);
        if(dirty())a.push_back(Focus::Apply);
        return a;
    }
    void navigate(int delta) {
        const auto a=order();const auto f=std::find(a.begin(),a.end(),focus_);
        const auto i=f==a.end()?0:static_cast<int>(f-a.begin());
        focus_=a[(i+delta+static_cast<int>(a.size()))%static_cast<int>(a.size())];
    }
    void categoryStep(int direction){
        if(modal_||!categoryFocus(focus_))return;
        const int i=static_cast<int>(focus_);
        select(static_cast<Focus>((i+direction+4)%4));
    }
    void focusOnly(Focus a){if(enabled(a))focus_=a;}
    void slider(unsigned value) {
        if(modal_||category_!=Category::Audio||draft_.empty())return;
        draft_[station_].volume=quantize(value);
        if(!enabled(focus_))focus_=Focus::Volume;
    }
    void sliderArrow(int delta){
        if(focus_!=Focus::Volume||!enabled(focus_))return;
        slider(static_cast<unsigned>(std::clamp(static_cast<int>(gain().volume)+5*delta,25,100)));
    }
    Result back(){
        if(modal_){modal_=false;focus_=Focus::Back;return Result::None;}
        if(!dirty())return Result::Back;
        modal_=true;focus_=Focus::Cancel;return Result::None;
    }
    Result select(Focus a) {
        if(!enabled(a))return Result::None;
        focus_=a;
        if(categoryFocus(a)){
            category_=static_cast<Category>(a);return Result::None;
        }
        switch(a){
        case Focus::Previous:station_=(station_+draft_.size()-1)%draft_.size();break;
        case Focus::Next:station_=(station_+1)%draft_.size();break;
        case Focus::Volume:slider(gain().volume>=100u?25u:(gain().volume/25u+1u)*25u);break;
        case Focus::Mute:draft_[station_].muted=!gain().muted;break;
        case Focus::Reset:for(auto& g:draft_){g.volume=100;g.muted=false;}break;
        case Focus::Apply:original_=draft_;focus_=Focus::Back;return Result::Apply;
        case Focus::Back:return back();
        case Focus::Cancel:modal_=false;focus_=Focus::Back;break;
        case Focus::Discard:draft_=original_;modal_=false;return Result::Back;
        case Focus::ApplyBack:original_=draft_;modal_=false;return Result::ApplyBack;
        default:break;
        }
        return Result::None;
    }
    Result activate(){return select(focus_);}
};
}
