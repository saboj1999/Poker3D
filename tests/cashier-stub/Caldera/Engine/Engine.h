#pragma once
#include <Caldera/Engine/ScreenSprites.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <map>
#include <optional>
inline constexpr unsigned INVALID_ID=~0u;
namespace Caldera::Core {
struct Vertex { glm::vec3 position,color,normal; glm::vec2 uv; };
}
namespace Caldera::Engine {
struct CalderaObject {
    unsigned physics=INVALID_ID;
    bool hasMesh() const {return true;}
    void setPhysicsBody(unsigned id) {physics=id;}
    unsigned getPhysicsId() const {return physics;}
    void setMass(float) {}
    void setColliderHalfExtents(glm::vec3) {}
    void setRestitution(float) {}
    void setFriction(float) {}
    void setDamping(float) {}
    void setAngularDamping(float) {}
    void setVelocity(glm::vec3) {}
    void setAngularVelocity(glm::vec3) {}
    void setPosition(glm::vec3) {}
    void setTexture(unsigned) {}
    void setModelMatrix(glm::mat4) {}
    void destroy() {}
};
class Engine {
    ScreenHud text;
    ScreenSprites sprites;
    std::map<unsigned,glm::vec3> bodies_;
    unsigned nextBody_=1;
public:
    unsigned totalObjects{};
    unsigned addBody(glm::vec3 at) {const auto id=nextBody_++;bodies_[id]=at;return id;}
    std::optional<glm::vec3> getBodyPosition(unsigned id) const {
        const auto at=bodies_.find(id);
        if(at==bodies_.end()) return {};
        return at->second;
    }
    void removeBody(unsigned id){bodies_.erase(id);}
    unsigned addTexture(const std::string&) { return 42; }
    unsigned addMesh(const std::vector<Core::Vertex>&,const std::vector<unsigned>&) { return 5; }
    CalderaObject addObject(unsigned,unsigned=INVALID_ID) { ++totalObjects; return {}; }
    CalderaObject addModel(unsigned,glm::vec3) {return {};}
    ScreenHud& screenHud() {return text;}
    ScreenSprites& screenSprites() {return sprites;}
};
}
