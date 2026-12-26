#include "ChessTableView.h"
#include <cassert>
#include <iostream>
#include <limits>

struct View { glm::vec3 position, forward, right, up; };
static std::pair<double,double> project(const View& eye,glm::vec3 p, float fov, int w,int h,float aspect) {
    const auto delta=p-eye.position;
    const float depth=glm::dot(delta,eye.forward);
    const float t=std::tan(glm::radians(fov)*.5f);
    const float x=glm::dot(delta,eye.right)/(depth*t*aspect);
    const float y=glm::dot(delta,eye.up)/(depth*t);
    return {(x+1.0)*.5*w,(1.0-y)*.5*h};
}
int main() {
    Poker3D::ChessTableView table;
    for(int i=0;i<64;++i) {
        assert(table.squareAt(table.squareCenter(i))==i);
        assert(table.squareAt(table.squareCenter(i)+glm::vec3(3,2,-9),{3,2,-9})==i);
    }
    for(int side : {-1,1}) {
        const float s=static_cast<float>(side);
        const auto forward=glm::normalize(glm::vec3(0,-1.f,-s*.17f));
        const glm::vec3 right{s,0,0};
        const View eye{{0,1.56f,s*.16f},forward,right,glm::cross(right,forward)};
        for(int i=0;i<64;++i) {
            const auto [x,y]=project(eye,table.squareCenter(i),45.f,977,734,2048.f/1440.f);
            assert(table.pickAt(eye,45.f,977,734,2048,1440,x,y)==i);
            const auto [xx,yy]=project(eye,table.squareCenter(i),45.f,1280,720,1280.f/720.f);
            assert(table.pickAt(eye,45.f,1280,720,xx,yy)==i);
        }
        assert(table.pickAt(eye,45.f,977,734,0,0)==-1);
        assert(table.pickAt(eye,45.f,977,734,977,400)==-1);
        assert(table.pickAt(eye,45.f,0,734,400,400)==-1);
        assert(table.pickAt(eye,std::numeric_limits<float>::quiet_NaN(),977,734,400,400)==-1);
    }
    assert(table.squareAt({.2f,.7844f,0})==-1);
    assert(table.squareAt({0,.7844f,-.2f})==-1);
    assert(table.squareAt({-.2f,.7844f,.2f})==0);
    std::cout<<"PASS: 64 legal board-square centers per side and viewport, HiDPI projection, bounds and invalid input\n";
}
