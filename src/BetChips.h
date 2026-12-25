#pragma once
#include "TableProps.h"
#include "TableVisualAnchor.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Poker3D {
namespace chipPhysics {
inline constexpr float floor = tableProps::feltY + tableProps::chipT*.5f + .0010f;
inline constexpr float gravity = 9.81f, tick = 1.f/120.f;
struct Chip {
    glm::vec3 pos{}, velocity{}, spinAxis{1,0,0};
    glm::quat rotation{1,0,0,0};
    float spin{}, age{}, delay{};
    int impacts{};
    bool stopped{};
};
inline glm::vec3 insideFelt(glm::vec3 p) {
    // Keep thrown cosmetics clear of the raised leather rail.
    constexpr float maxDistance=.49f, capsuleHalfSection=.64f;
    const glm::vec3 center(std::clamp(p.x,-capsuleHalfSection,capsuleHalfSection),p.y,0);
    const auto d=p-center;
    const auto dist=glm::length(d);
    return dist>maxDistance ? center+d*(maxDistance/dist) : p;
}
inline void step(Chip& c,float dt) {
    if(c.stopped) return;
    if(c.delay>0) { c.delay-=dt; if(c.delay>0) return; dt=-c.delay; }
    c.age+=dt;
    c.velocity.y-=gravity*dt;
    c.pos+=c.velocity*dt;
    c.pos=insideFelt(c.pos);
    c.rotation=glm::normalize(glm::angleAxis(c.spin*dt,c.spinAxis)*c.rotation);
    // The visual disc's projected half-height gives a closer impact than a
    // falling box, and lets it tap the felt while tumbling.
    const float up=std::clamp(std::abs((c.rotation*glm::vec3(0,1,0)).y),0.f,1.f);
    const float low=floor+tableProps::chipR*std::sqrt(std::max(0.f,1.f-up*up))
                         -(1.f-up)*tableProps::chipT*.5f;
    if(c.pos.y<=low) {
        c.pos.y=low;
        if(c.velocity.y>=0.f) return;
        const float speed=-c.velocity.y;
        if(c.impacts<3 && speed>.24f) {
            ++c.impacts;
            c.velocity.y=speed*.27f;
            c.velocity.x*=.40f; c.velocity.z*=.40f;
            c.spin*=.52f;
        } else {
            c.velocity.y=0;
            const float drag=std::max(0.f,1.f-14.f*dt);
            c.velocity.x*=drag; c.velocity.z*=drag;
            c.spin*=drag;
            const auto right=c.rotation*glm::vec3(1,0,0);
            const float yaw=std::atan2(-right.z,right.x);
            const glm::quat flat=glm::angleAxis(yaw,glm::vec3(0,1,0));
            c.rotation=glm::normalize(glm::slerp(c.rotation,flat,std::min(1.f,15.f*dt)));
            if((glm::length(c.velocity)<.025f && up>.99f && std::abs(c.spin)<.15f) || c.age>2.5f) {
                c.pos.y=floor;c.rotation=flat;c.velocity={};c.stopped=true;
            }
        }
    }
}
} // namespace chipPhysics

