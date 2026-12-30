#pragma once
#include "ImpossibleSyntheticFixture.h"
#include "PokerSteam.h"
namespace Poker3D::Net {
inline bool SteamRoom::impossibleLoopbackTest(){
    auto fail=[](int line){std::cerr<<"Impossible synthetic Steam fixture failed at "<<line<<"\n";return false;};
    namespace I=RecoveryImpossible;namespace W=I::Wire;namespace F=I::Fixtures;
    SteamRoom host;host.hosting=true;host.localSlot=0;host.sockets=SteamNetworkingSockets();if(!host.sockets)return fail(__LINE__);host.group=host.sockets->CreatePollGroup();if(!host.group)return fail(__LINE__);
    struct Guests{ISteamNetworkingSockets* s;std::array<HSteamNetConnection,capacity> h{};~Guests(){for(auto g:h)if(g)s->CloseConnection(g,0,nullptr,false);}} guests{host.sockets};
    auto connect=[&](unsigned p){host.slots.allowed[p-1]=100+p;return host.sockets->CreateSocketPair(&host.peers[p],&guests.h[p],false,nullptr,nullptr)&&host.sockets->SetConnectionPollGroup(host.peers[p],host.group)&&host.send(guests.h[p],hello(),k_nSteamNetworkingSend_ReliableNoNagle);};
    if(!connect(1)||!connect(2))return fail(__LINE__);
    const auto tick=[&]{host.tick(.05f,{0,0,0,0,0,0,true});std::this_thread::sleep_for(std::chrono::milliseconds(3));};
    for(unsigned i=0;i<100&&(!host.peerReady(1)||!host.peerReady(2));++i)tick();if(!host.peerReady(1)||!host.peerReady(2)||host.authenticatedPeer(1)!=101||host.authenticatedPeer(2)!=102)return fail(__LINE__);
    Phase2::RoomPokerTables ledger;ledger.sync({true,true,true,false},Phase2::RoomPokerTables::SeatMap{});if(!F::broke(ledger,1)||!F::broke(ledger,2))return fail(__LINE__);
    I::LiveRoom authority;I::Tick now{};bool desk=true,normal=false;unsigned sent=0;
    if(!authority.open(F::synthetic(),[&](unsigned p){auto f=ledger.cashierState(p);return f?I::Balance{f->money,f->chips,0,desk&&ledger.recoveryStanding(p),desk,false}:I::Balance{};},[&](unsigned p,int n){return I::creditImpossible(ledger,p,n);},[&](I::Identity){return normal;},[&]{return now;},13))return fail(__LINE__);
    host.setPeerDeparture([&](unsigned p){authority.depart(p);});
    host.setTableHandlers([&](unsigned p,std::string_view packet){if(auto request=W::decodeRequest(packet))if(auto o=authority.request(p,host.authenticatedPeer(p),*request);o&&o->recipient==p){auto data=W::encode(p,o->sequence,o->nonce,o->view);if(host.sendTableState(p,data))++sent;}},[](std::string_view){});
    auto receive=[&](unsigned p)->std::optional<W::OwnView>{std::optional<W::OwnView> out;SteamNetworkingMessage_t* msg{};while(host.sockets->ReceiveMessagesOnConnection(guests.h[p],&msg,1)==1){std::string_view packet(static_cast<const char*>(msg->m_pData),std::size_t(msg->m_cbSize));if(auto v=W::decodeView(packet))out=std::move(v);msg->Release();}return out;};
    auto request=[&](unsigned p,W::Request r)->std::optional<W::OwnView>{const auto packet=W::encode(r);if(!host.send(guests.h[p],packet,k_nSteamNetworkingSend_ReliableNoNagle))return{};for(unsigned i=0;i<100;++i){tick();if(auto v=receive(p)){if(v->recipient!=p||v->sequence!=r.sequence)return{};if(receive(p==1?2:1))return{};return v;}}return{};};
    auto a=request(1,{1,0,{I::Action::Poll}}),b=request(2,{1,0,{I::Action::Poll}});if(!a||!b||a->nonce==b->nonce)return fail(__LINE__);
    normal=true;auto no=request(1,{2,a->nonce,{I::Action::Start}});if(!no||no->view.phase!=I::Phase::Unavailable)return fail(__LINE__);normal=false;
    auto v=request(1,{3,a->nonce,{I::Action::Start}});if(!v||v->view.phase!=I::Phase::MultipleChoice)return fail(__LINE__);
    auto stale=F::answer(v->view);stale.promptToken^=1;auto same=request(1,{4,a->nonce,stale});if(!same||same->view.promptToken!=v->view.promptToken)return fail(__LINE__);
    std::uint32_t sequence=4;for(unsigned i=0;i<10;++i){const auto answer=F::answer(v->view);v=request(1,{++sequence,a->nonce,answer});if(!v)return fail(__LINE__);const auto old=sent;host.send(guests.h[1],W::encode({sequence,a->nonce,answer}),k_nSteamNetworkingSend_ReliableNoNagle);for(unsigned j=0;j<5;++j)tick();if(sent!=old||receive(1)||receive(2))return fail(__LINE__);}
    if(v->view.phase!=I::Phase::Passed||ledger.cashierState(1)->chips!=5100||ledger.cashierState(1)->money!=0||ledger.cashierState(2)->chips!=100)return fail(__LINE__);
    auto underway=request(2,{2,b->nonce,{I::Action::Start}});if(!underway||underway->view.phase!=I::Phase::MultipleChoice)return fail(__LINE__);
    const auto closed=host.peers[2];host.sockets->CloseConnection(guests.h[2],0,nullptr,false);guests.h[2]=0;for(unsigned i=0;i<100&&host.peerReady(2);++i){tick();SteamNetConnectionInfo_t info{};if(host.sockets->GetConnectionInfo(closed,&info)&&(info.m_eState==k_ESteamNetworkingConnectionState_ClosedByPeer||info.m_eState==k_ESteamNetworkingConnectionState_ProblemDetectedLocally)){SteamNetConnectionStatusChangedCallback_t event{};event.m_hConn=closed;event.m_info=info;host.onChanged(event);}}if(host.peerReady(2)||authority.active(102))return fail(__LINE__);
    if(!connect(2))return fail(__LINE__);for(unsigned i=0;i<100&&!host.peerReady(2);++i)tick();if(!host.peerReady(2))return fail(__LINE__);
    auto again=request(2,{1,0,{I::Action::Poll}});if(!again||again->nonce==b->nonce||again->view.retrySeconds!=300)return fail(__LINE__);
    const auto old=sent;host.send(guests.h[2],W::encode({2,b->nonce,F::answer(underway->view)}),k_nSteamNetworkingSend_ReliableNoNagle);for(unsigned i=0;i<10;++i)tick();if(sent!=old||receive(2)||receive(1))return fail(__LINE__);
    std::cout<<"Impossible actual Steam host/two guests: requester-only extended prompt, nonce, stale/duplicate, exact real ledger +5000 chips, disconnect/rejoin retry PASS\n";return true;
}
}
