#include "../src/CarryPose.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace Poker3D::CarryPose;
static glm::mat4 matrix(const Transform& t) {
    return glm::translate(glm::mat4(1.f),t.position)*glm::mat4_cast(t.rotation);
}
static void checkArm(const Arm& arm) {
    assert(glm::distance(point(arm[0],elbow),point(arm[1],elbow))<.0001f);
    assert(glm::distance(point(arm[1],wrist),point(arm[2],wrist))<.0001f);
    assert(std::abs(glm::distance(point(arm[0],shoulder),point(arm[1],elbow))-.265f)<.0001f);
    assert(std::abs(glm::distance(point(arm[1],elbow),point(arm[2],wrist))-.260f)<.0001f);
    assert(glm::distance(glm::vec3(gripSocket(matrix(arm[2]))[3]),point(arm[2],grip))<.0001f);
}
int main() {
    float stance=0.f, maxStep=0.f;
    glm::vec3 previous=point(target({},0.f,0.f)[2],grip);
    for(unsigned i=1;i<=90;++i) {
        stance=settleStance(stance,i<=45,1.f/60.f);
        if(i==14) assert(stance>0.f && stance<1.f);
        if(i==45) assert(stance==1.f);
        if(i==90) assert(stance==0.f);
        const auto pose=target({},float(i)/60.f,stance);
        checkArm(pose);
        const auto now=point(pose[2],grip);
        maxStep=std::max(maxStep,glm::distance(now,previous));
        previous=now;
    }
    assert(maxStep<.04f);
    bool measured=true;
    for(bool seated:{false,true}) {
        const auto& authoredTorso=Poker3D::StickRig::Clips[seated?3:0].frames[0][2];
        const auto torso=sample(authoredTorso,authoredTorso,0.f);
        float minLift=1.f,minReach=1.f;
        for(unsigned i=0;i<48;++i) {
            const float t=float(i)/30.f;
            const auto old=torso.position+torso.rotation*point(authored(t,seated)[2],grip);
            const auto posed=target(torso,t,seated?1.f:0.f);
            const auto now=point(posed[2],grip);
            checkArm(posed);
            minLift=std::min(minLift,now.y-old.y);
            minReach=std::min(minReach,now.z-old.z);
        }
        std::cout<<(seated?"seated":"standing")<<" minimum palm lift "<<minLift
                 <<" m, minimum forward gain "<<minReach<<" m"<<std::endl;
        measured &= minLift>(seated?.055f:.02f) && minReach>(seated?.035f:.02f);
    }
    assert(measured);
    const Transform crouched{{0,-.28f,.06f},glm::angleAxis(-.26f,glm::vec3(1,0,0))};
    auto normal=target({},.42f,.4f), lowered=target(crouched,.42f,.4f);
    checkArm(lowered);
    const auto normalPalm=point(normal[2],grip);
    assert(glm::distance(point(lowered[2],grip),crouched.position+crouched.rotation*normalPalm)<.0001f);
    static_assert(mirroredActionBone(dominantHand)==authoredShoulder+2);
    static_assert(mirroredActionBone(authoredShoulder)==dominantShoulder);
    const glm::vec3 worldUp{0,1,0};
    for(const auto heading:{0.f,1.5707963f,3.14159265f,-1.5707963f})
        for(bool seated:{false,true})
            for(unsigned frame=0;frame<48;++frame) {
                const auto world=glm::rotate(glm::mat4(1.f),heading,worldUp);
                const glm::vec3 right=glm::cross(glm::vec3(world*glm::vec4(0,0,1,0)),worldUp);
                const auto carry=target({},float(frame)/30.f,seated?1.f:0.f);
                const auto socket=world*gripSocket(matrix(carry[2]));
                assert(glm::dot(glm::vec3(socket[3]),right)>.055f);
                assert(glm::determinant(glm::mat3(socket))>.99f);
            }
    std::cout<<"PASS: right-sided socket for all headings, standing and seated; no reflected item geometry.\n";
    std::cout<<"PASS: linked arm and exact palm socket, stand/sit crossfade, grounded and crouched torso retarget, worst 60 Hz grip step "<<maxStep<<" m\n";
}