// Presentation only: no ownership, balances, bets, or real-world value.
// Pool retains renderer objects and simply reuses them on later hands.
class BetChips {
    using Object=Caldera::Engine::CalderaObject;
    static constexpr unsigned poolCap=36, batchCap=12;
    struct Visual {
        Object face, side;
        chipPhysics::Chip chip;
        std::uint64_t used{};
        bool active{};
    };
    Caldera::Engine::Engine& engine_;
    const TableVisualAnchor layout_;
    std::vector<Visual> pool_;
    std::array<std::array<std::uint32_t,2>,6> textureIds_{};
    std::array<std::uint32_t,2> meshIds_{};
    std::uint32_t seed_=0xf12e51bfU;
    std::uint64_t serial_{};
    float residual_{};
    static constexpr std::array<const char*,6> colors{"ivory","red","blue","emerald","violet","charcoal"};
    float roll() {
        seed_^=seed_<<13;seed_^=seed_>>17;seed_^=seed_<<5;
        return static_cast<float>(seed_ & 0xffffu)/65536.f;
    }
    static glm::mat4 hidden() {
        return glm::translate(glm::mat4(1.f),glm::vec3(0,-20,0));
    }
    static void move(Visual& v,const glm::mat4& m) {
        v.face.setModelMatrix(m);v.side.setModelMatrix(m);
    }
    Visual& take() {
        for(auto& v:pool_) if(!v.active) return v;
        if(pool_.size()<poolCap) {
            pool_.push_back({engine_.addObject(meshIds_[0],textureIds_[0][0]),
                             engine_.addObject(meshIds_[1],textureIds_[0][1]),{},0,false});
            return pool_.back();
        }
        // Prefer reclaiming an old resting chip, not one visibly in flight.
        return *std::min_element(pool_.begin(),pool_.end(),[](const auto& a,const auto& b) {
            if(a.chip.stopped!=b.chip.stopped) return a.chip.stopped;
            return a.used<b.used;
        });
    }
    glm::vec3 destination() {
        // Spread into a compact pot zone clear of decorative cards/stacks and
        // dealer recesses. A small random floor scattering is cosmetic only.
        return {.36f+(roll()-.5f)*.16f,chipPhysics::floor,-.02f+(roll()-.5f)*.24f};
    }
public:
    explicit BetChips(Caldera::Engine::Engine& engine,TableVisualAnchor layout={}):engine_(engine),layout_(layout) {
        pool_.reserve(poolCap);
        tableProps::Batches meshes;
        tableProps::chip(meshes,{0,-tableProps::chipT*.5f,0},0.f,colors[0]);
        for(unsigned i=0;i<colors.size();++i) {
            for(unsigned j=0;j<2;++j) {
                const std::string name=std::string("poker3d-chip-")+colors[i]+(j==0?"-face.png":"-side.png");
                textureIds_[i][j]=engine_.addTexture(name);
                if(textureIds_[i][j]==INVALID_ID) throw std::runtime_error("Missing chip throw texture: "+name);
                if(i==0) {
                    auto& m=meshes.at(name);
                    meshIds_[j]=engine_.addMesh(m.vertices,m.indices);
                    if(meshIds_[j]==INVALID_ID) throw std::runtime_error("Could not allocate chip throw mesh");
                }
            }
        }
    }
    // Seat, pot, rail bounds and simulation remain in table-local coordinates.
    void launch(glm::vec3 seat,std::int64_t amount) {
        if(amount<=0 || !std::isfinite(seat.x) || !std::isfinite(seat.z)) return;
        // A dramatic handful for bigger bets, capped independently of rules.
        const auto count=static_cast<unsigned>(std::min<std::int64_t>(batchCap,amount<4 ? amount : 4+amount/20));
        const unsigned baseColor=amount>=100?5:amount>=50?4:amount>=25?3:amount>=10?2:amount>=5?1:0;
        for(unsigned i=0;i<count;++i) {
            auto& v=take();
            const auto color=i%4==3 ? (baseColor+1)%colors.size() : baseColor;
            v.face.setTexture(textureIds_[color][0]);v.side.setTexture(textureIds_[color][1]);
            glm::vec3 start=chipPhysics::insideFelt({seat.x+(roll()-.5f)*.11f,.89f+roll()*.034f,seat.z+(roll()-.5f)*.075f});
            auto target=destination();
            const float flight=.54f+roll()*.17f;
            glm::vec3 v0=(target-start)/flight;
            v0.y+=.5f*chipPhysics::gravity*flight;
            const auto axis=glm::normalize(glm::vec3(.35f+roll(),.4f+roll(),roll()-.5f));
            v.chip={start,v0,axis,glm::angleAxis(1.f+roll()*2.f,axis),
                    (i%2?-1.f:1.f)*(13.f+roll()*13.f),0.f,static_cast<float>(i)*.026f,0,false};
            v.active=true;v.used=++serial_;
            move(v,v.chip.delay>0.f ? hidden() : glm::translate(glm::mat4(1.f),layout_.world(start))*glm::mat4_cast(v.chip.rotation));
        }
    }
    bool landingNear(glm::vec3 point,float radius) const {
        point=layout_.local(point);
        return std::any_of(pool_.begin(),pool_.end(),[&](const auto& v) {
            const auto& c=v.chip;
            const auto d=glm::vec2(c.pos.x-point.x,c.pos.z-point.z);
            return v.active && c.delay<=0.f && c.impacts>0 && c.age<1.1f && glm::dot(d,d)<=radius*radius;
        });
    }
    void clear() {
        for(auto& v:pool_) if(v.active) {v.active=false;move(v,hidden());}
        residual_=0.f;
    }
    void update(float dt) {
        if(!std::isfinite(dt) || dt<=0) return;
        residual_+=std::min(dt,.10f);
        const int ticks=static_cast<int>(residual_/chipPhysics::tick);
        residual_-=ticks*chipPhysics::tick;
        if(!ticks) return;
        for(auto& v:pool_) {
            if(!v.active || v.chip.stopped) continue;
            for(int i=0;i<ticks;++i) chipPhysics::step(v.chip,chipPhysics::tick);
            if(v.chip.delay<=0.f)
                move(v,glm::translate(glm::mat4(1.f),layout_.world(v.chip.pos))*glm::mat4_cast(v.chip.rotation));
        }
    }
};
} // namespace Poker3D
