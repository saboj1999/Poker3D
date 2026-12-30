#pragma once
#include "BubbleMultiAssetGate.h"
#include <Caldera/Engine/Caldera.h>
#include <stdexcept>
namespace Poker3D::BubbleMultiRuntimeVisual {
namespace P=BubbleMultiPlacement; namespace V=BubbleMultiPresentation;
using Id=BubbleMultiMachine::Id;
using Engine=Caldera::Engine::Engine;
using Object=Caldera::Engine::CalderaObject;
inline constexpr std::array<Id,2> newIds{Id::Crown,Id::Personal};
inline glm::mat4 hidden(){return glm::translate(glm::mat4(1),glm::vec3(0,-1000,0));}
inline bool liveModule(const V::Module& m) {
    const std::string_view p=m.path;
    // Installer retains neutral art and glass for immutable complete kit.
    // Live scene uses exactly one sign/display per station and open opaque guard.
    return p.find("-offline-")==p.npos&&p.find("-glass-")==p.npos;
}
inline std::optional<unsigned> dieIndex(std::string_view p) {
    if(p.find("-die-a-")!=p.npos)return 0;
    if(p.find("-die-b-")!=p.npos)return 1;
    return {};
}
inline glm::mat4 glyphMatrix(const V::Glyph& g) {
    glm::mat4 m(1);const auto right=g.br-g.bl,up=g.tl-g.bl;
    m[0]=glm::vec4(right,0);m[1]=glm::vec4(up,0);
    m[2]=glm::vec4(glm::normalize(glm::cross(right,up)),0);m[3]=glm::vec4(g.bl,1);return m;
}
class Visual {
    struct ModuleObject {Id id;std::optional<unsigned> die;Object object;};
    struct Display {const V::Face* face;std::array<std::string,3> last{};std::vector<Object> glyphs;};
    std::vector<ModuleObject> objects_;
    std::vector<Display> displays_;
    std::array<std::uint32_t,95> glyphMeshes_{};
    std::uint32_t atlas_=INVALID_ID;
    Engine* engine_{};
    static std::uint32_t mesh(Engine& e,InventoryTileUv uv) {
        std::vector<Caldera::Core::Vertex> v{{{0,0,0},{1,1,1},{0,0,1},{uv.u,uv.v1}},
           {{1,0,0},{1,1,1},{0,0,1},{uv.u1,uv.v1}},{{1,1,0},{1,1,1},{0,0,1},{uv.u1,uv.v}},
           {{0,1,0},{1,1,1},{0,0,1},{uv.u,uv.v}}};
        return e.addMesh(v,{0u,2u,1u,0u,3u,2u});
    }
public:
    bool loaded()const{return engine_!=nullptr;}
    void clear(){
        for(auto& d:displays_)for(auto& o:d.glyphs)o.destroy();
        for(auto& m:objects_)m.object.destroy();
        displays_.clear();objects_.clear();engine_=nullptr;
    }
    template<class Collider> void load(Engine& e,Collider addCollider) {
        if(loaded())throw std::runtime_error("Bubble multi already loaded");
        if(!BubbleMultiAssetGate::exact())throw std::runtime_error("Bubble multi exact runtime asset hash mismatch");
        engine_=&e;
        try {
            atlas_=e.addTexture("wh-bubble-v007-live-glyphs.png");
            if(atlas_==INVALID_ID)throw std::runtime_error("Bubble multi glyph texture unavailable");
            for(unsigned i=0;i<glyphMeshes_.size();++i){
                glyphMeshes_[i]=mesh(e,DecoHudArt::inkGlyph(i+32,0));
                if(glyphMeshes_[i]==INVALID_ID)throw std::runtime_error("Bubble multi glyph mesh unavailable");
            }
            for(const auto& m:V::modules)if(liveModule(m)){
                const auto model=e.loadModel(m.path);
                if(model==INVALID_ID)throw std::runtime_error("Bubble multi required model missing");
                const auto p=P::origin(m.machine)+m.pivot;
                auto object=e.addModel(model,p);
                if(!object.hasModel()){object.destroy();throw std::runtime_error("Bubble multi instance failed");}
                const auto die=dieIndex(m.path);
                object.setModelMatrix(die?hidden():glm::translate(glm::mat4(1),p));
                objects_.push_back({m.machine,die,std::move(object)});
            }
            for(const auto& face:V::faces)if(face.role==V::Role::Display)displays_.push_back({&face,{},{}});
            for(auto id:newIds)update(id,{});
            // Geometry and all public displays are verified/created before
            // installing any of the 11 exact colliders.
            for(auto id:newIds)for(const auto& box:P::body(id))addCollider(box.center,box.half);
        } catch(...){clear();throw;}
    }
    void update(Id id,const BubbleSolo::PublicView& state) {
        if(!loaded()||(id!=Id::Crown&&id!=Id::Personal))return;
        for(auto& m:objects_)if(m.id==id&&m.die)
            m.object.setModelMatrix(V::settledDie(id,*m.die,state).value_or(hidden()));
        const auto lines=V::publicLines(state);
        for(auto& d:displays_)if(d.face->machine==id&&d.last!=lines){
            for(auto& o:d.glyphs)o.destroy();d.glyphs.clear();
            for(const auto& g:V::glyphs(*d.face,state)){
                const auto index=(g.value<32||g.value>126?'?':g.value)-32;
                auto o=engine_->addObject(glyphMeshes_[index],atlas_);
                o.setModelMatrix(glyphMatrix(g));d.glyphs.emplace_back(std::move(o));
            }
            d.last=lines;
        }
    }
};
}
