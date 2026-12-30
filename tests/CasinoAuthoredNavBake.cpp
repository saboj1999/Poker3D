#include <Caldera/Physics/Navigation.h>
#include "CasinoInteriorStairs.h"
#include "WalkController.h"
#include <chrono>
#include <iostream>
#include <cassert>
#include <string_view>
using namespace Caldera::Physics::Navigation;
namespace P=Poker3D;
namespace S=P::CasinoInteriorStairs;
using V=glm::vec3;
constexpr V offset=P::CasinoGameplayLayout::shellOrigin;
constexpr V eyeOffset{0,S::eyeHeight,0};
constexpr float cell=.16f;
constexpr unsigned nx=625,nz=400;
// A pre-build source-content fingerprint is supplied by the bake driver.
bool validStep(V start,V finish,V& result){
    P::WalkController w{start+eyeOffset,49,45};
    w.roomSupport=S::support;
    w.grandStations=true;w.serviceFixtures=true;
    w.crapsPreview=w.pinballPreview=w.pinballOnline=w.bubblePreview=true;
#ifdef POKER3D_CASINO_ARCADE
    w.arcadePreview=true;
#endif
    w.secondTable=P::CasinoGameplayLayout::pokerOrigins[1];
    if(!w.supportedStep(finish+eyeOffset))return false;
    result=w.eye-eyeOffset;
    return true;
}
bool same(V a,V b){return glm::length(a-b)<.025f;}
bool segment(V a,V b){
    V prev=a;
    if(std::abs(a.y-b.y)>.25f)return false;
    for(unsigned i=1;i<=4;++i){
        V next=a+(b-a)*(float(i)/4.f),got;
        if(!validStep(prev,next,got)||std::abs(got.y-next.y)>.12f)return false;
        prev=got;
    }
    return same(prev,b);
}
int main(int argc,char** argv){
    if(argc!=3)return 2; auto fingerprint=std::stoull(argv[2],nullptr,16);
    Poker3D::Slots::Cabinet::enabled=true;
    auto t0=std::chrono::steady_clock::now();
    std::vector<V> points;
    std::vector<std::vector<std::uint32_t>> columns(nx*nz);
    for(unsigned z=0;z<nz;++z)for(unsigned x=0;x<nx;++x){
        float sx=S::minX+(x+.5f)*cell,sz=S::minZ+(z+.5f)*cell;
        float raw=S::surfaceAt(sx,sz,S::stairRows,S::stairRuns);
        float deck=S::surfaceAt(sx,sz,S::deckRows,S::deckRuns);
        float stair=S::rampHeight(sx,sz,raw);
        for(float y:{0.f,stair,deck}){
            V p=offset+V{sx,y,sz},got;
            if(!validStep(p,p,got)||!same(p,got))continue;
            auto& column=columns[z*nx+x];
            if(std::any_of(column.begin(),column.end(),[&](auto i){return same(points[i],got);}))continue;
            column.push_back(std::uint32_t(points.size()));points.push_back(got);
        }
    }
    std::vector<std::pair<std::uint32_t,std::uint32_t>> links;
    auto connect=[&](unsigned u,unsigned v){for(auto a:columns[u])for(auto b:columns[v])
        if(segment(points[a],points[b])&&segment(points[b],points[a]))links.emplace_back(a,b);};
    for(unsigned z=0;z<nz;++z)for(unsigned x=0;x<nx;++x){
        if(x+1<nx)connect(z*nx+x,z*nx+x+1);
        if(z+1<nz)connect(z*nx+x,(z+1)*nx+x);
    }
    auto mesh=NavMesh::fromSampledGraph(points,links,fingerprint);
    auto t1=std::chrono::steady_clock::now();
    auto file=std::filesystem::path(argv[1]);if(!mesh.save(file))return 3;
    auto loaded=NavMesh::load(file,fingerprint);if(!loaded||NavMesh::load(file,fingerprint+1))return 4;
    std::vector<std::uint32_t> parent(points.size());
    for(std::uint32_t i=0;i<parent.size();++i)parent[i]=i;
    auto component=[&](std::uint32_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
    for(auto [a,b]:links)parent[component(a)]=component(b);
    std::vector<unsigned> sizes(points.size());
    for(std::uint32_t i=0;i<points.size();++i)++sizes[component(i)];
    const auto largest=std::uint32_t(std::max_element(sizes.begin(),sizes.end())-sizes.begin());
    unsigned components=0;std::optional<std::uint32_t> island;
    for(std::uint32_t i=0;i<sizes.size();++i)if(sizes[i]){++components;if(i!=largest&&!island)island=i;}
        auto corrupt=file;corrupt+=".corrupt";
    std::filesystem::copy_file(file,corrupt,std::filesystem::copy_options::overwrite_existing);
    {std::fstream f(corrupt,std::ios::in|std::ios::out|std::ios::binary);
        f.seekg(150);char v=0;f.read(&v,1);v^=1;f.seekp(150);f.write(&v,1);}
    if(NavMesh::load(corrupt,fingerprint))return 7;
    std::cout<<"components="<<components<<" largest="<<sizes[largest]<<std::endl;
    if(island){
        if(loaded->findPath(points[largest],points[*island],.001f))return 6;
        std::cout<<"actual disconnected island PASS, nodes="<<sizes[*island]<<std::endl;
    }
    std::cout<<"nodes="<<points.size()<<" edges="<<links.size()<<" bakeMs="<<std::chrono::duration_cast<std::chrono::milliseconds>(t1-t0).count()<<" bytes="<<std::filesystem::file_size(file)<<std::endl;
    struct Route{char const* name;V a,b;};
    const std::array<Route,6> routes{{
        {"lobby to west poker",{0,0,15.3f},{-37.5f,0,-19}},
        {"west poker to east roulette",{-37.5f,0,-19},{36.6f,0,-19}},
        {"west poker to baccarat",{-37.5f,0,-19},{-36,0,3}},
        {"lobby to upper east",{0,0,15.3f},{36,5.44f,-19}},
        {"upper west to east",{-36,5.44f,-19},{36,5.44f,-19}},
        {"west baccarat to upper west",{-36,0,3},{-36,5.44f,-19}}
    }};
    unsigned failed=0;
    for(auto r:routes){
        auto start=offset+r.a,goal=offset+r.b;auto path=loaded->findPath(start,goal,.65f);
        bool safe=bool(path);
        if(path)for(unsigned i=1;i<path->size();++i)if(!segment((*path)[i-1],(*path)[i]))safe=false;
        std::cout<<r.name<<": "<<(safe?"PASS":"FAIL")<<" points="<<(path?path->size():0)
            <<" snapStart="<<bool(loaded->nearestPoint(start,.65f))<<" snapGoal="<<bool(loaded->nearestPoint(goal,.65f))<<std::endl;
        failed+=!safe;
    }
    // Air inside central upper void and outside the authored bounds must not snap.
    if(loaded->nearestPoint(offset+V{0,5.44f,-12},.35f)||
       loaded->nearestPoint(offset+V{60,0,0},.35f))++failed;
    return failed?5:0;
}
