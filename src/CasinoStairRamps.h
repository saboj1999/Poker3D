#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace Poker3D::CasinoInteriorStairs {
// Actual v031 stair limestone cross-sections (shell-local metres), from the
// installed grand-stair GLB's shared tread edges. The right branch mirrors X.
// Heights describe the invisible sloping controller support; visual treads,
// guard rails and the pre-existing grid footprint are not changed.
struct RampEdge { float ix,iz,ox,oz; };
inline constexpr std::array<RampEdge,19> grandBranchEdges{{
    {2.72500f,2.12000f,2.72500f,-.08000f},
    {3.17950f,2.11914f,3.26642f,-.07914f},
    {3.61741f,2.15454f,3.82277f,-.03585f},
    {4.06628f,2.20290f,4.36413f,.02316f},
    {4.49221f,2.27305f,4.92091f,.11523f},
    {4.90160f,2.36810f,5.48154f,.24591f},
    {5.28991f,2.48999f,6.04317f,.42297f},
    {5.65217f,2.64021f,6.60037f,.65504f},
    {5.98371f,2.81965f,7.14395f,.95046f},
    {6.28107f,3.02876f,7.66034f,1.31481f},
    {6.54277f,3.26812f,8.13282f,1.74767f},
    {6.76905f,3.53871f,8.54524f,2.24057f},
    {6.96087f,3.84141f,8.88695f,2.77829f},
    {7.11910f,4.17580f,9.15553f,3.34335f},
    {7.24451f,4.53954f,9.35565f,3.92061f},
    {7.33827f,4.92860f,9.49601f,4.49947f},
    {7.40398f,5.35258f,9.58436f,5.05941f},
    {7.45173f,5.76385f,9.64827f,5.64047f},
    {7.45000f,6.20000f,9.65000f,6.20000f}
}};
inline float edgeDistance(float x,float z,RampEdge e) {
    const float dx=e.ox-e.ix,dz=e.oz-e.iz;
    return (dx*(z-e.iz)-dz*(x-e.ix))/std::sqrt(dx*dx+dz*dz);
}
inline float branchRamp(float x,float z) {
    x=std::abs(x);
    float before=edgeDistance(x,z,grandBranchEdges.front());
    if(before<=0.f) return 2.38f;
    for(unsigned i=1;i<grandBranchEdges.size();++i) {
        const float after=edgeDistance(x,z,grandBranchEdges[i]);
        if(after<=0.f) {
            const float fraction=std::clamp(before/(before-after),0.f,1.f);
            return 2.38f+.17f*(float(i-1)+fraction);
        }
        before=after;
    }
    return 5.44f;
}
// Original treads serve only as the authored support mask and floor selector.
// Preserve exact plateaus: central landing 2.38m and west landing 2.72m.
// The switchback endpoints match the original straight-flight guard anchors.
inline float rampHeight(float x,float z,float raw) {
    if(raw<=0.f) return 0.f;
    if(x<-38.f) {
        if(z>-10.85f)
            return 2.72f*std::clamp((-40.28f-x)/3.8f,0.f,1.f);
        return 2.72f+2.72f*std::clamp((x+44.08f)/3.8f,0.f,1.f);
    }
    if(raw<2.379f || (raw<=2.381f && z>=2.32f))
        return 2.38f*std::clamp((6.8f-z)/4.48f,0.f,1.f);
    if(raw>2.381f || std::abs(x)>=2.725f)
        return branchRamp(x,z);
    return 2.38f;
}
}
