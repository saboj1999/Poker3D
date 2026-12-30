#pragma once
#include "RecoveryImpossible.h"
namespace Poker3D::RecoveryImpossible {
// Room-owner-thread bridge. One gate per authenticated host-room identity,
// shared by all four recovery tiers, independent of Impossible retry state.
class SharedRecoveryGate {
 enum class Kind{Normal,Impossible};struct Lease{Session session;Kind kind;};std::map<Identity,Lease> leases_;
 bool reserve(Session s,Kind k){return s.authenticated&&s.identity&&s.connection&&leases_.emplace(s.identity,Lease{s,k}).second;}
 void release(Session s,Kind k){auto i=leases_.find(s.identity);if(i!=leases_.end()&&i->second.session==s&&i->second.kind==k)leases_.erase(i);}
public:
 bool reserveNormal(Session s){return reserve(s,Kind::Normal);}bool reserveImpossible(Session s){return reserve(s,Kind::Impossible);}
 bool normalBusy(Session s)const {auto i=leases_.find(s.identity);return i!=leases_.end()&&i->second.kind==Kind::Normal;}
 bool impossibleBusy(Session s)const {auto i=leases_.find(s.identity);return i!=leases_.end()&&i->second.kind==Kind::Impossible;}
 void releaseNormal(Session s){release(s,Kind::Normal);}void releaseImpossible(Session s){release(s,Kind::Impossible);}
 void disconnect(Session s){releaseNormal(s);releaseImpossible(s);}
};
// Coordinated normal-quiz chip helper API bridge. Call ONLY from authenticated host room owner
// after all existing station/pose, escrow, wallet and pending-game checks.
// Do not bind this callback to arbitrary client messages; only Authority settlement.
template<class Room> bool creditHost(Room& room,unsigned peer,int amount,bool verifiedClear){
 if(amount!=Reward||!verifiedClear||!room.recoveryStanding(peer))return false;
 auto funds=room.cashierState(peer);if(!funds||!eligible({funds->money,funds->chips,0,true,true,false})||funds->chips>ChipLimit-Reward)return false;
 return room.creditRecoveryChips(peer,Reward,true);
}
// Coordinated standalone chip helper applies the stack and preserves current tickets.
// Caller supplies LocalWallet::cash(0), not a HUD copy. No cash adjustment.
template<class Holdem> bool creditSolo(Holdem& holdem,int cash,int amount,bool verifiedClear){
 if(amount!=Reward||!verifiedClear)return false;
 const auto chips=holdem.localStack();
 if(!eligible({cash,chips,0,true,true,false})||chips>ChipLimit-Reward)return false;
 return holdem.creditRecoveryChips(Reward,true);
}
}
