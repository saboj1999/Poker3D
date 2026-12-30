#pragma once
#include "CasinoArcadePlacement.h"
#include "arcade/CabinetDisplay.h"
#include "arcade/CabinetFocus.h"
#include "arcade/ArcadeSession.h"

#ifdef near
#undef near
#endif
#ifdef far
#undef far
#endif
#include <optional>
#include <filesystem>
namespace Poker3D::CasinoArcade {
// This uses the existing Workshop cabinet geometry verbatim, with a continuous
// UV-mapped convex CRT face. All objects are allocated once.
struct Mesh {
    std::vector<Caldera::Core::Vertex> v;std::vector<uint32_t> ix;
    void face(std::array<glm::vec3,4> pts,glm::vec3 normal,glm::vec3 color,std::array<glm::vec2,4> uv={{{0,0},{1,0},{1,1},{0,1}}}){
        auto first=static_cast<uint32_t>(v.size());for(unsigned i=0;i<4;++i)v.push_back({pts[i],color,normal,uv[i]});
        if(glm::dot(glm::cross(pts[1]-pts[0],pts[2]-pts[0]),normal)<0)ix.insert(ix.end(),{first,first+1,first+2,first,first+2,first+3});
        else ix.insert(ix.end(),{first,first+2,first+1,first,first+3,first+2});
    }
    void box(glm::vec3 c,glm::vec3 h,glm::vec3 color){for(unsigned i=0;i<3;++i)for(float sign:{-1.f,1.f}){
        glm::vec3 n(0),u(0),w(0);n[i]=sign;u[(i+1)%3]=h[(i+1)%3];w[(i+2)%3]=h[(i+2)%3];const auto p=c+n*h[i];face({p-u-w,p+u-w,p+u+w,p-u+w},n,color);}}
    uint32_t commit(Caldera::Engine::Engine& e){return e.addMesh(std::move(v),std::move(ix),true);}
};
class Cabinet {
    workshop::CabinetDisplay display_{{1280,960}};
    workshop::ArcadeSession session_;
    std::optional<Caldera::Engine::CalderaObject> body_,screen_;
    bool attached_{},started_{},soundPlaying_{};
    unsigned soundWord_{};
    std::string issue_;
    static constexpr std::array<const wchar_t*,8> sounds{L"",L"start.wav",L"pickup.wav",L"delivery.wav",L"jam.wav",L"hit.wav",L"clear.wav",L"game-over.wav"};
public:
    bool attach(Caldera::Engine::Engine& e){
        Mesh b,s;b.box({0,.84f,0},{.40f,.84f,.37f},{.18f,.13f,.11f});
        b.box({0,.87f,.36f},{.39f,.10f,.13f},{.56f,.27f,.12f});
        b.box({0,1.42f,.375f},{.35f,.33f,.05f},{.29f,.32f,.34f});
        b.box({0,1.84f,.31f},{.38f,.095f,.15f},{.59f,.25f,.15f});
        for(unsigned k=0;k<3;++k)b.box({-.22f+.16f*k,.985f,.414f},{.045f,.013f,.04f},{.75f,.47f,.25f});
        const auto z=[](float x){return .429f+.023f*(1-(x/.30f)*(x/.30f));};
        for(unsigned i=0;i<24;++i){const float u=float(i)/24,v=float(i+1)/24,x0=-.30f+.60f*u,x1=-.30f+.60f*v;
            const auto n=glm::normalize(glm::vec3(z(x0)-z(x1),0,x1-x0));
            s.face({glm::vec3{x0,1.18f,z(x0)},glm::vec3{x1,1.18f,z(x1)},glm::vec3{x1,1.66f,z(x1)},glm::vec3{x0,1.66f,z(x0)}},n,{.015f,.032f,.033f},{{{u,1},{v,1},{v,0},{u,0}}});}
        const auto bid=b.commit(e),sid=s.commit(e);if(bid==INVALID_ID||sid==INVALID_ID)return false;
        body_.emplace(e.addObject(bid));screen_.emplace(e.addObject(sid));body_->setPosition(origin);screen_->setPosition(origin);
        if(!(attached_=display_.attach(e,*screen_))){screen_->destroy();body_->destroy();screen_.reset();body_.reset();return false;}
        std::vector<uint8_t> black(1280*960*4,0);for(size_t i=3;i<black.size();i+=4)black[i]=255;display_.setPixels(1280,960,black.data(),black.size());return true;
    }
    void start(){if(started_)return;started_=true;try{session_.start("assets/arcade","assets/arcade/cartridge");}catch(const std::exception& e){issue_=e.what();}}
    bool ready()const{return attached_&&session_.ready();}
    bool failed()const{return !issue_.empty()||(started_&&!session_.running());}
    const auto& issue()const{return issue_;}
    bool poll(bool audible){
        if(!audible&&soundPlaying_){PlaySoundW(nullptr,nullptr,0);soundPlaying_=false;}
        if(!session_.poll())return false;
        const auto& bytes=session_.frame();if(!display_.setPixels(1280,960,bytes.data(),bytes.size()))return false;
        const auto cue=session_.soundWord();if(cue!=soundWord_){soundWord_=cue;const auto id=cue&255u;if(audible&&id>0&&id<sounds.size()){
            const auto p=std::filesystem::path("assets/arcade/arcade-audio")/sounds[id];soundPlaying_=PlaySoundW(p.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT)!=FALSE;}}
        return true;
    }
    void input(bool active,bool left,bool right,uint8_t edge,bool up=false,bool down=false){session_.input(active,left,right,edge,up,down);}
    void leave(){session_.input(false,false,false,0);if(soundPlaying_){PlaySoundW(nullptr,nullptr,0);soundPlaying_=false;}}
    void release(Caldera::Engine::Engine& e){leave();session_.stop();if(attached_)display_.detach(e);attached_=false;if(screen_)screen_->destroy();if(body_)body_->destroy();screen_.reset();body_.reset();}
};
}
