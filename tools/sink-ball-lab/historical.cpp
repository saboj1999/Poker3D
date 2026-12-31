#include "SinkBallLab.h"
#include <cassert>
#include <iostream>
using namespace SinkBallLab;
int main(int argc,char**argv){
 auto path=std::filesystem::absolute(argv[1]);AS::HostStore s(path,AS::Lane::Test);auto now=2000000000ULL;
 AS::BoardKey old{AS::Variant::SinkABall,1,AS::Mode::Solo},current{AS::Variant::SinkABall,2,AS::Mode::Solo};
 for(auto [key,score,initials]:{std::tuple{old,9000,"OLD"},std::tuple{current,1000,"NEW"}}){auto run=s.begin(key,AS::localSoloOwner);auto r=s.complete(run,AS::localSoloOwner,score,now);assert(r.status==AS::Status::Pending);assert(s.claim(r.ticket,AS::localSoloOwner,initials,now).status==AS::Status::Saved);}
 Game g(s);g.open(now);Inputs k;g.step(k,0,now,1);k.score.board=true;g.step(k,0,now,1);assert(g.scorePanel().text.find("NEW")!=std::string::npos&&g.scorePanel().text.find("OLD")==std::string::npos);k={};g.step(k,0,now,1);k.score.board=true;g.step(k,0,now,1);assert(g.scorePanel().text.find("OLD")!=std::string::npos&&g.scorePanel().text.find("PREVIOUS RULES")!=std::string::npos);
 assert(s.leaderboard(old,now).size()==1&&s.leaderboard(current,now).size()==1);std::cout<<"PASS historical R1 preserved, R2 distinct and UI H cycles correct rules.\n";
}
