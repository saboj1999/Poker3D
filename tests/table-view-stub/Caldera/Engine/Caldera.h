#pragma once
#include "ScreenHud.h"
#include <glm/glm.hpp>
#include <vector>
#include <cstdint>

inline constexpr unsigned INVALID_ID=~0u;
namespace Caldera::Core {
struct Vertex { glm::vec3 position,color,normal; glm::vec2 uv; };
}
namespace Caldera::Engine {
struct ObjectRecord {
    glm::vec3 p{};
    unsigned texture{};
    bool visible=true;
};
struct CalderaObject {
    std::vector<ObjectRecord>* pool{};
    std::size_t id{};
    void setPosition(glm::vec3 p) { (*pool)[id].p=p; }
    void setModelMatrix(const glm::mat4& m) {setPosition(glm::vec3(m[3]));}
    void setTexture(unsigned texture) {(*pool)[id].texture=texture;}
    void destroy() {(*pool)[id].visible=false;}
};
class Engine {
    ScreenHud hud_;
public:
    std::vector<std::string> textures;
    std::vector<ObjectRecord> objects;
    unsigned addTexture(const std::string& name) {
        textures.push_back(name);
        return static_cast<unsigned>(textures.size()-1);
    }
    unsigned addMesh(const std::vector<Core::Vertex>&,const std::vector<std::uint32_t>&) {return 1;}
    CalderaObject addObject(unsigned,unsigned texture=INVALID_ID) {
        objects.push_back({{},texture});
        return {&objects,objects.size()-1};
    }
    ScreenHud& screenHud() {return hud_;}
};
}
