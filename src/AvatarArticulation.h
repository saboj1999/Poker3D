#pragma once
// Local presentation only: constrained avatar landmarks, not engine rigid
// bodies, authoritative poses, hitboxes, props, or gameplay movement.
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace Poker3D::AvatarArticulation {
inline constexpr unsigned boneCount=19,pointCount=20;
using Pose=std::array<glm::mat4,boneCount>;
enum Joint : unsigned { Pelvis,LHip,RHip,Chest,LShoulder,RShoulder,Neck,Head,
    LElbow,LWrist,LHand,RElbow,RWrist,RHand,LKnee,LAnkle,LToe,RKnee,RAnkle,RToe };
struct Landmark {unsigned bone;glm::vec3 p;float radius;float inverseMass;};
// Caldera Y-up rest coordinates from Generate-StickAvatarRig.py. Different
// visible meshes taking the same bone continue to share a transform.
inline constexpr std::array<Landmark,pointCount> rest{{
    {1,{0,.704f,0},.10f,.44f},{8,{-.083f,.704f,0},.061f,.75f},{14,{.083f,.704f,0},.061f,.75f},
    {2,{0,1.217f,0},.081f,.48f},{5,{-.10f,1.217f,0},.055f,.84f},{11,{.10f,1.217f,0},.055f,.84f},
    {3,{0,1.36f,0},.056f,.9f},{4,{0,1.445f,0},.170f,.7f},
    {6,{-.365f,1.217f,0},.042f,1.f},{7,{-.625f,1.217f,0},.042f,1.15f},{7,{-.704f,1.217f,0},.046f,1.1f},
    {12,{.365f,1.217f,0},.042f,1.f},{13,{.625f,1.217f,0},.042f,1.15f},{13,{.704f,1.217f,0},.046f,1.1f},
    {9,{-.083f,.373f,0},.042f,.92f},{10,{-.083f,.075f,0},.071f,1.07f},{10,{-.083f,.040f,.13f},.038f,1.15f},
    {15,{.083f,.373f,0},.042f,.92f},{16,{.083f,.075f,0},.071f,1.07f},{16,{.083f,.040f,.13f},.038f,1.15f}
}};
struct Edge {Joint a,b;};
inline constexpr std::array<Edge,24> edges{{
    {Pelvis,LHip},{Pelvis,RHip},{LHip,RHip},{Pelvis,Chest},
    {Chest,LShoulder},{Chest,RShoulder},{LShoulder,RShoulder},
    {Pelvis,LShoulder},{Pelvis,RShoulder},{Chest,LHip},{Chest,RHip},
    {Chest,Neck},{Neck,Head},{LShoulder,LElbow},{LElbow,LWrist},{LWrist,LHand},
    {RShoulder,RElbow},{RElbow,RWrist},{RWrist,RHand},
    {LHip,LKnee},{LKnee,LAnkle},{RHip,RKnee},{RKnee,RAnkle},{LAnkle,LToe}
}};

// Conservative sampled support patch owned by one corpse. No external
// callbacks are retained, so scene teardown cannot leave a dangling query.
struct FloorPatch {
    static constexpr int half=24, side=2*half+1;
    static constexpr float cell=.10f;
    glm::vec3 origin{};
    std::array<bool,side*side> allowed{};
    template<class Probe> static FloorPatch sample(glm::vec3 feet,Probe probe) {
        FloorPatch p;p.origin=feet;
        for(int z=-half;z<=half;++z)for(int x=-half;x<=half;++x)
            p.allowed[(z+half)*side+x+half]=probe(feet+glm::vec3(x*cell,0,z*cell));
        return p;
    }
    bool contains(glm::vec3 point) const noexcept {
        const float x=(point.x-origin.x)/cell+half,z=(point.z-origin.z)/cell+half;
        if(!std::isfinite(x)||!std::isfinite(z)||x<0||z<0||x>=side-1||z>=side-1)return false;
        const auto i=static_cast<int>(x),j=static_cast<int>(z);
        return allowed[j*side+i]&&allowed[j*side+i+1]&&allowed[(j+1)*side+i]&&allowed[(j+1)*side+i+1];
    }
};

class Solver {
    using Points=std::array<glm::vec3,pointCount>;
    Pose seedPose_{};
    std::optional<FloorPatch> support_;
    Points seed_{},now_{},prior_{};
    std::array<float,edges.size()> lengths_{};
    bool active_{},resting_{};
    float floor_{},age_{};
    double carry_{};
    glm::vec2 center_{};
    static constexpr float dt=1.f/120.f;
    static constexpr float maximumDrift=1.10f;
    static bool finite(glm::vec3 p) {return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    static glm::mat4 translate(const glm::vec3& p) {return glm::translate(glm::mat4(1.f),p);}
    static glm::vec3 normalized(glm::vec3 a,glm::vec3 fallback) {
        const auto l=glm::length(a);return l>.0001f?a/l:fallback;
    }
    static glm::quat swing(glm::vec3 a,glm::vec3 b) {
        a=normalized(a,{0,1,0});b=normalized(b,a);
        const float d=glm::clamp(glm::dot(a,b),-1.f,1.f);
        if(d>-.9995f) {const auto c=glm::cross(a,b);return glm::normalize(glm::quat(1.f+d,c.x,c.y,c.z));}
        auto axis=glm::cross(a,glm::vec3(1,0,0));
        if(glm::dot(axis,axis)<.01f) axis=glm::cross(a,glm::vec3(0,1,0));
        return glm::angleAxis(3.14159265f,glm::normalize(axis));
    }
    static glm::mat3 frame(glm::vec3 x,glm::vec3 y) {
        x=normalized(x,{1,0,0});
        auto z=normalized(glm::cross(x,y),{0,0,1});
        y=normalized(glm::cross(z,x),{0,1,0});
        z=normalized(glm::cross(x,y),z);
        return {x,y,z};
    }
    void projectDistance(unsigned i,unsigned j,float low,float high) {
        const auto delta=now_[j]-now_[i];
        const auto n=glm::length(delta);
        if(n<=.0001f) return;
        const auto correction=((n-std::clamp(n,low,high))/n)*delta;
        const float a=rest[i].inverseMass,b=rest[j].inverseMass;
        now_[i]+=correction*(a/(a+b));now_[j]-=correction*(b/(a+b));
    }
    void bend(unsigned a,unsigned joint,unsigned b,float minRatio) {
        // The endpoint bound limits hinge folding without fixing any limb to a
        // pre-authored angle. Real cone/twist joints remain a Caldera feature.
        const float upper=glm::length(seed_[a]-seed_[joint]);
        const float lower=glm::length(seed_[b]-seed_[joint]);
        projectDistance(a,b,std::max(std::abs(upper-lower),minRatio*(upper+lower)),upper+lower);
    }
    void step() {
        for(unsigned i=0;i<pointCount;++i) {
            const auto visible=now_[i];
            now_[i]+=(now_[i]-prior_[i])*.979f+glm::vec3(0,-9.81f*dt*dt,0);
            prior_[i]=visible;
        }
        for(unsigned pass=0;pass<12;++pass) {
            for(unsigned i=0;i<edges.size();++i) {
                const auto e=edges[i];projectDistance(e.a,e.b,lengths_[i],lengths_[i]);
            }
            const float foot=glm::length(seed_[RToe]-seed_[RAnkle]);
            projectDistance(RAnkle,RToe,foot,foot);
            bend(LShoulder,LElbow,LWrist,.32f);bend(RShoulder,RElbow,RWrist,.32f);
            bend(LHip,LKnee,LAnkle,.36f);bend(RHip,RKnee,RAnkle,.36f);
            for(unsigned i=0;i<pointCount;++i) {
                auto& p=now_[i];
                if(support_&&!support_->contains(p)) {
                    const auto safe=support_->contains(prior_[i])?prior_[i]:seed_[i];
                    p.x=safe.x;p.z=safe.z;
                }
                p.y=std::max(p.y,floor_+rest[i].radius);
            }
        }
        const glm::vec2 horizontal{now_[Pelvis].x,now_[Pelvis].z};
        const auto delta=horizontal-center_;const auto distance=glm::length(delta);
        if(distance>maximumDrift) {
            const auto shift=(maximumDrift/distance-1.f)*delta;
            for(unsigned i=0;i<pointCount;++i) {
                const glm::vec3 correction{shift.x,0,shift.y};prior_[i]+=correction;now_[i]+=correction;
            }
        }
        if(support_) for(unsigned i=0;i<pointCount;++i) if(!support_->contains(now_[i])) {
            const auto safe=support_->contains(prior_[i])?prior_[i]:seed_[i];
            now_[i].x=prior_[i].x=safe.x;now_[i].z=prior_[i].z=safe.z;
        }
        for(unsigned i=0;i<pointCount;++i) if(now_[i].y<=floor_+rest[i].radius+.0002f) {
            prior_[i].y=now_[i].y;
            prior_[i].x=glm::mix(prior_[i].x,now_[i].x,.40f);
            prior_[i].z=glm::mix(prior_[i].z,now_[i].z,.40f);
        }
        age_+=dt;
        resting_=age_>=3.3f;
    }
    glm::mat4 axis(unsigned bone,unsigned a,unsigned b) const {
        const auto rotation=swing(seed_[b]-seed_[a],now_[b]-now_[a]);
        return translate(now_[a])*glm::mat4_cast(rotation)*translate(-seed_[a])*seedPose_[bone];
    }
    glm::mat4 torso(unsigned bone,unsigned pivot,unsigned left,unsigned right) const {
        const auto r=frame(now_[right]-now_[left],now_[Chest]-now_[Pelvis])*
            glm::transpose(frame(seed_[right]-seed_[left],seed_[Chest]-seed_[Pelvis]));
        return translate(now_[pivot])*glm::mat4(r)*translate(-seed_[pivot])*seedPose_[bone];
    }
public:
    void clear() noexcept {active_=resting_=false;carry_=0;age_=0;support_.reset();}
    bool active() const noexcept {return active_;}
    bool resting() const noexcept {return resting_;}
    const Points& points() const noexcept {return now_;}
    float lengthError() const {
        float error=0.f;
        for(unsigned i=0;i<edges.size();++i)
            error=std::max(error,std::abs(glm::length(now_[edges[i].a]-now_[edges[i].b])-lengths_[i]));
        return error;
    }
    bool start(const Pose& pose,float floor,glm::vec3 drift,const FloorPatch* support=nullptr) {
        if(active_ || !std::isfinite(floor) || !finite(drift)) return false;
        for(unsigned i=0;i<pointCount;++i) {
            seed_[i]=glm::vec3(pose[rest[i].bone]*glm::vec4(rest[i].p,1.f));
            if(!finite(seed_[i]) || seed_[i].y<floor-.20f || seed_[i].y>floor+2.4f || (support&&!support->contains(seed_[i]))) return false;
        }
        for(unsigned i=0;i<edges.size();++i) {
            const auto e=edges[i];lengths_[i]=glm::length(seed_[e.b]-seed_[e.a]);
            if(lengths_[i]<.015f || lengths_[i]>.85f) return false;
        }
        support_=support?std::optional<FloorPatch>(*support):std::nullopt;
        seedPose_=pose;now_=seed_;center_={seed_[Pelvis].x,seed_[Pelvis].z};floor_=floor;
        drift.y=0.f;
        drift=normalized(drift,{0,0,-1})*.51f;
        const auto angular=glm::cross(glm::vec3(0,1.f,0),drift)*1.90f;
        for(unsigned i=0;i<pointCount;++i) {
            const auto velocity=drift+glm::cross(angular,seed_[i]-seed_[Pelvis]);
            prior_[i]=seed_[i]-velocity*dt;
        }
        carry_=0;age_=0;resting_=false;active_=true;return true;
    }
    void advance(float seconds) {
        if(!active_ || resting_ || !std::isfinite(seconds) || seconds<=0.f) return;
        carry_+=std::min(seconds,.05f);
        for(unsigned stepCount=0;stepCount<6 && carry_+1e-8>=dt && !resting_;++stepCount) {
            carry_-=dt;step();
        }
    }
    void render(Pose& p) const {
        if(!active_) return;
        p=seedPose_;
        p[1]=torso(1,Pelvis,LHip,RHip);p[2]=torso(2,Pelvis,LShoulder,RShoulder);
        p[3]=axis(3,Chest,Neck);p[4]=axis(4,Head,Neck);
        p[5]=axis(5,LShoulder,LElbow);p[6]=axis(6,LElbow,LWrist);p[7]=axis(7,LWrist,LHand);
        p[8]=axis(8,LHip,LKnee);p[9]=axis(9,LKnee,LAnkle);p[10]=axis(10,LAnkle,LToe);
        p[11]=axis(11,RShoulder,RElbow);p[12]=axis(12,RElbow,RWrist);p[13]=axis(13,RWrist,RHand);
        p[14]=axis(14,RHip,RKnee);p[15]=axis(15,RKnee,RAnkle);p[16]=axis(16,RAnkle,RToe);
    }
};
}

