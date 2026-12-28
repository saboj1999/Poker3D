#include "../src/CasinoInteriorStairs.h"
#include "../src/WalkController.h"
#include "../src/CasinoArrival.h"
#include "../src/HighRollerVisuals.h"
#include <cassert>
#include <deque>
#include <iostream>
#include <vector>
using namespace Poker3D;namespace S=CasinoInteriorStairs;namespace R=ReservePlan;using L=CasinoGameplayLayout;
constexpr float step=.10f,x0=-48.3f,z0=-16.f;constexpr int nx=231,nz=108;constexpr float Y=5.44f+S::eyeHeight;
const auto eye=[](float x,float z){return L::shellOrigin+glm::vec3(x,Y,z);};
const auto point=[](int i){return eye(x0+step*(i%nx),z0+step*(i/nx));};
const auto cell=[](float x,float z){auto ix=int(std::lround((x-x0)/step)),iz=int(std::lround((z-z0)/step));return ix<0||ix>=nx||iz<0||iz>=nz?-1:ix+nx*iz;};
Net::Pose pose(glm::vec3 p){Net::Pose r{};r.x=p.x;r.y=p.y-S::eyeHeight;r.z=p.z;r.active=true;r.motion=1;r.scene=Net::PoseScene::Interior;return r;}
int main(){
 assert(R::slots.size()==21&&std::string_view(R::slots[6].label)=="Reserve Bar"&&std::string_view(R::slots[20].label)=="Reserve Bar Service");
 for(unsigned i:{6u,20u})assert(R::slots[i].yaw==R::north&&R::slots[i].use==R::Use::PreviewProp);
 WalkController w{};w.grandStations=true;w.roomSupport=S::support;Slots::Cabinet::enabled=true;w.crapsPreview=true;w.pinballPreview=true;w.bubblePreview=true;
 auto valid=[&](glm::vec3 p){auto t=w;t.eye=p;return t.supportedStep(p)&&std::abs(t.eye.y-Y)<.02f;};
 unsigned steps=0,host=0;auto prev=eye(-38.5f,-10.85f);w.eye=prev;assert(valid(prev));for(unsigned k=0;k<=115;++k){auto now=eye(-38.5f+.10f*k,-10.85f);assert(w.supportedStep(now)&&std::abs(w.eye.y-Y)<.02f);++steps;if(k){assert(CasinoArrival::admitPose(1,pose(prev),pose(w.eye)));++host;}prev=w.eye;}
 // Flood actual upper floor support with BOTH new authored source guards; this is not a conditional proposal proxy.
 std::vector<int>d(nx*nz,-1);std::deque<int> q;const int seed=cell(-39.1f,-12.1f);assert(valid(point(seed)));q.push_back(seed);d[seed]=0;
 while(!q.empty()){int i=q.front();q.pop_front();for(int e:{-1,1,-nx,nx}){if((i%nx==0&&e==-1)||(i%nx==nx-1&&e==1))continue;int j=i+e;if(j<0||j>=nx*nz||d[j]>=0)continue;auto a=point(i),b=point(j);auto probe=w;probe.eye=a;if(!probe.supportedStep((a+b)*.5f)||!probe.supportedStep(b)||std::abs(probe.eye.y-Y)>.02f)continue;d[j]=d[i]+1;q.push_back(j);}}
 auto reaches=[&](float x,float z){int j=cell(x,z);return j>=0&&d[j]>=0;};assert(reaches(-27.3f,-10.8f));
 unsigned footprints=0;for(unsigned i:{6u,20u}){const auto& a=R::slots[i];const auto p=a.shellOrigin;assert(!valid(eye(p.x,p.z)));assert(!CasinoArrival::admitPose(1,pose(eye(-38.3f,-10.85f)),pose(eye(p.x,p.z))));assert(reaches(p.x,p.z-a.halfXZ.y-.35f));assert(reaches(p.x,p.z+a.halfXZ.y+.35f));
  for(float x=p.x-a.halfXZ.x;x<=p.x+a.halfXZ.x+.0001f;x+=.05f)for(float z=p.z-a.halfXZ.y;z<=p.z+a.halfXZ.y+.0001f;z+=.05f){assert(std::abs(S::surfaceAt(x,z,S::deckRows,S::deckRuns)-5.44f)<.001f);++footprints;}}
 // The four actual West return footprint triangles correspond to 0.30–0.32m physical extensions only. Existing intended central portal clear.
 for(float z:{-6.49f,-6.4f,-6.31f,-15.19f,-15.28f,-15.40f})for(float x:{-37.87f,-37.80f,-37.72f}){assert(CasinoUpperWallV032::blocks({x,0,z}));assert(!valid(eye(x,z)));}
 for(float z:{-11.45f,-10.85f,-10.15f})assert(valid(eye(-37.80f,z)));
 // Authoring rotates all original 8 independent presentation details with the main exact model.
 unsigned mounts=0;for(const auto& m:HighRollerVisuals::mounts){auto a=HighRollerVisuals::toShell(R::slots[6].shellOrigin,R::slots[6].yaw,m.barLocal);assert(std::abs(a.x-R::slots[6].shellOrigin.x)<=1.50f&&std::abs(a.z-R::slots[6].shellOrigin.z)<=.685f&&a.y>=5.44f);++mounts;}
 std::cout<<"Actual source "<<steps<<"/116 rear stair center route, "<<host<<"/115 host samples, both guest/staff pads connected, "<<footprints<<" physical deck footprint samples; 18 closed wall gap probes and central portal retained, "<<mounts<<" existing tap/accessory mounts rotate with bar. PASS\n";
}
