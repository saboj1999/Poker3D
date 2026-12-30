#define POKER3D_RECOVERY_V006_RUNTIME 1
#include "RecoveryQuizUi.h"
#include "RoomPokerTables.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace R=RecoveryQuiz;namespace W=R::Wire;
int main(int argc,char** argv){
 assert(argc==2);auto data=R::Bank::load(argv[1]);assert(data&&data->notesCount()==148);
 for(const auto& q:data->questions())assert(q.text.find("SYNTHETIC fixture row")!=std::string_view::npos);
 R::Authority host(data,42),absent;assert(!absent.available()&&!absent.start(1,R::Tier::Five,{0,0,0,true},0));
 W::SessionGate gate;Phase2::RoomPokerTables ledger;ledger.sync({true,true,true,false},Phase2::RoomPokerTables::SeatMap{});
 for(unsigned p=1;p<3;++p){assert(ledger.submitCashier(p,{1,ExchangeDirection::BuyChips,5000},true)==ExchangeResult::Applied);assert(ledger.setRouletteChips(p,0));}
 R::Tick now=0;std::array<std::optional<W::OwnView>,4> views;unsigned credits=0;
 auto send=[&](unsigned p,W::Intent i,bool accepted=true){const auto wire=W::encode(i);assert(!wire.empty());auto decoded=W::decodeIntent(wire);assert(decoded);const auto cash=*ledger.cashierState(p);
  auto v=gate.dispatch(host,p,100+p,*decoded,{cash.money,cash.chips,0,true},now++,[&](int amount,bool chips){++credits;return chips?ledger.creditRecoveryChips(p,amount):ledger.creditRecovery(p,amount);});
  assert(bool(v)==accepted);if(v){assert(W::accepts(*v,p,i.session,i.sequence)&&W::encodeOwnFor(p,*v).size()>0&&W::encodeOwnFor(p==1?2:1,*v).empty());views[p]=std::move(v);}return accepted;};
 send(1,{W::Action::Open,0,0,0,0,1});auto nonce=views[1]->session;assert(views[1]->state.phase==R::Phase::Ready);
 send(2,{W::Action::Open,0,0,0,0,1});const auto other=views[2]->session;assert(other!=nonce);
 send(1,{W::Action::Notes,0,0,0,nonce,2});assert(views[1]->note.find("SYNTHETIC")!=std::string::npos);
 send(1,{W::Action::Gift,0,0,0,nonce,3});assert(ledger.cashierState(1)->money==100&&ledger.cashierState(2)->money==0);
 send(1,{W::Action::Gift,0,0,0,nonce,3},false);send(1,{W::Action::Continue,0,0,0,nonce,4});
 send(1,{W::Action::Start,0,0,0,nonce,5});assert(host.active(101)&&!host.active(102));
 auto v=*views[1];send(2,{W::Action::Answer,0,v.state.question,v.state.token,nonce,2},false);
 send(1,{W::Action::Notes,0,0,0,nonce,6});assert(views[1]->note.empty()&&views[1]->state.phase==R::Phase::Question);
 for(unsigned n=0;n<5;++n){auto q=views[1]->view();const auto it=std::find_if(data->questions().begin(),data->questions().end(),[&](auto& x){return x.text==q.prompt.text;});assert(it!=data->questions().end());
  const auto option=unsigned(std::find(q.prompt.choices.begin(),q.prompt.choices.end(),it->choices[it->correct])-q.prompt.choices.begin());
  const W::Intent i{W::Action::Answer,option,q.question,q.token,nonce,7+n};send(1,i);send(1,i,false);if(n<4)assert(views[1]->state.correct==0&&views[1]->state.reward==0);}
 assert(views[1]->state.phase==R::Phase::Completed&&views[1]->state.reward==100&&ledger.cashierState(1)->chips==100&&credits==2);
 gate.disconnect(1,host);send(1,{W::Action::Open,0,0,0,0,1});const auto newNonce=views[1]->session;assert(newNonce!=nonce);
 send(1,{W::Action::Gift,0,0,0,nonce,12},false);send(1,{W::Action::Gift,0,0,0,newNonce,2});assert(credits==2&&ledger.cashierState(1)->money==100);
 assert(!W::accepts(*views[1],2,newNonce,2)&&!W::accepts(*views[1],1,nonce,2));
 std::cout<<"Recovery runtime PASS: synthetic host-only bank, recipient note/prompt, 100 cash gift, 100 actual quiz chips, duplicate/stale/wrong-session rejection and retained identity gift.\n";
}
