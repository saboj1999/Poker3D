#pragma once
#include "SlotGame.h"
#include "PokerWire.h"
#include <optional>
#include <type_traits>
namespace Poker3D::Slots::Wire {
// Reserved with release coordinator; no global protocol magic change in this
// independently reviewable component. Combined release must bump once.
inline constexpr auto intentMsg=static_cast<Net::Msg>(32),stateMsg=static_cast<Net::Msg>(33);
inline bool family(std::string_view p){return p.size()>=5&&p.substr(0,4)==Net::magic&&(static_cast<std::uint8_t>(p[4])==32||static_cast<std::uint8_t>(p[4])==33);}
// Wrong-direction, malformed, or wrong-recipient family packets are consumed,
// never forwarded to generic gameplay handlers.
template<class Handler>bool routeGuest(std::string_view p,unsigned authenticatedPeer,Handler&& f);
template<class Handler>bool routeHost(std::string_view p,unsigned ownPeer,Handler&& f);
namespace Detail {
template<class U>void put(std::string& s,U x){static_assert(std::is_unsigned_v<U>);for(unsigned i=0;i<sizeof(U);++i)s.push_back(static_cast<char>((x>>(i*8))&255u));}
template<class U>bool take(std::string_view& s,U& x){static_assert(std::is_unsigned_v<U>);if(s.size()<sizeof(U))return false;std::uint64_t n=0;for(unsigned i=0;i<sizeof(U);++i)n|=std::uint64_t(static_cast<std::uint8_t>(s[i]))<<(8*i);x=static_cast<U>(n);s.remove_prefix(sizeof(U));return true;}
}
inline constexpr std::size_t intentBytes=5+2+4*8+1+2,stateBytes=5+2+4*8+1+1+1+2+1+3+2+4;
inline std::string encode(const Intent& i){if(!valid(i))return {};using Detail::put;auto s=Net::begin(intentMsg);put(s,i.machine);put(s,i.round);put(s,i.sequence);put(s,i.token.peerGeneration);put(s,i.token.seatGeneration);put(s,static_cast<std::uint8_t>(i.action));put(s,i.stake);return s;}
inline std::optional<Intent> decodeIntent(std::string_view s){if(s.size()!=intentBytes||!Net::type(s,intentMsg))return {};using Detail::take;Intent x;std::uint8_t a{};if(!take(s,x.machine)||!take(s,x.round)||!take(s,x.sequence)||!take(s,x.token.peerGeneration)||!take(s,x.token.seatGeneration)||!take(s,a)||!take(s,x.stake)||!s.empty())return {};x.action=static_cast<Action>(a);return valid(x)?std::optional{x}:std::nullopt;}
inline std::string encode(const State& x){if(!valid(x))return {};using Detail::put;auto s=Net::begin(stateMsg);put(s,x.machine);put(s,x.round);put(s,x.revision);put(s,x.ownToken.peerGeneration);put(s,x.ownToken.seatGeneration);put(s,x.recipient);put(s,x.occupant);put(s,static_cast<std::uint8_t>(x.phase));put(s,x.ms);put(s,static_cast<std::uint8_t>(x.hasResult));for(auto r:x.reels)put(s,static_cast<std::uint8_t>(r));put(s,x.stake);put(s,x.gross);return s;}
inline std::optional<State> decodeState(std::string_view s){if(s.size()!=stateBytes||!Net::type(s,stateMsg))return {};using Detail::take;State x;std::uint8_t p{},res{};if(!take(s,x.machine)||!take(s,x.round)||!take(s,x.revision)||!take(s,x.ownToken.peerGeneration)||!take(s,x.ownToken.seatGeneration)||!take(s,x.recipient)||!take(s,x.occupant)||!take(s,p)||!take(s,x.ms)||!take(s,res)||res>1)return {};x.phase=static_cast<Phase>(p);x.hasResult=res;for(auto& r:x.reels){std::uint8_t n{};if(!take(s,n))return {};r=static_cast<Symbol>(n);}if(!take(s,x.stake)||!take(s,x.gross)||!s.empty())return {};return valid(x)?std::optional{x}:std::nullopt;}
template<class Handler>bool routeGuest(std::string_view p,unsigned authenticatedPeer,Handler&& f){if(!family(p))return false;if(authenticatedPeer<peers)if(const auto i=decodeIntent(p))f(authenticatedPeer,*i);return true;}
template<class Handler>bool routeHost(std::string_view p,unsigned ownPeer,Handler&& f){if(!family(p))return false;if(ownPeer<peers)if(const auto s=decodeState(p);s&&s->recipient==ownPeer)f(*s);return true;}
static_assert(intentBytes<512&&stateBytes<512);
}
