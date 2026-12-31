#pragma once
#include "SinkBallController.h"
#include <vector>
#include <algorithm>
#include <limits>
namespace SinkBallV003::Proof {
#include "DecodedCupMesh.h"
inline Vec3 cross(Vec3 a,Vec3 b){return {a.s*b.h-a.h*b.s,a.h*b.x-a.x*b.h,a.x*b.s-a.s*b.x};}
struct Tri {Vec3 a,b,c,lo,hi;int kind;};
inline Vec3 minv(Vec3 a,Vec3 b){return {std::min(a.x,b.x),std::min(a.s,b.s),std::min(a.h,b.h)};}
inline Vec3 maxv(Vec3 a,Vec3 b){return {std::max(a.x,b.x),std::max(a.s,b.s),std::max(a.h,b.h)};}
inline double aabb2(Vec3 p,Tri const&t){
 auto d=[](double p,double n,double x){return p<n?n-p:p>x?p-x:0.;};
 double a=d(p.x,t.lo.x,t.hi.x),b=d(p.s,t.lo.s,t.hi.s),c=d(p.h,t.lo.h,t.hi.h);return a*a+b*b+c*c;
}
inline Vec3 closestPoint(Vec3 p, Tri const&t){
 // Ericson closest point on triangle; all geometry coordinates decoded from V003.
 auto a=t.a,b=t.b,c=t.c,ab=b-a,ac=c-a,ap=p-a;double d1=dot(ab,ap),d2=dot(ac,ap);
 if(d1<=0&&d2<=0)return a;
 auto bp=p-b;double d3=dot(ab,bp),d4=dot(ac,bp);if(d3>=0&&d4<=d3)return b;
 double vc=d1*d4-d3*d2;if(vc<=0&&d1>=0&&d3<=0)return a+ab*(d1/(d1-d3));
 auto cp=p-c;double d5=dot(ab,cp),d6=dot(ac,cp);if(d6>=0&&d5<=d6)return c;
 double vb=d5*d2-d1*d6;if(vb<=0&&d2>=0&&d6<=0)return a+ac*(d2/(d2-d6));
 double va=d3*d6-d5*d4;if(va<=0&&d4-d3>=0&&d5-d6>=0)return b+(c-b)*((d4-d3)/((d4-d3)+(d5-d6)));
 double sm=va+vb+vc;if(std::abs(sm)<1e-26)return a;return a+ab*(vb/sm)+ac*(vc/sm);
}
inline std::vector<Tri> makeMesh(unsigned cup){
 std::vector<Tri> v;auto C=center(cup);
 for(auto const& r:cupMesh){
  Tri t{r.a,r.b,r.c,minv(minv(r.a,r.b),r.c),maxv(maxv(r.a,r.b),r.c),r.kind};

  if(norm(cross(t.b-t.a,t.c-t.a))>1e-13)v.push_back(t);
 }return v;
}
struct Nearest {double d=1e9;Vec3 q{};int kind{};};
inline Nearest nearest(Vec3 p,std::vector<Tri>const& mesh,double limit){
 Nearest out;out.d=limit;
 for(auto const&t:mesh){
  if(aabb2(p,t)>=out.d*out.d)continue;
  auto q=closestPoint(p,t);auto d=norm(p-q);if(d<out.d){out={d,q,t.kind};}
 }return out;
}
struct Ball {
 Pose pose;std::vector<Tri> mesh;double maxPenetration{},maxResidual{};std::array<bool,20> hits{};
 Ball(unsigned body,unsigned cup,Vec3 p,Vec3 v):pose{body,p,v,0,false},mesh(makeMesh(cup)){}
 void step(double dt){
  pose.v+=gravity()*dt;pose.p+=pose.v*dt;
  pose.actualContact=false;pose.supportKind=0;hits.fill(false);
  int bestSupport=0;double bestUp=-1;
  for(int iter=0;iter<7;iter++){
   auto n=nearest(pose.p,mesh,radius+1e-6);
   if(n.d>=radius+1e-6)break;
   auto dir=unit(pose.p-n.q);double overlap=radius-n.d;
   maxPenetration=std::max(maxPenetration,std::max(0.,overlap));
   if(overlap>0)pose.p+=dir*(overlap+1e-8);
   double approaching=dot(pose.v,dir);
   if(approaching<0){if(n.kind>=10&&n.kind<20)hits[n.kind]=true;double e=n.kind==0?.12:.04;pose.v+=dir*(-(1.+e)*approaching);}
   if(dir.h>.10){pose.actualContact=true;if(dir.h>bestUp){bestUp=dir.h;bestSupport=n.kind;}}
   if(overlap<=0)break;
  }
  maxResidual=std::max(maxResidual,std::max(0.,radius-nearest(pose.p,mesh,radius).d));
  if(pose.actualContact){
   pose.supportKind=bestSupport;
   // Dissipation only on measured supporting contact, not a centering spring or position snap.
   double drag=bestSupport>=1&&bestSupport<=4?9.:.24;
   pose.v=pose.v*std::exp(-drag*dt);
  }
 }
};
struct Candidate {bool clear{};Vec3 dv{};double t{};double minClear{};};
inline Candidate planArc(unsigned cup,Pose pose,std::vector<Tri>const&mesh){
 // Use actual settled center, actual velocity. An impulse is applied to current body only.
 // Enumerate conservative normal/tangent speeds and directions away from cup; validate all sampled sphere positions.
 Candidate best{};auto c=center(cup);auto d0=exitDirection(cup);auto g=gravity();
 for(double vn:{1.,1.10,1.20,1.30})for(double vt:{.34,.30,.40,.45})for(double angle:{0.,.15,-.15,.30,-.30,.50,-.50,.75,-.75}){
  Vec3 d{d0.x*std::cos(angle)-d0.s*std::sin(angle),d0.x*std::sin(angle)+d0.s*std::cos(angle),0};
  Vec3 v=d*vt+Vec3{0,0,vn};double disc=vn*vn-2*g.h*(pose.p.h-radius);if(disc<=0)continue;
  double end=(-vn-std::sqrt(disc))/g.h;if(!(end>0&&end<.5))continue;
  Vec3 ep=pose.p+v*end+g*(.5*end*end);Vec3 radial=ep-c;radial.h=0;
  if(norm(radial)<.031+radius+.002)continue;
  bool valid=true;double minClear=1.;
  for(int i=0;i<=320;i++){
   double t=end*i/320;Vec3 q=pose.p+v*t+g*(.5*t*t);
   auto n=nearest(q,mesh,radius+.008);double clearance=n.d-radius;
   minClear=std::min(minClear,clearance);
   // Existing exact bottom/board contacts acceptable; reject penetration beyond 0.05 mm.
   if(clearance<-.00005){valid=false;break;}
  }
  if(valid){return {true,v-pose.v,end,minClear};}
 }
 return best;
}
} // namespace
