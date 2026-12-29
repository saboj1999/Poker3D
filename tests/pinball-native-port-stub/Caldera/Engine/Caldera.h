#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <string>
#include <cassert>
#include <cstdint>
#include <optional>
#include <map>
inline constexpr std::uint32_t INVALID_ID=~0u;
namespace Caldera::Core {struct Vertex{glm::vec3 position,color,normal;glm::vec2 uv;};}
namespace Caldera::Engine {
struct ObjectData {std::string model;glm::mat4 matrix{1};std::uint32_t mesh{},texture{};};
struct BodyData {glm::vec3 pos{},velocity{},rotation{},half{};float sphere{},mass{};bool fixed{},removed{};};
class CalderaObject {
 std::shared_ptr<ObjectData> data_;
 BodyData* body_{};std::map<unsigned,BodyData>* bodies_{};unsigned physics_{INVALID_ID};
public:
 explicit CalderaObject(std::shared_ptr<ObjectData> d):data_(std::move(d)){}
 bool hasModel()const{return !data_->model.empty();}
 void setModelMatrix(const glm::mat4& m){data_->matrix=m;}
 void setupBodies(std::map<unsigned,BodyData>& b){bodies_=&b;}
 void destroy(){}
 void setPhysicsBody(unsigned i){physics_=i;body_=&bodies_->at(i);}
 unsigned getPhysicsId()const{return physics_;}
 void setPosition(glm::vec3 v){body_->pos=v;}
 void setRotation(glm::vec3 v){body_->rotation=v;}
 void setColliderHalfExtents(glm::vec3 v){body_->half=v;}
 void setStatic(bool v){body_->fixed=v;}
 void setRestitution(float){}
 void setFriction(float){}
 void setMass(float v){body_->mass=v;}
 void setDamping(float){}
 void setAngularDamping(float){}
 void setVelocity(glm::vec3 v){body_->velocity=v;}
 void impulse(glm::vec3 v){body_->velocity+=v/body_->mass;}
 void setMesh(std::uint32_t m,std::uint32_t t){data_->mesh=m;data_->texture=t;}
};
class Engine {
 std::vector<std::string> models_;
public:
 std::vector<std::shared_ptr<ObjectData>> objects;
 std::map<unsigned,BodyData> bodies;
 unsigned nextBody{1};
 unsigned addBody(glm::vec3 p){unsigned id=nextBody++;bodies[id].pos=p;return id;}
 void removeBody(unsigned id){bodies.at(id).removed=true;}
 bool setBodySphereCollider(unsigned id,float r){bodies.at(id).sphere=r;return true;}
 std::optional<glm::vec3> getBodyPosition(unsigned id){if(!bodies.contains(id)||bodies.at(id).removed)return{};return bodies.at(id).pos;}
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
 CalderaObject addObject(std::uint32_t m,std::uint32_t t=0){auto d=std::make_shared<ObjectData>();d->mesh=m;d->texture=t;objects.push_back(d);CalderaObject o(d);o.setupBodies(bodies);return o;}
};
}
