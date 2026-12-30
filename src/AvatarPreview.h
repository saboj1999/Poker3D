#pragma once
#include "SeatedGaze.h"
#include "ZoomEyes.h"
#include "CarryPose.h"
#include "AvatarArticulation.h"

#include <Caldera/Engine/Caldera.h>
#include "PokerWire.h"
#include "Crouch.h"
#include "PlayerColliderDebug.h"
#include "../assets/models/avatar/rig/PreviewRigData.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Poker3D {

// The installed SDK doesn't skin imported meshes yet. Use the exported rig's
// sampled rigid deltas for this scene preview; the separately exported GLB is skinned.
enum class Motion { Idle, Walk, Run, Sit, Takeoff, Fall, Land };
static_assert(static_cast<unsigned>(Motion::Sit)==Net::seatedPoseMotion);
static_assert(AvatarArticulation::boneCount==StickRig::BoneCount);
static_assert(std::size(StickRig::Clips) == 13, "Expected seven locomotion clips and six item clips");

class AvatarPreview {
    friend struct CapturedLookNativeSmoke;
public:
    AvatarPreview(Caldera::Engine::Engine& engine, uint32_t eyeModel, uint32_t stoolModel, bool networked = false,unsigned patronColor=0,const AvatarPreview* shareRig=nullptr) {
        renderCount_=patronColor?1u:players.size();
        auto& meshes=rigMeshes_;
        if(shareRig)meshes=shareRig->rigMeshes_;
        else for (std::size_t i = 0; i < meshes.size(); ++i)
            meshes[i] = createPart(engine, StickRig::Parts[i]);

        constexpr std::array<const char*,4> colors{
            "avatar-red-player-color.png", "avatar-blue-player-color.png",
            "avatar-yellow-player-color.png", "avatar-purple-player-color.png"
        };
        for (std::size_t slot = 0; slot < renderCount_; ++slot) {
            auto& player = players[slot];
            player.anchor = {(static_cast<float>(slot)-1.5f)*1.62f,0,-2.05f};
            const auto tint = patronColor?engine.addTexture("avatar-patron-grey-"+std::to_string(patronColor)+".png"):engine.addTexture(colors[slot]);
            if (tint == INVALID_ID) throw std::runtime_error("Avatar color texture missing");
            player.parts.reserve(meshes.size());
            for (auto mesh : meshes)
                player.parts.emplace_back(engine.addObject(mesh,tint));
            for (const auto& mount : eyeMounts)
                player.eyes.emplace_back(engine.addModel(eyeModel,player.anchor+mount));
        }
        if (!networked&&!patronColor) engine.addModel(stoolModel, players[3].anchor + glm::vec3(0,-.03f,0));

    }

    // The offline practice roster owns slots 1..3 only. Real Steam peers
    // always keep their original player-color materials.
    bool setPracticePatronColors(Caldera::Engine::Engine& engine) {
        std::array<uint32_t,3> textures{};
        for(unsigned i=0;i<textures.size();++i) {
            textures[i]=engine.addTexture("avatar-patron-grey-"+std::to_string(i+1)+".png");
            if(textures[i]==INVALID_ID)return false;
        }
        for(unsigned i=0;i<textures.size();++i)for(auto& part:players[i+1].parts)
            part.setTexture(textures[i]);
        return true;
    }

