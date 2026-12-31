#include "GoldenReturnLab.h"
#include "GoldenReturnPrivateSolver.h"
#include "GoldenReturnPrivateAssets.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <filesystem>
using namespace Poker3D;
namespace L=GoldenReturnLab;
namespace H=ArcadeHighScores;
static std::uint64_t utc(){return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();}
static const char* phase(L::Phase p){switch(p){case L::Phase::Ready:return "ready";case L::Phase::Playing:return "playing";case L::Phase::Finished:return "finished";case L::Phase::Fault:return "fault";default:return "abandoned";}}
int main(int argc,char** argv){
 try{
  if(argc!=5||std::string_view(argv[1])!="--developer-lab"){std::cerr<<"Usage: GoldenReturnLab --developer-lab PRIVATE_ROOT ABSOLUTE_TEST_DATA_ROOT SEED\n";return 2;}
  const auto privateRoot=std::filesystem::path(argv[2]);const auto data=std::filesystem::path(argv[3]);
  if(!data.is_absolute()||!GoldenReturnPrivateAssets::verify(privateRoot)){std::cerr<<"Exact private provision unavailable or changed. Refusing lab.\n";return 3;}
  int seed=std::stoi(argv[4]);const std::string owner(64,'a');
  H::HostStore scores(data,H::Lane::Test); // private test board, never live/Steam balances
  L::Session<GoldenReturnPrivate::Solver> session(scores,owner,seed);
  std::cout<<std::fixed<<std::setprecision(9);
  const auto status=[&](bool ok){
   const auto& v=session.view();const auto& b=v.motion;
   std::cout<<"{\"ok\":"<<(ok?"true":"false")<<",\"phase\":\""<<phase(v.phase)<<"\",\"ball\":"<<v.ball<<",\"drains\":"<<v.drains<<",\"charge\":"<<v.charge<<",\"score\":"<<v.score
    <<",\"x\":"<<b.x<<",\"s\":"<<b.s<<",\"height\":"<<b.height<<",\"vx\":"<<b.vx<<",\"vs\":"<<b.vs<<",\"leftAngle\":"<<b.leftAngle<<",\"rightAngle\":"<<b.rightAngle
    <<",\"ballScore\":"<<b.score<<",\"entries\":"<<b.rampEntries<<",\"exits\":"<<b.rampExits<<",\"rollbacks\":"<<b.rampRollbacks<<",\"returns\":"<<b.returns<<",\"leftHits\":"<<b.leftHits<<",\"rightHits\":"<<b.rightHits<<",\"rampAward\":"<<b.rampAward<<",\"raised\":"<<(b.rampMoving?"true":"false")<<",\"reason\":\""<<b.reason<<"\"";
   if(session.receipt())std::cout<<",\"receiptStatus\":"<<unsigned(session.receipt()->status);
   std::cout<<"}"<<std::endl;
  };
  std::string line;status(true);
  while(std::getline(std::cin,line)){
   std::istringstream in(line);std::string cmd;in>>cmd;bool ok=false;unsigned n=0,l=0,r=0;
   if(cmd=="charge"&&in>>n)ok=session.holdCharge(n);
   else if(cmd=="release")ok=session.release();
   else if(cmd=="step"&&in>>n>>l>>r&&l<=1&&r<=1)ok=session.step(l!=0,r!=0,n);
   else if(cmd=="status")ok=true;
   else if(cmd=="finish")ok=session.finish(utc()).has_value();
   else if(cmd=="initials"){std::string name;in>>name;ok=session.initials(name,utc()).has_value();}
   else if(cmd=="leaderboard"){
    std::cout<<"{\"scores\":[";
    bool first=true;for(const auto& s:scores.leaderboard(L::board,utc())){if(!first)std::cout<<',';first=false;std::cout<<"{\"initials\":\""<<s.initials<<"\",\"score\":"<<s.score<<'}';}
    std::cout<<"]}"<<std::endl;continue;
   }else if(cmd=="quit"){session.leave();break;}
   status(ok);
  }
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 4;}
}
