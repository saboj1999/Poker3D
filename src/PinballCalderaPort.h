#pragma once

#include "PinballNativeEvents.h"
#include "PinballCollisionLayout.h"
#include "PinballPresentation.h"
#include <glm/geometric.hpp>
#include <array>
#include <cmath>
#include <optional>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Poker3D::PinballCaldera {
namespace C=PinballMidnight;
namespace E=PinballNativeEvents;
namespace P=PinballPresentation;
namespace L=PinballCollisionLayout;
using Engine=Caldera::Engine::Engine;
using Object=Caldera::Engine::CalderaObject;

// One native solver. These coordinates only project its sampled sphere pose
// onto the authored playfield and turn solid/sensor crossings into score events.
inline constexpr float slope=L::slope;
inline constexpr float ballMass=.079f;
inline constexpr float drainS=-.04f;
inline const glm::vec3 up=P::normal;
inline const glm::vec3 across{1,0,0};
inline const glm::vec3 rear=glm::normalize(glm::vec3(0,slope,-1));
inline const float planeScale=std::hypot(1.f,slope),tilt=std::atan(slope);
inline glm::vec3 world(C::Vec p,float h=0.f,glm::vec3 origin=PinballPlacement::origin) {
    return origin+P::field(p)+up*h;
}
struct Sample {C::Vec xy{};float height{};};
inline Sample sample(glm::vec3 position,glm::vec3 origin=PinballPlacement::origin) {
    const auto delta=position-world({},0.f,origin);
    return {{delta.x,glm::dot(delta,rear)/planeScale},glm::dot(delta,up)};
}
inline C::Vec scaled(C::Vec p) {return {p.x,p.s*planeScale};}
inline C::Vec nearest(C::Vec p,C::Segment line) {
    const auto delta=line.b-line.a;
    const double d=C::dot(delta,delta);
    return d>1e-12 ? line.a+delta*std::clamp(C::dot(p-line.a,delta)/d,0.,1.) : line.a;
}
inline double area(C::Vec a,C::Vec b) {return a.x*b.s-a.s*b.x;}
inline double distance(C::Segment a,C::Segment b) {
    const auto u=a.b-a.a,v=b.b-b.a,start=b.a-a.a;
    const double div=area(u,v);
    if(std::abs(div)>1e-12) {
        const double t=area(start,v)/div, r=area(start,u)/div;
        if(t>=0.&&t<=1.&&r>=0.&&r<=1.)return 0.;
    }
    return std::min({C::norm(a.a-nearest(a.a,b)),C::norm(a.b-nearest(a.b,b)),
                     C::norm(b.a-nearest(b.a,a)),C::norm(b.b-nearest(b.b,a))});
}
inline C::Segment scaled(C::Segment s){return {scaled(s.a),scaled(s.b)};}
inline bool drainCrossed(Sample prev,Sample next) {
    // Drain is a real downward/frontward exit across the open edge, or a
    // genuine fall below the cabinet. Never reset a stationary/stuck ball.
    return (prev.xy.s>=drainS&&next.xy.s<drainS&&std::abs(next.xy.x)<.34) ||
           (prev.height>=-.055f&&next.height<-.055f);
}
struct Body {
    Engine* e{};
    std::optional<Object> object;
    unsigned id=INVALID_ID;
    Body()=default;
    Body(Body&& o)noexcept:e(std::exchange(o.e,nullptr)),object(std::move(o.object)),id(std::exchange(o.id,INVALID_ID)){}
    Body& operator=(Body&&)=delete;
    Body(const Body&)=delete;
    Body& operator=(const Body&)=delete;
    ~Body(){clear();}
    void clear() noexcept {
        if(!e)return;
        if(object)object->destroy();
        if(id!=INVALID_ID)e->removeBody(id);
        object.reset();id=INVALID_ID;e=nullptr;
    }
    void make(Engine& engine,unsigned mesh,glm::vec3 where,bool fixed){
        if(e)throw std::logic_error("Duplicate pinball body");
        e=&engine;id=e->addBody(where);
        if(id==INVALID_ID)throw std::runtime_error("Native pinball body allocation failed");
        object.emplace(e->addObject(mesh));
        object->setPhysicsBody(id);
        if(object->getPhysicsId()!=id)throw std::runtime_error("Native pinball body attach failed");
        object->setPosition(where);object->setStatic(fixed);
    }
};
class Port final : public E::PhysicsPort {
    Engine& e_;
    unsigned proxy_;
    const glm::vec3 origin_;
    struct Paddle {Body middle,nose,base,tip;};
    std::array<Paddle,2> paddles_{};
    std::vector<Body> fixtures_;
    Body ball_;
    E::Stamp stamp_{};
    std::uint64_t poseSeq_{},contactSeq_{};
    std::array<bool,E::partSlots> edge_{};
    std::array<double,2> angles_{C::restAngles};
    std::array<double,2> precedingAngles_{C::restAngles};
    std::array<bool,2> sampledHeld_{},kicked_{};
    std::optional<Sample> last_;
    std::optional<glm::vec3> lastWorld_;
    glm::vec3 velocity_{},previousVelocity_{},savedVelocity_{};
    double dtSinceMotion_{};
    bool frozen_{};
    bool strict_{};
    bool recovery_{};
    void lost(E::Session& sink,E::Stamp stamp,const char* why) {
        if(strict_)throw std::runtime_error(why);
        std::cerr<<why<<" (readying same ball, no score/drain).\n";
        clearBall();recovery_=sink.recoverLostBall(stamp);
    }

