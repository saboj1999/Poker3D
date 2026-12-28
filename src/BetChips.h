#pragma once
#include "ChipContactGate.h"
#include "BetChipPhysics.h"
#include "ChipLookTextures.h"
#include "GameAudio.h"
#include "TableVisualAnchor.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Poker3D {


// Presentation only: no ownership, balances, bets, or real-world value.
// Pool retains renderer objects and simply reuses them on later hands.
class BetChips {
    using Object=Caldera::Engine::CalderaObject;
    static constexpr unsigned poolCap=chipPhysics::capacity,batchCap=12;
    struct Return {
        glm::vec3 from{},to{};
        float age{},delay{},yaw{};
        static constexpr float travel=.42f, hold=.16f;
    };
    struct Visual {
        Object face, side;
        chipPhysics::Chip chip;
        std::uint64_t used{};
        bool active{};
        bool returning{};
        Return motion{};
    };
    Caldera::Engine::Engine& engine_;
    const TableVisualAnchor layout_;
    std::vector<Visual> pool_;
    ChipLookTextures textures_;
    std::array<ChipLook,4> payoutLooks_{};
    std::array<std::uint32_t,2> meshIds_{};
    std::uint32_t seed_=0xf12e51bfU;
    std::uint64_t serial_{};
    float residual_{};
    std::array<glm::vec3,4> payoutSeats_{};
    std::array<int,4> payoutAmounts_{};
    float payoutWait_{};
    ChipContactGate contactGate_;
    static unsigned chipColor(std::int64_t amount) {
        return amount>=100?5:amount>=50?4:amount>=25?3:amount>=10?2:amount>=5?1:0;
    }
    void beginPayout() {
        std::array<glm::vec3,poolCap> starts{};
        unsigned occupied=0,source=0;
        for(auto& v:pool_) if(v.active) {
            if(!v.returning && v.chip.delay<=0.f) starts[occupied++]=v.chip.pos;
            v.active=false;move(v,hidden());
        }
        for(unsigned seat=0;seat<payoutSeats_.size();++seat) {
            const auto amount=payoutAmounts_[seat];
            if(amount<=0) continue;
            const auto anchor=payoutSeats_[seat];
            if(!std::isfinite(anchor.x) || !std::isfinite(anchor.z)) continue;
            const unsigned count=static_cast<unsigned>(std::clamp(1+amount/20,1,6));
            const auto color=chipColor(amount);
            for(unsigned i=0;i<count;++i) {
                auto* slot=take();
                if(!slot) break;
                auto& v=*slot;
                const auto tex=textures_.get(payoutLooks_[seat],color);
                v.face.setTexture(tex[0]);v.side.setTexture(tex[1]);
                const auto from=occupied ? starts[(source++)%occupied] : destination();
                const auto to=chipPhysics::insideFelt({anchor.x*.76f+(roll()-.5f)*.08f,
                    chipPhysics::floor,anchor.z*.76f+(roll()-.5f)*.08f});
                v.motion={from,to,0.f,.037f*float(i),roll()*6.28f};
                v.active=v.returning=true;v.used=++serial_;
                move(v,hidden());
            }
        }
        payoutAmounts_={};
    }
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
    Visual* take() {
        for(auto& v:pool_) if(!v.active) return &v;
        if(pool_.size()<poolCap) {
            const auto tex=textures_.get(ChipLook::Standard,0);
            pool_.push_back({engine_.addObject(meshIds_[0],tex[0]),engine_.addObject(meshIds_[1],tex[1]),{},0,false});
            return &pool_.back();
        }
        // Existing pot chips are never stolen from the pile until payout.
        // Over-cap bets still go through normally; only extra cosmetics drop.
        return nullptr;
    }
    glm::vec3 destination() {
        // Spread into a compact pot zone clear of decorative cards/stacks and
        // dealer recesses. A small random floor scattering is cosmetic only.
        return {.36f+(roll()-.5f)*.16f,chipPhysics::floor,-.02f+(roll()-.5f)*.24f};
    }
public:
    explicit BetChips(Caldera::Engine::Engine& engine,TableVisualAnchor layout={}):engine_(engine),layout_(layout),textures_(engine) {
        pool_.reserve(poolCap);
        tableProps::Batches meshes;
        tableProps::chip(meshes,{0,-tableProps::chipT*.5f,0},0.f,colors[0]);
        textures_.ready(ChipLook::Standard);
        for(unsigned j=0;j<2;++j) {
            const std::string name=std::string("poker3d-chip-")+colors[0]+(j==0?"-face.png":"-side.png");
            auto& m=meshes.at(name);
            meshIds_[j]=engine_.addMesh(m.vertices,m.indices);
            if(meshIds_[j]==INVALID_ID) throw std::runtime_error("Could not allocate chip throw mesh");
        }
    }
    // Seat, pot, rail bounds and simulation remain in table-local coordinates.
    void launch(glm::vec3 seat,std::int64_t amount,ChipLook look=ChipLooks::houseDefault) {
        look=ChipLooks::atTable(look,layout_.chipZone);
        if(amount<=0 || !std::isfinite(seat.x) || !std::isfinite(seat.z)) return;
        // A dramatic handful for bigger bets, capped independently of rules.
        const auto count=static_cast<unsigned>(std::min<std::int64_t>(batchCap,amount<4 ? amount : 4+amount/20));
        const unsigned baseColor=chipColor(amount);
        for(unsigned i=0;i<count;++i) {
            auto* slot=take();
            if(!slot) break;
            auto& v=*slot;
            const auto color=i%4==3 ? (baseColor+1)%colors.size() : baseColor;
            const auto tex=textures_.get(look,color);v.face.setTexture(tex[0]);v.side.setTexture(tex[1]);
            glm::vec3 start=chipPhysics::insideFelt({seat.x+(roll()-.5f)*.11f,.89f+roll()*.034f,seat.z+(roll()-.5f)*.075f});
            auto target=destination();
            const float flight=.54f+roll()*.17f;
            glm::vec3 v0=(target-start)/flight;
            v0.y+=.5f*chipPhysics::gravity*flight;
            const auto axis=glm::normalize(glm::vec3(.35f+roll(),.4f+roll(),roll()-.5f));
            v.chip={start,v0,axis,glm::angleAxis(1.f+roll()*2.f,axis),
                    (i%2?-1.f:1.f)*(13.f+roll()*13.f),0.f,static_cast<float>(i)*.026f,0,false};
            v.active=true;v.returning=false;v.used=++serial_;
            move(v,v.chip.delay>0.f ? hidden() : glm::translate(glm::mat4(1.f),layout_.world(start))*glm::mat4_cast(v.chip.rotation));
        }
    }
    bool payoutAnimating() const {
        return std::any_of(pool_.begin(),pool_.end(),[](const auto& v){return v.active && v.returning && v.motion.age>=v.motion.delay;});
    }
    bool landingNear(glm::vec3 point,float radius) const {
        point=layout_.local(point);
        return std::any_of(pool_.begin(),pool_.end(),[&](const auto& v) {
            const auto& c=v.chip;
            const auto d=glm::vec2(c.pos.x-point.x,c.pos.z-point.z);
            return v.active && !v.returning && c.delay<=0.f && c.impacts>0 && c.age<1.1f && glm::dot(d,d)<=radius*radius;
        });
    }
    // An animated acknowledgement only. The game has already credited payouts.
    // Keep some air after the final bet/card before sliding the pot to each seat.
    void award(const std::array<glm::vec3,4>& seats,const std::array<int,4>& amounts,bool showdown,const std::array<ChipLook,4>& looks=ChipLooks::houseLooks) {
        if(std::none_of(amounts.begin(),amounts.end(),[](int n){return n>0;})) return;
        payoutSeats_=seats; payoutAmounts_=amounts;
        for(unsigned seat=0;seat<looks.size();++seat)
            payoutLooks_[seat]=ChipLooks::atTable(looks[seat],layout_.chipZone);
        payoutWait_=showdown?.58f:.44f;
    }
    void clear() {
        for(auto& v:pool_) if(v.active) {v.active=false;move(v,hidden());}
        residual_=0.f;payoutWait_=0.f;payoutAmounts_={};contactGate_={};
    }
    void update(float dt,bool contactsAudible=true) {
        if(!std::isfinite(dt) || dt<=0) return;
        dt=std::min(dt,.10f);
        if(payoutWait_>0.f) {
            payoutWait_-=dt;
            if(payoutWait_<=0.f) beginPayout();
        }
        for(auto& v:pool_) {
            if(!v.active || !v.returning) continue;
            auto& m=v.motion;
            m.age+=dt;
            const auto age=m.age-m.delay;
            if(age<0.f) continue;
            if(age>=Return::travel+Return::hold) {v.active=false;move(v,hidden());continue;}
            const float t=std::clamp(age/Return::travel,0.f,1.f);
            const float eased=t*t*(3.f-2.f*t);
            auto point=m.from+(m.to-m.from)*eased;
            point.y+=.019f*4.f*t*(1.f-t);
            const auto translated=glm::translate(glm::mat4(1.f),layout_.world(point));
            move(v,glm::rotate(translated,m.yaw+1.7f*eased,glm::vec3(0,1,0)));
        }
        residual_+=dt;
        const int ticks=static_cast<int>(residual_/chipPhysics::tick);
        residual_-=ticks*chipPhysics::tick;
        contactGate_.advance(dt);
        if(!ticks) return;
        std::array<chipPhysics::Chip*,poolCap> active{};
        std::array<bool,poolCap> resting{};
        unsigned count=0;
        for(auto& v:pool_) if(v.active && !v.returning) {
            active[count]=&v.chip;resting[count++]=v.chip.stopped;
        }
        chipPhysics::Contacts pulse;
        for(int i=0;i<ticks;++i)
            pulse.merge(chipPhysics::advance(std::span(active).first(count)));
        const auto cues=contactGate_.consume(pulse.felt,pulse.chip,contactsAudible);
        if(cues.felt) playChipContact(false,std::clamp(.18f+pulse.felt*.035f,.18f,.32f));
        if(cues.chip) playChipContact(true,std::clamp(.29f+pulse.chip*.05f,.29f,.52f));
        unsigned index=0;
        for(auto& v:pool_) {
            if(!v.active || v.returning) continue;
            if(resting[index++]) continue;
            if(v.chip.delay<=0.f)
                move(v,glm::translate(glm::mat4(1.f),layout_.world(v.chip.pos))*glm::mat4_cast(v.chip.rotation));
        }
    }
};
} // namespace Poker3D
