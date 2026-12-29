#pragma once
#include "PinballContract.h"
#include "PinballBoardV006.h"
#include "PinballPlacement.h"
#include "PinballMidnightParts.h"
#include <Caldera/Engine/Caldera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace Poker3D::PinballPresentation {
using Object=Caldera::Engine::CalderaObject;
using Engine=Caldera::Engine::Engine;
namespace Core=PinballMidnight;
inline const glm::vec3 normal=glm::normalize(glm::vec3(0,1,.13f/1.20f));
inline glm::vec3 field(Core::Vec p){return {float(p.x),.94f+.13f*float(p.s)/1.20f,.60f-float(p.s)};}
inline glm::mat4 at(glm::vec3 local){return glm::translate(glm::mat4(1),PinballPlacement::origin+local);}
inline glm::mat4 hidden(){return glm::translate(glm::mat4(1),glm::vec3(0,-1000,0));}
inline std::optional<unsigned> findPart(std::string_view name){for(unsigned i=0;i<parts.size();++i)if(parts[i].name==name)return i;return {};}
inline unsigned partIndex(std::string_view name){if(auto id=findPart(name))return *id;throw std::runtime_error("Unknown pinball component");}
inline constexpr const char* manifestDigest="df6a8fe324c49fe96983711e915c76f1892f55b21ab86730af86a942644ce94f";
inline constexpr const char* installMarker="assets/models/pinball-midnight-express-v006/runtime-installed.sha256";
// Rev10 Caldera ignores local transforms on imported glTF child meshes.
inline std::filesystem::path bakedPath(std::string_view source){
    const auto name=std::filesystem::path(source).filename();
    return std::filesystem::path("assets/models/pinball-midnight-express-v006-baked")/name;
}
inline bool assetsPresent(){
    std::ifstream marker(installMarker);std::string digest,extra;
    if(!(marker>>digest)||digest!=manifestDigest||(marker>>extra))return false;
    for(const auto& p:required){std::error_code ec;if(!std::filesystem::is_regular_file(p.path,ec)||std::filesystem::file_size(p.path,ec)!=p.bytes||ec)return false;}
    for(const auto& p:parts){std::error_code ec;const auto baked=bakedPath(p.path);
        if(!std::filesystem::is_regular_file(baked,ec)||ec||std::filesystem::file_size(baked,ec)<28||ec)return false;}
    return true;
}
class Visual {
    glm::vec3 origin_=PinballPlacement::origin;
    glm::mat4 at(glm::vec3 local) const{return glm::translate(glm::mat4(1),origin_+local);}
    std::array<std::optional<Object>,parts.size()> objects_{};
    std::array<std::optional<Object>,9> digits_{};
    std::optional<Object> ballGuide_;
    std::array<std::uint32_t,10> digitMeshes_{};
    std::uint32_t digitTexture_{INVALID_ID};
    std::uint32_t displayed_{~0u};
    std::array<float,parts.size()> flashes_{};
    std::uint64_t consumed_{},spinnerSerial_{},visualReset_{};
    float spinnerAngle_{},spinnerVelocity_{};
    static void rect(std::vector<Caldera::Core::Vertex>& v,std::vector<std::uint32_t>& indices,float x,float y,float w,float h){
        const auto n=static_cast<std::uint32_t>(v.size());const glm::vec3 color{2.15f,1.25f,.35f};
        for(const auto& p:std::array<glm::vec3,4>{{{x,y,0},{x+w,y,0},{x+w,y+h,0},{x,y+h,0}}})
            v.push_back({p,color,{0,0,1},{.5f,.5f}});
        // Existing Caldera procedural meshes require clockwise front winding.
        indices.insert(indices.end(),{n,n+2,n+1,n,n+3,n+2});
    }
    static unsigned ballGuideMesh(Engine& e){
        // Two thin, contrasting bands on the sloped felt, never a collider,
        // never an alternative ball pose or a modification to the return opening.
        std::vector<Caldera::Core::Vertex> vertices;
        std::vector<std::uint32_t> indices;
        constexpr unsigned sides=24;
        constexpr std::array<float,3> radii{.019f,.023f,.026f};
        const auto rear=glm::normalize(glm::cross(normal,glm::vec3(1,0,0)));
        const auto point=[&](unsigned n,float radius){
            const auto a=2.f*float(Core::pi)*float(n)/sides;
            return glm::vec3(std::cos(a)*radius,0,0)+rear*(std::sin(a)*radius);
        };
        for(unsigned ring=0;ring<2;++ring)for(unsigned k=0;k<sides;++k){
            const unsigned j=static_cast<unsigned>(vertices.size());
            const glm::vec3 color=ring==0?glm::vec3(1.72f,1.20f,.40f):glm::vec3(.13f,.08f,.035f);
            for(const auto& p:std::array<glm::vec3,4>{point(k,radii[ring+1]),point(k+1,radii[ring+1]),
                point(k+1,radii[ring]),point(k,radii[ring])})vertices.push_back({p,color,normal,{.5f,.5f}});
            indices.insert(indices.end(),{j,j+2,j+1,j,j+3,j+2});
        }
        return e.addMesh(vertices,indices);
    }
    void move(unsigned id,const glm::mat4& m){if(objects_[id])objects_[id]->setModelMatrix(m);}
    void place(std::string_view name,const glm::mat4& m){move(partIndex(name),m);}
    void flash(std::string_view name){flashes_[partIndex(name)]=.24f;}
    void reflect(std::string_view name,bool lit){
        const auto base=partIndex(name);const auto hit=partIndex(std::string(name)+"-hit");
        move(base,lit?hidden():at(parts[base].pivot));move(hit,lit?at(parts[hit].pivot):hidden());
    }
    void score(std::uint32_t n){
        if(n==displayed_)return;
        displayed_=n;
        // 9 actual amber seven-segment digits within .43x.12m physical panel.
        // One reusable mesh per digit, no text texture or wallet dependency.
        bool any=false;
        for(unsigned i=9;i-->0;){
            if(n||!any){const unsigned value=n%10;n/=10;any=true;
                digits_[i]->setMesh(digitMeshes_[value],digitTexture_);
                digits_[i]->setModelMatrix(at({-.198f+float(i)*.044f,1.411f,-.560f}));
            }else digits_[i]->setModelMatrix(hidden());
        }
    }
public:
    struct SharedMeshes {
        const Engine* owner=nullptr;
        std::array<std::uint32_t,parts.size()> models{};
        std::array<std::uint32_t,10> digits{};
        std::uint32_t texture=INVALID_ID,guide=INVALID_ID;
    };
    template<class AddCollider> void load(Engine& e,AddCollider addCollider,
        glm::vec3 origin=PinballPlacement::origin,SharedMeshes* reusable=nullptr){
        SharedMeshes privateMeshes;
        auto& assets=reusable?*reusable:privateMeshes;
        if(assets.owner&&assets.owner!=&e)throw std::runtime_error("Pinball meshes belong to another scene engine.");
        if(!assets.owner){
            if(!assetsPresent())throw std::runtime_error("Exact Pinball v006 runtime or compatibility bake missing; reinstall matching private overlay.");
            for(unsigned i=0;i<parts.size();++i){
                assets.models[i]=e.loadModel(bakedPath(parts[i].path).generic_string());
                if(assets.models[i]==INVALID_ID)throw std::runtime_error(std::string("Pinball component missing: ")+parts[i].path);
            }
            assets.texture=e.addTexture("default_texture.png");
            if(assets.texture==INVALID_ID)throw std::runtime_error("Pinball display texture missing");
        constexpr std::array<unsigned,10> masks{0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        for(unsigned i=0;i<10;++i){
            std::vector<Caldera::Core::Vertex> v;std::vector<std::uint32_t> idx;
            const auto bit=[&](unsigned n){return masks[i]&(1u<<n);};
            if(bit(0))rect(v,idx,.006f,.064f,.026f,.006f);
            if(bit(1))rect(v,idx,.032f,.037f,.006f,.027f);
            if(bit(2))rect(v,idx,.032f,.006f,.006f,.027f);
            if(bit(3))rect(v,idx,.006f,0,.026f,.006f);
            if(bit(4))rect(v,idx,0,.006f,.006f,.027f);
            if(bit(5))rect(v,idx,0,.037f,.006f,.027f);
            if(bit(6))rect(v,idx,.006f,.032f,.026f,.006f);
            assets.digits[i]=e.addMesh(v,idx);if(assets.digits[i]==INVALID_ID)throw std::runtime_error("Pinball digits failed");
        }
            assets.guide=ballGuideMesh(e);
            if(assets.guide==INVALID_ID)throw std::runtime_error("Pinball ball contrast cue failed");
            assets.owner=&e;
        }
        origin_=origin;digitMeshes_=assets.digits;digitTexture_=assets.texture;
        for(unsigned i=0;i<parts.size();++i){
            auto o=e.addModel(assets.models[i],origin_+parts[i].pivot);
            if(!o.hasModel())throw std::runtime_error("Pinball component instantiate failed");
            o.setModelMatrix((std::string_view(parts[i].name).ends_with("-hit")||std::string_view(parts[i].name).ends_with("-contact"))?hidden():at(parts[i].pivot));objects_[i].emplace(std::move(o));
        }
        for(auto& digit:digits_){auto o=e.addObject(digitMeshes_[0],digitTexture_);o.setModelMatrix(hidden());digit.emplace(std::move(o));}
        auto cue=e.addObject(assets.guide,digitTexture_);cue.setModelMatrix(hidden());ballGuide_.emplace(std::move(cue));
        const auto mid=(PinballPlacement::low+PinballPlacement::high)*.5f,half=(PinballPlacement::high-PinballPlacement::low)*.5f;
        addCollider(origin_+mid,half);
        update(Core::View{},0.);
    }
    void update(const Core::View& v,double elapsed,bool focusedPlay=false){
        const auto dt=float(std::clamp(elapsed,0.,.1));
        if(v.explicitLights){
            // Native-event session owns timers/masks independently of the
            // short diagnostic event ring; a burst cannot lose a lamp.
            if(v.visualReset!=visualReset_){spinnerAngle_=spinnerVelocity_=0;visualReset_=v.visualReset;}
            for(unsigned i=0;i<3;++i){
                flashes_[partIndex("pop-"+std::to_string(i+1))]=v.popFlash[i];
                flashes_[partIndex("rollover-"+std::to_string(i+1))]=v.laneFlash[i];
            }
            for(unsigned i=0;i<5;++i)flashes_[partIndex("bank-"+std::to_string(i+1))]=v.targetFlash[i];
            for(unsigned i=0;i<2;++i){
                flashes_[partIndex(i==0?"slingshot-left":"slingshot-right")]=v.slingFlash[i];
                if(const auto id=findPart(i==0?"flipper-left-contact":"flipper-right-contact"))
                    move(*id,v.flipperFlash[i]>0?at(parts[*id].pivot):hidden());
            }
            flashes_[partIndex("spinner")]=v.spinnerFlash;
            if(v.spinnerSerial && v.spinnerSerial!=spinnerSerial_){spinnerVelocity_=20.f;spinnerSerial_=v.spinnerSerial;}
            if(v.spinnerFlash<=0)spinnerVelocity_=0;
            consumed_=v.eventSerial;
        }else{
        // Historical deterministic harness only, never the live ball authority.
        for(auto& t:flashes_)t=std::max(0.f,t-dt);
        const auto first=std::max(consumed_+1,v.eventSerial>=v.events.size()?v.eventSerial-v.events.size()+1:1);
        for(auto serial=first;serial<=v.eventSerial&&serial; ++serial){
            const auto& event=v.events[(serial-1)%v.events.size()];if(event.serial!=serial)continue;
            switch(event.kind){
                case Core::EventKind::Pop:flash("pop-"+std::to_string(event.index+1));break;
                case Core::EventKind::Sling:flash(event.index==0?"slingshot-left":"slingshot-right");break;
                case Core::EventKind::Target:flash("bank-"+std::to_string(event.index+1));break;
                case Core::EventKind::Lane:flash("rollover-"+std::to_string(event.index+1));break;
                case Core::EventKind::Spinner:flash("spinner");spinnerVelocity_=20.f;break;
                case Core::EventKind::TargetBank:for(unsigned i=1;i<=5;++i)flash("bank-"+std::to_string(i));break;
                case Core::EventKind::LaneBank:for(unsigned i=1;i<=3;++i)flash("rollover-"+std::to_string(i));break;
                default:break;
            }
            if(serial==v.eventSerial)break;
        }
        consumed_=std::max(consumed_,v.eventSerial);
        }
        const bool visibleBall=v.phase!=Core::Phase::GameOver&&v.ballPoseValid;
        place("ball",visibleBall?at(field(v.ball)+normal*float(v.ballNormalOffset)):hidden());
        if(ballGuide_)ballGuide_->setModelMatrix(focusedPlay&&visibleBall?at(field(v.ball)+normal*.006f):hidden());
        for(unsigned i=0;i<2;++i){
            const auto name=i==0?"flipper-left":"flipper-right";
            place(name,glm::rotate(at(parts[partIndex(name)].pivot),float(v.flippers[i]),normal));
        }
        place("plunger",at(parts[partIndex("plunger")].pivot+glm::vec3(0,0,.035f*float(v.charge))));
        for(unsigned i=0;i<3;++i){
            const auto name="pop-"+std::to_string(i+1);reflect(name,flashes_[partIndex(name)]>0);
        }
        for(unsigned i=0;i<5;++i){
            const auto name="bank-"+std::to_string(i+1);reflect(name,(v.targetMask&(1u<<i))||flashes_[partIndex(name)]>0);
        }
        for(unsigned i=0;i<3;++i){
            const auto name="rollover-"+std::to_string(i+1);reflect(name,(v.laneMask&(1u<<i))||flashes_[partIndex(name)]>0);
        }
        for(auto name:{"slingshot-left","slingshot-right"})reflect(name,flashes_[partIndex(name)]>0);
        spinnerAngle_=std::fmod(spinnerAngle_+spinnerVelocity_*dt,6.2831853f);spinnerVelocity_=std::max(0.f,spinnerVelocity_-dt*38.f);
        const auto spinning=flashes_[partIndex("spinner")]>0;
        for(auto name:{"spinner","spinner-hit"}){
            const bool shown=std::string_view(name).ends_with("-hit")==spinning;
            place(name,shown?glm::rotate(at(parts[partIndex(name)].pivot),spinnerAngle_,glm::vec3(1,0,0)):hidden());
        }
        constexpr std::array<const char*,4> routeNames{"inlane-left","inlane-right","outlane-left","outlane-right"};
        for(unsigned i=0;i<routeNames.size();++i){
            // Guest replicas expose actual admitted host position only, not
            // local input or inferred score. Await a sampled near-sensor pose.
            const bool sampled=v.phase==Core::Phase::Playing&&v.ballPoseValid&&v.ballNormalOffset<.035&&
                Core::norm(v.ball-PinballBoardV006::routes[i])<.015;
            reflect(routeNames[i],v.explicitLights?v.routeFlash[i]>0:sampled);
        }
        reflect("shooter-return-lamp",v.phase==Core::Phase::Ready&&v.ballPoseValid&&
            v.ball.s<.075&&v.ball.s>.054&&v.ball.x>.252&&v.ball.x<.283);
        score(v.score);
    }
};
}
