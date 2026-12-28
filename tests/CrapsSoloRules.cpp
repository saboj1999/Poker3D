#include "CrapsSoloRules.h"
#include <cassert>
#include <iostream>
#include <random>
using namespace Poker3D::CrapsSolo;
using namespace Poker3D::CrapsRound;
static Ledger ledger(unsigned chips=1000){Ledger l{};l[0]={1,chips,0,true};return l;}
static Dice sum(unsigned n){const auto a=n>7?6:1;return {static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(n-a)};}
static void add(Rules& r,Ledger& l,Bet b,unsigned chip=5){assert(r.placeBet(r.version(),0,1,b,chip,l)==Status::Applied);}
static void roll(Rules& r,Ledger& l,Dice d){const auto v=r.version();assert(r.hostRoll(v,d,l)==Status::Applied);assert(r.hostRoll(v,d,l)==Status::Stale);}
int main(){
 unsigned checks=0;
 // Independent exact all ordered point and roll combinations.
 for(unsigned p:{0u,4u,5u,6u,8u,9u,10u}) for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();add(r,l,Bet::Pass);add(r,l,Bet::DontPass,10);
   if(p)roll(r,l,sum(p));
   const auto n=a+b;
   unsigned ret=0;bool resolves=false;
   if(!p){if(n==7||n==11){ret=10;resolves=true;}else if(n==2||n==3){ret=20;resolves=true;}else if(n==12){ret=10;resolves=true;}}
   else if(n==p){ret=10;resolves=true;}else if(n==7){ret=20;resolves=true;}
   roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   assert(l[0].chips==985+ret);assert(r.total()==(resolves?0:15));assert(r.point()==(resolves?0:p?p:n));checks++;
 }
 const std::array<unsigned,13> fieldProfit{0,0,2,1,1,0,0,0,0,1,1,1,2};
 for(unsigned p:{0u,4u,5u,6u,8u,9u,10u}) for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();if(p){add(r,l,Bet::Pass);roll(r,l,sum(p));}
   add(r,l,Bet::Field,10);const unsigned n=a+b;
   const unsigned line=p&&n==p?10:0;const unsigned returned=fieldProfit[n]?(fieldProfit[n]+1)*10:0;
   const auto before=l[0].chips;roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   assert(r.amount(Bet::Field)==0&&l[0].chips==before+returned+line);checks++;
 }
 const unsigned placeWin[]{9,7,7,7,7,9},placeUnit[]{5,5,6,6,5,5};
 for(unsigned i=0;i<6;++i)for(unsigned p:{0u,4u,5u,6u,8u,9u,10u})for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();auto bet=static_cast<Bet>(index(Bet::Place4)+i);
   if(p){add(r,l,Bet::Pass);roll(r,l,sum(p));}
   add(r,l,bet,1);assert(r.amount(bet)==placeUnit[i]);
   const auto before=l[0].chips;const unsigned n=a+b;
   roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   assert(r.amount(bet)==(p&&n==7?0:placeUnit[i]));
   assert(l[0].chips==before+(p&&n==numbers[i]?placeWin[i]:0)+(p&&n==p?10:0));checks++;
 }
 const unsigned oddsWin[]{2,3,6,6,3,2},oddsUnit[]{1,2,5,5,2,1};
 for(unsigned i=0;i<6;++i)for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();const auto p=numbers[i];add(r,l,Bet::Pass);add(r,l,Bet::DontPass);roll(r,l,sum(p));
   add(r,l,Bet::PassOdds,1);add(r,l,Bet::DontOdds,1);
   assert(r.amount(Bet::PassOdds)==oddsUnit[i]&&r.amount(Bet::DontOdds)==oddsWin[i]);
   const auto before=l[0].chips;const unsigned n=a+b;
   roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   const unsigned returned=n==p||n==7?10+oddsWin[i]+oddsUnit[i]:0;
   assert(l[0].chips==before+returned);assert(r.amount(Bet::PassOdds)==(returned?0:oddsUnit[i]));checks++;
 }
 for(unsigned p:numbers)for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();add(r,l,Bet::Pass);roll(r,l,sum(p));add(r,l,Bet::Come,10);
   const auto before=l[0].chips;const unsigned n=a+b;
   roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   assert(r.amount(Bet::Come)==0);
   const unsigned comeRet=n==7||n==11?20:0;assert(l[0].chips==before+comeRet+(n==p?10:0));
   for(unsigned j:numbers)assert(r.come(j)==(j==n?10:0));checks++;
 }
 for(unsigned i=0;i<6;++i)for(bool off:{false,true})for(unsigned a=1;a<=6;++a)for(unsigned b=1;b<=6;++b){
   Rules r;auto l=ledger();const auto c=numbers[i];const auto p=off?c:(c==4?5:4);add(r,l,Bet::Pass);roll(r,l,sum(p));
   add(r,l,Bet::Come,10);roll(r,l,sum(c));assert(r.come(c)==10);assert((r.point()==0)==off);
   auto odds=static_cast<Bet>(index(Bet::ComeOdds4)+i);add(r,l,odds,1);
   const auto before=l[0].chips;const unsigned n=a+b;
   roll(r,l,{static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)});
   const bool hit=n==c,seven=n==7;
   const unsigned returned=hit?20+(off?oddsUnit[i]:oddsUnit[i]+oddsWin[i]):seven&&off?oddsUnit[i]:0;
   assert(l[0].chips==before+returned+(!off&&n==p?10:0));
   assert(r.come(c)==(hit||seven?0:10));assert(r.amount(odds)==(hit||seven?0:oddsUnit[i]));checks++;
 }
 // Rolling a traveled number AND a fresh Come on one roll pays old then moves new.
 {Rules r;auto l=ledger();add(r,l,Bet::Pass);roll(r,l,sum(4));add(r,l,Bet::Come,10);roll(r,l,sum(6));
  add(r,l,Bet::Come,5);auto before=l[0].chips;roll(r,l,sum(6));assert(l[0].chips==before+20&&r.come(6)==5);}
 // Point lock, stale/invalid, mixed undo/remove, exact cap and cancel.
 {Rules r;auto l=ledger();add(r,l,Bet::Pass);roll(r,l,sum(4));
  auto version=r.version();const auto snapshot=l;
  assert(r.placeBet(version,0,1,Bet::Pass,1,l)==Status::Locked&&l==snapshot);
  assert(r.takeDown(version,Bet::Pass,l)==Status::Locked&&l==snapshot);
  add(r,l,Bet::Field);add(r,l,Bet::Place6,1);assert(r.undo(r.version(),0,1,l)==Status::Applied&&r.amount(Bet::Place6)==0);
  add(r,l,Bet::PassOdds);assert(r.takeDown(r.version(),Bet::PassOdds,l)==Status::Applied);
  assert(r.undo(r.version(),0,1,l)==Status::Applied&&r.amount(Bet::Field)==0);
  assert(r.hostCancel(r.version(),l)==Status::Applied&&l[0].chips==1000);
  assert(!r.hasWagers()&&!r.point());}
 {Rules r;auto l=ledger(999991);add(r,l,Bet::Place4,1);roll(r,l,sum(4));roll(r,l,sum(4));
  assert(l[0].chips==chipLimit&&r.report().autoRemoved&&!r.hasWagers());}
 {Rules r;auto l=ledger();add(r,l,Bet::Pass);l[0].generation=99;const auto v=r.version();const auto before=l;
  assert(r.hostRoll(v,{3,4},l)==Status::GenerationMismatch&&l==before&&r.version()==v);}
 // No-wager continuation of an established point only; no free idle
 // come-out, no payout, no exposure, no fabricated reward.
 {Rules r;auto l=ledger();assert(r.hostRoll(r.version(),sum(6),l)==Status::Empty);
  add(r,l,Bet::Field);roll(r,l,sum(6));assert(r.point()==6&&!r.hasWagers()&&l[0].chips==995);
  const auto before=l;roll(r,l,sum(5));assert(r.point()==6&&l==before&&!r.report().returned&&!r.report().net);
  roll(r,l,sum(6));assert(!r.point()&&l==before&&!r.report().returned&&!r.report().net);
  assert(r.hostRoll(r.version(),sum(7),l)==Status::Empty&&l==before);
  add(r,l,Bet::DontPass);roll(r,l,sum(4));assert(r.takeDown(r.version(),Bet::DontPass,l)==Status::Applied);
  assert(r.point()==4&&!r.hasWagers());roll(r,l,sum(7));assert(!r.point()&&l==before);
  add(r,l,Bet::Place6,1);roll(r,l,sum(8));assert(r.takeDown(r.version(),Bet::Place6,l)==Status::Applied);
  assert(r.point()==8&&!r.hasWagers());roll(r,l,sum(8));assert(!r.point()&&l==before);}
 // Deterministic randomized accounting: every operation must preserve cap,
 // exact debt position, and either complete or leave state/ledger/version intact.
 std::mt19937 rng(0x367);Rules r;auto l=ledger(500000);unsigned randomCases=0;
 for(unsigned i=0;i<20000;++i){
   auto b=static_cast<Bet>(rng()%betCount);auto old=l;const auto v=r.version();const auto held=r.total();
   Status s;
   switch(rng()%5){
      case 0:s=r.placeBet(v,0,1,b,denominations[rng()%denominations.size()],l);break;
      case 1:s=r.undo(v,0,1,l);break;
      case 2:s=r.takeDown(v,b,l);break;
      case 3:s=r.hostRoll(v,{static_cast<std::uint8_t>(1+rng()%6),static_cast<std::uint8_t>(1+rng()%6)},l);break;
      default:s=r.hasWagers()&&i%97==0?r.hostCancel(v,l):Status::Empty;break;
   }
   if(s!=Status::Applied){assert(l==old&&r.version()==v&&r.total()==held);}
   else{assert(r.version()!=v&&l[0].chips+r.reservedGross(0)<=chipLimit);randomCases++;}
 }
 std::cout<<"Solo expanded represented felt PASS "<<checks<<" independent ordered outcomes, "<<randomCases<<" accepted deterministic mixed actions / 20000 attempts, whole-chip place/odds, correct travel and off, cap cash-out, locks/refund/replay.\n";
}
