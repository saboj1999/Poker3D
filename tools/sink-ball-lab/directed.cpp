#include "SinkBallPhysics.h"
#include <iostream>
using namespace SinkBallLab;
struct Outcome{int post=0,flips=0;double peak=0;std::string reason;};
Outcome run(double x,double vx,double vs,int delay,std::ostream* tr=nullptr){
 SinkBallV003::Session session;assert(session.Begin(5,1000));Physics a(session,1000);a.ready(97);assert(a.launch(97,.72));a.p={x,.30};a.v={vx,vs};Outcome o;int postStep=-1;bool seen=false;
 for(int i=0;i<480*4;i++){
  bool fire=delay>=0&&seen&&i>=postStep+delay&&i<postStep+delay+48;
  a.step({fire,false});
  if(!seen&&a.railHits["passive_shoulder"]>0){seen=true;postStep=i;}
  if(seen){o.peak=std::max(o.peak,a.p.s);}
  if(tr&&i%4==0)*tr<<i*fixedStep<<","<<a.p.x<<","<<a.p.s<<","<<fire<<","<<a.railHits["passive_shoulder"]<<","<<a.flip[0]<<","<<session.score<<"\n";
  if(!a.reason.empty())break;
 }
 o.post=a.railHits["passive_shoulder"];o.flips=a.flip[0];o.reason=a.reason;return o;
}
int main(){
 int good=0,total=0;double best=0;
 for(double x=-.205;x<-.155;x+=.004)for(double vx=-.09;vx<=.09;vx+=.03)for(double vs=-.7;vs<-.34;vs+=.09){++total;auto passive=run(x,vx,vs,-1);for(int delay=12;delay<110;delay+=12){auto hit=run(x,vx,vs,delay);if(passive.post&&hit.post&&hit.flips>0&&hit.peak>passive.peak+.10){++good;if(hit.peak-passive.peak>best){best=hit.peak-passive.peak;std::ofstream a("qa/directed-passive.csv"),b("qa/directed-pressed.csv");a<<"time,x,s,press,posts,flips,score\n";b<<"time,x,s,press,posts,flips,score\n";run(x,vx,vs,-1,&a);run(x,vx,vs,delay,&b);std::cout<<x<<" "<<vx<<" "<<vs<<" peak "<<passive.peak<<" -> "<<hit.peak<<" physical flips "<<hit.flips<<" delay "<<delay<<"\n";}}}}
 std::cout<<"directed same-state paired tips "<<good<<"/"<<total*9<<" tested timing windows (post then timed manual contact returns upward >.1m)\n";
}