    // These are cosmetic, per-avatar overlays. Simulation and networking own acceptance.
    void playItemThrow(unsigned slot, bool seated) { playItemClip(slot,seated ? 8 : 7); }
    // The first fully extended frame immediately after the forward swing.
    static constexpr float releaseTime(bool seated) { return (seated ? 5.f : 6.f)/StickRig::SampleRate; }
    void beginPropThrow(unsigned slot, bool seated) {
        if(slot>=players.size()) return;
        playItemThrow(slot,seated);
        players[slot].propWindup=true;
    }
    std::optional<glm::mat4> propReleaseSocket(unsigned slot) const {
        if(slot>=players.size() || !players[slot].releasePose) return {};
        return players[slot].heldItemSocket;
    }
    void finishPropThrow(unsigned slot,bool placed) {
        if(slot>=players.size() || !players[slot].propWindup) return;
        auto& p=players[slot];
        if(placed) p.itemTime=std::max(p.itemTime,releaseTime(p.itemClip==8));
        else p.itemClip=-1;
        p.propWindup=false;
        p.releasePose=false;
        p.propReleased=placed;
    }
    bool propThrowActive(unsigned slot) const {return slot<players.size() && players[slot].propWindup;}
    bool propReleased(unsigned slot) const {
        return slot<players.size() && players[slot].propReleased && players[slot].itemClip>=0;
    }
    void playItemHit(unsigned slot, bool seated) { playItemClip(slot,seated ? 10 : 9); }

    void setItemHeld(unsigned slot,bool held) {
        if(slot<players.size()) players[slot].holdingItem=held;
    }

    void pet(unsigned slot,glm::vec3 where) {
        if(slot<players.size()) { players[slot].petTarget=where; players[slot].petTime=.86f; }
    }

