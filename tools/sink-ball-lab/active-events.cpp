#include "SinkBallPhysics.h"
#include <iostream>
#include <fstream>
using namespace SinkBallLab;
int main(int argc,char**argv){std::ofstream tab(std::string(argv[1])+"-balls.csv"),tr(std::string(argv[1])+"-trace.csv");std::ofstream events(std::string(argv[1])+"-events.csv");events<<"profile,seed,ball,t,x,s,vx,vs,press_left,press_right,event,score,sincePost\n";int offset=std::stoi(argv[2]),games=std::stoi(argv[3]);
 tab<<"profile,seed,ball,seconds,outcome,score_delta,score,presses,flips,rack_combos,cups,ejects,outside_crossings,body,shoulder_hits\n";
 tr<<"profile,seed,ball,t,x,s,vx,vs,left_angle,right_angle,score,state,h\n";
 for(int policy=0;policy<3;policy++)for(int g=offset;g<offset+games;g++){SinkBallV003::Session session;assert(session.Begin(5,1000));
 for(int i=0;i<3;i++){unsigned body=1000+i;if(i>0)assert(session.SupplyNewBody(body));int seed=(g+1)*9187+i*1739+policy*383;std::mt19937 rng((g+1)*9187+i*1739+policy*3);std::uniform_real_distribution<double> u(-1,1);double charge=std::clamp(.72+.20*u(rng)+(policy-1)*.05,.0,1.);
 unsigned initial=session.score;Physics a(session,body);a.ready(seed);assert(a.launch(seed,charge));
 std::array<int,2> hold{},delay{},rearm{};bool prevApproach[2]={};std::mt19937 handRng(seed^0x4ead2da4);std::uniform_real_distribution<double> h(-1,1);const double react[3]={.165,.115,.080},error[3]={.064,.038,.020},miss[3]={.22,.12,.05},keyhold[3]={.14,.17,.20};int nextSample=0;Vec perceived{};
 double lastPost=-100;for(int k=0;k<480*90;k++){std::array<bool,2> press{};if(k>=nextSample){nextSample=k+(policy==0?16:policy==1?12:8);perceived={a.p.x+h(handRng)*.008,a.p.s+h(handRng)*.008};if(session.state==SinkBallV003::State::Rolling){for(int j=0;j<2;j++){bool close=perceived.s>.20&&perceived.s<.47&&a.v.s<-.075&&(j==0?perceived.x<.035:perceived.x>-.035);double arrival=(perceived.s-.205)/std::max(.12,-a.v.s);bool timed=close&&arrival<react[policy]+.14;if(timed&&!prevApproach[j]&&!hold[j]&&!delay[j]&&!rearm[j]){rearm[j]=120;if((h(handRng)+1)*.5>miss[policy]){double latency=std::max(.045,react[policy]+error[policy]*h(handRng));delay[j]=int(std::max(latency,arrival-.050)*480.);hold[j]=int((keyhold[policy]+.03*h(handRng))*480.);}}prevApproach[j]=timed;}}}
 for(int j=0;j<2;j++){if(rearm[j]>0)--rearm[j];if(delay[j]>0)--delay[j];else if(hold[j]>0){press[j]=true;--hold[j];}}
 int oldpost=a.railHits["passive_shoulder"],oldflips=a.flip[0]+a.flip[1];a.step(press);if(a.railHits["passive_shoulder"]>oldpost){lastPost=a.t;events<<policy<<','<<g<<','<<i+1<<','<<a.t<<','<<a.p.x<<','<<a.p.s<<','<<a.v.x<<','<<a.v.s<<','<<press[0]<<','<<press[1]<<",post,"<<session.score<<",0\n";}if(a.flip[0]+a.flip[1]>oldflips){events<<policy<<','<<g<<','<<i+1<<','<<a.t<<','<<a.p.x<<','<<a.p.s<<','<<a.v.x<<','<<a.v.s<<','<<press[0]<<','<<press[1]<<",flipper,"<<session.score<<','<<a.t-lastPost<<"\n";}if(session.state==SinkBallV003::State::RetryReady){assert(a.launch(seed,.78));}if(!a.reason.empty())break;
 }
 if(a.reason.empty())a.reason="90s-cap";tab<<policy<<','<<g<<','<<i+1<<','<<a.t<<','<<a.reason<<','<<session.score-initial<<','<<session.score<<','<<a.pressCount<<','<<a.flip[0]+a.flip[1]<<','<<a.rackCombos<<','<<a.cupHits[0]+a.cupHits[1]<<','<<a.ejects[0]+a.ejects[1]<<','<<a.outsideCrossings<<','<<body<<','<<a.railHits["passive_shoulder"]<<'\n';
 if(g==offset)for(auto q:a.samples){tr<<policy<<','<<g<<','<<i+1;for(double d:q)tr<<','<<d;tr<<'\n';}
 if(a.reason!="center-drain"&&a.reason!="outside-bypass-drain")break;
 }}
}
