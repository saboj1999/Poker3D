#pragma once
// Private multi-machine authority core. Not connected to release transport,
// visuals or scene yet. Preserve existing one-machine Host default behavior.
#include "BubbleRoomHost.h"
#include <limits>
namespace Poker3D::BubbleMultiMachine {
using namespace BubbleRoom;
enum class Id:std::uint8_t { Existing=0,Crown=1,Personal=2 };
inline constexpr std::array<Id,3> ids{Id::Existing,Id::Crown,Id::Personal};
inline constexpr unsigned index(Id id){return static_cast<unsigned>(id);}
inline constexpr bool validId(Id id){return index(id)<ids.size();}
inline constexpr unsigned seatCount(Id id){return id==Id::Personal?1u:validId(id)?seats:0u;}
inline constexpr Serial namespaceSize=Serial(1)<<61;
inline constexpr Serial seed(Id id){return Serial(index(id))*namespaceSize;}
inline constexpr Serial ceiling(Id id){return seed(id)+namespaceSize-1;}
inline constexpr bool belongs(Id id,Serial v){return validId(id)&&v>seed(id)&&v<=ceiling(id);}
struct RoutedIntent {Id machine{};Intent intent{};};
struct RoutedState {Id machine{};OwnState state{};};
inline constexpr bool validIntent(const RoutedIntent& r) {
    const auto& i=r.intent;
    return validId(r.machine)&&BubbleRoom::validIntent(i)&&i.stand<seatCount(r.machine)&&
           belongs(r.machine,i.token.peerGeneration)&&
           (!i.token.seatGeneration||belongs(r.machine,i.token.seatGeneration));
}
inline bool validState(const RoutedState& r) {
    const auto& s=r.state;
    if(!validId(r.machine)||!belongs(r.machine,s.token.peerGeneration)||
       (s.stand!=noStand&&s.stand>=seatCount(r.machine))||
       (s.token.seatGeneration&&!belongs(r.machine,s.token.seatGeneration)))return false;
    for(unsigned i=seatCount(r.machine);i<seats;++i)if(s.occupants[i]!=noStand)return false;
    return !s.display.shooter||*s.display.shooter<seatCount(r.machine);
}
class HostBank {
    std::array<Host,ids.size()> machines_;
    static constexpr std::uint64_t add(std::uint64_t a,std::uint64_t b) {
        return b>UINT64_MAX-a?UINT64_MAX:a+b;
    }
    Host& m(Id id){return machines_[index(id)];}
    const Host& m(Id id)const{return machines_[index(id)];}
    bool busyElsewhere(Id id,unsigned p)const{
        for(const auto i:ids)if(i!=id&&m(i).busy(p))return true;
        return false;
    }
    template<class Other>auto exposure(Id id,unsigned p,Other&& other)const{
        auto total=static_cast<std::uint64_t>(other(p));
        for(const auto i:ids)if(i!=id)total=add(total,m(i).reservedGross(p));
        return total;
    }
public:
    explicit HostBank(Phase2::RoomPokerTables& wallet):machines_{{
        Host(wallet,seed(Id::Existing),ceiling(Id::Existing)),
        Host(wallet,seed(Id::Crown),ceiling(Id::Crown)),
        Host(wallet,seed(Id::Personal),ceiling(Id::Personal))}}{}
    // Authenticated room slot session must be admitted for all machines at once.
    // On the theoretical serial-exhaustion failure, roll back admitted sessions.
    bool connect(unsigned p){
        if(p>=seats)return false;
        for(auto i:ids)if(m(i).generation(p))return false;
        std::array<Serial,ids.size()> generation{};
        for(auto i:ids){
            generation[index(i)]=m(i).connect(p);
            if(!generation[index(i)]){
                for(auto j:ids)if(generation[index(j)])m(j).departResetSession(p,generation[index(j)]);
                return false;
            }
        }
        return true;
    }
    Serial generation(Id id,unsigned p)const{return validId(id)?m(id).generation(p):0;}
    // Authenticated connection's legacy-machine generation is the stable
    // room lifecycle token; per-machine token values are intentionally distinct.
    bool departResetSession(unsigned p,Serial existingGeneration){
        if(!existingGeneration||generation(Id::Existing,p)!=existingGeneration)return false;
        for(auto i:ids)if(!generation(i,p))return false;
        for(auto i:ids)if(!m(i).departResetSession(p,generation(i,p)))return false;
        return true; // caller then discards the real disconnected wallet, once.
    }
    std::optional<Id> seatedMachine(unsigned p)const{
        for(auto i:ids)if(m(i).stand(p))return i;
        return {};
    }
    std::optional<Id> reservedMachine(unsigned p)const{
        for(auto i:ids)if(m(i).reservedGross(p))return i;
        return {};
    }
    bool busy(unsigned p)const{
        return std::any_of(ids.begin(),ids.end(),[&](auto i){return m(i).busy(p);});
    }
    std::uint64_t reservedGross(unsigned p)const{
        std::uint64_t total=0;for(auto i:ids)total=add(total,m(i).reservedGross(p));return total;
    }
    std::optional<RoutedState> own(Id i,unsigned p)const{
        if(!validId(i))return {};
        auto s=m(i).own(p);return s?std::optional<RoutedState>{{i,*s}}:std::nullopt;
    }
    void forceLeave(unsigned p){for(auto i:ids)m(i).forceLeave(p);}
    template<class Permit,class Other>
    Status consume(unsigned p,const RoutedIntent& r,Tick now,Permit&& permit,Other&& other){
        if(!validIntent(r)||p>=seats)return Status::Invalid;
        auto allowed=[&](unsigned peer,unsigned stand){
            return !busyElsewhere(r.machine,peer)&&stand<seatCount(r.machine)&&permit(r.machine,peer,stand);
        };
        return m(r.machine).consume(p,r.intent,now,allowed,[&](unsigned peer){return exposure(r.machine,peer,other);});
    }
    template<class Permit,class Other,class Draw>
    bool tick(Tick now,Permit&& permit,Other&& other,Draw&& draw){
        bool all=true;
        for(auto i:ids){
            // A fault in one circuit cannot freeze another machine's clock;
            // preserve each host's fail-closed escrow exactly as before.
            const auto okay=m(i).tick(now,
                [&](unsigned p,unsigned stand){return !busyElsewhere(i,p)&&stand<seatCount(i)&&permit(i,p,stand);},
                [&](unsigned p){return exposure(i,p,other);},
                [&]{return draw(i);});
            all=okay&&all;
        }
        return all;
    }
};
}
