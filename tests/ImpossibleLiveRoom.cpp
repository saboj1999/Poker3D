#include "ImpossibleSyntheticFixture.h"
#include <cassert>
#include <iostream>
using namespace Poker3D; namespace I=RecoveryImpossible;namespace W=I::Wire;namespace F=I::Fixtures;
int main(){
    Phase2::RoomPokerTables ledger;Phase2::RoomPokerTables::SeatMap seats{};ledger.sync({true,true,true,false},seats);assert(F::broke(ledger,0)&&F::broke(ledger,1));
    std::array<bool,4> desk{true,true,true,false};std::array<bool,4> normals{};I::Tick now{};I::LiveRoom host;
    auto read=[&](unsigned p){auto w=ledger.cashierState(p);return w?I::Balance{w->money,w->chips,0,desk[p]&&ledger.recoveryStanding(p),desk[p],false}:I::Balance{};};
    assert(host.open(F::synthetic(),read,[&](unsigned p,int n){return I::creditImpossible(ledger,p,n);},[&](I::Identity id){return normals[id-100];},[&]{return now;},11));
    auto first=host.request(0,100,{1,0,{I::Action::Poll}});assert(first&&first->nonce&&first->view.phase==I::Phase::Ready);
    auto second=host.request(1,101,{1,0,{I::Action::Poll}});assert(second&&second->nonce!=first->nonce);
    std::uint32_t seq=1;auto request=[&](I::Intent i){auto r=host.request(0,100,{++seq,first->nonce,std::move(i)});assert(r);return *r;};
    normals[0]=true;auto v=request({I::Action::Start}).view;assert(v.phase==I::Phase::Unavailable&&!host.active(100));normals[0]=false;
    v=request({I::Action::Start}).view;assert(v.phase==I::Phase::MultipleChoice&&host.active(100));
    auto full=W::encode(0,seq,first->nonce,v);assert(full.size()>512&&Net::isExtendedTableState(full));auto decoded=W::decodeView(full);assert(decoded&&decoded->recipient==0&&decoded->nonce==first->nonce&&decoded->view.prompt==v.prompt);
    for(unsigned n=0;n<full.size();++n)assert(!W::decodeView(full.substr(0,n)));assert(!W::decodeView(full+"x"));
    auto bad=F::answer(v);bad.promptToken^=17;assert(request(bad).view.promptToken==v.promptToken);assert(!host.request(1,101,{2,first->nonce,F::answer(v)}));
    for(unsigned j=0;j<10;++j){auto answer=F::answer(v);auto r=request(answer);assert(!host.request(0,100,{seq,first->nonce,answer}));v=std::move(r.view);if(j<9)assert(v.chipsAwarded==0&&host.active(100));}
    assert(v.phase==I::Phase::Passed&&v.chipsAwarded==5000&&!host.active(100));assert(ledger.cashierState(0)->money==0&&ledger.cashierState(0)->chips==5100&&ledger.cashierState(1)->chips==100);
    auto again=request({I::Action::Poll});assert(again.view.receiptToken==v.receiptToken&&ledger.cashierState(0)->chips==5100);
    auto p2=host.request(1,101,{2,second->nonce,{I::Action::Start}});assert(p2&&p2->view.phase==I::Phase::MultipleChoice);host.depart(1);assert(!host.active(101));
    auto fresh=host.request(1,101,{1,0,{I::Action::Poll}});assert(fresh&&fresh->nonce!=second->nonce&&fresh->view.retrySeconds==300);assert(!host.request(1,101,{2,second->nonce,F::answer(p2->view)}));
    now+=I::Retry;auto next=host.request(1,101,{2,fresh->nonce,{I::Action::Start}});assert(next&&next->view.phase==I::Phase::MultipleChoice);desk[1]=false;host.expire();auto ended=host.request(1,101,{3,fresh->nonce,{I::Action::Poll}});assert(ended&&ended->view.phase==I::Phase::Failed&&ledger.cashierState(1)->chips==100);
    assert(!I::Provision::decode("not a bank"));assert(!W::decodeRequest(W::encode({1,0,{I::Action::Poll}})+"x"));
    std::cout<<"Impossible exact live room: authoritative chip-only 5000 settlement, bounded >512 private view, cross-mode gate, duplicate/stale/owner/reconnect/expiry PASS\n";
}
