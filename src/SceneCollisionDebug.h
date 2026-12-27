#pragma once
#include "CasinoInteriorStairs.h"
#include "CasinoExteriorLayout.h"
#include <limits>
#include <vector>

namespace Poker3D::SceneCollisionDebug {
enum class Layer { Floor, Raised, Barrier };
struct Grid {
    unsigned w,h;
    float x,z,step;
};

// Trace boundaries and height changes in the runtime support grid, not in the
// rendered shell. Missing cells are distinct from valid ground at height zero.
template<class Fill,class Emit>
void contour(Grid g,Fill fill,Emit emit) {
    constexpr short missing=std::numeric_limits<short>::min();
    std::vector<short> previous(g.w,missing), row(g.w,missing);
    for(unsigned r=0;r<=g.h;++r) {
        std::fill(row.begin(),row.end(),missing);
        if(r<g.h) fill(r,row);
        const float z=g.z+float(r)*g.step;
        // Coalesce adjacent edges on the same horizontal boundary.
        for(unsigned c=0;c<g.w;) {
            const auto below=previous[c],above=row[c];
            if(below==above) {++c;continue;}
            unsigned end=c+1;
            while(end<g.w && previous[end]==below && row[end]==above) ++end;
            const float y=float(std::max(below,above))*.01f;
            emit(glm::vec3{g.x+float(c)*g.step,y,z},glm::vec3{g.x+float(end)*g.step,y,z},below,above);
            c=end;
        }
        if(r<g.h) for(unsigned c=0;c<=g.w;++c) {
            const short left=c?row[c-1]:missing,right=c<g.w?row[c]:missing;
            if(left==right) continue;
            const float y=float(std::max(left,right))*.01f,x=g.x+float(c)*g.step;
            emit(glm::vec3{x,y,z},glm::vec3{x,y,z+g.step},left,right);
        }
        previous.swap(row);
    }
}

template<class Emit>
void interior(Emit emit) {
    namespace Nav=EntrancePreview::CasinoNav;
    namespace S=CasinoInteriorStairs;
    const auto world=CasinoGameplayLayout::shellOrigin;
    const auto surface=[&](Layer layer,glm::vec3 a,glm::vec3 b) {emit(a+world,b+world,layer);};
    contour({Nav::width,Nav::height,Nav::x0,Nav::z0,Nav::step},
        [](unsigned r,auto& row) {
            for(unsigned i=Nav::rowStart[r];i<Nav::rowStart[r+1];++i)
                std::fill(row.begin()+Nav::runs[i].begin,row.begin()+Nav::runs[i].end,short(0));
        },[&](auto a,auto b,short,short){surface(Layer::Floor,a,b);});
    const auto raised=[&](const unsigned* rows,const S::StairRun* runs,bool ramp) {
        contour({S::width,S::height,S::minX,S::minZ,S::step},
            [&](unsigned r,auto& row) {
                for(unsigned i=rows[r];i<rows[r+1];++i)
                    std::fill(row.begin()+runs[i].first,row.begin()+runs[i].last,ramp?short(1):static_cast<short>(runs[i].centimetres));
            },[&](auto a,auto b,short,short){
                if(!ramp) {surface(Layer::Raised,a,b);return;}
                // Show the actual smooth perimeter, not the obsolete riser
                // contour lines. Split long grid edges to follow the curve.
                const auto d=b-a;
                const unsigned n=std::max(1u,static_cast<unsigned>(std::ceil(glm::length(glm::vec2(d.x,d.z))/S::step)));
                auto rampPoint=[&](glm::vec3 p) {
                    // Grid edges may lie on either side of the half-open mask;
                    // use the nearby authored stair cell to classify the ramp.
                    float raw=0.f;
                    for(float dx:{-.001f,.001f})for(float dz:{-.001f,.001f}) {
                        float h=S::surfaceAt(p.x+dx,p.z+dz,S::stairRows,S::stairRuns);
                        if(h>0.f)raw=h;
                    }
                    p.y=S::rampHeight(p.x,p.z,raw);return p;
                };
                for(unsigned i=0;i<n;++i)
                    surface(Layer::Raised,rampPoint(a+d*(float(i)/float(n))),rampPoint(a+d*(float(i+1)/float(n))));
            });
    };
    raised(S::deckRows,S::deckRuns,false);
    raised(S::stairRows,S::stairRuns,true);
    const auto rim=[&](glm::vec3 a,glm::vec3 b,float radius,float h) {
        const auto line=[&](auto p,auto q){surface(Layer::Barrier,p,q);};
        const glm::vec3 up{0,h,0};
        const glm::vec2 along{b.x-a.x,b.z-a.z};
        const float l=glm::length(along);
        const glm::vec2 d=l>1.e-5f ? along/l : glm::vec2(1,0);
        const glm::vec3 n{-d.y*radius,0,d.x*radius};
        for(float s:{-1.f,1.f}) {line(a+s*n,b+s*n);line(a+s*n+up,b+s*n+up);}
        for(unsigned end=0;end<2;++end) {
            const auto c=end?b:a;
            auto p=c+n;
            line(p,p+up);
            for(unsigned i=1;i<=8;++i) {
                const float theta=3.14159265f*float(i)/8.f;
                const auto q=c+n*std::cos(theta)+glm::vec3(d.x,0,d.y)*(std::sin(theta)*radius*(end?1.f:-1.f));
                line(p,q);line(p+up,q+up);
                p=q;
            }
            line(p,p+up);
        }
    };
    for(const auto& g:S::guards)
        rim({g.ax,g.ay+g.base,g.az},{g.bx,g.by+g.base,g.bz},g.half,g.height);
    for(const auto& b:S::upperWalls)
        rim({b.ax,5.44f,b.az},{b.bx,5.44f,b.bz},.20f,S::eyeHeight);
    const auto footprint=[&](glm::vec3 p,float x,float z) {
        const glm::vec3 a=p+glm::vec3{-x,0,-z}, b=p+glm::vec3{x,0,-z};
        const glm::vec3 c=p+glm::vec3{x,0,z}, d=p+glm::vec3{-x,0,z};
        surface(Layer::Barrier,a,b);surface(Layer::Barrier,b,c);
        surface(Layer::Barrier,c,d);surface(Layer::Barrier,d,a);
    };
    for(const auto& b:CasinoBars::bodies) footprint({b.center.x,0,b.center.z},b.half.x+.20f,b.half.z+.20f);
    for(const auto& t:CasinoGameplayLayout::newGamePreviews) {
        auto p=t.origin+t.bodyOffset-world;p.y=0;
        footprint(p,t.bodyHalf.x+.20f,t.bodyHalf.z+.20f);
    }
    for(auto p:CasinoGameplayLayout::rouletteOrigins) footprint(p-world,1.78f,.96f);
    for(const auto& p:ReservePlan::slots) if(p.use==ReservePlan::Use::PreviewProp)
        footprint(p.shellOrigin,p.halfXZ.x+.20f,p.halfXZ.y+.20f);
}

template<class Emit>
void exterior(Emit emit) {
    namespace E=EntrancePreview;
    constexpr auto missing=std::numeric_limits<short>::min();
    // The high-resolution plaza replaces the coarse atlas in its footprint.
    // Use the same runtime ground function on both sides to avoid a fake seam.
    const auto sample=[](glm::vec3 p) {
        const float y=E::exteriorGround(p);
        return std::isfinite(y)?static_cast<short>(std::lround(y*100.f)):missing;
    };
    const auto edge=[&](glm::vec3 a,glm::vec3 b,short lo,short hi) {
        if(lo==missing || hi==missing || std::abs(int(lo)-int(hi))>38) emit(a,b,Layer::Floor);
    };
    contour({E::atlasWidth,E::atlasHeight,E::atlasMinX,E::atlasMinZ,E::atlasStep},
        [&](unsigned r,auto& row) {
            const float z=E::atlasMinZ+(float(r)+.5f)*E::atlasStep;
            for(unsigned i=E::atlasRows[r];i<E::atlasRows[r+1];++i) {
                const auto& run=E::atlasRuns[i];
                if(!run.solid) std::fill(row.begin()+run.begin,row.begin()+run.end,run.heightCm);
            }
            if(z>=E::exteriorMinZ && z<E::exteriorMaxZ)
                for(unsigned i=0;i<row.size();++i) {
                    const float x=E::atlasMinX+(float(i)+.5f)*E::atlasStep;
                    if(x>=E::exteriorMinX && x<E::exteriorMaxX) row[i]=sample({x,0,z});
                }
        },[&](auto a,auto b,short lo,short hi) {
            const auto mid=(a+b)*.5f;
            if(mid.z<E::exteriorMinZ || mid.z>E::exteriorMaxZ ||
               std::max(a.x,b.x)<E::exteriorMinX || std::min(a.x,b.x)>E::exteriorMaxX) {
                edge(a,b,lo,hi);return;
            }
            // Clip a coalesced horizontal contour instead of hiding its urban ends.
            if(a.z!=b.z) return;
            if(a.x<E::exteriorMinX) {auto end=b;end.x=E::exteriorMinX;edge(a,end,lo,hi);}
            if(b.x>E::exteriorMaxX) {auto start=a;start.x=E::exteriorMaxX;edge(start,b,lo,hi);}
        });
    // One surrounding cell keeps the plaza-to-atlas join inspectable.
    constexpr Grid plaza{92,98,E::exteriorMinX-E::exteriorCell,E::exteriorMinZ-E::exteriorCell,E::exteriorCell};
    contour(plaza,[&](unsigned r,auto& row) {
        for(unsigned i=0;i<plaza.w;++i) row[i]=sample({plaza.x+(float(i)+.5f)*plaza.step,0,
                                                       plaza.z+(float(r)+.5f)*plaza.step});
    },[&](auto a,auto b,short lo,short hi) {
        const auto mid=(a+b)*.5f;
        if(mid.x>=E::exteriorMinX-.001f && mid.x<=E::exteriorMaxX+.001f &&
           mid.z>=E::exteriorMinZ-.001f && mid.z<=E::exteriorMaxZ+.001f) edge(a,b,lo,hi);
    });
}
}
