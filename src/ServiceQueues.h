#pragma once
#include "InteractionBounds.h"
#include <glm/glm.hpp>
#include <array>
#include <algorithm>
#include <cmath>
#include <optional>

namespace Poker3D::ServiceQueues {
// Source-verified exact owner-approved placements. A = forward from service
// facade; B = tangent along the facade. Only this frame owns the layout.
struct Frame {
    glm::vec3 origin,normal,tangent;
    float yaw;
    constexpr glm::vec3 at(float a,float y,float b) const {
        return origin+normal*a+tangent*b+glm::vec3(0,y,0);
    }
    constexpr glm::vec3 local(glm::vec3 p) const {
        p-=origin;
        return {p.x*tangent.x+p.z*tangent.z,p.y,p.x*normal.x+p.z*normal.z};
    }
    constexpr glm::vec3 localVector(glm::vec3 p) const {
        return {p.x*tangent.x+p.z*tangent.z,p.y,p.x*normal.x+p.z*normal.z};
    }
};
inline constexpr float nx=.8741572761f,nz=.4856429312f;
inline constexpr Frame main{{21.2241f,0,1.5372f},{-nx,0,-nz},{-nz,0,nx},-2.077894831f};
inline constexpr Frame prize{{-14.2730326f,0,2.1198959f},{nx,0,-nz},{nz,0,nx},2.077894831f};
inline constexpr Frame reserve{{-43.28f,5.44f,-14.f},{1,0,0},{0,0,1},1.570796327f};
inline constexpr float mainFront=1.24f,mainRear=-2.24f,mainHalfWidth=2.72f;
inline constexpr float prizeFront=.984f,prizeRear=-1.f,prizeHalfWidth=2.823f;
inline constexpr float reserveFront=1.105f;
// Original logical IDs 0/1 are retained for windows 2/4; append 1/3/5.
// Exact V006 front enamel plaque centres (local X), measured from the
// baseline cage GLB required by ServiceQueuesV001Runtime.json.
inline constexpr std::array<float,5> cashTellers{-1.048f,1.048f,-2.096f,0.f,2.096f};
inline constexpr std::array<unsigned,5> cashWindowNumbers{2,4,1,3,5};
inline constexpr std::array<float,2> prizeTellers{-1.575f,1.575f};
inline constexpr float playerRadius=.20f,ropeEnvelope=.20f,postRadius=.165f;
// The game has no authenticated staff role; a closed leaf is not an
// interactable public door. The authored rear passage remains 1 m wide,
// protected until a real staff authorization and hinge/sweep are implemented.
inline constexpr bool publicStaffDoorCanOpen=false;
inline constexpr char postModel[]="assets/models/service-queue/wh-gold-stanchion-caldera.glb";
inline constexpr char ropeModel[]="assets/models/service-queue/wh-burgundy-rope-span-caldera.glb";
inline constexpr char mainRug[]="assets/models/service-queue/wh-queue-rug-main-caldera.glb";
inline constexpr char prizeRug[]="assets/models/service-queue/wh-queue-rug-prize-caldera.glb";
inline constexpr char reserveRug[]="assets/models/service-queue/wh-queue-rug-reserve-caldera.glb";
inline constexpr char mainReturn[]="assets/models/service-queue/wh-main-cashier-fitted-return-caldera.glb";
inline constexpr char prizeModel[]="assets/models/regular-prize-exchange/WH-Regular-Prize-Exchange-v004-combined-caldera.glb";
// Integer millimetres keep corner-post identity exact at alternating turns.
// These are authored spans, not a support grid.
struct Rail {int a,b,x,z;};
struct Post {int a,b;constexpr bool operator==(const Post&) const=default;};
struct Layout {
    Frame frame;
    std::array<Rail,14> rails{};
    std::array<Post,16> posts{};
    unsigned railCount{},postCount{};
    float rugA{},rugB{};
    const char* rug{};
    unsigned rugCount{1};
    std::array<float,2> rugCenters{};
    constexpr glm::vec3 rugPosition(unsigned i) const {return frame.at(rugA,0,rugB+rugCenters[i]);}
    constexpr void addPost(Post p) {
        for(unsigned i=0;i<postCount;++i) if(posts[i]==p)return;
        posts[postCount++]=p;
    }
    constexpr void add(Rail r){rails[railCount++]=r;addPost({r.a,r.b});addPost({r.x,r.z});}
    constexpr void row(int a,int lo,int hi,int shift) {
        for(int b=lo;b<hi;b+=1400)add({a,b+shift,a,b+1400+shift});
    }
    static constexpr float metres(int mm){return float(mm)*.001f;}
    constexpr glm::vec3 toWorld(Post p) const{return frame.at(metres(p.a),0,metres(p.b));}
    constexpr glm::vec3 midpoint(Rail r)const{return frame.at(metres(r.a+r.x)*.5f,0,metres(r.b+r.z)*.5f);}
    float ropeYaw(Rail r)const{const auto v=toWorld({r.x,r.z})-toWorld({r.a,r.b});return std::atan2(-v.z,v.x);}
};
constexpr Layout snake(Frame f,int start,int half,int shift,const char* rug) {
    Layout l{};l.frame=f;l.rugA=Layout::metres(start+2100);l.rugB=Layout::metres(shift);l.rug=rug;
    l.row(start,-half+1400,half,shift);l.row(start+1400,-half,half-1400,shift);
    l.row(start+2800,-half+1400,half,shift);l.row(start+4200,-half,half,shift);
    for(int k=0;k<3;++k)l.add({start+1400*k,-half+shift,start+1400*(k+1),-half+shift});
    for(int k=0;k<2;++k)l.add({start+1400*k,half+shift,start+1400*(k+1),half+shift});
    return l;
}
// Separate lanes centered on the two existing teller windows (±0.80 m).
// The shared divider and outer rails stop before the unobstructed apron.
// 1.60 m post center spacing / 1.20 m between rope envelopes;
// 1.845 m face-to-first-post, 1.245 m usable controller apron.
constexpr Layout direct() {
    Layout l{};l.frame=reserve;l.rugA=4.35f;l.rugB=0;l.rug=reserveRug;l.rugCount=2;l.rugCenters={-.80f,.80f};
    for(int b:{-1600,0,1600})for(int k=0;k<2;++k)l.add({2950+1400*k,b,2950+1400*(k+1),b});
    return l;
}
inline constexpr std::array<Layout,3> queues{
    snake(main,2400,2100,1600,mainRug),
    snake(prize,2000,1400,500,prizeRug),
    direct()
};
static_assert(queues[0].postCount==16 && queues[0].railCount==14);
static_assert(queues[1].postCount==12 && queues[1].railCount==10);
static_assert(queues[2].postCount==9 && queues[2].railCount==6 && queues[2].rugCount==2);
struct Security {Frame frame;glm::vec3 localMin,localMax;};
// Literal Recovery clipboard attached shelf, exact measured model AABB in the
// main cashier frame (x=tangent, z=facade-forward). The shared local/host
// collision path adds only this narrow projection, not a new room grid.
inline constexpr Security recoveryClipboardShelf{main,{-2.800f,.9285f,-.05f},{-2.690f,1.7585f,.45f}};
inline constexpr std::array<Security,6> secured{{
    {main,{-mainHalfWidth,0,mainRear},{mainHalfWidth,2.51f,mainFront}},
    {main,{-2.855f,0,mainRear},{-mainHalfWidth,2.51f,-1.24f}},
    {main,{mainHalfWidth,0,mainRear},{2.786f,2.51f,-1.24f}},
    {prize,{-prizeHalfWidth,0,prizeRear},{prizeHalfWidth,2.52f,prizeFront}},
    {reserve,{-1.615f,0,-1.080f},{1.600f,2.630f,reserveFront}},
    recoveryClipboardShelf
}};
inline bool floorMatches(float floor,const Frame& f){return std::abs(floor-f.origin.y)<.08f;}
inline glm::vec2 xz(glm::vec3 p){return {p.x,p.z};}
inline float dot2(glm::vec2 a,glm::vec2 b){return glm::dot(a,b);}
inline float cross(glm::vec2 a,glm::vec2 b){return a.x*b.y-a.y*b.x;}
inline float pointSegment2(glm::vec2 p,glm::vec2 a,glm::vec2 b) {
    const auto d=b-a;const float n=dot2(d,d);
    const auto v=p-a-d*(n>1.e-10f?std::clamp(dot2(p-a,d)/n,0.f,1.f):0.f);
    return dot2(v,v);
}
inline float segmentDistance2(glm::vec2 a,glm::vec2 b,glm::vec2 c,glm::vec2 d) {
    const auto u=b-a,v=d-c;const float den=cross(u,v);
    if(std::abs(den)>1.e-8f) {
        const float x=cross(c-a,v)/den,y=cross(c-a,u)/den;
        if(x>=0&&x<=1&&y>=0&&y<=1)return 0.f;
    }
    return std::min({pointSegment2(a,c,d),pointSegment2(b,c,d),
                     pointSegment2(c,a,b),pointSegment2(d,a,b)});
}
inline bool segmentRect(glm::vec2 a,glm::vec2 b,glm::vec2 lo,glm::vec2 hi) {
    float near=0,far=1;const auto d=b-a;
    for(unsigned i=0;i<2;++i){
        if(std::abs(d[i])<1.e-8f){if(a[i]<lo[i]||a[i]>hi[i])return false;continue;}
        float x=(lo[i]-a[i])/d[i],y=(hi[i]-a[i])/d[i];if(x>y)std::swap(x,y);
        near=std::max(near,x);far=std::min(far,y);if(near>far)return false;
    }
    return true;
}
inline bool blocksSecure(const Security& s,glm::vec3 from,glm::vec3 to,float radius) {
    return segmentRect(xz(s.frame.local(from)),xz(s.frame.local(to)),xz(s.localMin)-glm::vec2(radius),xz(s.localMax)+glm::vec2(radius));
}
inline bool blocksQueue(const Layout& q,glm::vec3 from,glm::vec3 to,float radius) {
    const auto a=xz(q.frame.local(from)),b=xz(q.frame.local(to));
    const float r=radius+ropeEnvelope;
    for(unsigned i=0;i<q.railCount;++i) {
        const auto p=q.rails[i];
        if(segmentDistance2(a,b,{Layout::metres(p.b),Layout::metres(p.a)},
            {Layout::metres(p.z),Layout::metres(p.x)})<r*r) return true;
    }
    return false;
}
inline bool blocksAtFloor(glm::vec3 from,glm::vec3 to,float floor,float radius=playerRadius) {
    for(const auto& s:secured)if(floorMatches(floor,s.frame)&&blocksSecure(s,from,to,radius))return true;
    for(const auto& q:queues)if(floorMatches(floor,q.frame)&&blocksQueue(q,from,to,radius))return true;
    return false;
}
inline bool blocksAtFloor(glm::vec3 at,float floor,float radius=playerRadius){return blocksAtFloor(at,at,floor,radius);}
inline bool blocksCamera(glm::vec3 p,float radius) {
    for(const auto& s:secured) {
        const auto l=s.frame.local(p);
        if(l.y>=s.localMin.y-radius&&l.y<=s.localMax.y+radius&&blocksSecure(s,p,p,radius))return true;
    }
    for(const auto& q:queues) {
        const float y=p.y-q.frame.origin.y;
        if(y>=-radius&&y<=1.056f+radius&&blocksQueue(q,p,p,radius))return true;
    }
    return false;
}
// Security reach occlusion is three-dimensional; decorative ropes do not
// create a magic reach barrier. All service item pickups share this gate.
inline bool blocksReach(glm::vec3 from,glm::vec3 to) {
    if(glm::dot(to-from,to-from)<1.e-8f)return false;
    for(const auto& s:secured)if(rayBox(s.frame.local(from),s.frame.localVector(to-from),
        (s.localMin+s.localMax)*.5f,(s.localMax-s.localMin)*.5f,1.f))return true;
    return false;
}
inline bool guestZone(const Frame& f,const Layout& q,glm::vec3 eye,float front,float teller,float side,float extra=0.f) {
    const auto l=f.local(eye);
    if(std::abs(l.y-1.464f)>.6f||l.z<=front+.18f||l.z>=front+1.40f+extra||std::abs(l.x-teller)>=side)return false;
    // Do not open or transact through a rope or from another lane; target is
    // just outside the authored front window, not inside the protected cage.
    return !blocksQueue(q,eye,f.at(front+.18f,l.y,teller),playerRadius);
}
inline std::optional<float> aimedWindow(const Frame& f,glm::vec3 eye,glm::vec3 forward,float front,float teller,float side,float range) {
    return rayBox(f.local(eye),f.localVector(forward),{teller,1.27f,front},{side,.36f,.16f},range);
}
}
