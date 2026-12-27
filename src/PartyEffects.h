#pragma once
#include <Caldera/Engine/Caldera.h>
#include <Caldera/Engine/ParticleEmitter.h>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <cmath>
#include <vector>

namespace Poker3D {
class PartyEffects {
    using E=Caldera::Engine::ParticleEmitter;
    using O=Caldera::Engine::CalderaObject;
    struct Layer {
        E emitter;
        glm::vec3 tint;
        std::vector<O> objects;
        std::size_t shown{};
        uint32_t mesh=INVALID_ID;
        bool paper{};
        explicit Layer(E::Settings s,glm::vec3 color,unsigned seed,bool confetti=false):emitter(s,seed),tint(color),paper(confetti) {}
    };
    Caldera::Engine::Engine& engine_;
    static E::Settings config(unsigned cap,float duration,float start,float end,glm::vec3 drift,glm::vec3 spread) {
        E::Settings s;
        s.capacity=cap;s.lifetime=duration;s.startSize=start;s.endSize=end;
        s.velocity=drift;s.velocitySpread=spread;s.acceleration={0.f,.15f,0.f};
        return s;
    }
    Layer flash_{config(10,.075f,.20f,.018f,{0,.1f,0},{.7f,.7f,.7f}),{1.6f,1.f,.31f},1721};
    Layer smoke_{config(16,.30f,.12f,.045f,{0,.55f,0},{.35f,.25f,.35f}),{.26f,.28f,.31f},1722};
    Layer burst_{config(36,.52f,.32f,.035f,{0,.70f,0},{2.4f,1.5f,2.4f}),{1.4f,.42f,.075f},1723};
    Layer dust_{config(28,.78f,.28f,.14f,{0,.50f,0},{1.32f,.5f,1.32f}),{.25f,.22f,.20f},1724};
    static E::Settings paperSettings() {
        auto s=config(24,1.22f,.065f,.035f,{0.f,1.65f,0.f},{1.55f,.55f,1.55f});
        s.acceleration={0.f,-3.35f,0.f};
        return s;
    }
    Layer paperA_{paperSettings(),{.95f,.54f,.19f},1725,true};
    Layer paperB_{paperSettings(),{.12f,.84f,.79f},1726,true};
    static glm::mat4 hidden() {return glm::translate(glm::mat4(1.f),{0.f,-1000.f,0.f});}
    uint32_t disk(glm::vec3 color) {
        using V=Caldera::Core::Vertex;
        std::vector<V> v{{{0,0,0},color,{0,0,1},{.5f,.5f}}};
        std::vector<uint32_t> ix;
        for(unsigned i=0;i<8;++i) {
            const float a=6.2831853f*static_cast<float>(i)*.125f;
            const float x=.5f*std::cos(a), y=.5f*std::sin(a);
            v.push_back(V{{x,y,0},color,{0,0,1},{x+.5f,y+.5f}});
            const unsigned j=(i+1)%8;
            ix.insert(ix.end(),{0u,i+1,j+1,0u,j+1,i+1});
        }
        return engine_.addMesh(v,ix);
    }
    void show(Layer& l,const Caldera::Core::Camera& camera,float dt) {
        l.emitter.update(dt,{});
        const auto p=l.emitter.particles();
        if(p.empty() && !l.shown) return;
        if(l.mesh==INVALID_ID && !p.empty()) {
            if(l.paper) {
                const std::vector<Caldera::Core::Vertex> v{
                    {{-.5f,-.4f,0},l.tint,{0.f,0.f,1.f},{0.f,0.f}},
                    {{ .5f,-.4f,0},l.tint,{0.f,0.f,1.f},{1.f,0.f}},
                    {{ .5f, .4f,0},l.tint,{0.f,0.f,1.f},{1.f,1.f}},
                    {{-.5f, .4f,0},l.tint,{0.f,0.f,1.f},{0.f,1.f}}};
                l.mesh=engine_.addMesh(v,{0,1,2,0,2,3,2,1,0,3,2,0});
            } else l.mesh=disk(l.tint);
        }
        while(l.mesh!=INVALID_ID && l.objects.size()<p.size()) {
            auto object=engine_.addObject(l.mesh);
            if(!object.isRenderable()) break;
            l.objects.push_back(std::move(object));
        }
        const auto n=std::min(p.size(),l.objects.size());
        for(std::size_t i=0;i<n;++i) {
            glm::mat4 m(1.f);
            m[0]={camera.right*p[i].size,0.f};
            m[1]={camera.up*p[i].size,0.f};
            m[2]={-camera.forward*p[i].size,0.f};
            m[3]={p[i].position,1.f};
            if(l.paper) {
                const float phase=p[i].age*8.f+float(i)*1.91f;
                m=glm::rotate(m,phase*.69f,{0.f,0.f,1.f});
                m[0]*=.24f+.76f*std::abs(std::cos(phase));
                m[3]+=glm::vec4(camera.right*(.045f*std::sin(phase)),0.f);
            }
            l.objects[i].setModelMatrix(m);
        }
        for(std::size_t i=n;i<l.shown;++i) l.objects[i].setModelMatrix(hidden());
        l.shown=n;
    }
public:
    explicit PartyEffects(Caldera::Engine::Engine& engine):engine_(engine) {}
    PartyEffects(const PartyEffects&)=delete;
    PartyEffects& operator=(const PartyEffects&)=delete;
    ~PartyEffects() {release();}
    void puff(glm::vec3 at) {smoke_.emitter.burst(at,5);}
    void confetti(glm::vec3 at) {
        paperA_.emitter.burst(at+glm::vec3(0.f,.2f,0.f),15);
        paperB_.emitter.burst(at+glm::vec3(0.f,.2f,0.f),15);
    }
    void muzzle(glm::vec3 at) {flash_.emitter.burst(at,2);smoke_.emitter.burst(at,4);}
    void explosion(glm::vec3 at) {burst_.emitter.burst(at,28);dust_.emitter.burst(at,20);}
    void frame(const Caldera::Core::Camera& camera,float dt) {
        if(!std::isfinite(dt)) return;
        for(auto* l:{&flash_,&smoke_,&burst_,&dust_,&paperA_,&paperB_}) show(*l,camera,std::clamp(dt,0.f,.075f));
    }
    std::size_t active() const {
        return flash_.emitter.particles().size()+smoke_.emitter.particles().size()+
               burst_.emitter.particles().size()+dust_.emitter.particles().size()+
               paperA_.emitter.particles().size()+paperB_.emitter.particles().size();
    }
    void clear() {
        for(auto* l:{&flash_,&smoke_,&burst_,&dust_,&paperA_,&paperB_}) {
            l->emitter.clear();
            for(std::size_t i=0;i<l->shown;++i) l->objects[i].setModelMatrix(hidden());
            l->shown=0;
        }
    }
    void release() {
        clear();
        for(auto* l:{&flash_,&smoke_,&burst_,&dust_,&paperA_,&paperB_}) {
            for(auto& object:l->objects) object.destroy();
            l->objects.clear();
        }
    }
};
}
