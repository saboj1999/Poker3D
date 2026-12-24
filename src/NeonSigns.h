#pragma once
#include <Caldera/Engine/Caldera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace Poker3D {
struct NeonPlacement {
    const char* key;
    glm::vec3 origin;
    glm::vec3 inward;
    float yaw;
    glm::vec3 spill;
};
inline const std::array<NeonPlacement,3> neonPlacements{{
    {"jackpot",{-2.42f,2.44f,-3.992f},{0,0,1},0.f,{1.f,.043956f,.67033f}},
    {"white-house",{4.492f,2.23f,-1.42f},{-1,0,0},-1.570796327f,{.06f,.52f,1.f}},
    {"love",{-4.492f,2.29f,.36f},{1,0,0},1.570796327f,{1.f,.018f,.004f}}
}};
inline void placeNeonSigns(Caldera::Engine::Engine& engine) {
    static_assert(std::endian::native==std::endian::little);
    for(const auto& sign:neonPlacements) {
        const std::string path=std::string("assets/models/neon-signs/")+sign.key+".neon";
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f) throw std::runtime_error("Missing wall sign: "+path);
        const auto size=f.tellg(); f.seekg(0);
        std::array<std::uint32_t,3> header{};
        auto read=[&](auto* out,std::size_t count) {
            return bool(f.read(reinterpret_cast<char*>(out),static_cast<std::streamsize>(sizeof(*out)*count)));
        };
        if(!read(header.data(),header.size()) || header[0]!=0x314e454eu ||
           header[1]<3 || header[1]>50000 || header[2]<3 || header[2]>50000 || header[2]%3 ||
           size!=std::streamoff(12+36*header[1]+4*header[2]))
            throw std::runtime_error("Bad neon mesh header: "+path);
        std::vector<Caldera::Core::Vertex> verts;
        verts.reserve(header[1]); unsigned lit=0;
        for(std::uint32_t i=0;i<header[1];++i) {
            std::array<float,9> v{};
            if(!read(v.data(),v.size()) ||
               !std::all_of(v.begin(),v.end(),[](float x){return std::isfinite(x);}))
                throw std::runtime_error("Bad neon vertex: "+path);
            if(std::max({v[3],v[4],v[5]})>1.1f) { ++lit; for(unsigned c=3;c<6;++c) v[c]*=1.18f; }
            verts.push_back({{v[0],v[1],v[2]},{v[3],v[4],v[5]},{v[6],v[7],v[8]},{0,0}});
        }
        std::vector<std::uint32_t> indices(header[2]);
        if(!lit || !read(indices.data(),indices.size()) ||
           std::any_of(indices.begin(),indices.end(),[&](auto i){return i>=verts.size();}))
            throw std::runtime_error("Bad neon surface: "+path);
        const auto mesh=engine.addMesh(std::move(verts),std::move(indices));
        if(mesh==INVALID_ID) throw std::runtime_error("Could not upload wall sign: "+path);
        auto mount=engine.addObject(mesh);
        mount.setModelMatrix(glm::rotate(glm::translate(glm::mat4(1.f),sign.origin),sign.yaw,glm::vec3(0,1,0)));
#ifdef POKER3D_NATIVE_SPOTLIGHT
        // Aim from the room back onto the sign. Sign spill has no shadow slot, so
        // it neither competes with the pendant nor casts a fake sign silhouette.
        const auto light=engine.addSpotLight(false,sign.origin+1.15f*sign.inward,-sign.inward,
            2.25f*sign.spill,2.65f,37.f,60.f);
        if(light==INVALID_ID) throw std::runtime_error("Could not register wall sign light: "+path);
#endif
    }
}
}
