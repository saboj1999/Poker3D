#pragma once
#include "ImpossibleWire.h"
#include <memory>
namespace Poker3D::RecoveryImpossible {
// Prefer shared trusted chip helper once #72 is integrated. The current
// release fallback uses the exact public ledger commit, not an independent balance.
template<class Room> bool creditImpossible(Room& room,unsigned peer,int amount){
    if(amount!=Reward||!room.recoveryStanding(peer))return false;
    auto funds=room.cashierState(peer);if(!funds||!eligible({funds->money,funds->chips,0,true,true,false})||funds->chips>ChipLimit-Reward)return false;
    if constexpr(requires{room.creditRecoveryChips(peer,amount,true);})return room.creditRecoveryChips(peer,amount,true);
    else{std::array<std::optional<int>,Net::capacity> next{};next[peer]=funds->chips+Reward;return room.commitRouletteBalances(next);}
}
// Room-owner thread. Authenticated identity and connection generation are
// bound exclusively by the actual transport caller, never by request bytes.
class LiveRoom {
 struct Peer {Session session{};std::uint32_t last{};std::uint64_t nonce{};};
 std::array<Peer,Net::capacity> peers_{};std::uint64_t generation_{};std::mt19937_64 nonceRng_{std::random_device{}()};
 std::unique_ptr<Authority> authority_;
 std::function<Balance(unsigned)> read_;std::function<bool(unsigned,int)> credit_;
 std::function<bool(Identity)> normalBusy_;
 std::optional<unsigned> owner(Session s)const{for(unsigned i=0;i<peers_.size();++i)if(peers_[i].session==s)return i;return{};}
public:
 void reset(){authority_.reset();peers_={};generation_=0;read_={};credit_={};normalBusy_={};}
 bool available()const{return bool(authority_);}
 bool active(Identity id){return authority_&&authority_->active(id);}
 bool open(Bank bank,std::function<Balance(unsigned)> read,std::function<bool(unsigned,int)> credit,std::function<bool(Identity)> normalBusy,std::function<Tick()> now=[] {return Clock::now();},std::uint64_t seed=std::random_device{}()){
    reset();if(!read||!credit||!normalBusy)return false;read_=std::move(read);credit_=std::move(credit);normalBusy_=std::move(normalBusy);
    try{authority_=std::make_unique<Authority>(std::move(bank),WalletHooks{
        [this](Session s){auto p=owner(s);if(!p)return Balance{};auto b=read_(*p);b.otherRecoveryActive=normalBusy_(s.identity);return b;},
        [this](Session s,Tick){return owner(s).has_value()&&!normalBusy_(s.identity);},[](Session){},
        [this](Session s,std::uint64_t,int n){auto p=owner(s);if(!p||n!=Reward||normalBusy_(s.identity))return false;auto b=read_(*p);return eligible(b)&&credit_(*p,n);}},std::move(now),seed);return true;
    }catch(...){reset();return false;}
 }
 void depart(unsigned peer){if(peer>=peers_.size())return;auto& p=peers_[peer];if(authority_&&p.session.authenticated)authority_->disconnect(p.session);p={};}
 void expire(){if(authority_)authority_->expire();}
 std::optional<Wire::OwnView> request(unsigned peer,Identity authenticated,Wire::Request r){
    if(peer>=peers_.size()||!authenticated||!r.sequence||!validIntent(r.intent))return{};
    auto& p=peers_[peer];if(!p.session.authenticated||p.session.identity!=authenticated){
        depart(peer);if(r.sequence!=1||r.nonce||r.intent.action!=Action::Poll||generation_==(std::numeric_limits<std::uint64_t>::max)())return{};
        p.session={authenticated,++generation_,true};while(!p.nonce)p.nonce=nonceRng_();
    }else if(r.nonce!=p.nonce)return{};
    if(p.last==(std::numeric_limits<std::uint32_t>::max)()||r.sequence!=p.last+1)return{};p.last=r.sequence;
    if(!authority_)return Wire::OwnView{peer,r.sequence,p.nonce,{}};
    auto v=authority_->apply(p.session,r.intent);return Wire::OwnView{peer,r.sequence,p.nonce,std::move(v)};
 }
};
}
