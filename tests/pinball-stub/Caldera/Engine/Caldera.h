#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <string>
#include <cassert>
#include <cstdint>
inline constexpr std::uint32_t INVALID_ID=~0u;
namespace Caldera::Core {struct Vertex{glm::vec3 position,color,normal;glm::vec2 uv;};}
namespace Caldera::Engine {
struct ObjectData {std::string model;glm::mat4 matrix{1};std::uint32_t mesh{},texture{};};
class CalderaObject {
 std::shared_ptr<ObjectData> data_;
public:
 explicit CalderaObject(std::shared_ptr<ObjectData> d):data_(std::move(d)){}
 bool hasModel()const{return !data_->model.empty();}
 void setModelMatrix(const glm::mat4& m){data_->matrix=m;}
 void setMesh(std::uint32_t m,std::uint32_t t){data_->mesh=m;data_->texture=t;}
};
class Engine {
 std::vector<std::string> models_;
public:
 std::vector<std::shared_ptr<ObjectData>> objects;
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
 CalderaObject addObject(std::uint32_t m,std::uint32_t t){auto d=std::make_shared<ObjectData>();d->mesh=m;d->texture=t;objects.push_back(d);return CalderaObject(d);}
};
}
