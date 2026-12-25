#pragma once
#include <Caldera/Engine/Engine.h>
#include <glm/glm.hpp>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
namespace Poker3D {
struct LiveLightSpec {
    glm::vec3 from{0,4,0}, aim{0,0,0}, rgb{};
    float range=12,inner=25,outer=40;
};
inline std::optional<LiveLightSpec> parseLiveLight(const std::string& raw) {
    if(raw.size()>512) return {};
    std::istringstream in(raw);in.imbue(std::locale::classic()); std::string command,extra;
    if(!(in>>command)) return {};
    LiveLightSpec l;
    if(command=="off") {if(in>>extra)return {};return l;}
    if(command!="spot" || !(in>>l.from.x>>l.from.y>>l.from.z>>l.aim.x>>l.aim.y>>l.aim.z>>
        l.rgb.r>>l.rgb.g>>l.rgb.b>>l.range>>l.inner>>l.outer) || (in>>extra)) return {};
    for(int axis=0;axis<3;++axis)
        if(!std::isfinite(l.from[axis])||!std::isfinite(l.aim[axis])||
           std::abs(l.from[axis])>100.f||std::abs(l.aim[axis])>100.f||
           !std::isfinite(l.rgb[axis])||l.rgb[axis]<0||l.rgb[axis]>8) return {};
    if(!std::isfinite(l.range)||!std::isfinite(l.inner)||!std::isfinite(l.outer)||
       glm::length(l.aim-l.from)<.05f||l.range<1||l.range>60||l.inner<1||l.outer<l.inner||l.outer>85) return {};
    return l;
}
class LiveLightPreview {
    Caldera::Engine::Engine& engine_;
    std::filesystem::path command_;
    unsigned id_=INVALID_ID,applied_=0;
    std::optional<std::string> last_;
    std::chrono::steady_clock::time_point next_{};
public:
    LiveLightPreview(Caldera::Engine::Engine& engine,std::filesystem::path path)
        :engine_(engine),command_(std::move(path)) {
        id_=engine_.addSpotLight(false,{0,4,0},{0,-1,0},{0,0,0},12,25,40);
        if(id_==INVALID_ID) throw std::runtime_error("No spotlight slot available for local lighting preview");
        std::cout<<"Live casino spotlight ready."<<std::endl;
    }
    bool accept(const std::string& raw) {
        const auto l=parseLiveLight(raw);
        if(!l) return false;
        if(!engine_.updateSpotLight(id_,l->from,glm::normalize(l->aim-l->from),l->rgb,l->range,l->inner,l->outer))
            return false;
        ++applied_;
        std::cout<<"Live spotlight applied "<<applied_<<": "<<raw<<std::endl;
        return true;
    }
    void poll(std::chrono::steady_clock::time_point now) {
        if(now<next_) return;
        next_=now+std::chrono::milliseconds(125);
        std::ifstream file(command_,std::ios::binary);
        if(!file) return;
        char data[513];
        file.read(data,sizeof(data));
        std::string raw(data,static_cast<std::size_t>(file.gcount()));
        if(last_==raw) return;
        last_=raw;
        if(!accept(raw)) std::cerr<<"Invalid live spotlight edit; previous light kept.\n";
    }
    unsigned applied()const{return applied_;}
};
}
