#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "SlotCabinetScreenMesh.inl"
namespace Poker3D::Slots::Cabinet::Screen {
// Source mesh metadata is glTF CCW; Caldera's procedural addMesh path uses
// clockwise facing triangles (same convention as TableProps::Batch::tri).
// Convert only index order; leave exact UV, authored normals and positions.
inline double signedFacing(const V& a,const V& b,const V& c) {
    const double ux=double(b.x)-a.x,uy=double(b.y)-a.y,uz=double(b.z)-a.z;
    const double vx=double(c.x)-a.x,vy=double(c.y)-a.y,vz=double(c.z)-a.z;
    return (uy*vz-uz*vy)*(double(a.nx)+b.nx+c.nx)+
           (uz*vx-ux*vz)*(double(a.ny)+b.ny+c.ny)+
           (ux*vy-uy*vx)*(double(a.nz)+b.nz+c.nz);
}
inline std::vector<std::uint32_t> clockwiseIndices(Mesh m) {
    if(!m.v||!m.i||!m.nv||!m.ni||m.ni%3)throw std::runtime_error("Invalid slot screen source mesh");
    std::vector<std::uint32_t> out;out.reserve(m.ni);
    for(std::size_t n=0;n<m.ni;n+=3){
        const auto a=m.i[n],b=m.i[n+1],c=m.i[n+2];
        if(a>=m.nv||b>=m.nv||c>=m.nv)throw std::runtime_error("Invalid slot screen source index");
        const auto face=signedFacing(m.v[a],m.v[b],m.v[c]);
        if(!(face>1e-12||face<-1e-12))throw std::runtime_error("Invalid slot screen source triangle");
        out.push_back(a);out.push_back(face>0?c:b);out.push_back(face>0?b:c);
    }
    return out;
}
}