    void advance(float dt, bool replay, glm::vec3 hostAnchor, float hostYaw, Motion desired, float jumpProgress, float groundSpeed, unsigned localSlot=0, const Net::Room* peers=nullptr,float localCrouch=0.f,SeatedGaze localGaze={},float localEyeZoom=0.f) {
        colliderGuides_={};
        dt = glm::clamp(dt,0.f,.05f);
        if (replay && !wasReplay) elapsed = 0.f;
        wasReplay = replay;
        elapsed += dt;
        if (!hasPose || desired != motion) {
            previous = hostPose;
            motion = desired;
            hostTime = fade = 0.f;
        }
        hostTime += dt;
        fade += dt;
        // Keep the gait phase ticking across jumps so the landing blends
        // back into a moving pose, not into the start of a new stride.
        gait = std::fmod(gait + dt*groundSpeed*.41f,1.f);
        const float blendLength = desired >= Motion::Takeoff ? .11f : .16f;
        for (std::size_t slot = 0; slot < renderCount_; ++slot) {
            const bool isLocal = slot == localSlot;
            auto& player = players[slot];
            if(isLocal || !peers) player.remoteBaseline=false;
            if (peers && !isLocal && !(*peers)[slot].active) {
                player.remoteBaseline=false;player.heldPresentationReady=false;
                clearFloorFall(static_cast<unsigned>(slot));
                if (player.visible) {
                    const auto hidden=glm::translate(glm::mat4(1.f),glm::vec3(0,-40,0));
                    for(auto& part:player.parts) part.setModelMatrix(hidden);
                    for(auto& eye:player.eyes) eye.setModelMatrix(hidden);
                    player.visible=false;
                    player.itemClip=-1;
                    player.propWindup=player.releasePose=player.propReleased=false;
                    player.petTime=0.f;
                    player.gaze={};
                    player.holdingItem=false;
                    player.holdWeight=player.holdTime=player.carryStance=0.f;
                }
                player.zoomEyes.reset();
                continue;
            }
            player.zoomEyes.step(dt,isLocal ? localEyeZoom : peers ? Net::unpackEyeZoom((*peers)[slot].eyeZoom) : 0.f);
            const auto sequence = isLocal ? static_cast<std::size_t>(motion) :
                                  peers ? static_cast<std::size_t>((*peers)[slot].motion) : slot;
            glm::vec3 anchor=isLocal ? hostAnchor : player.anchor;
            float heading=isLocal ? hostYaw : 0.f;
            float phase=jumpProgress, remoteTime=elapsed, crouch=isLocal?localCrouch:0.f;
            if(peers && !isLocal) {
                const auto& pose=(*peers)[slot];
                const glm::vec3 goal(pose.x,pose.y,pose.z);
                const float alpha=1.f-std::exp(-18.f*dt);
                // Render parts initially exist so they can be hidden, but that
                // doesn't make a default-zero heading an authoritative sample.
                const bool firstRemote=!player.remoteBaseline;
                if(firstRemote || !player.visible || glm::distance(goal,player.smoothed)>1.8f) {
                    player.smoothed=goal; player.heading=pose.yaw;
                } else {
                    player.smoothed=glm::mix(player.smoothed,goal,alpha);
                    player.heading+=alpha*std::remainder(pose.yaw-player.heading,6.2831853f);
                }
                if(firstRemote || !player.visible || player.remoteMotion!=pose.motion) player.clock=0.f;
                player.clock+=dt; player.remoteMotion=pose.motion; player.remoteBaseline=true;
                anchor=player.smoothed; heading=player.heading; phase=pose.phase; remoteTime=player.clock;
                const float remoteTarget=pose.motion<=static_cast<unsigned>(Motion::Walk)?pose.phase:0.f;
                player.crouch+=alpha*(remoteTarget-player.crouch);
                crouch=remoteTarget==0.f && pose.motion>=static_cast<unsigned>(Motion::Sit)?0.f:player.crouch;
            }
            const bool firstVisible=!hasPose || !player.visible;
            player.visible=true;
            player.petTime=glm::max(0.f,player.petTime-dt);
            const auto& clip = StickRig::Clips[sequence];
            player.holdWeight=glm::clamp(player.holdWeight+(player.holdingItem ? dt : -dt)*7.f,0.f,1.f);
            player.holdTime=player.holdWeight>0.f ? player.holdTime+dt : 0.f;
            const bool holding=player.holdWeight>0.f;
            const bool heldSeated=sequence==static_cast<std::size_t>(Motion::Sit);
            colliderGuides_[slot]=PlayerColliderDebug::sample(isLocal || peers,anchor,crouch,heldSeated,isLocal);
            player.carryStance=firstVisible ? (heldSeated?1.f:0.f) :
                CarryPose::settleStance(player.carryStance,heldSeated,dt);
            CarryPose::Arm carryTargets{};
            const int itemIndex=player.itemClip;
            const auto* item=itemIndex>=0 ? &StickRig::Clips[itemIndex] : nullptr;
            const float itemMaxFrame=item ? float(item->frameCount-1) : 0.f;
            const float itemFrame=item ? glm::min(player.itemTime*StickRig::SampleRate,itemMaxFrame) : 0.f;
            const auto itemFirst=static_cast<std::size_t>(itemFrame);
            const auto itemNext=static_cast<std::size_t>(glm::min(float(itemFirst+1),itemMaxFrame));
            const float itemBlend=item ? glm::smoothstep(0.f,2.f,itemFrame)*
                (1.f-glm::smoothstep(itemMaxFrame-4.f,itemMaxFrame,itemFrame)) : 0.f;
            if(item) {
                if(player.propWindup) {
                    const float marker=releaseTime(itemIndex==8);
                    player.releasePose=player.itemTime>=marker;
                    player.itemTime=std::min(player.itemTime+dt,marker);
                } else {
                    player.itemTime+=dt;
                    if(player.itemTime*StickRig::SampleRate>=itemMaxFrame+1.f) player.itemClip=-1;
                }
            }
            const float maxFrame = static_cast<float>(clip.frameCount-1);
            const float nativeFrame = (isLocal ? hostTime : remoteTime)*StickRig::SampleRate;
            const float current = sequence >= 4 ? glm::clamp(phase,0.f,1.f)*maxFrame :
                                  sequence == 3 ? glm::min(nativeFrame,maxFrame) : std::fmod(nativeFrame,maxFrame);
            const auto first = static_cast<std::size_t>(isLocal && (motion == Motion::Walk || motion == Motion::Run) ? gait*maxFrame : current);
            const auto next = glm::min(first+1,static_cast<std::size_t>(clip.frameCount-1));
            const float sample = isLocal && (motion == Motion::Walk || motion == Motion::Run) ? gait*maxFrame : current;
            const float mix = sample-static_cast<float>(first);
            auto world = glm::translate(glm::mat4(1.f),anchor);
            world = glm::rotate(world,heading,glm::vec3(0,1,0));
            std::array<glm::mat4,StickRig::BoneCount> poses{};
            for (std::size_t bone = 0; bone < poses.size(); ++bone) {
                const auto& a = clip.frames[first][bone];
                const auto& b = clip.frames[next][bone];
                const glm::vec3 pa(a.position[0],a.position[1],a.position[2]);
                const glm::vec3 pb(b.position[0],b.position[1],b.position[2]);
                const glm::quat qa(a.quaternionWXYZ[0],a.quaternionWXYZ[1],a.quaternionWXYZ[2],a.quaternionWXYZ[3]);
                const glm::quat qb(b.quaternionWXYZ[0],b.quaternionWXYZ[1],b.quaternionWXYZ[2],b.quaternionWXYZ[3]);
                LocalPose local{glm::mix(pa,pb,mix),glm::normalize(glm::slerp(qa,qb,mix))};
                if (isLocal) {
                    if (motion == Motion::Land && groundSpeed > .15f) {
                        const auto& stride = StickRig::Clips[groundSpeed > 2.8f ? 2 : 1];
                        const auto strideFrame = gait*static_cast<float>(stride.frameCount-1);
                        const auto j = static_cast<std::size_t>(strideFrame);
                        const auto& poseA = stride.frames[j][bone];
                        const auto& poseB = stride.frames[j+1][bone];
                        const float strideMix = strideFrame-static_cast<float>(j);
                        const auto pos = [](const StickRig::Pose& p) {return glm::vec3(p.position[0],p.position[1],p.position[2]);};
                        const auto rot = [](const StickRig::Pose& p) {return glm::quat(p.quaternionWXYZ[0],p.quaternionWXYZ[1],p.quaternionWXYZ[2],p.quaternionWXYZ[3]);};
                        const float weight = glm::smoothstep(.25f,1.f,jumpProgress)*glm::smoothstep(.15f,1.3f,groundSpeed);
                        local.position = glm::mix(local.position,glm::mix(pos(poseA),pos(poseB),strideMix),weight);
                        local.rotation = glm::normalize(glm::slerp(local.rotation,glm::slerp(rot(poseA),rot(poseB),strideMix),weight));
                    }
                    if (hasPose && fade < blendLength) {
                        const float t = glm::smoothstep(0.f,1.f,fade/blendLength);
                        local.position = glm::mix(previous[bone].position,local.position,t);
                        local.rotation = glm::normalize(glm::slerp(previous[bone].rotation,local.rotation,t));
                    }
                    hostPose[bone] = local;
                }
                if(crouch>0.f && sequence<=static_cast<std::size_t>(Motion::Walk)) {
                    const auto low=crouchPose(bone,local);
                    local.position=glm::mix(local.position,low.position,crouch);
                    local.rotation=glm::normalize(glm::slerp(local.rotation,low.rotation,crouch));
                }
                if(holding && bone>=CarryPose::dominantShoulder && bone<=CarryPose::dominantHand) {
                    const auto& target=carryTargets[bone-CarryPose::dominantShoulder];
                    const float weight=glm::smoothstep(0.f,1.f,player.holdWeight);
                    local.position=glm::mix(local.position,target.position,weight);
                    local.rotation=glm::normalize(glm::slerp(local.rotation,target.rotation,weight));
                }
                // Keep the locomotion pelvis and legs unchanged, especially while seated.
                if(item && itemBlend>0.f && ((bone>=2 && bone<=7) ||
                                             (bone>=11 && bone<=13) || bone>=17)) {
                    const bool throwing=itemIndex==7 || itemIndex==8;
                    const auto authoredBone=throwing?CarryPose::mirroredActionBone(static_cast<unsigned>(bone)):bone;
                    auto action=CarryPose::sample(item->frames[itemFirst][authoredBone],
                                                 item->frames[itemNext][authoredBone],itemFrame-float(itemFirst));
                    if(throwing) action=CarryPose::reflectAcrossBody(action);
                    local.position=glm::mix(local.position,action.position,itemBlend);
                    local.rotation=glm::normalize(glm::slerp(local.rotation,action.rotation,itemBlend));
                }
                if(bone==2 && holding)
                    carryTargets=CarryPose::target({local.position,local.rotation},player.holdTime,player.carryStance);
                poses[bone] = world * glm::translate(glm::mat4(1.f),local.position) * glm::mat4_cast(local.rotation);
            }
            if(player.petTime>0.f && sequence<=static_cast<std::size_t>(Motion::Sit)) {
                const float t=1.f-player.petTime/.86f;
                const float blend=glm::smoothstep(0.f,.28f,t)*(1.f-glm::smoothstep(.65f,1.f,t));
                // Pet with a free hand; preserve the held prop and its right-arm pose.
                const bool useFreeHand=holding || item;
                const unsigned shoulder=useFreeHand ? CarryPose::authoredShoulder : CarryPose::dominantShoulder;
                const float side=useFreeHand ? 1.f : -1.f;
                const glm::vec3 restShoulder(side*.15f,1.217f,0.f), restElbow(side*.403f,1.217f,0.f),
                                restHand(side*.606f,1.217f,0.f);
                const glm::vec3 target=player.petTarget+glm::vec3(0.f,.045f,0.f);
                if(!heldSeated && !holding && !item) {
                    const auto hip=anchor+glm::vec3(0.f,.704f,0.f);
                    auto toward=target-hip; toward.y=0.f;
                    if(glm::length(toward)>.01f) {
                        const auto axis=glm::normalize(glm::cross(glm::vec3(0,1,0),toward));
                        const float lean=glm::clamp((hip.y-target.y+.30f)*1.75f,0.f,1.08f)*blend;
                        const auto bow=glm::translate(glm::mat4(1.f),hip)*
                            glm::mat4_cast(glm::angleAxis(lean,axis))*glm::translate(glm::mat4(1.f),-hip);
                        for(auto i:{1u,2u,3u,4u,5u,6u,7u,11u,12u,13u,17u,18u}) poses[i]=bow*poses[i];
                    }
                }
                const glm::vec3 a=glm::vec3(poses[shoulder]*glm::vec4(restShoulder,1.f));
                const glm::vec3 current=glm::vec3(poses[shoulder+2]*glm::vec4(restHand,1.f));
                const glm::vec3 desired=glm::mix(current,target,blend);
                auto d=desired-a;
                const float distance=glm::clamp(glm::length(d),.07f,.449f);
                if(glm::length(d)>.001f) {
                    d=glm::normalize(d);
                    constexpr float upper=.253f,lower=.203f;
                    const float along=(upper*upper-lower*lower+distance*distance)/(2.f*distance);
                    auto plane=glm::vec3(0,-1,0)-d*glm::dot(d,glm::vec3(0,-1,0));
                    if(glm::length(plane)<.01f) plane=glm::vec3(1,0,0)-d*d.x;
                    const auto b=a+d*along+glm::normalize(plane)*std::sqrt(glm::max(0.f,upper*upper-along*along));
                    const auto c=a+d*distance;
                    const auto align=[side](glm::vec3 origin,glm::vec3 to,glm::vec3 rest) {
                        const auto dir=glm::normalize(to-origin)*side;
                        const auto rot=dir.x<-.999f?glm::angleAxis(3.14159265f,glm::vec3(0,1,0)):
                            glm::normalize(glm::quat(1.f+dir.x,0.f,-dir.z,dir.y));
                        return glm::translate(glm::mat4(1.f),origin)*glm::mat4_cast(rot)*glm::translate(glm::mat4(1.f),-rest);
                    };
                    poses[shoulder]=align(a,b,restShoulder); poses[shoulder+1]=align(b,c,restElbow);
                    poses[shoulder+2]=align(c,c+(c-b),restHand);
                }
            }
            const auto baseHead=poses[StickRig::HeadBone];
            if(heldSeated) {
                const auto target=isLocal ? localGaze : peers ? SeatedGaze::decode((*peers)[slot].gaze) : SeatedGaze{};
                const float blend=1.f-std::exp(-22.f*dt);
                player.gaze.yaw=glm::mix(player.gaze.yaw,target.yaw,blend);
                player.gaze.pitch=glm::mix(player.gaze.pitch,target.pitch,blend);
                poses[StickRig::HeadBone]=player.gaze.headOnly(baseHead);
            } else player.gaze={};
            if(player.requestedFloor) {
                if(!heldSeated) player.fall.start(poses,*player.requestedFloor,
                    {-std::sin(heading),0,-std::cos(heading)},player.requestedSupport?&*player.requestedSupport:nullptr);
                player.requestedFloor.reset();player.requestedSupport.reset();
            }
            if(player.fall.active()) {player.fall.advance(dt);player.fall.render(poses);}
            for (std::size_t part = 0; part < player.parts.size(); ++part)
                player.parts[part].setModelMatrix(poses[StickRig::Parts[part].bone]);
            for (std::size_t eye = 0; eye < eyeMounts.size(); ++eye)
                player.eyes[eye].setModelMatrix(player.zoomEyes.atSocket(poses[StickRig::HeadBone],eyeMounts[eye]));
            // Each held visual follows its own world palm, unaffected by head-only gaze.
            player.heldItemSocket=CarryPose::gripSocket(poses[CarryPose::dominantHand]);
            player.heldItemFacing=heading;player.heldPresentationReady=true;
            if (isLocal) {
                headPivot=glm::vec3(baseHead*glm::vec4(0,1.464f,0,1));
                localViewSlot=slot;
            }
        }
        hasPose = true;
    }

