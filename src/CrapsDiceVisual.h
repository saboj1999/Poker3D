#pragma once
#include <array>
#include <cstdint>
namespace Poker3D::CrapsDiceVisual {
struct Pip{int x,z;};
struct Face {std::array<Pip,6> pips{};unsigned count{};};
constexpr Face face(unsigned value){
    switch(value){
    case 1:return {{{{0,0}}},1};
    case 2:return {{{{-1,-1},{1,1}}},2};
    case 3:return {{{{-1,-1},{0,0},{1,1}}},3};
    case 4:return {{{{-1,-1},{1,-1},{-1,1},{1,1}}},4};
    case 5:return {{{{-1,-1},{1,-1},{0,0},{-1,1},{1,1}}},5};
    case 6:return {{{{-1,-1},{1,-1},{-1,0},{1,0},{-1,1},{1,1}}},6};
    default:return {};
    }
}
// Logical axis order +X,-X,+Y,-Y,+Z,-Z. Explicit proper rotations
// of one standard die, opposite faces sum seven, requested top face +Y.
constexpr std::array<unsigned,6> faces(unsigned top){
    switch(top){
    case 1:return {2,5,1,6,3,4};
    case 2:return {6,1,2,5,3,4};
    case 3:return {2,5,3,4,6,1};
    case 4:return {2,5,4,3,1,6};
    case 5:return {1,6,5,2,3,4};
    case 6:return {5,2,6,1,3,4};
    default:return {};
    }
}
inline constexpr float half=.032f,pipGap=.015f,pipRadius=.005f,pipLift=.0005f;
}
