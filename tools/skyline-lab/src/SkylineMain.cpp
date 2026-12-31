#include "SkylineLab.h"
#include <iomanip>
#include <sstream>
#include <iostream>
#include <chrono>
using namespace SkylineLab;
static std::string quote(std::string_view s){std::string o="\"";for(char c:s){if(c=='\\'||c=='"')o+='\\';if(c=='\n')o+="\\n";else if(c=='\r'){}else o+=c;}return o+'"';}
int main(int argc,char**argv){
 try{
  bool live=argc==2&&std::string_view(argv[1])=="--pipe-profile";bool test=argc==3&&std::string_view(argv[1])=="--pipe-test";if(!live&&!test){std::cerr<<"Use --pipe-profile (explicit local high score profile) or --pipe-test ABSOLUTE_TEST_DIR\n";return 2;}
  auto root=live?AS::defaultDataRoot():std::filesystem::path(argv[2]);if(!root.is_absolute())return 2;AS::HostStore store(root,live?AS::Lane::Live:AS::Lane::Test);Game g(store);auto utc=[](){return AS::utcNow();};g.open(utc());
  auto emit=[&]{auto const&s=g.board();auto* p=g.physics();auto panel=g.panel();std::cout<<std::setprecision(9)<<"{\"phase\":"<<(!p?0:!p->fault.empty()?5:int(s.state)+1)<<",\"remaining\":"<<s.balls<<",\"score\":"<<s.score<<",\"crown\":"<<int(s.crownMask)<<",\"charge\":"<<g.charge()<<",\"charging\":"<<g.charging()<<",\"id\":"<<(p?p->id:0)<<",\"x\":"<<(p?p->p.x:0)<<",\"s\":"<<(p?p->p.y:0)<<",\"vx\":"<<(p?p->v.x:0)<<",\"vs\":"<<(p?p->v.y:0)<<",\"angles\":["<<s.angle[0]<<","<<s.angle[1]<<","<<s.angle[2]<<","<<s.angle[3]<<"],\"entry\":"<<panel.capture<<",\"panel\":"<<quote(panel.text)<<",\"best\":"<<quote(panel.compact)<<",\"notice\":"<<quote(g.notice())<<"}\n"<<std::flush;};
  emit();std::string line;unsigned seed=unsigned(std::chrono::steady_clock::now().time_since_epoch().count());while(std::getline(std::cin,line)){if(line=="quit")break;std::istringstream cmd(line);std::string op,extra;double dt;unsigned mask,letters;if(!(cmd>>op>>dt>>mask>>letters)||op!="step"||(cmd>>extra)||!std::isfinite(dt)||dt<0||dt>.25||mask>=8192||letters>0x3ffffffu){std::cout<<"{\"error\":\"invalid input\"}\n"<<std::flush;continue;}
   Inputs k;k.score.focus=mask&1;k.plunger=mask&2;k.left=mask&4;k.right=mask&8;k.restart=mask&16;k.quit=mask&32;k.score.enter=mask&64;k.score.escape=mask&128;k.score.board=mask&256;k.score.left=mask&512;k.score.right=mask&1024;k.score.up=mask&2048;k.score.down=mask&4096;for(int i=0;i<26;++i)k.score.letters[i]=(letters>>i)&1u;g.step(k,dt,utc(),seed++);emit();
  }g.abandon();return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}
}
