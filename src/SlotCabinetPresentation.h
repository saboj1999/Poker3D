#pragma once
// Runtime visuals use exact detached v007 model modules, not duplicate static full cabinets.
// Source-defined dynamic screen face pieces are clipped from the original physical monitor UV mesh.
#include "SlotCabinetLayout.h"
#include "SlotCabinetScreenMesh.inl"
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <string>
namespace Poker3D::Slots::Cabinet {
using Object=Caldera::Engine::CalderaObject;
using Engine=Caldera::Engine::Engine;
struct MachineVisual {
    std::optional<Object> shell,face,status;
    std::array<std::optional<Object>,6> buttons;
    std::array<std::optional<Object>,3> reels;
    std::array<std::optional<Object>,7> cash;
    std::array<std::optional<Object>,4> bet;
    std::uint32_t background{};
    bool paytable=false;
    unsigned stake=0,chips=0;
    bool localControls=false;
    Phase phase=Phase::Idle;
};
inline glm::mat4 matrix(unsigned id,glm::vec3 pivot={0,0,0}) {
    auto a=glm::translate(glm::mat4(1.f),toWorld(id,pivot));
    return glm::rotate(a,instances[id].front==1?0.f:3.141592653589793f,glm::vec3(0,1,0));
}
inline glm::mat4 hiddenMatrix(){return glm::translate(glm::mat4(1.f),glm::vec3(0,-1000,0));}
inline void move(std::optional<Object>& o,const glm::mat4&m){if(o)o->setModelMatrix(m);}
inline void texture(std::optional<Object>&o,std::uint32_t t){if(o)o->setTexture(t);}
struct VisualState {
    std::vector<MachineVisual> machines;
    std::array<std::uint32_t,6> symbols;
    std::array<std::uint32_t,11> digits;
    std::array<std::uint32_t,3> statuses;
    std::array<std::uint32_t,2> paytables;
};
template<typename Collider>
inline void load(Engine& e,Collider addCollider) {
    if(enabled)throw std::runtime_error("Slot cabinet setup repeated");
    auto v=std::make_shared<VisualState>();
    std::unordered_map<std::string,std::uint32_t> models,textures;
    auto tex=[&](std::string name){auto q=textures.find(name);if(q!=textures.end())return q->second;auto id=e.addTexture(name);if(id==INVALID_ID)throw std::runtime_error("Required slot texture missing: "+name);textures.emplace(name,id);return id;};
    auto model=[&](const Component& c,unsigned id)->Object{
        auto q=models.find(c.asset);std::uint32_t m;if(q==models.end()){m=e.loadModel(c.asset);if(m==INVALID_ID)throw std::runtime_error(std::string("Required slot visual missing: ")+c.asset);models.emplace(c.asset,m);}else m=q->second;
        auto o=e.addModel(m,toWorld(id,c.pivot));if(!o.hasModel())throw std::runtime_error(std::string("Slot component instantiate failed: ")+c.asset);o.setModelMatrix(matrix(id,c.pivot));return o;
    };
    std::unordered_map<const Screen::V*,std::uint32_t> meshes;
    auto plane=[&](Screen::Mesh m,unsigned id,std::uint32_t t)->Object{
        auto q=meshes.find(m.v);std::uint32_t meshId;
        if(q==meshes.end()){
            std::vector<Caldera::Core::Vertex> verts;verts.reserve(m.nv);for(std::size_t i=0;i<m.nv;++i){auto p=m.v[i];verts.push_back({{p.x,p.y,p.z},{1,1,1},{p.nx,p.ny,p.nz},{p.u,p.v}});}
            std::vector<std::uint32_t> idx(m.i,m.i+m.ni);meshId=e.addMesh(verts,idx);if(meshId==INVALID_ID)throw std::runtime_error("Slot active screen mesh failed");meshes.emplace(m.v,meshId);
        }else meshId=q->second;
        auto o=e.addObject(meshId,t);o.setModelMatrix(matrix(id));return o;
    };
    for(unsigned i=0;i<v->symbols.size();++i)v->symbols[i]=tex("slot-v007-symbol-"+std::to_string(i)+".png");
    for(unsigned i=0;i<v->digits.size();++i)v->digits[i]=tex("slot-v007-digit-"+std::to_string(i)+".png");
    for(unsigned i=0;i<v->statuses.size();++i)v->statuses[i]=tex("slot-v007-status-"+std::to_string(i)+".png");
    v->paytables={tex("slot-v007-paytable-video.png"),tex("slot-v007-paytable-classic.png")};
    v->machines.reserve(instances.size());
    for(unsigned id=0;id<instances.size();++id){
        const auto& d=design(id);const auto& s=Screen::sets.at(instances[id].design);
        if(s.classic!=d.classic)throw std::runtime_error("Slot screen design mismatch");
        MachineVisual m;
        m.shell.emplace(model(d.shell,id));
        for(unsigned k=0;k<6;++k)m.buttons[k].emplace(model(d.buttons[k],id));
        m.background=tex(s.background);m.face.emplace(plane(s.base,id,m.background));
        for(unsigned k=0;k<7;++k)m.cash[k].emplace(plane(s.cash[k],id,v->digits[10]));
        for(unsigned k=0;k<4;++k)m.bet[k].emplace(plane(s.bet[k],id,v->digits[10]));
        m.status.emplace(plane(s.status,id,v->statuses[0]));
        for(unsigned k=0;k<3;++k){
            if(d.classic)m.reels[k].emplace(model(d.reels[k],id));
            else m.reels[k].emplace(plane(s.reels[k],id,v->symbols[0]));
        }
        const auto center=(d.bounds.min+d.bounds.max)*.5f,half=(d.bounds.max-d.bounds.min)*.5f;
        addCollider(toWorld(id,center),half);
        v->machines.emplace_back(std::move(m));
    }
    auto updateOverlay=[v](unsigned id){
        auto&m=v->machines.at(id);const auto&d=design(id);const auto at=matrix(id);const auto hide=hiddenMatrix();
        texture(m.face,m.paytable?v->paytables[d.classic?1:0]:m.background);
        for(auto &o:m.cash)move(o,m.paytable?hide:at);
        for(auto &o:m.bet)move(o,m.paytable?hide:at);
        move(m.status,m.paytable?hide:at);
        if(!d.classic)for(auto&o:m.reels)move(o,m.paytable?hide:at);
    };
    auto setDigits=[v](auto&objects,unsigned value,bool show){
        // Right-aligned bounded unsigned values; blank is 10. Caller supplies host-authenticated chips.
        bool any=false;for(std::size_t i=objects.size();i-->0;){unsigned k=10;if(show&&(value||!any)){k=value%10;value/=10;any=true;}texture(objects[i],v->digits[k]);}
    };
    controlsPresentation=[v,setDigits](unsigned id,unsigned stake,unsigned chips,bool canPlay){
        if(id>=v->machines.size()||chips>static_cast<unsigned>(cap)||stake>5000)return;
        auto&m=v->machines[id];m.stake=stake;m.chips=chips;m.localControls=canPlay;
        const bool show=stake!=0;setDigits(m.cash,chips,show);setDigits(m.bet,stake,show);
    };
    paytablePresentation=[v,updateOverlay](unsigned id,bool show){
        if(id>=v->machines.size())return;auto&m=v->machines[id];if(m.paytable==show)return;m.paytable=show;updateOverlay(id);
    };
    presentation=[v,updateOverlay](unsigned id,Phase phase,Reels reels,float progress){
        if(id>=v->machines.size()||!valid(reels))return;
        auto&m=v->machines[id];const auto&d=design(id);
        if(phase==Phase::Spinning&&m.paytable){m.paytable=false;updateOverlay(id);}
        if(m.phase!=phase){m.phase=phase;texture(m.status,v->statuses[static_cast<unsigned>(phase)]);}
        const float t=std::clamp(progress,0.f,1.f);
        for(unsigned k=0;k<3;++k){
            // During Spin, the display uses only deterministic visual rotation, not an outcome.
            // Only authoritative Result reveals the supplied valid reel indices.
            const unsigned symbol=phase==Phase::Spinning?unsigned((int(t*38)+int(k)*2)%6):static_cast<unsigned>(reels[k]);
            if(d.classic){
                const unsigned q=(5u+6u+2u*k-symbol)%6u;
                const float angle=phase==Phase::Spinning?-(t*22.f+k*.6f)*3.141592653589793f:float(q)*1.047197551196598f;
                move(m.reels[k],glm::rotate(matrix(id,d.reels[k].pivot),angle,{1,0,0}));
            }else{
                texture(m.reels[k],v->symbols[symbol]);move(m.reels[k],m.paytable?hiddenMatrix():matrix(id));
            }
        }
    };
    // No feature advertisement or collision admission until every required asset has loaded.
    enabled=true;
}
}
