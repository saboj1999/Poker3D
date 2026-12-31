#include "PublicTableObserver.h"
#include "MixedPokerWire.h"
#include "CasinoTableRoom.h"
#include "BubbleRoomWire.h"
#include "BubblePreview.h"
#include <iostream>
#include <cstdlib>
using namespace Poker3D;
namespace O=PublicTableObserver;
namespace CW=CasinoTableWire;
namespace CR=CasinoRoom;
namespace RW=RouletteWire;
namespace R=RouletteRound;
namespace B=BubbleRoom;
namespace W=TableWaypoints;
unsigned checks{};
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<'\n';std::exit(1);}}while(false)
W::View look(glm::vec3 eye,glm::vec3 target){
    const auto f=glm::normalize(target-eye),r=glm::normalize(glm::cross(f,{0.f,1.f,0.f}));
    return {eye,f,r,glm::cross(r,f),60.f,16.f/9.f};
}
int main(){
    CHECK(!O::poker({}, {-1,-1,-1,-1})); CHECK(!O::cards({}));CHECK(!O::roulette({}));CHECK(!O::bubble({}));
    Phase2::HostTable p;
    const std::array<bool,4> all{true,true,true,true};
    std::array<int,4> physical{0,1,-1,-1};
    CHECK(p.sync(all,physical)&&p.start(0,889));
    const auto first=p.snapshot(0);
    auto pv=O::poker(first,physical);
    CHECK(pv&&O::availability(*pv)=="ACTIVE | 2 free");
    for(int who=0;who<4;++who){
        Phase2::Snapshot s;
        CHECK(Phase2::decodeSnapshot(Phase2::encodeSnapshot(p.snapshot(who)),s));
        CHECK(O::poker(s,physical)==pv);
        if(who>=2)CHECK(!s.ownHole[0].rank);
    }
    const auto before=p.snapshot(2);
    CHECK(!p.submit(2,{before.revision,Action::Call,0}));
    physical[1]=-1;CHECK(p.sync(all,physical));
    pv=O::poker(p.snapshot(2),physical);
    CHECK(pv->seats[1]==O::Seat::Reserved&&O::available(*pv)==2&&!p.permitsSeatClaim(2,1));
    CHECK(!p.snapshot(1).ownHole[0].rank);
    CHECK(p.permitsSeatClaim(1,1));
    physical[1]=1;CHECK(p.sync(all,physical));
    CHECK(O::poker(p.snapshot(2),physical)->seats[1]==O::Seat::Taken);
    // A fresh unseated observer leaves table untouched. Completing the hand
    // removes the dealt-chair hold; result state is not an active reservation.
    for(int n=0;p.active()&&n<40;++n){auto s=p.snapshot(0);CHECK(p.submit(s.actor,{s.revision,s.toCall?Action::Call:Action::Check,0}));}
    CHECK(!p.active());physical[1]=-1;CHECK(p.sync(all,physical));
    CHECK(O::poker(p.snapshot(2),physical)->seats[1]==O::Seat::Open);
    // Exact mixed Poker with NPC and reconnect: public projection identical to
    // every authenticated recipient; departed binding stays held in live hand.
    Phase2::RoomBankroll bankroll;for(unsigned i=0;i<4;++i)bankroll.resetPeer(i,1000);
    const PokerTableLayout layout{0,{0,0,0}};
    MixedPoker::Authority mixed(bankroll,layout);
    for(unsigned i=0;i<4;++i)CHECK(mixed.connectHuman(i,1));
    const auto npc=MixedPoker::Identity::npc(101,1);
    CHECK(mixed.enrollNpc(npc,1000)&&mixed.claimHuman(0,1,0)&&mixed.claimHuman(1,1,1)&&mixed.claimNpc(npc,2,layout.seat(2).anchor)&&mixed.claimHuman(2,1,3)&&mixed.begin(4831));
    auto mv=mixed.snapshotHuman(3,1).value();
    CHECK(mv.poker.recipient==-1&&!mv.poker.ownHole[0].rank);
    auto mixedView=O::poker(mv.poker,mv.physicalStools,true);
    CHECK(O::available(*mixedView)==0&&mixedView->seats[2]==O::Seat::Taken);
    for(unsigned peer=0;peer<4;++peer){
        auto source=mixed.snapshotHuman(peer,1).value();MixedPoker::View decoded;
        CHECK(MixedPoker::Wire::decodeView(MixedPoker::Wire::encodeView(source),decoded));
        CHECK(O::poker(decoded.poker,decoded.physicalStools,true)==mixedView);
    }
    CHECK(mixed.disconnectHuman(2,1)&&mixed.connectHuman(2,2)&&!mixed.claimHuman(2,2,3));
    mv=*mixed.snapshotHuman(2,2);
    CHECK(O::poker(mv.poker,mv.physicalStools,true)->seats[3]==O::Seat::Reserved);
    // Both actual card tables. Main host + guest with separate replica,
    // exactly the NPC authored chair on second baccarat/BJ not marked open.
    Phase2::RoomPokerTables ledger;
    ledger.sync(all,Phase2::RoomPokerTables::SeatMap{});
    CR::Host card1(ledger,0),card2(ledger,1);
    for(unsigned i=0;i<4;++i)CHECK(card1.connect(i)&&card2.connect(i));
    CHECK(card2.enableBlackjackPatron());
    CHECK(card2.configureBaccaratPatron({101,1},[](auto,auto){return Baccarat::WalletResult::Applied;}));
    CHECK(card2.claimBaccaratPatron({101,1},2,10,true));
    for(const auto key:CR::allKeys){
        auto& host=key.table?card2:card1;
        auto base=host.snapshot(3,key,10).value();
        auto v=O::cards(base);CHECK(v&&O::available(*v)==(key.table?3:4));
        if(key.table)CHECK(v->seats[2]==O::Seat::Taken);
        for(unsigned peer=0;peer<4;++peer){
            auto source=host.snapshot(peer,key,10).value();auto decoded=CW::decodeState(CW::encodeState(source));CHECK(decoded);
            CHECK(O::cards(*decoded)==v);
        }
        auto mutated=base;mutated.ownReturns={100,200,300};mutated.ownStakes={7,8,9};mutated.turn=999;mutated.legalMask=15;
        mutated.revealedDealerTail.size=1;mutated.revealedDealerTail.value[0]=52;
        CHECK(O::cards(mutated)==v);
    }
    CR::Replica cardClient;
    auto submit=[&](CW::Action action,unsigned chair,unsigned amount){
        auto v=card1.snapshot(0,CR::blackjackKey,10).value();cardClient.accept(0,v);
        auto i=cardClient.intent(CR::blackjackKey,action,chair,amount);CHECK(i);
        return card1.consume(0,*i,10,[](auto,auto,auto){return true;});
    };
    CHECK(submit(CW::Action::Claim,0,0)==CW::Result::Accepted);
    CHECK(submit(CW::Action::Bet,0,10)==CW::Result::Accepted);
    auto obs=card1.snapshot(3,CR::blackjackKey,10).value();
    CHECK(O::cards(obs)->seats[0]==O::Seat::Taken&&O::available(*O::cards(obs))==3);
    CHECK(!obs.ownSeat.seatGeneration&&!obs.ownStakes[0]&&!obs.legalMask);
    CR::Replica observerClient;observerClient.accept(3,obs);
    CHECK(!observerClient.intent(CR::blackjackKey,CW::Action::Bet,0,10));
    CHECK(ledger.cashierState(3)->chips==1000);
    card1.update(10+CR::cardBettingMs,[]{return Baccarat::Deal{};},[]{return CR::BJ::Rules::shuffled(183);});
    obs=*card1.snapshot(3,CR::blackjackKey,10+CR::cardBettingMs);
    CHECK(obs.phase==CW::Phase::Playing||obs.phase==CW::Phase::Resolved);
    CHECK(!obs.legalMask&&!obs.turn&&!obs.ownStakes[0]);
    CHECK(obs.phase==CW::Phase::Resolved||!obs.revealedDealerTail.size);
    CHECK(O::cards(obs)==O::cards(*card1.snapshot(0,CR::blackjackKey,10+CR::cardBettingMs)));
    // Roulette two authoritative stations, actual gate then state encode/decode.
    R::Table roulette;RW::HostGate gate;R::Wallet cash{1000,0};
    auto state=[&](unsigned peer,R::ClockMs now,unsigned serial){
        return RW::makeState(serial,peer,roulette.snapshot(now),roulette,gate,cash,{});
    };
    CHECK(O::available(*O::roulette(state(0,0,1)))==4);
    CHECK(gate.apply(0,RW::command(1,0,RW::Action::Sit,2),{true,true,true,false},0,roulette,cash)==RW::Result::Accepted);
    CHECK(roulette.open(1));
    CHECK(gate.apply(0,RW::command(2,roulette.snapshot(25).roundId,RW::Action::Place,RW::noSeat,0,1),{true,true,true,false},25,roulette,cash)==RW::Result::Accepted);
    auto rv=state(3,25,2);CHECK(O::roulette(rv)==O::roulette(state(0,25,2)));
    CHECK(O::availability(*O::roulette(rv))=="ACTIVE | 3 free");
    R::Wallet viewerCash{1000,0};
    CHECK(gate.apply(3,RW::command(1,rv.round,RW::Action::Place,RW::noSeat,0,1),{true,true,true,false},26,roulette,viewerCash)==RW::Result::Denied);
    CHECK(viewerCash.chips==1000);
    rv.pocket=37;rv.outcome.pocket=37;rv.wallet.chips=12345;rv.own[0]=999;
    CHECK(O::roulette(rv)==O::roulette(state(3,25,2)));
    CHECK(roulette.tick(15025));CHECK(O::roulette(state(3,15025,3))->summary.empty());
    // Bubble actual shared host, observer and private bets never projected.
    Phase2::RoomPokerTables bwallet; bwallet.sync(all,Phase2::RoomPokerTables::SeatMap{});
    B::Host bubble(bwallet);for(unsigned i=0;i<4;++i)CHECK(bubble.connect(i));
    const auto permit=[](unsigned,unsigned){return true;};const auto noOther=[](unsigned){return 0ull;};
    const auto dice=[](){return CrapsRound::Dice{3,4};};CHECK(bubble.tick(4000,permit,noOther,dice));
    auto send=[&](unsigned peer,B::Action a,unsigned stand,unsigned seq,unsigned amount=0){
        auto src=*bubble.own(peer);return bubble.consume(peer,{src.version,seq,src.token,a,stand,B::Bet::Pass,amount},4000+seq,permit,noOther);
    };
    CHECK(send(0,B::Action::Claim,1,1)==B::Status::Applied);
    CHECK(send(0,B::Action::Place,1,2,10)==B::Status::Applied);
    auto bv=*bubble.own(3);CHECK(!bv.token.seatGeneration&&!bv.ownBets[0]);
    CHECK(O::bubble(bv)==O::bubble(*bubble.own(0)));
    CHECK(O::available(*O::bubble(bv))==3);
    CHECK(send(3,B::Action::Place,1,1,10)==B::Status::Invalid&&bwallet.cashierState(3)->chips==1000);
    auto altered=bv;altered.ownBets[0]=999;altered.balance=0;altered.display.settledDice=CrapsRound::Dice{6,6};
    CHECK(O::bubble(altered)==O::bubble(bv));
    CHECK(send(0,B::Action::Leave,1,3)==B::Status::Applied);
    CHECK(O::available(*O::bubble(*bubble.own(3)))==4);
    // Real authored nearby station ray selection. Never a table on another
    // floor or behind camera; approach uses actual map support mask.
    unsigned visible=0,excluded=0;
    constexpr glm::vec3 height(0.f,W::markerHeight,0.f);
    for(unsigned i=0;i<8;++i){
        auto station=W::stations[i];
        unsigned rays=0;
        for(unsigned n=0;n<32;++n){
            float a=float(n)*glm::radians(360.f/32.f);glm::vec3 dir{std::sin(a),0,std::cos(a)};
            auto foot=station.floor+3.f*dir;auto camera=look(foot+height,station.floor+height);
            std::optional<O::Nearby> near;
            O::consider(near,camera,foot,station,pv);
            if(!near){++excluded;continue;}
            ++rays;CHECK(near->title==station.label);
            std::optional<O::Nearby> other;
            O::consider(other,camera,foot+glm::vec3(0,5.44f,0),station,pv);CHECK(!other);
            auto reverse=camera;reverse.forward=-reverse.forward;reverse.right=-reverse.right;
            O::consider(other,reverse,foot,station,pv);CHECK(!other);
            O::consider(other,camera,foot,station,{});CHECK(!other);
            if(i==1)CHECK(O::caption(*near).find("Watching Poker 2")==0);
        }
        CHECK(rays);visible+=rays;
        std::cout<<station.label<<": "<<rays<<" visible real approaches\n";
    }
    W::Station bubbleStation{"","Bubble Craps",BubblePreview::origin};unsigned bubbleRays=0;
    for(unsigned n=0;n<32;++n){
        float a=float(n)*glm::radians(360.f/32.f);auto foot=bubbleStation.floor+3.f*glm::vec3{std::sin(a),0,std::cos(a)};
        std::optional<O::Nearby> near;O::consider(near,look(foot+height,bubbleStation.floor+height),foot,bubbleStation,O::bubble(*bubble.own(3)));
        if(near)++bubbleRays;
    }
    CHECK(bubbleRays);
    // The closest public station wins even when another valid marker is in
    // view. Exercise real Poker2 with all eight available snapshots.
    const auto& poker2=W::stations[1];
    unsigned poker2Nearest=0;
    for(unsigned n=0;n<32;++n){
        float a=float(n)*glm::radians(360.f/32.f);auto foot=poker2.floor+2.f*glm::vec3{std::sin(a),0,std::cos(a)};
        auto cam=look(foot+height,poker2.floor+height);std::optional<O::Nearby> selected;
        for(unsigned i=0;i<8;++i)O::consider(selected,cam,foot,W::stations[i],pv);
        if(selected&&selected->title=="Poker 2")++poker2Nearest;
    }
    CHECK(poker2Nearest>0);
    std::cout<<"Poker 2 selected from all 8 actual stations: "<<poker2Nearest<<"/32 near approaches.\n";
    std::cout<<"Poker reservations, mixed reconnect/NPC, 4 card stations, Roulette and shared Bubble public projection PASS. "<<visible<<" authored visible approaches, "<<excluded<<" suppressed, Bubble "<<bubbleRays<<", "<<checks<<" checks.\n";
}
