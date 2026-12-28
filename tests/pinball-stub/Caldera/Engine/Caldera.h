#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <string>
#include <cassert>
#include <cstdint>
#include <optional>
inline constexpr std::uint32_t INVALID_ID=~0u;
namespace Caldera::Core {struct Vertex{glm::vec3 position,color,normal;glm::vec2 uv;};}
namespace Caldera::Engine {
struct ObjectData {std::string model;glm::mat4 matrix{1};std::uint32_t mesh{},texture{};};
struct FakeBody {
 glm::vec3 position{},velocity{},rotation{},half{};
 float radius{};
 bool live{true},fixed{};
};
class CalderaObject {
 std::shared_ptr<ObjectData> data_;
 std::vector<FakeBody>* bodies_{};
 unsigned id_=INVALID_ID;
public:
 explicit CalderaObject(std::shared_ptr<ObjectData> d,std::vector<FakeBody>* b=nullptr):data_(std::move(d)),bodies_(b){}
 void destroy(){}
 void setPhysicsBody(unsigned id){id_=id;}
 unsigned getPhysicsId()const{return id_;}
 void setPosition(glm::vec3 p){bodies_->at(id_).position=p;}
 void setRotation(glm::vec3 a){bodies_->at(id_).rotation=a;}
 void setColliderHalfExtents(glm::vec3 h){bodies_->at(id_).half=h;}
 void setStatic(bool v){bodies_->at(id_).fixed=v;}
 void setVelocity(glm::vec3 v){bodies_->at(id_).velocity=v;}
 void impulse(glm::vec3 v){bodies_->at(id_).velocity+=v;}
 void setRestitution(float){}
 void setMass(float){}
 void setDamping(float){}
 void setFriction(float){}
 void setAngularDamping(float){}
 bool hasModel()const{return !data_->model.empty();}
 void setModelMatrix(const glm::mat4& m){data_->matrix=m;}
 void setMesh(std::uint32_t m,std::uint32_t t){data_->mesh=m;data_->texture=t;}
};
class Engine {
 std::vector<std::string> models_;
public:
 std::vector<std::shared_ptr<ObjectData>> objects;
 std::vector<FakeBody> bodies;
 unsigned addBody(glm::vec3 p){bodies.push_back({p});return static_cast<unsigned>(bodies.size()-1);}
 void removeBody(unsigned id){assert(bodies.at(id).live);bodies.at(id).live=false;}
 std::optional<glm::vec3> getBodyPosition(unsigned id)const{
  const auto& b=bodies.at(id);return b.live?std::optional<glm::vec3>{b.position}:std::nullopt;
 }
 bool setBodySphereCollider(unsigned id,float r){bodies.at(id).radius=r;return bodies.at(id).live;}
 std::vector<std::vector<Core::Vertex>> meshes;
 std::uint32_t loadModel(std::string path){models_.push_back(std::move(path));return static_cast<std::uint32_t>(models_.size()-1);}
 std::uint32_t addTexture(const char*){return 1u;}
 std::uint32_t addMesh(const std::vector<Core::Vertex>& v,const std::vector<std::uint32_t>& i){
  assert(!v.empty()&&!i.empty());for(auto k:i)assert(k<v.size());
  for(std::size_t k=0;k<i.size();k+=3){
   const auto a=v[i[k]].position,b=v[i[k+1]].position,c=v[i[k+2]].position;
   assert(glm::dot(glm::cross(b-a,c-a),v[i[k]].normal)<0);
  }
  meshes.push_back(v);return static_cast<std::uint32_t>(meshes.size()-1);
 }
 CalderaObject addModel(std::uint32_t m,glm::vec3){auto d=std::make_shared<ObjectData>();d->model=models_.at(m);objects.push_back(d);return CalderaObject(d);}
 CalderaObject addObject(std::uint32_t m,std::uint32_t t=INVALID_ID){auto d=std::make_shared<ObjectData>();d->mesh=m;d->texture=t;objects.push_back(d);return CalderaObject(d,&bodies);}
};
}
