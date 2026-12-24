#pragma once
#include "CatBehavior.h"
#include <Caldera/Engine/Caldera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <bit>
#include <random>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
namespace Poker3D {
class CatNpc {
public:
    CatBehavior behavior;
    CatNpc(Caldera::Engine::Engine& engine,bool demo,bool smoke=false):behavior(demo,smoke?0xb7419a2du:std::random_device{}()),engine_(engine) {
        static_assert(std::endian::native==std::endian::little);
        std::ifstream f("assets/models/room-cat/poker-cat-poses.bin",std::ios::binary|std::ios::ate);
        if(!f) throw std::runtime_error("Missing room cat pose cache");
        const auto fileSize=f.tellg();
        f.seekg(0);
        std::array<std::uint32_t,4> header{};
        if(!take(f,header.data(),header.size()) || header[0]!=0x31544143u ||
           !header[1] || header[1]>20000 || !header[2] || header[2]>80000 ||
           header[2]%3 || header[3]!=catClips[std::size(catClips)-1].first+catClips[std::size(catClips)-1].count ||
           fileSize != std::streamoff(16+header[1]*8+header[2]*4+header[1]*12*header[3]))
            throw std::runtime_error("Invalid room cat pose cache");
        std::vector<float> uv(2*header[1]);
        std::vector<std::uint32_t> indices(header[2]);
        if(!take(f,uv.data(),uv.size()) || !take(f,indices.data(),indices.size()) ||
           std::any_of(indices.begin(),indices.end(),[&](auto i){return i>=header[1];}))
            throw std::runtime_error("Invalid room cat geometry");
        for(std::size_t i=0;i<indices.size();i+=3) std::swap(indices[i+1],indices[i+2]);
        texture_=engine_.addTexture("poker-cat-atlas.png");
        if(texture_==INVALID_ID) throw std::runtime_error("Missing cat atlas");
        meshes_.assign(header[3],INVALID_ID);
        std::vector<std::int16_t> pose(6*header[1]);
        for(unsigned i=0;i<header[3];++i) {
            if(!take(f,pose.data(),pose.size())) throw std::runtime_error("Truncated room cat pose");
            // Keep every source clip in the cache, but don't allocate the two unused jumps.
            if(i>=catClip(CatMotion::Startle).first && i<catClip(CatMotion::FloorNap).first) continue;
            std::vector<Caldera::Core::Vertex> vertices;
            vertices.reserve(header[1]);
            for(unsigned j=0;j<header[1];++j) {
                const auto* a=&pose[6*j];
                glm::vec3 n(a[3],a[4],a[5]);
                n=glm::dot(n,n)>0.f?glm::normalize(n):glm::vec3(0,1,0);
                vertices.push_back({glm::vec3(a[0],a[1],a[2])/16000.f,glm::vec3(1.f),n,{uv[2*j],1.f-uv[2*j+1]}});
            }
            meshes_[i]=engine_.addMesh(std::move(vertices),indices);
            if(meshes_[i]==INVALID_ID) throw std::runtime_error("Room cat mesh allocation failed");
        }
        drawPose();
    }
    void drawPose() {
        drawPose(behavior.position,behavior.yaw,behavior.motion(),behavior.phase());
    }
    void hide() {
        if(visual_) visual_->setModelMatrix(glm::translate(glm::mat4(1.f),glm::vec3(0,-100,0)));
    }
    void drawPose(glm::vec3 position,float yaw,CatMotion motion,float phase) {
        const auto c=catClip(motion);
        const auto frame=c.first+std::min(c.count-1,static_cast<unsigned>(phase*float(c.count-1)+.5f));
        if(!visual_) visual_=std::make_unique<Caldera::Engine::CalderaObject>(engine_.addObject(meshes_.at(frame),texture_));
        else if(last_!=frame) visual_->setMesh(meshes_.at(frame),texture_);
        last_=frame;
        auto world=glm::translate(glm::mat4(1.f),position);
        world=glm::rotate(world,yaw,glm::vec3(0,1,0));
        visual_->setModelMatrix(world);
    }
private:
    Caldera::Engine::Engine& engine_;
    std::vector<std::uint32_t> meshes_;
    std::uint32_t texture_=INVALID_ID,last_=INVALID_ID;
    std::unique_ptr<Caldera::Engine::CalderaObject> visual_;
    template<class T> static bool take(std::istream& f,T* p,std::size_t count) {
        return bool(f.read(reinterpret_cast<char*>(p),std::streamsize(sizeof(T)*count)));
    }
};
}
