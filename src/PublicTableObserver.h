#pragma once
#include "PokerPhase2.h"
#include "CasinoTableWire.h"
#include "RouletteWire.h"
#include "BubbleRoomHost.h"
#include "TableWaypoints.h"
#include <array>
#include <optional>
#include <string>

namespace Poker3D::PublicTableObserver {
// Only a visual projection. Never an admission, ownership, wager, receipt or
// transport capability. Unknown snapshots must not be advertised as open.
enum class Seat { Open, Taken, Reserved };
using Seats=std::array<Seat,4>;
struct View {
    Seats seats{};
    std::string phase,summary;
    bool active{};
    bool operator==(const View&) const=default;
};
inline unsigned available(const View& v){return unsigned(std::count(v.seats.begin(),v.seats.end(),Seat::Open));}
inline std::string availability(const View& v){
    const auto free=available(v);
    return std::string(v.active?"ACTIVE | ":"")+(free?std::to_string(free)+" free":"Full");
}
inline const char* seatLabel(Seat s){
    return s==Seat::Open?"Open":s==Seat::Taken?"Taken":"Held";
}
inline std::string seatLine(const View& v){
    std::string result;
    for(unsigned i=0;i<v.seats.size();++i){
        if(i)result+=" | ";
        result+=std::to_string(i+1)+" "+seatLabel(v.seats[i]);
    }
    return result;
}
inline bool validStool(int stool){return stool>=0&&stool<4;}
inline void occupied(View& v,int stool){if(validStool(stool))v.seats[stool]=Seat::Taken;}
inline void reserved(View& v,int stool){if(validStool(stool)&&v.seats[stool]==Seat::Open)v.seats[stool]=Seat::Reserved;}
// Physical stools are from authenticated seat tags, or MixedPoker's public
// physicalStools. The per-hand snapshot can intentionally retain a stool
// after its owner stands. As in authority permitsSeatClaim, a still-connected
// participant's live dealt stool remains reserved even if folded/away.
// Mixed authority also retains departed participant bindings until completion;
// mark those hand positions held rather than advertise an unsafe claim.
inline std::optional<View> poker(const Phase2::Snapshot& s,const std::array<int,4>& physical,bool mixed=false){
    if(!s.revision)return {};
    View v;
    v.active=s.street>=Street::Preflop&&s.street<=Street::River;
    for(int stool:physical)occupied(v,stool);
    if(v.active)for(const auto& p:s.players)if(p.inHand&&(p.connected||mixed))reserved(v,p.handStool);
    switch(s.street){
    case Street::Preflop:v.phase="Pre-flop";break;
    case Street::Flop:v.phase="Flop";break;
    case Street::Turn:v.phase="Turn";break;
    case Street::River:v.phase="River";break;
    case Street::Complete:v.phase="Hand complete";break;
    default:v.phase="Waiting";break;
    }
    if(v.active)v.summary="Public pot "+std::to_string(s.pot);
    return v;
}
inline std::optional<View> cards(const CasinoTableWire::State& s){
    namespace CW=CasinoTableWire;
    if(!s.revision||!s.round)return {};
    View v;
    for(unsigned i=0;i<s.occupant.size();++i)if(s.occupant[i]!=CW::noTurn)occupied(v,int(i));
    v.active=s.phase==CW::Phase::Betting||s.phase==CW::Phase::Playing;
    switch(s.phase){
    case CW::Phase::Betting:v.phase="Bets open";break;
    case CW::Phase::Playing:v.phase="Cards in play";break;
    case CW::Phase::Resolved:v.phase="Round complete";break;
    default:v.phase="Waiting";break;
    }
    if(s.key.game==CW::Game::Blackjack&&s.dealerUp&&s.phase>=CW::Phase::Playing){
        const unsigned rank=2+(s.dealerUp-1)%13;
        v.summary=std::string("Dealer shows ")+(rank==14?"A":rank==13?"K":rank==12?"Q":rank==11?"J":std::to_string(rank));
    }
    return v;
}
inline std::optional<View> roulette(const RouletteWire::State& s){
    namespace RW=RouletteWire;
    if(!s.serial)return {};
    View v;
    for(auto stool:s.seat)if(stool<RW::seats)occupied(v,stool);
    v.active=s.phase==RouletteRound::Phase::Betting||s.phase==RouletteRound::Phase::Spinning;
    switch(s.phase){
    case RouletteRound::Phase::Betting:v.phase="Bets open";break;
    case RouletteRound::Phase::Spinning:v.phase="Wheel spinning";break;
    case RouletteRound::Phase::Result:v.phase="Round complete";break;
    default:v.phase="Waiting";break;
    }
    // Do not project the preselected pocket or outcome fields while spinning.
    if(s.phase==RouletteRound::Phase::Result&&s.pocket<=37)
        v.summary="Result "+RouletteOutcome::pocketText(s.pocket);
    return v;
}
inline std::optional<View> bubble(const BubbleRoom::OwnState& s){
    if(!s.token.peerGeneration||!s.version.round||!s.version.revision)return {};
    View v;
    for(unsigned i=0;i<s.occupants.size();++i)if(s.occupants[i]!=BubbleRoom::noStand)occupied(v,int(i));
    const auto& d=s.display;
    v.active=d.phase==BubbleSolo::Phase::Betting||d.phase==BubbleSolo::Phase::Shooter||d.phase==BubbleSolo::Phase::Rolling;
    v.phase=std::string(BubbleSolo::phaseLabel(d.phase));
    v.summary=d.point?"Point "+std::to_string(d.point):"Point off";
    if(d.phase==BubbleSolo::Phase::Result&&d.settledDice&&d.settledDice->valid())
        v.summary+=" | Roll "+std::to_string(d.settledDice->total());
    return v;
}
struct Nearby {std::string title; View view; float distance{};};
inline void consider(std::optional<Nearby>& selected,const TableWaypoints::View& camera,glm::vec3 feet,
                     const TableWaypoints::Station& station,const std::optional<View>& state){
    if(!state)return;
    const auto mark=TableWaypoints::locate(camera,feet,station);
    if(!mark||mark->distance>TableWaypoints::near||(selected&&selected->distance<=mark->distance))return;
    selected=Nearby{station.label,*state,mark->distance};
}
inline std::string caption(const Nearby& n){
    return "Watching "+n.title+" | "+n.view.phase+" | "+std::to_string(available(n.view))+" free";
}
}
