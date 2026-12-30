#include "BarPintInteraction.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace Poker3D::BarPint;
int main(int argc,char** argv){
    const auto m=liquidMesh();
    assert(m.vertices.size()==480&&m.indices.size()==576);
    unsigned checks=0;
    for(unsigned i=0;i<m.indices.size();i+=3){
        auto a=m.vertices.at(m.indices[i]),b=m.vertices.at(m.indices[i+1]),c=m.vertices.at(m.indices[i+2]);
        auto normal=glm::cross(b.position-a.position,c.position-a.position);
        assert(glm::length(normal)>1e-8f&&glm::dot(normal,a.normal)<0);
        for(unsigned p=0;p<=20;++p)for(unsigned q=0;q<=20-p;++q){
            auto point=a.position*(1.f-(p+q)/20.f)+b.position*(p/20.f)+c.position*(q/20.f);
            const float radius=glm::length(glm::vec2(point.x,point.z)),inner=.029f+(.0397f-.029f)*(point.y-.012f)/(.142f-.012f);
            assert(point.y>=.01299f&&point.y<=.12501f&&inner-radius>=.00069f);++checks;
        }
    }
    if(argc==2){std::ofstream out(argv[1]);for(auto v:m.vertices)out<<"v "<<v.position.x<<' '<<v.position.y<<' '<<v.position.z<<'\n';
        for(unsigned j=0;j<m.indices.size();j+=3)out<<"f "<<m.indices[j]+1<<' '<<m.indices[j+2]+1<<' '<<m.indices[j+1]+1<<'\n';}
    std::cout<<checks<<" actual mesh barycentric samples, 192 clockwise nondegenerate triangles, inside exact glass profile PASS\n";
}