    void requestFloorFall(unsigned slot,float floor) {
        if(slot<players.size() && std::isfinite(floor) && !players[slot].fall.active())
            players[slot].requestedFloor=floor;
    }
    void requestFloorFall(unsigned slot,const AvatarArticulation::FloorPatch& patch) {
        if(slot<players.size() && !players[slot].fall.active() && std::isfinite(patch.origin.y)) {
            players[slot].requestedFloor=patch.origin.y;
            players[slot].requestedSupport=patch;
        }
    }
    void clearFloorFall(unsigned slot) {
        if(slot<players.size()) {players[slot].requestedFloor.reset();players[slot].requestedSupport.reset();players[slot].fall.clear();}
    }
    // A respawn is a presentation discontinuity, not an inventory command.
    void resetHeldPresentationAfterRespawn(unsigned slot) {
        if(slot>=players.size()) return;
        auto& p=players[slot];
        p.remoteBaseline=false;
        p.heldPresentationReady=false;
        p.holdWeight=p.holdTime=p.carryStance=0.f;
        // Never replay a completed release at a new spawn. An unfinished
        // authoritative prop action still owns its windup/timing.
        p.propReleased=false;
        if(!p.propWindup) {p.itemClip=-1;p.itemTime=0.f;}
    }
    bool heldPresentationReady(unsigned slot) const {
        return slot<players.size() && players[slot].visible && players[slot].heldPresentationReady;
    }
    bool floorFallActive(unsigned slot) const {return slot<players.size() && players[slot].fall.active();}
    float floorFallJointError(unsigned slot) const {return players.at(slot).fall.lengthError();}
    std::optional<glm::vec3> floorFallTorso(unsigned slot)const {
        if(!floorFallActive(slot))return {};
        return players[slot].fall.points()[AvatarArticulation::Chest];
    }
    const auto& colliderGuides() const noexcept {return colliderGuides_;}
    void hideAll() {
        colliderGuides_={};
        const auto hidden=glm::translate(glm::mat4(1.f),glm::vec3(0,-40,0));
        for(auto& player:players) {
            player.requestedFloor.reset();player.requestedSupport.reset();player.fall.clear();
            for(auto& part:player.parts) part.setModelMatrix(hidden);
            for(auto& eye:player.eyes) eye.setModelMatrix(hidden);
            player.visible=false;player.remoteBaseline=false;player.heldPresentationReady=false;
            player.itemClip=-1;
            player.propWindup=player.releasePose=player.propReleased=false;
            player.petTime=0.f;
            player.gaze={};
            player.zoomEyes.reset();
            player.holdingItem=false;
            player.holdWeight=player.holdTime=player.carryStance=0.f;
        }
        hasPose=false;
        hostTime=fade=gait=0.f;
    }

