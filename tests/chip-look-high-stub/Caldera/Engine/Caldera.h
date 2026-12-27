#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>
inline constexpr std::uint32_t INVALID_ID=~std::uint32_t{};
namespace Caldera::Core {
struct Vertex { glm::vec3 position,color,normal; glm::vec2 uv; };
}
namespace Caldera::Engine {
struct Record { std::uint32_t texture{}; glm::vec3 position{}; bool visible=true; };
struct CalderaObject {
    std::vector<Record>* pool{};
    std::size_t index{};
    bool hasMesh() const {return true;}
    void setTexture(std::uint32_t id) {pool->at(index).texture=id;}
    void setPosition(glm::vec3 p) {pool->at(index).position=p;}
    void destroy() {pool->at(index).visible=false;}
};
struct Engine {
    std::vector<std::string> loaded;
    std::vector<Record> objects;
    std::uint32_t addMesh(const std::vector<Core::Vertex>&,const std::vector<std::uint32_t>&) {return 101;}
    CalderaObject addObject(unsigned,unsigned texture) {objects.push_back({texture,{}});return {&objects,objects.size()-1};}
    std::string fail;
    std::uint32_t addTexture(const std::string& path) {
        if(path==fail) return INVALID_ID;
        const auto at=std::find(loaded.begin(),loaded.end(),path);
        if(at!=loaded.end()) return static_cast<std::uint32_t>(at-loaded.begin());
        loaded.push_back(path);
        return static_cast<std::uint32_t>(loaded.size()-1);
    }
};
}
