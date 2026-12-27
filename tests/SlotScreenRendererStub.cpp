#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <map>
#include <memory>
#include <cassert>
#include <iostream>
#include <cstdint>
#include <string>
#define INVALID_ID 0xffffffffu
namespace Caldera::Core {struct Vertex {glm::vec3 p,c,n;glm::vec2 uv;};}
namespace Caldera::Engine {
struct State {bool model=false;unsigned asset=0,texture=0;glm::mat4 transform{1.f};};
struct CalderaObject{
    std::shared_ptr<State> s;
    bool hasModel(){return s&&s->model;}
    void setModelMatrix(glm::mat4 m){s->transform=m;}
    void setTexture(unsigned t){s->texture=t;}
};
struct Engine{
    std::map<std::string,unsigned> textures,models;
    std::vector<std::shared_ptr<State>> objects;
    unsigned meshes=0,triangles=0;
    unsigned addTexture(const std::string& name){return textures.emplace(name,static_cast<unsigned>(textures.size()+1)).first->second;}
    unsigned loadModel(const std::string& name){return models.emplace(name,static_cast<unsigned>(models.size()+1)).first->second;}
    unsigned addMesh(const std::vector<Core::Vertex>& v,const std::vector<unsigned>& ix){
        assert(ix.size()%3==0);
        for(unsigned i=0;i<ix.size();i+=3){
            const auto &a=v.at(ix[i]),&b=v.at(ix[i+1]),&c=v.at(ix[i+2]);
            assert(glm::dot(glm::cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0.f);
            ++triangles;
        }return ++meshes;
    }
    CalderaObject addModel(unsigned id,glm::vec3 p){auto s=std::make_shared<State>();s->model=true;s->asset=id;s->transform=glm::translate(glm::mat4(1),p);objects.push_back(s);return{s};}
    CalderaObject addObject(unsigned mesh,unsigned t){assert(mesh&&t);auto s=std::make_shared<State>();s->asset=mesh;s->texture=t;objects.push_back(s);return{s};}
};
}
#include "../src/SlotCabinetPresentation.h"
using namespace Poker3D::Slots;
namespace C=Cabinet;
int main(){
    Caldera::Engine::Engine e;unsigned colliders=0;
    C::load(e,[&](auto,auto){++colliders;});
    assert(C::enabled&&colliders==33&&e.meshes==199&&e.triangles==710);
    const auto belongs=[&](const auto& o,unsigned id){
        return glm::length(glm::vec3(o->transform[3])-C::worldOrigin(id))<1e-4f;
    };
    unsigned idleFaces=0,ready=0;
    for(unsigned id=0;id<C::instances.size();++id){
        const auto t=e.textures.at(C::Screen::sets[C::instances[id].design].background);
        unsigned n=0;
        for(auto& o:e.objects)if(!o->model&&belongs(o,id)){
            if(o->texture==t)++n;
            if(o->texture==e.textures.at("slot-v007-status-0.png"))++ready;
        }
        assert(n==1);++idleFaces;
    }
    assert(idleFaces==33&&ready==33);
    unsigned video=0;while(C::design(video).classic)++video;
    const auto background=e.textures.at(C::Screen::sets[C::instances[video].design].background);
    std::shared_ptr<Caldera::Engine::State> face;
    for(auto& o:e.objects)if(!o->model&&belongs(o,video)&&o->texture==background)face=o;
    assert(face);
    C::present(video,Phase::Spinning,{Symbol::Cherry,Symbol::Lemon,Symbol::Bar},.4f);
    C::present(video,Phase::Result,{Symbol::Cherry,Symbol::Lemon,Symbol::Bar},1.f);
    for(auto symbol:{0,1,5}){
        auto t=e.textures.at("slot-v007-symbol-"+std::to_string(symbol)+".png");unsigned n=0;
        for(auto& o:e.objects)if(!o->model&&belongs(o,video)&&o->texture==t)++n;
        assert(n==1);
    }
    C::presentPaytable(video,true);
    assert(face->texture==e.textures.at("slot-v007-paytable-video.png")&&belongs(face,video));
    for(auto symbol:{0,1,5}){auto t=e.textures.at("slot-v007-symbol-"+std::to_string(symbol)+".png");for(auto& o:e.objects)if(!o->model&&belongs(o,video))assert(o->texture!=t);}
    C::presentPaytable(video,false);assert(face->texture==background);
    C::presentControls(video,25,1000,true);
    unsigned digit=0;for(auto& o:e.objects)if(!o->model&&belongs(o,video)&&o->texture==e.textures.at("slot-v007-digit-1.png"))++digit;assert(digit==1);
    std::cout<<"Actual slot loader stub: 33 idle panel/title/READY faces, all 199 mesh uploads clockwise, physical video symbols/result, mounted paytable and verified digits PASS\n";
}