    glm::vec3 hostEyePivot() const { return headPivot; }
    const glm::mat4& heldItemSocket(unsigned slot) const { return players.at(slot).heldItemSocket; }
    const glm::mat4& hostHeldItemSocket() const { return heldItemSocket(static_cast<unsigned>(localViewSlot)); }
    float heldItemFacing(unsigned slot) const { return players.at(slot).heldItemFacing; }
    bool heldPoseVisible(unsigned slot) const { return hasPose && slot<players.size() && players[slot].visible; }

    // Hide only the local rendered body. The world-space grip and gameplay
    // pose remain intact; advance() restores all part transforms per frame.
    void maskLocalBodyInFirstPerson() {
        if(!hasPose) return;
        auto& local=players[localViewSlot];
        const auto hidden=glm::translate(glm::mat4(1.f),glm::vec3(0,-40,0));
        for(auto& part:local.parts) part.setModelMatrix(hidden);
        for(auto& eye:local.eyes) eye.setModelMatrix(hidden);
    }
private:
    static constexpr std::array<glm::vec3,2> eyeMounts{{
        {-.072f,1.464f,.127f}, {.072f,1.464f,.127f}
    }};
    struct Player {
        AvatarArticulation::Solver fall;
        std::optional<float> requestedFloor;
        std::optional<AvatarArticulation::FloorPatch> requestedSupport;
        ZoomEyes zoomEyes;
        glm::vec3 anchor{}, smoothed{},petTarget{};
        glm::mat4 heldItemSocket{1.f};
        float heldItemFacing{};
        float petTime{};
        SeatedGaze gaze{};
        float heading{}, clock{}, crouch{};
        unsigned remoteMotion{};
        int itemClip=-1;
        float itemTime{}, holdTime{}, holdWeight{}, carryStance{};
        bool holdingItem=false, propWindup=false, releasePose=false, propReleased=false;
        bool visible=true, remoteBaseline=false, heldPresentationReady=false;
        std::vector<Caldera::Engine::CalderaObject> parts, eyes;
    };
    std::array<Player,4> players;
    std::size_t renderCount_=4;
    std::array<uint32_t,StickRig::PartCount> rigMeshes_{};
    std::array<std::optional<PlayerColliderDebug::Bounds>,4> colliderGuides_{};
    void playItemClip(unsigned slot,int clip) {
        if(slot>=players.size()) return;
        players[slot].itemClip=clip;
        players[slot].itemTime=0.f;
        players[slot].propWindup=players[slot].releasePose=players[slot].propReleased=false;
    }
    float elapsed = 0.f;
    bool wasReplay = false, hasPose = false;
    Motion motion = Motion::Idle;
    float hostTime = 0.f, fade = 0.f, gait = 0.f;
    std::size_t localViewSlot{};
    glm::vec3 headPivot{};
    struct LocalPose { glm::vec3 position{}; glm::quat rotation{1,0,0,0}; };
    std::array<LocalPose,StickRig::BoneCount> previous{}, hostPose{};
    static LocalPose crouchPose(std::size_t bone,LocalPose base) {
        const auto fromTo=[](glm::vec3 a,glm::vec3 b) {
            a=glm::normalize(a);b=glm::normalize(b);
            const float dot=glm::dot(a,b);
            if(dot<-.999f)return glm::angleAxis(3.14159265f,glm::vec3(1,0,0));
            const auto axis=glm::cross(a,b);
            return glm::normalize(glm::quat(1.f+dot,axis.x,axis.y,axis.z));
        };
        if((bone>=8 && bone<=10) || (bone>=14 && bone<=16)) {
            const auto part=bone>=14?bone-14:bone-8;
            const float x=bone>=14?.083f:-.083f;
            const glm::vec3 restHip{x,.704f,0},restKnee{x,.377f,0},restAnkle{x,.075f,0};
            // Keep the authored walk phase at the ankle, with a shorter stride.
            const auto moved=base.position+base.rotation*restAnkle;
            const glm::vec3 hip{x,.425f,-.12f};
            auto ankle=restAnkle+glm::vec3(0,glm::clamp(moved.y-restAnkle.y,0.f,.08f),.42f*moved.z);
            const auto line=ankle-hip; const auto dir=glm::normalize(line);
            constexpr float upper=.327f, lower=.302f;
            const float d=glm::clamp(glm::length(line),.10f,upper+lower-.001f);
            ankle=hip+dir*d;
            const float along=(upper*upper-lower*lower+d*d)/(2.f*d);
            const glm::vec3 forward{0,0,1};
            const auto bend=glm::normalize(forward-dir*glm::dot(forward,dir));
            const auto knee=hip+dir*along+bend*std::sqrt(glm::max(0.f,upper*upper-along*along));
            if(part==2) return {ankle-restAnkle,glm::quat(1,0,0,0)};
            const auto q=part==0?fromTo(restKnee-restHip,knee-hip):fromTo(restAnkle-restKnee,ankle-knee);
            return {part==0?hip-q*restHip:knee-q*restKnee,q};
        }
        const glm::vec3 src(0,.704f,0),dst(0,.425f,-.12f);
        const auto body=glm::angleAxis(bone==1?.07f:bone==4?.17f:.32f,glm::vec3(1,0,0));
        const auto& rest=StickRig::Clips[0].frames[0][bone];
        const glm::vec3 trans(rest.position[0],rest.position[1],rest.position[2]);
        const glm::quat rot(rest.quaternionWXYZ[0],rest.quaternionWXYZ[1],rest.quaternionWXYZ[2],rest.quaternionWXYZ[3]);
        return {dst+body*(trans-src),body*rot};
    }


