#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <array>
#include <cmath>
#include <optional>

namespace workshop {
struct CabinetPose {
    glm::vec3 floor{};
    float yawDeg{},scale{1};
    glm::vec3 world(glm::vec3 local) const {
        const float rad=glm::radians(yawDeg),c=std::cos(rad),s=std::sin(rad);
        local*=scale;return floor+glm::vec3(c*local.x+s*local.z,local.y,-s*local.x+c*local.z);
    }
    glm::vec3 front() const {return glm::normalize(world({0,0,1})-floor);}
    glm::vec3 screen() const {return world({0,1.42f,.44f});}
    glm::vec3 camera() const {return world({0,1.43f,.44f+.79f/std::max(.55f,scale)});}
    bool canEnter(glm::vec3 eye,glm::vec3 facing) const {
        const glm::vec3 d{eye.x-floor.x,0,eye.z-floor.z};
        const auto toward=front();const auto side=glm::vec3(toward.z,0,-toward.x);
        const auto yaw=glm::vec3(facing.x,0,facing.z);
        const float longitudinal=glm::dot(d,toward),lateral=glm::dot(d,side);
        const float distance=glm::length(d);
        return floor.y<=.35f && longitudinal>=.32f*scale && longitudinal<=1.80f+.30f*scale &&
            std::abs(lateral)<=.95f && distance<=2.3f &&
            glm::length(yaw)>.01f && glm::dot(glm::normalize(yaw),-d/distance)>.47f;
    }
};
struct KeyFence {
    std::array<bool,GLFW_KEY_LAST+1> previous{}, blocked{};
    template<class Read> void rebase(Read read) {
        for(unsigned i=0;i<previous.size();++i) previous[i]=blocked[i]=read(int(i));
    }
    bool held(int key,bool raw) {
        if(!raw)blocked[key]=false;
        return raw&&!blocked[key];
    }
    bool edge(int key,bool raw) {
        const bool now=held(key,raw), edge=now&&!previous[key];
        previous[key]=now;return edge;
    }
};
}
