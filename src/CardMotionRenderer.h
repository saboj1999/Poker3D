#pragma once
#include "CardMotion.h"
#include "TableProps.h"
#include <glm/gtc/matrix_transform.hpp>
#include <optional>

namespace Poker3D {
template<std::size_t N,class Timing=CardMotion::DefaultTiming>
class CardMotionRenderer {
    using Object=Caldera::Engine::CalderaObject;
    struct Rendered {
        std::optional<Object> object;
        CardMotion::Surface surface{};
        std::uint8_t face{};
        void clear(){if(object) object->destroy();object.reset();surface={};face=0;}
    };
    std::array<Rendered,N> active_,outgoing_;
    CardMotion::Track<N,Timing> track_;
    template<class Mesh,class World>
    static void draw(Caldera::Engine::Engine& e,Rendered& r,const CardMotion::Sample& s,
                     const Mesh& mesh,const World& world) {
        if(!s.visible()){r.clear();return;}
        if(!r.object || r.surface!=s.surface || r.face!=s.face){
            r.clear();
            const auto [m,t]=mesh(s.surface,s.face);
            r.object.emplace(e.addObject(m,t));r.surface=s.surface;r.face=s.face;
        }
        const auto& p=s.pose;
        auto transform=glm::translate(glm::mat4(1.f),world(glm::vec3(p.x,p.y,p.z)));
        transform=glm::rotate(transform,p.yaw,glm::vec3(0,1,0));
        // Lift the center during the roll so the lower edge stays above the felt.
        transform=glm::translate(transform,glm::vec3(0,.5f*tableProps::cardW*std::sin(s.roll),0));
        transform=glm::rotate(transform,s.roll,glm::vec3(0,0,1));
        r.object->setModelMatrix(transform);
    }
public:
    static CardMotion::Pose pose(glm::vec3 p,float yaw=0.f){return {p.x,p.y,p.z,yaw};}
    void observe(CardMotion::Stamp stamp,const std::array<CardMotion::Target,N>& targets,
                 CardMotion::Pose shoe,CardMotion::Pose discard){
        track_.observe(stamp,targets,shoe,discard);
    }
    void tick(float dt){track_.tick(dt);}
    bool settled() const{return track_.settled();}
    template<class Mesh,class World>
    void draw(Caldera::Engine::Engine& e,const Mesh& mesh,const World& world) {
        for(std::size_t i=0;i<N;++i){
            const auto s=track_.sample(i);
            draw(e,active_[i],s.card,mesh,world);
            draw(e,outgoing_[i],s.collecting,mesh,world);
        }
    }
    void clear(){for(auto& r:active_)r.clear();for(auto& r:outgoing_)r.clear();track_.clear();}
};
}