    template<class Part>
    static uint32_t createPart(Caldera::Engine::Engine& engine, const Part& part) {
        constexpr uint32_t slices=20, rings=14;
        constexpr float pi=3.14159265358979323846f;
        const glm::vec3 center(part.center[0],part.center[1],part.center[2]);
        const glm::vec3 radius(part.radius[0],part.radius[1],part.radius[2]);
        std::vector<Caldera::Core::Vertex> vertices;
        std::vector<uint32_t> indices;
        for (uint32_t i=0; i<=rings; ++i) {
            const float y=pi*static_cast<float>(i)/rings;
            for (uint32_t j=0; j<=slices; ++j) {
                const float x=2.f*pi*static_cast<float>(j)/slices;
                const glm::vec3 n(std::sin(y)*std::cos(x),std::cos(y),std::sin(y)*std::sin(x));
                vertices.push_back({center+n*radius,glm::vec3(1.f),glm::normalize(n/radius),
                                    {static_cast<float>(j)/slices,static_cast<float>(i)/rings}});
            }
        }
        // Caldera's preview uses clockwise front faces. The parametric
        // surface's outward triangle order is reversed for that convention.
        for (uint32_t i=0; i<rings; ++i) {
            for (uint32_t j=0; j<slices; ++j) {
                const uint32_t a=i*(slices+1)+j, b=a+slices+1;
                if(i != 0) indices.insert(indices.end(),{a,b,a+1});
                if(i+1 != rings) indices.insert(indices.end(),{a+1,b,b+1});
            }
        }
        const auto mesh=engine.addMesh(std::move(vertices),std::move(indices));
        if(mesh == INVALID_ID) throw std::runtime_error("Avatar preview mesh could not be created");
        return mesh;
    }
};
} // namespace Poker3D