    glm::vec3 placed(C::Vec p,float h=0.f) const {return world(p,h,origin_);}
    Sample readLocal(glm::vec3 position) const {return sample(position,origin_);}
    void boxPose(Body& b,C::Segment path,float midHeight,float height,float crossHalf,float end=0.f) {
        const C::Vec d=scaled(path.b-path.a);
        const auto x=static_cast<float>(std::atan2(d.s,d.x));
        b.object->setPosition(placed((path.a+path.b)*.5,midHeight));
        b.object->setRotation({tilt,x,0});
        b.object->setColliderHalfExtents({float(C::norm(d)*.5)+end,height,crossHalf});
    }
    Body& fixed(glm::vec3 at,float restitution) {
        auto& body=fixtures_.emplace_back();
        body.make(e_,proxy_,at,true);
        body.object->setRestitution(restitution);body.object->setFriction(.025f);
        return body;
    }
    void sphere(Body& body,float radius) {
        if(!e_.setBodySphereCollider(body.id,radius))throw std::runtime_error("Pinball sphere rejected by Caldera");
    }
    void setPaddle(unsigned i,double angle) {
        auto& b=paddles_[i];
        const auto shape=L::paddle(i,angle);
        boxPose(b.middle,shape.shaft,float(C::radius),float(C::flipperRadius),float(L::paddleShaftRadius));
        boxPose(b.nose,shape.nose,float(C::radius),float(L::paddleTipRadius),float(L::paddleTipRadius));
        b.base.object->setPosition(placed(shape.shaft.a,float(C::radius)));
        b.tip.object->setPosition(placed(shape.nose.b,float(C::radius)));
    }
    void clearBall() {
        ball_.clear();last_.reset();lastWorld_.reset();velocity_={};previousVelocity_={};savedVelocity_={};edge_={};kicked_={};frozen_=false;dtSinceMotion_=0;
    }
    void launch(E::Commands commands,E::Session& sink) {
        if(ball_.id!=INVALID_ID||!commands.launch)return;
        const auto l=*commands.launch;
        const auto at=placed(C::launchPosition,float(C::radius)+.001f);
        ball_.make(e_,proxy_,at,false);
        auto& b=*ball_.object;
        sphere(ball_,float(C::radius));b.setMass(ballMass);
        b.setDamping(.015f);b.setFriction(.024f);b.setRestitution(L::ballRestitution);b.setAngularDamping(.040f);
        // Only the real body receives the first velocity. Tuning is capped to
        // stay compatible with the installed SDK's discrete 60-Hz contacts.
        recovery_=false;
        velocity_=rear*L::launchSpeed(l.charge);
        b.setVelocity(velocity_);
        if(sink.acknowledgeLaunch(l.stamp,l.sequence)!=E::Receipt::Applied){clearBall();return;}
        lastWorld_=at;last_=readLocal(at);dtSinceMotion_=0;
        sink.pose({commands.stamp,++poseSeq_,last_->xy,last_->height});
    }
    glm::vec3 tangent(C::Vec n) const {return across*float(n.x)+rear*float(n.s);}
    void observe(E::Session& sink,E::Commands commands,Sample before,Sample now,
                 E::Part part,unsigned index,C::Segment shape,double radius,bool solid,float boost) {
        const auto slot=*E::slot(part,index);
        const C::Segment line=scaled(shape);
        const C::Vec a=scaled(before.xy), b=scaled(now.xy);
        const C::Vec near=nearest(b,line);
        const double endDistance=C::norm(b-near);
        const double enter=radius+(solid?C::radius+.003:.003);
        const double out=enter+.007;
        const bool closeToPlane=solid ? std::min(before.height,now.height)<float(C::radius+.021)
                                       : std::min(before.height,now.height)<.055f;
        const double d=distance({a,b},line);
        const auto n=C::unit(b-near,C::unit(a-nearest(a,line),{0,1}));
        const auto normal=tangent(n);
        const float rate=glm::dot(velocity_,normal);
        const float incoming=glm::dot(previousVelocity_,normal);
        // A solid Begin needs a tight fitted crossing and approach evidence,
        // a very near native rebound, or an actual moving flipper reaching it.
        const bool entersSolid=d<=radius+C::radius+.0007 && (rate<.015f||
            (incoming<-.055f&&rate>incoming+.07f)||
            endDistance<=radius+C::radius-.001f);
        const bool crossed=closeToPlane&&(solid?entersSolid:d<=enter);
        if(!edge_[slot]&&crossed){
            const auto ret=sink.contact({commands.stamp,++contactSeq_,part,index,E::Edge::Begin});
            edge_[slot]=ret==E::Receipt::Applied||ret==E::Receipt::Ignored||ret==E::Receipt::Debounced;
            // Fit test plus motion reaching the surface, not key state or an
            // overlap tick alone. Engine has no exported manifold stream;
            // normal velocity helps reject a separating near miss.
            if(ret==E::Receipt::Applied&&entersSolid&&boost>0&&ball_.object) {
                const auto direction=part==E::Part::Flipper?glm::normalize(normal*.35f+rear*.85f):normal;
                ball_.object->impulse(direction*(ballMass*boost));
            }
        }
        if(edge_[slot]&&(!closeToPlane||endDistance>out)){
            sink.contact({commands.stamp,++contactSeq_,part,index,E::Edge::End});
            edge_[slot]=false;
        }
    }
public:
    Port(Engine& engine,unsigned proxy,bool strict=false)
        :Port(engine,proxy,PinballPlacement::origin,strict) {}
    Port(Engine& engine,unsigned proxy,bool strict,glm::vec3 origin)
        :Port(engine,proxy,origin,strict) {}
    // Independent instances may share an Engine, never a placement or body ID.
    // Translation is intended; the authored playfield axis remains unchanged.
    Port(Engine& engine,unsigned proxy,glm::vec3 origin,bool strict=false)
        :e_(engine),proxy_(proxy),origin_(origin),strict_(strict) {
        if(!std::isfinite(origin_.x)||!std::isfinite(origin_.y)||!std::isfinite(origin_.z))
            throw std::invalid_argument("Pinball placement origin must be finite");
        fixtures_.reserve(22);
        // Board stops at the actual drain lip, not a gameplay timeout.
        auto& floor=fixed(placed({0,.6025},-.033f),.04f);
        floor.object->setRotation({tilt,0,0});
        floor.object->setColliderHalfExtents({.350f,.033f,float(1.285*planeScale*.5)});
        for(unsigned i=0;i<C::rails.size();++i) {
            auto line=C::rails[i];
            const float face=float(C::railRadius)+.002f;
            if(i<5) {
                // One deep outer wall per segment: retain its authored inner
                // face while removing the gap behind the thin old rail. Use
                // the actual sloped-plane normal perpendicular to this segment.
                constexpr float halfDepth=.057f;
                const auto a=scaled(line.a),b=scaled(line.b);
                const auto v=b-a;const double len=std::hypot(v.x,v.s);
                const double sign=(i==1||i==3)?-1.:1.;
                const auto outward=C::Vec{-v.s*sign/len,v.x*sign/(len*planeScale)};
                const auto offset=outward*(halfDepth-face);
                line.a=line.a+offset;line.b=line.b+offset;
                auto& rail=fixed(placed((line.a+line.b)*.5,.037f),L::railRestitution);
                boxPose(rail,line,.037f,.085f,halfDepth,.028f);
            }else{
                const bool lower=i>=6;
                if(lower)line=L::lowerGuides[i-6];
                auto& rail=fixed(placed((line.a+line.b)*.5,.020f),lower?L::guideRestitution:L::railRestitution);
                boxPose(rail,line,.020f,.031f,lower?L::guideHalf:face,lower?L::guideEnd:.013f);
            }
        }
        for(const auto p:C::bumpers){auto& b=fixed(placed(p,float(C::radius)),L::popRestitution);sphere(b,float(C::bumperRadius));}
        for(const auto p:C::targets){auto& b=fixed(placed(p,float(C::radius)),.53f);sphere(b,float(C::targetRadius));}
        for(const auto line:C::slings){
            auto& b=fixed(placed((line.a+line.b)*.5,float(C::radius)),L::slingRestitution);
            boxPose(b,line,float(C::radius),.017f,.012f,.006f);
        }
        for(unsigned i=0;i<2;++i) {
            auto& b=paddles_[i];for(auto* part:{&b.middle,&b.nose,&b.base,&b.tip}){
                part->make(e_,proxy_,placed(C::pivots[i],float(C::radius)),true);
                part->object->setRestitution(.55f);part->object->setFriction(.04f);
            }
            sphere(b.base,float(L::paddleShaftRadius));sphere(b.tip,float(L::paddleTipRadius));
            setPaddle(i,angles_[i]);
        }
    }
    glm::vec3 placementOrigin() const {return origin_;}
    // Diagnostics intentionally expose samples, never a set-position/test injection path.
    std::optional<glm::vec3> currentBallPosition() const {
        return ball_.id==INVALID_ID?std::nullopt:e_.getBodyPosition(ball_.id);
    }
    unsigned currentBallId()const{return ball_.id;}
    bool recentRecovery()const{return recovery_;}
    std::array<double,2> paddleAngles()const{return angles_;}
    void update(E::Commands commands,double elapsed,E::Session& sink) override {
        if(commands.stamp!=stamp_){
            if(commands.stamp.ball!=stamp_.ball||commands.phase==C::Phase::Ready||commands.phase==C::Phase::GameOver)clearBall();
            stamp_=commands.stamp;poseSeq_=contactSeq_=0;
        }
        if(!commands.active){
            sampledHeld_={};
            if(ball_.object&&!frozen_){
                savedVelocity_=velocity_;
                ball_.object->setStatic(true);frozen_=true;
            }
            return;
        }
        // The readback below was solved against the preceding actuator command.
        const auto sampleAngles=angles_;
        const auto previousAngles=std::exchange(precedingAngles_,angles_);
        const auto wasHeld=std::exchange(sampledHeld_,commands.paddleHeld);
        for(unsigned i=0;i<2;++i){
            const auto delta=commands.paddleAngles[i]-angles_[i];
            if(!wasHeld[i])kicked_[i]=false;
            if(std::abs(delta)>.0001){angles_[i]=commands.paddleAngles[i];setPaddle(i,angles_[i]);}
        }
        if(commands.phase==C::Phase::AwaitingLaunch){launch(commands,sink);return;}
        if(commands.phase!=C::Phase::Playing||!ball_.object)return;
        if(frozen_){
            ball_.object->setStatic(false);ball_.object->setMass(ballMass);
            ball_.object->setVelocity(savedVelocity_);
            velocity_=savedVelocity_;frozen_=false;dtSinceMotion_=0;
        }
        const auto where=currentBallPosition();
        if(!where||!std::isfinite(where->x)||!std::isfinite(where->y)||!std::isfinite(where->z)){
            lost(sink,commands.stamp,"Native pinball lost the Caldera ball body");return;
        }
        const Sample now=readLocal(*where),before=last_.value_or(now);
        dtSinceMotion_+=std::clamp(elapsed,0.,.10);
        if(lastWorld_&&glm::distance(*lastWorld_,*where)>1e-5f){
            previousVelocity_=velocity_;
            velocity_=(*where-*lastWorld_)/float(std::max(dtSinceMotion_,1./60.));
            lastWorld_=*where;dtSinceMotion_=0;
        } else if(dtSinceMotion_>.065) { previousVelocity_={};velocity_={}; }
        if(drainCrossed(before,now)){
            sink.contact({commands.stamp,++contactSeq_,E::Part::Drain,0,E::Edge::Begin});
            clearBall();return;
        }
        if(std::abs(now.xy.x)>.41||now.xy.s>1.33||now.height>.31f) {
            std::cerr<<"Native pinball escape x/s/h "<<now.xy.x<<"/"<<now.xy.s<<"/"<<now.height
                     <<" previous "<<before.xy.x<<"/"<<before.xy.s<<"/"<<before.height
                     <<" v "<<velocity_.x<<","<<velocity_.y<<","<<velocity_.z<<"\n";
            lost(sink,commands.stamp,"Native pinball escaped the authored playfield geometry");return;
        }
        sink.pose({commands.stamp,++poseSeq_,now.xy,std::max(0.f,now.height)});
        for(unsigned i=0;i<C::bumpers.size();++i)
            observe(sink,commands,before,now,E::Part::PopBumper,i,{C::bumpers[i],C::bumpers[i]},C::bumperRadius,true,L::popImpulse);
        for(unsigned i=0;i<C::slings.size();++i)
            observe(sink,commands,before,now,E::Part::Slingshot,i,C::slings[i],.012,true,L::slingImpulse);
        for(unsigned i=0;i<C::targets.size();++i)
            observe(sink,commands,before,now,E::Part::StationTarget,i,{C::targets[i],C::targets[i]},C::targetRadius,true,0.f);
        for(unsigned i=0;i<C::lanes.size();++i)
            observe(sink,commands,before,now,E::Part::TopLane,i,{C::lanes[i],C::lanes[i]},C::laneRadius,false,0.f);
        observe(sink,commands,before,now,E::Part::Spinner,0,{C::spinner,C::spinner},C::spinnerRadius,false,0.f);
        for(unsigned i=0;i<2;++i){
            const auto shape=L::paddle(i,sampleAngles[i]);
            const C::Segment motion{scaled(before.xy),scaled(now.xy)};
            const bool atShaft=distance(motion,scaled(shape.shaft))-L::paddleShaftRadius
                <distance(motion,scaled(shape.nose))-L::paddleTipRadius;
            observe(sink,commands,before,now,E::Part::Flipper,i,atShaft?shape.shaft:shape.nose,
                    atShaft?L::paddleShaftRadius:L::paddleTipRadius,true,0.f);
            if(wasHeld[i]&&!kicked_[i]&&
               std::min(before.height,now.height)<float(C::radius+.018)) {
                if(const auto n=L::sweptUpstroke(i,previousAngles[i],sampleAngles[i],before.xy,now.xy)){
                    const auto dir=glm::normalize(tangent(*n)*.35f+rear*.85f);
                    ball_.object->impulse(dir*(ballMass*L::flipperImpulse));
                    kicked_[i]=true;
                }
            }
        }
        last_=now;
    }
};
}
