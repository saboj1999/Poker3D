#define POKER3D_RECOVERY_V006_SYNTHETIC_TEST 1
#include "RecoveryQuiz.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace Poker3D::RecoveryQuiz;
int main(){
 static_assert(bankValid()&&factMaskValid()&&bank.size()==150);
 for(auto const&q:bank)assert(q.text.find("SYNTHETIC fixture row")!=std::string_view::npos);
 for(unsigned seed=0;seed<128;++seed)for(unsigned t=0;t<3;++t){
  Authority host(seed);Balance funds{0,0,0,true};unsigned credited=0;unsigned wh=0,history=0,hard=0,mercy=0;
  assert(host.start(1,Tier(t),funds,0));FactMask seen{};
  for(unsigned n=1;n<=plans[t].count;++n){
   auto v=host.status(1,funds,n);assert(v.phase==Phase::Question&&v.reward==0&&v.correct==0);
   auto q=std::find_if(bank.begin(),bank.end(),[&](auto const&x){return x.text==v.prompt.text;});assert(q!=bank.end());
   wh+=q->domain==Domain::Notes;history+=q->domain==Domain::History;hard+=q->level==2;mercy+=q->mercy;
   auto mask=quizFactMask(unsigned(q-bank.begin()));assert(!seen.overlaps(mask));seen=seen.merged(mask);
   auto ans=std::find(v.prompt.choices.begin(),v.prompt.choices.end(),q->choices[q->correct]);assert(ans!=v.prompt.choices.end());
   assert(host.answer(1,v.token,n,unsigned(ans-v.prompt.choices.begin()),funds,n,[&](int n){credited+=unsigned(n);return true;}));
  }
  assert((wh==std::array<unsigned,3>{2,4,7}[t]&&history==1));if(t==2)assert(hard==12&&mercy==3);
  auto v=host.status(1,funds,20);assert(v.phase==Phase::Completed&&credited==plans[t].maxReward&&v.reward==plans[t].maxReward);
 }
 assert(!eligible({500,500,0,true}));assert(eligible({500,499,0,true}));assert(!eligible({0,0,1,true}));
 std::cout<<"PASS synthetic-only V006 384 complete tier forms, no factual data, wallet boundary and rewards\n";
}
