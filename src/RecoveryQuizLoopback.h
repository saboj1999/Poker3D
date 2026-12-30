#pragma once
#include "RecoveryQuizWireRuntime.h"
#include "RoomPokerTables.h"
#include "PokerSteam.h"
#include "ImpossibleSyntheticFixture.h"
namespace Poker3D::RecoveryQuiz {
// Explicit synthetic provision test only; no private content in the binary.
// Uses actual existing host raw table packet routing and local Steam links.
inline bool checkRecoveryV006Loopback(Net::SteamRoom& room,ISteamNetworkingSockets& sockets,const std::array<HSteamNetConnection,Net::capacity>& links){
 const char* path=std::getenv("POKER3D_RECOVERY_TEST_BANK");if(!path||!*path)return true;
 auto bank=Bank::load(path);if(!bank)return false;for(const auto& q:bank->questions())if(q.text.find("SYNTHETIC fixture row")==std::string_view::npos)return false;
 Authority host(bank,42);Wire::SessionGate sessions;Phase2::RoomPokerTables ledger;ledger.sync({true,true,true,true},Phase2::RoomPokerTables::SeatMap{});
 for(unsigned p=1;p<3;++p)if(ledger.submitCashier(p,{1,ExchangeDirection::BuyChips,5000},true)!=ExchangeResult::Applied||!ledger.setRouletteChips(p,0))return false;
 Tick now=1;unsigned processed=0,credited=0;bool sentOk=true;std::array<std::optional<Wire::OwnView>,Net::capacity> views;
 room.setTableHandlers([&](unsigned peer,std::string_view payload){
  auto i=Wire::decodeIntent(payload);if(!i||!room.peerReady(peer))return;++processed;
  const auto cash=ledger.cashierState(peer);if(!cash)return;
  // In-process fixture has no real Steam user IDs. Peer is authenticated by
  // the real accepted local socket; fixture identity remains stable on reconnect.
  const auto reply=sessions.dispatch(host,peer,100+peer,*i,{cash->money,cash->chips,0,ledger.recoveryStanding(peer)},now++,[&](int amount,bool chips){++credited;return chips?ledger.creditRecoveryChips(peer,amount):ledger.creditRecovery(peer,amount);});
  if(reply){const auto packet=Wire::encodeOwnFor(peer,*reply);sentOk&=!packet.empty()&&room.sendTableState(peer,packet);}
 },{});
 struct Detach{Net::SteamRoom& r;~Detach(){r.setTableHandlers({},{});}} detach{room};
 auto send=[&](unsigned peer,Wire::Intent intent,bool expect=true){const auto bytes=Wire::encode(intent);if(bytes.empty())return false;const auto before=processed;
  if(sockets.SendMessageToConnection(links[peer],bytes.data(),uint32_t(bytes.size()),k_nSteamNetworkingSend_ReliableNoNagle,nullptr)!=k_EResultOK)return false;
  bool got=false;for(unsigned poll=0;poll<100;++poll){room.tick(.05f,{0,0,2,0,0,0,true});
   for(unsigned p=1;p<Net::capacity;++p){SteamNetworkingMessage_t* msgs[32]{};int n=sockets.ReceiveMessagesOnConnection(links[p],msgs,32);
    for(int k=0;k<n;++k){auto* m=msgs[k];auto v=Wire::decodeView({static_cast<const char*>(m->m_pData),std::size_t(m->m_cbSize)});m->Release();
     if(v){if(p!=peer||!expect||!Wire::accepts(*v,peer,intent.session,intent.sequence))return false;views[p]=std::move(v);got=true;}}}
   if(processed==before+1&&got==expect&&sentOk)return true;std::this_thread::sleep_for(std::chrono::milliseconds(3));}
  return false;};
 if(!send(1,{Wire::Action::Open,0,0,0,0,1})||!send(2,{Wire::Action::Open,0,0,0,0,1}))return false;
 const auto nonce=views[1]->session;if(nonce==views[2]->session||!Wire::encodeOwnFor(2,*views[1]).empty())return false;
 // The full private note page can exceed the ordinary table packet limit.
 // Exercise the actual host-only extended state path, not a guest upload.
 auto longNote=views[1]->view();const std::string syntheticPage(1500,'S');longNote.notesCount=1;longNote.notesPage=0;longNote.note=syntheticPage;
 const auto extended=Wire::encode(1,longNote,nonce,1);if(extended.size()<=512||!Net::isExtendedTableState(extended)||!room.sendTableState(1,extended))return false;
 bool delivered=false;for(unsigned poll=0;poll<100&&!delivered;++poll){
  room.tick(.05f,{0,0,2,0,0,0,true});
  for(unsigned p=1;p<Net::capacity;++p){SteamNetworkingMessage_t* msgs[32]{};int n=sockets.ReceiveMessagesOnConnection(links[p],msgs,32);
   for(int k=0;k<n;++k){auto* m=msgs[k];auto v=Wire::decodeView({static_cast<const char*>(m->m_pData),std::size_t(m->m_cbSize)});m->Release();
    if(v){if(p!=1||v->recipient!=1||v->note!=syntheticPage||v->session!=nonce)return false;delivered=true;}}}
  if(!delivered)std::this_thread::sleep_for(std::chrono::milliseconds(3));}
 if(!delivered)return false;

 if(!send(1,{Wire::Action::Notes,0,0,0,nonce,2})||views[1]->note.empty()||!send(1,{Wire::Action::Gift,0,0,0,nonce,3})||!send(1,{Wire::Action::Gift,0,0,0,nonce,3},false)||!send(1,{Wire::Action::Continue,0,0,0,nonce,4})||!send(1,{Wire::Action::Start,0,0,0,nonce,5}))return false;
 for(unsigned i=0;i<5;++i){const auto v=views[1]->view();const auto q=std::find_if(bank->questions().begin(),bank->questions().end(),[&](auto& x){return x.text==v.prompt.text;});if(q==bank->questions().end())return false;
  const auto choice=unsigned(std::find(v.prompt.choices.begin(),v.prompt.choices.end(),q->choices[q->correct])-v.prompt.choices.begin());
  const Wire::Intent answer{Wire::Action::Answer,choice,v.question,v.token,nonce,6+i};if(i==0&&!send(2,answer,false))return false;
  if(!send(1,answer)||!send(1,answer,false))return false;
 }
 if(ledger.cashierState(1)->money!=100||ledger.cashierState(1)->chips!=100||ledger.cashierState(2)->money||ledger.cashierState(2)->chips||credited!=2)return false;
 // Shared departure hook, then accepted new nonce on the same stable fixture
 // identity. Old connection packet must not award or re-enter the session.
 sessions.disconnect(1,host);
 if(!send(1,{Wire::Action::Open,0,0,0,0,1})||views[1]->session==nonce||!send(1,{Wire::Action::Gift,0,0,0,nonce,11},false)||!send(1,{Wire::Action::Gift,0,0,0,views[1]->session,2})||credited!=2)return false;
 std::cout<<"Recovery V006 Steam PASS: synthetic runtime only, recipient-scoped note/prompt/result, actual cash/chip ledger, cross-peer/duplicate/stale and stable-identity session reconnect checks.\n";return true;
}
// Both live modes share one actual room ledger and reciprocal admission.
// No production provision file is accepted by this synthetic gate.
inline bool checkJointQuizGateLoopback(Net::SteamRoom& room,ISteamNetworkingSockets& sockets,const std::array<HSteamNetConnection,Net::capacity>& links){
    const char* path=std::getenv("POKER3D_RECOVERY_TEST_BANK");if(!path||!*path)return true;
    auto bank=Bank::load(path);if(!bank)return false;
    for(const auto& q:bank->questions())if(q.text.find("SYNTHETIC fixture row")==std::string_view::npos)return false;
    namespace I=RecoveryImpossible;namespace IW=I::Wire;
    Authority recovery(bank,46);Wire::SessionGate sessions;I::LiveRoom impossible;
    Phase2::RoomPokerTables ledger;ledger.sync({true,true,true,true},Phase2::RoomPokerTables::SeatMap{});
    if(!I::Fixtures::broke(ledger,1)||!I::Fixtures::broke(ledger,2))return false;
    Tick now=1;I::Tick impossibleNow{};unsigned credited=0,processed=0;
    const auto read=[&](unsigned p){auto f=ledger.cashierState(p);return f?I::Balance{f->money,f->chips,0,ledger.recoveryStanding(p),true,false}:I::Balance{};};
    if(!impossible.open(I::Fixtures::synthetic(),read,[&](unsigned p,int n){++credited;return I::creditImpossible(ledger,p,n);},
        [&](I::Identity id){return recovery.active(id);},[&]{return impossibleNow;},17))return false;
    room.setTableHandlers([&](unsigned peer,std::string_view payload){
        if(!room.peerReady(peer))return;
        if(auto r=Wire::decodeIntent(payload)){
            ++processed;auto funds=read(peer);const auto id=100+peer;
            const bool clear=funds.clear&&!impossible.active(id);
            auto v=sessions.dispatch(recovery,peer,id,*r,{funds.money,funds.chips,clear?0:1,clear},now++,[&](int n,bool chips){
                ++credited;return clear&&(chips?ledger.creditRecoveryChips(peer,n):ledger.creditRecovery(peer,n));});
            if(v)room.sendTableState(peer,Wire::encodeOwnFor(peer,*v));return;
        }
        if(auto r=IW::decodeRequest(payload)){
            ++processed;if(auto v=impossible.request(peer,100+peer,*r);v&&v->recipient==peer)
                room.sendTableState(peer,IW::encode(peer,v->sequence,v->nonce,v->view));
        }
    },{});
    struct Detach{Net::SteamRoom& r;~Detach(){r.setTableHandlers({},{});}} detach{room};
    std::optional<Wire::OwnView> rv;std::optional<IW::OwnView> iv;
    const auto exchange=[&](std::string bytes,bool expectRecovery){
        rv.reset();iv.reset();const auto before=processed;
        if(bytes.empty()||sockets.SendMessageToConnection(links[1],bytes.data(),uint32_t(bytes.size()),k_nSteamNetworkingSend_ReliableNoNagle,nullptr)!=k_EResultOK)return false;
        for(unsigned poll=0;poll<100;++poll){
            room.tick(.05f,{0,0,2,0,0,0,true});
            for(unsigned peer=1;peer<Net::capacity;++peer){
                SteamNetworkingMessage_t* msgs[32]{};int n=sockets.ReceiveMessagesOnConnection(links[peer],msgs,32);
                for(int k=0;k<n;++k){auto* m=msgs[k];const std::string_view payload(static_cast<const char*>(m->m_pData),std::size_t(m->m_cbSize));
                    auto r=Wire::decodeView(payload);auto i=IW::decodeView(payload);m->Release();
                    if(r){if(peer!=1||!expectRecovery||r->recipient!=1)return false;rv=std::move(r);}
                    if(i){if(peer!=1||expectRecovery||i->recipient!=1)return false;iv=std::move(i);}
                }
            }
            if(processed==before+1&&(expectRecovery?rv.has_value():iv.has_value()))return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }return false;
    };
    auto r=[&](Wire::Intent intent){return exchange(Wire::encode(intent),true)&&Wire::accepts(*rv,1,intent.session,intent.sequence);};
    auto i=[&](IW::Request req){return exchange(IW::encode(req),false)&&iv->sequence==req.sequence&&(!req.nonce||iv->nonce==req.nonce);};
    if(!r({Wire::Action::Open,0,0,0,0,1}))return false;
    const auto recoveryNonce=rv->session;
    if(!r({Wire::Action::Start,0,0,0,recoveryNonce,2})||!recovery.active(101)||rv->state.phase!=Phase::Question)return false;
    if(!i({1,0,{I::Action::Poll}}))return false;
    const auto impossibleNonce=iv->nonce;
    if(!i({2,impossibleNonce,{I::Action::Start}})||iv->view.phase!=I::Phase::Unavailable||impossible.active(101)||!recovery.active(101))return false;
    if(!r({Wire::Action::Cancel,0,0,0,recoveryNonce,3})||recovery.active(101))return false;
    if(!i({3,impossibleNonce,{I::Action::Start}})||iv->view.phase!=I::Phase::MultipleChoice||!impossible.active(101))return false;
    if(!r({Wire::Action::Open,0,0,0,0,1}))return false;
    const auto nextRecoveryNonce=rv->session;
    if(nextRecoveryNonce==recoveryNonce||!r({Wire::Action::Start,0,0,0,nextRecoveryNonce,2})||recovery.active(101)||!impossible.active(101))return false;
    if(!i({4,impossibleNonce,{I::Action::Cancel}})||impossible.active(101)||credited||ledger.cashierState(1)->chips!=100||ledger.cashierState(1)->money!=0)return false;
    if(!r({Wire::Action::Cancel,0,0,0,nextRecoveryNonce,3})||
       !r({Wire::Action::Notes,0,0,0,0,1})||rv->note.empty()||!rv->session||recovery.active(101)||credited)return false;

    std::cout<<"Joint Recovery/Impossible actual Steam PASS: reciprocal active-attempt refusal, typed requester only, no duplicate or cross-mode credit.\n";return true;
}

}
