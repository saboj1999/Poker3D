#include "../src/SlotGame.h"
#include "../src/SlotWire.h"
#include "../src/SlotWallet.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace S=Slots;
int main(){
    using enum S::Symbol;using enum S::Action;using enum S::Result;
    S::Host h;std::array<int,S::peers> wallet{1000,1000,1000000,0};unsigned writes=0,draws=0;bool permission=true,failWrite=false;
    auto permit=[&](unsigned,unsigned){return permission;};
    auto read=[&](unsigned p,S::Serial g)->std::optional<int>{return h.generation(p)==g?std::optional<int>(wallet[p]):std::nullopt;};
    auto commit=[&](unsigned p,S::Serial g,int before,int next){if(failWrite||h.generation(p)!=g||wallet[p]!=before)return false;++writes;wallet[p]=next;return true;};
    S::Reels outcome{Cherry,Cherry,Cherry};auto draw=[&]{++draws;return outcome;};
    const auto g=h.connect(0),g1=h.connect(1),g2=h.connect(2),g3=h.connect(3);assert(g&&g1&&g2&&g3);
    auto exec=[&](unsigned p,S::Intent i,S::Time now){const auto raw=S::Wire::encode(i);assert(raw.size()==S::Wire::intentBytes);const auto d=S::Wire::decodeIntent(raw);assert(d&&*d==i);return h.consume(p,*d,now,permit,read,commit,draw);};
    assert(S::grossReturn(S::sampleRules,{Cherry,Cherry,Cherry},25)==100);
    assert(S::grossReturn(S::sampleRules,{Cherry,Cherry,Bar},25)==25);
    assert(S::grossReturn(S::sampleRules,{Cherry,Bar,Cherry},25)==0);
    assert(S::grossReturn(S::sampleRules,{Bar,Bar,Bar},5000)==100000);
    for(unsigned a=0;a<6;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<6;++c){auto r=S::Reels{S::Symbol(a),S::Symbol(b),S::Symbol(c)};const auto gross=S::grossReturn(S::sampleRules,r,100);assert(gross&&*gross>=0&&*gross<=2000);}
    S::Intent claim{0,1,1,{g,0},Claim,0};assert(exec(0,claim,0)==Applied);assert(exec(0,claim,0)==Replay);
    assert(exec(1,{0,1,1,{g1,0},Claim,0},0)==Busy);
    auto own=h.snapshot(0,0,0).value();assert(own.ownToken&&own.occupant==0);
    S::Replica replica;assert(replica.accept(0,own));assert(!replica.accept(1,own));
    unsigned guestRoutes=0,hostRoutes=0; auto qi=S::Wire::encode(claim),qs=S::Wire::encode(own);
    assert(S::Wire::routeGuest(qi,0,[&](unsigned,const S::Intent&){++guestRoutes;}));
    assert(S::Wire::routeGuest(qs,0,[&](unsigned,const S::Intent&){++guestRoutes;}));
    assert(S::Wire::routeHost(qs,1,[&](const S::State&){++hostRoutes;}));
    assert(S::Wire::routeHost(qi,0,[&](const S::State&){++hostRoutes;}));
    assert(S::Wire::routeHost(qs,0,[&](const S::State&){++hostRoutes;}));
    assert(guestRoutes==1&&hostRoutes==1);
    assert(Net::decodeHello(Net::hello(true),true)&&Net::decodeHello(Net::hello(false),false));
    assert(!Net::decodeHello(Net::hello(true),false)&&!Net::decodeHello(Net::hello(false),true));
    assert(Net::otherProtocol(Net::hello(!Net::slotFeatureEnabled())));
    auto oldPacket=qi;oldPacket[3]=char(0x22);assert(!S::Wire::decodeIntent(oldPacket));oldPacket[3]=char(0x27);assert(!S::Wire::decodeIntent(oldPacket));
    auto wire=S::Wire::encode(own);assert(wire.size()==S::Wire::stateBytes&&S::Wire::decodeState(wire)==own);for(size_t i=0;i<wire.size();++i)assert(!S::Wire::decodeState(std::string_view(wire).substr(0,i)));
    assert(exec(0,{0,1,2,own.ownToken,Spin,25},0)==Applied);assert(wallet[0]==1075&&writes==1&&draws==1);
    assert(exec(0,{0,1,2,own.ownToken,Spin,25},0)==Replay&&writes==1);
    assert(exec(0,{0,1,3,own.ownToken,Spin,25},0)==Stale&&writes==1);
    auto spinning=h.snapshot(0,0,0).value();assert(spinning.phase==S::Phase::Spinning&&!spinning.hasResult&&spinning.gross==0&&spinning.stake==0&&spinning.ms>0);
    assert(spinning.reels==S::Reels{}&&replica.accept(0,spinning));assert(!replica.accept(0,own));
    auto guest=h.snapshot(1,0,0).value();assert(!guest.ownToken.seatGeneration&&!guest.hasResult);
    assert(exec(0,{0,2,4,own.ownToken,Spin,25},1)==Busy);
    h.update(1800);auto result=h.snapshot(0,0,1800).value();assert(result.hasResult&&result.gross==100&&result.stake==25&&wallet[0]==1075&&writes==1);assert(replica.accept(0,result));
    assert(exec(0,{0,2,5,own.ownToken,Leave,0},1801)==Applied);
    assert(exec(1,{0,2,2,{g1,0},Claim,0},1801)==Busy);
    assert(h.depart(0,g));wallet[0]=1000;auto gNew=h.connect(0);assert(gNew!=g); // invalid generation
    assert(h.consume(0,{0,2,6,own.ownToken,Spin,25},1801,permit,read,commit,draw)==Invalid);
    assert(wallet[0]==1000&&writes==1);h.update(4000);
    assert(exec(2,{21,1,1,{g2,0},Claim,0},4000)==Applied);auto t2=h.snapshot(2,21,4000)->ownToken;
    assert(exec(2,{21,1,2,t2,Spin,5000},4000)==Limit&&draws==1&&writes==1);
    assert(exec(3,{2,1,1,{g3,0},Claim,0},4000)==Applied);auto t3=h.snapshot(3,2,4000)->ownToken;
    assert(exec(3,{2,1,2,t3,Spin,1},4000)==Unaffordable&&draws==1);
    assert(exec(1,{5,1,3,{g1,0},Claim,0},4000)==Applied);auto t1=h.snapshot(1,5,4000)->ownToken;
    failWrite=true;assert(exec(1,{5,1,4,t1,Spin,5},4000)==WalletUnavailable&&wallet[1]==1000&&writes==1);failWrite=false;
    permission=false;assert(exec(1,{5,1,5,t1,Spin,5},4000)==Denied);permission=true;
    outcome={Cherry,Lemon,Bar};assert(exec(1,{5,1,6,t1,Spin,5},4000)==Applied&&wallet[1]==995&&writes==2);assert(h.depart(1,g1));wallet[1]=1000;auto new1=h.connect(1);assert(new1!=g1);h.update(5800);assert(wallet[1]==1000&&writes==2); // committed result never touches replaced identity
    // Actual existing room ledger bridge: no separate wallet; exact shared chip write.
    Phase2::RoomPokerTables ledger;std::array<bool,Phase2::capacity> online{{true,false,false,false}};Phase2::RoomPokerTables::SeatMap seats{};ledger.sync(online,seats);
    S::Host live;auto lg=live.connect(0);S::SharedWallet shared(ledger,live);assert(shared.read(0,lg)==1000);assert(shared.commit(0,lg,1000,1050));assert(ledger.cashierState(0)->chips==1050);assert(!shared.commit(0,lg,1000,1050));assert(!shared.commit(0,lg,1050,1000001));assert(!shared.read(0,lg+1));
    std::cout<<"216 reel outcomes; host/auth/replay/seat/cap/wallet/late-join/disconnect/codec tests PASS; 2 atomic commits, no duplicate writes\n";
}
