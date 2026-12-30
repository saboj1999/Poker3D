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
namespace G=PinballBoardV006;
using Engine=Caldera::Engine::Engine;
using Object=Caldera::Engine::CalderaObject;

// One native solver. These coordinates only project its sampled sphere pose
// onto the authored playfield and turn solid/sensor crossings into score events.
inline constexpr float slope=L::slope;
inline constexpr float ballMass=.079f;
inline constexpr float drainS=G::drainS;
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
    // Drain is only a real downward/frontward exit through the center opening.
    if(prev.xy.s>=drainS&&next.xy.s<drainS){
        const auto t=(drainS-prev.xy.s)/(next.xy.s-prev.xy.s);
        return std::abs(prev.xy.x+(next.xy.x-prev.xy.x)*t)<G::drainHalf;
    }
    // Out-of-bounds fall elsewhere is NOT a physical center drain.
    return false;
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
    double dtSinceMotion_{},shooterRestSeconds_{},stuckSeconds_{};
    std::optional<glm::vec3> stuckAnchor_;
    void resetStuck(){stuckAnchor_.reset();stuckSeconds_=0;}
    // A continuously confined rolling ball (not slow passage, shooter rest,
    // intentional flipper cradle, focus pause or normal drain) can be recovered
    // on the host only. The same turn/count and already-earned score survive.
    bool stuckAt(Sample now,glm::vec3 where,double elapsed,const E::Commands& commands){
        if(!std::isfinite(elapsed)||elapsed<=0.||now.height<C::radius-.005||now.height>C::radius+.012||
            now.xy.s<.10||now.xy.s>1.21||std::abs(now.xy.x)>.30||
            G::shooterRest(now.xy,now.height,glm::length(velocity_))||
            (now.xy.s<.28&&(commands.paddleHeld[0]||commands.paddleHeld[1]))){resetStuck();return false;}
        if(!stuckAnchor_||glm::distance(where,*stuckAnchor_)>.004f||glm::length(velocity_)>.035f){
            stuckAnchor_=where;stuckSeconds_=0;return false;
        }
        stuckSeconds_+=std::clamp(elapsed,0.,.10);
        return stuckSeconds_>=3.;
    }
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
        ball_.clear();last_.reset();lastWorld_.reset();velocity_={};previousVelocity_={};savedVelocity_={};edge_={};kicked_={};frozen_=false;dtSinceMotion_=0;shooterRestSeconds_=0;resetStuck();
    }
    void launch(E::Commands commands,E::Session& sink) {
        if(!commands.launch)return;
        const auto l=*commands.launch;
        if(commands.sameBallReturn){
            // Same existing native body, parked only after verified rest at
            // the physical stop. Charge release never changes its position.
            const auto actual=currentBallPosition();
            if(!actual||!ball_.object||!G::shooterRest(readLocal(*actual).xy,readLocal(*actual).height,0.))
                throw std::runtime_error("Returned pinball no longer at the actual shooter stop");
            if(sink.acknowledgeLaunch(l.stamp,l.sequence)!=E::Receipt::Applied)return;
            ball_.object->setStatic(false);ball_.object->setMass(ballMass);
            frozen_=false;velocity_=rear*L::launchSpeed(l.charge);
            ball_.object->setVelocity(velocity_);
            lastWorld_=*actual;last_=readLocal(*actual);dtSinceMotion_=0;shooterRestSeconds_=0;
            sink.pose({commands.stamp,++poseSeq_,last_->xy,last_->height});return;
        }
        if(ball_.id!=INVALID_ID)return;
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
        fixtures_.reserve(110);
        // Source model floor terminates at s=0. The funnel, not an invisible
        // side drain or timer, guides the sphere to the lower opening.
        auto& floor=fixed(placed({0,.60},-.033f),.04f);
        floor.object->setRotation({tilt,0,0});
        floor.object->setColliderHalfExtents({.30f,.033f,float(1.20*planeScale*.5)});
        const auto fittedRail=[&](G::Rail spec){
            auto line=spec.span;
            float half=spec.half;
            if(spec.outer){
                // Preserve visible inner face and the existing native thick
                // outward backstop for discrete contacts; never narrow playfield.
                constexpr float deep=.057f;
                const auto d=scaled(line.b-line.a);
                const double n=C::norm(d);
                auto outward=C::Vec{-d.s/n,d.x/(n*planeScale)};
                const auto middle=(line.a+line.b)*.5;
                if(C::dot(outward,middle-C::Vec{0,.6})<0)outward=outward*-1.;
                const auto offset=outward*(deep-half);
                line.a+=offset;line.b+=offset;half=deep;
            }
            const float mid=(spec.normalMin+spec.normalMax)*.5f,height=(spec.normalMax-spec.normalMin)*.5f;
            auto& r=fixed(placed((line.a+line.b)*.5,mid),L::railRestitution);
            boxPose(r,line,mid,height,half,spec.outer?.012f:0.f);
            // Actual exported segment end posts at both ends. A native sphere
            // centered at rolling height gives the correct rounded plan fit.
            if(!spec.outer)for(auto p:{spec.span.a,spec.span.b}){
                auto& cap=fixed(placed(p,float(C::radius)),L::railRestitution);
                sphere(cap,spec.half);
            }
        };
        for(auto r:G::rails)fittedRail(r);
        for(const auto p:G::bumpers){auto& b=fixed(placed(p,float(C::radius)),L::popRestitution);sphere(b,float(C::bumperRadius));}
        for(const auto p:G::targets){auto& b=fixed(placed(p,float(C::radius)),.53f);sphere(b,float(C::targetRadius));}
        for(auto triangle:G::slings)for(unsigned i=0;i<3;++i){
            const C::Segment line{triangle[i],triangle[(i+1)%3]};
            auto& b=fixed(placed((line.a+line.b)*.5,.020f),L::slingRestitution);
            boxPose(b,line,.020f,.020f,.006f);
            auto& cap=fixed(placed(triangle[i],float(C::radius)),L::slingRestitution);
            sphere(cap,.006f);
        }
        for(double sign:{-1.,1.}){
            auto& post=fixed(placed(G::spinnerCenter+C::Vec{sign*.043,0},float(C::radius)),L::railRestitution);
            sphere(post,.006f);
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
            if(commands.stamp.ball!=stamp_.ball||(commands.phase==C::Phase::Ready&&!commands.sameBallReturn)||commands.phase==C::Phase::GameOver)clearBall();
            stamp_=commands.stamp;poseSeq_=contactSeq_=0;
        }
        if(!commands.active){
            sampledHeld_={};resetStuck();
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
            velocity_=savedVelocity_;frozen_=false;dtSinceMotion_=0;shooterRestSeconds_=0;resetStuck();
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
        if(std::abs(now.xy.x)>.41||now.xy.s>1.33||now.height>.31f||now.height<-.065f||now.xy.s<-.09) {
            std::cerr<<"Native pinball escape x/s/h "<<now.xy.x<<"/"<<now.xy.s<<"/"<<now.height
                     <<" previous "<<before.xy.x<<"/"<<before.xy.s<<"/"<<before.height
                     <<" v "<<velocity_.x<<","<<velocity_.y<<","<<velocity_.z<<"\n";
            lost(sink,commands.stamp,"Native pinball escaped the authored playfield geometry");return;
        }
        sink.pose({commands.stamp,++poseSeq_,now.xy,std::max(0.f,now.height)});
        if(G::shooterRest(now.xy,now.height,glm::length(velocity_))){
            shooterRestSeconds_+=std::clamp(elapsed,0.,.10);
            if(shooterRestSeconds_>=.35&&sink.returnToShooter(commands.stamp)){
                savedVelocity_={};ball_.object->setStatic(true);frozen_=true;return;
            }
        }else shooterRestSeconds_=0;
        if(stuckAt(now,*where,elapsed,commands)){
            // A failed native rest state, not a gameplay event. Never infer
            // collision/score from the relocation; fresh neutral charge required.
            if(sink.recoverLostBall(commands.stamp)){
                clearBall();recovery_=true;
            }
            return;
        }
        for(unsigned i=0;i<G::bumpers.size();++i)
            observe(sink,commands,before,now,E::Part::PopBumper,i,{G::bumpers[i],G::bumpers[i]},C::bumperRadius,true,L::popImpulse);
        for(unsigned i=0;i<G::slings.size();++i)
            observe(sink,commands,before,now,E::Part::Slingshot,i,G::activeSling(i),.006,true,L::slingImpulse);
        for(unsigned i=0;i<G::targets.size();++i)
            observe(sink,commands,before,now,E::Part::StationTarget,i,{G::targets[i],G::targets[i]},C::targetRadius,true,0.f);
        for(unsigned i=0;i<G::lanes.size();++i)
            observe(sink,commands,before,now,E::Part::TopLane,i,{G::lanes[i],G::lanes[i]},C::laneRadius,false,0.f);
        observe(sink,commands,before,now,E::Part::Spinner,0,{G::spinnerCenter,G::spinnerCenter},C::spinnerRadius,false,0.f);
        for(unsigned i=0;i<G::routes.size();++i)
            observe(sink,commands,before,now,E::Part::Route,i,{G::routes[i],G::routes[i]},.012,false,0.f);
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
