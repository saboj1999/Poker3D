#pragma once
#include "ChessRoom.h"
#include "PokerWire.h"

namespace chess::wire {
namespace net=Poker3D::Net;
static_assert(net::capacity==roomCapacity);
inline constexpr auto request=static_cast<net::Msg>(27), snapshot=static_cast<net::Msg>(28), historyPacket=static_cast<net::Msg>(29);
inline constexpr std::size_t packetBound=256, intentSize=22;
enum class Action : std::uint8_t { Sit,Stand,MovePiece,Rematch };
struct Intent {
    Action action{};
    std::uint32_t match{},revision{},sequence{};
    int color{};
    Move move{};
};
inline void put(std::string& s,std::uint64_t x,unsigned bytes=1) {
    for(unsigned i=0;i<bytes;++i)s.push_back(static_cast<char>((x>>(i*8u))&255u));
}
inline std::uint64_t take(std::string_view& v,unsigned bytes=1) {
    std::uint64_t x=0;
    for(unsigned i=0;i<bytes;++i)x|=std::uint64_t(static_cast<unsigned char>(v[i]))<<(i*8u);
    v.remove_prefix(bytes);return x;
}
inline int takeSquare(std::string_view& v) {const auto a=take(v);return a==255?-1:static_cast<int>(a);}
inline void putSquare(std::string& s,int sq) {put(s,sq<0?255u:static_cast<unsigned>(sq));}
inline bool validSquare(int a){return a>=0 && a<64;}
inline bool validPromotion(Piece p){return p==Piece::Queen || p==Piece::Rook || p==Piece::Bishop || p==Piece::Knight;}
inline bool validMove(Move m) {return validSquare(m.from) && validSquare(m.to) && m.from!=m.to && validPromotion(m.promotion);}
inline void putMove(std::string& s,Move m){putSquare(s,m.from);putSquare(s,m.to);put(s,static_cast<unsigned>(m.promotion));}
inline Move takeMove(std::string_view& v) {
    const auto f=takeSquare(v), t=takeSquare(v);
    return {f,t,static_cast<Piece>(take(v))};
}
inline bool family(std::string_view s) {
    auto copy=s;
    auto other=s;
    return net::type(copy,request)||net::type(other,snapshot)||net::type(s,historyPacket);
}
inline std::string encodeIntent(const Intent& i) {
    auto s=net::begin(request);
    put(s,static_cast<unsigned>(i.action));put(s,i.match,4);put(s,i.revision,4);put(s,i.sequence,4);
    put(s,static_cast<unsigned>(i.color));putMove(s,i.move);
    return s;
}
inline std::optional<Intent> decodeIntent(std::string_view s) {
    if(s.size()!=intentSize || !net::type(s,request))return {};
    Intent i{};
    const auto action=take(s);
    if(action>static_cast<unsigned>(Action::Rematch))return {};
    i.action=static_cast<Action>(action);
    i.match=static_cast<std::uint32_t>(take(s,4));i.revision=static_cast<std::uint32_t>(take(s,4));
    i.sequence=static_cast<std::uint32_t>(take(s,4));i.color=static_cast<int>(take(s));i.move=takeMove(s);
    if(!i.match || !i.revision || !i.sequence || i.color>1)return {};
    if(i.action==Action::MovePiece ? !validMove(i.move) : (i.move.from!=-1 || i.move.to!=-1 || i.move.promotion!=Piece::Queen))return {};
    if(i.action!=Action::Sit && i.color!=0)return {};
    return i;
}
inline std::string encodeState(const RoomState& x) {
    auto s=net::begin(snapshot);
    put(s,x.match,4);put(s,x.revision,4);put(s,x.plyCount,2);
    for(auto p:x.participants)put(s,p);
    for(auto p:x.seats)put(s,p);
    put(s,x.whiteToMove);put(s,static_cast<unsigned>(x.phase));put(s,static_cast<unsigned>(x.finish));
    put(s,static_cast<unsigned>(x.outcome));put(s,x.rematchMask);putSquare(s,x.checkSquare);putMove(s,x.lastMove);
    for(auto p:x.board)s.push_back(std::bit_cast<char>(p));
    for(unsigned k=0;k<64;++k)if(x.legal[k]){put(s,k);put(s,x.legal[k],8);}
    return s;
}
inline std::optional<RoomState> decodeState(std::string_view s) {
    // The fixed part is 92 bytes including header; at most 16 legal origins.
    constexpr std::size_t fixedBytes=5+8+2+4+6+3+64;
    static_assert(fixedBytes+16*9<=packetBound);
    if(s.size()<fixedBytes || s.size()>fixedBytes+16*9 || (s.size()-fixedBytes)%9 || !net::type(s,snapshot))return {};
    RoomState x{};
    x.match=static_cast<std::uint32_t>(take(s,4));x.revision=static_cast<std::uint32_t>(take(s,4));
    x.plyCount=static_cast<std::uint16_t>(take(s,2));
    for(auto& p:x.participants)p=static_cast<Player>(take(s));
    for(auto& p:x.seats)p=static_cast<Player>(take(s));
    const auto white=take(s), phase=take(s), finish=take(s), outcome=take(s), mask=take(s);
    x.checkSquare=takeSquare(s);x.lastMove=takeMove(s);
    if(!x.match || !x.revision || white>1 || phase>static_cast<unsigned>(Phase::Finished) ||
       finish>static_cast<unsigned>(Finish::BlackDisconnected) ||
       outcome>static_cast<unsigned>(Outcome::ThreefoldRepetition) || mask>3 ||
       (x.checkSquare!=-1&&!validSquare(x.checkSquare)) ||
       (!validMove(x.lastMove) && (x.lastMove.from!=-1||x.lastMove.to!=-1||x.lastMove.promotion!=Piece::Queen)))return {};
    x.whiteToMove=white!=0;x.phase=static_cast<Phase>(phase);x.finish=static_cast<Finish>(finish);
    if(x.plyCount>maxHistoryPly || x.whiteToMove!=(x.plyCount%2==0) ||
       (x.plyCount==0)!=(x.lastMove.from==-1) || (x.phase==Phase::Waiting && x.plyCount))return {};
    x.outcome=static_cast<Outcome>(outcome);x.rematchMask=static_cast<std::uint8_t>(mask);
    if((x.participants[0] && x.participants[0]==x.participants[1]) ||
       (x.phase==Phase::Playing && (!x.participants[0] || !x.participants[1])) ||
       (x.phase==Phase::Waiting && x.participants[0] && x.participants[1]) ||
       (x.phase==Phase::Finished)!=(x.finish!=Finish::None) ||
       (x.finish==Finish::Rules)!=(x.outcome!=Outcome::Ongoing) ||
       (x.phase!=Phase::Finished && mask) ||
       (x.finish==Finish::WhiteDisconnected && (x.participants[0] || !x.participants[1])) ||
       (x.finish==Finish::BlackDisconnected && (x.participants[1] || !x.participants[0])))return {};
    for(unsigned i=0;i<2;++i)if((x.participants[i] && !validPlayer(x.participants[i])) ||
        (x.seats[i] && x.seats[i]!=x.participants[i]) || ((mask & (1ULL<<i)) && !x.seats[i]))return {};
    unsigned kings[2]={},men[2]={};
    for(auto& p:x.board) {
        p=std::bit_cast<std::int8_t>(s.front());s.remove_prefix(1);
        if(p < -6 || p > 6)return {};
        if(p!=0){const auto i=p>0?0u:1u;++men[i];if(p==6||p==-6)++kings[i];}
    }
    if(kings[0]!=1 || kings[1]!=1 || men[0]>16 || men[1]>16 ||
       (x.checkSquare>=0 && x.board[static_cast<unsigned>(x.checkSquare)]!=(x.whiteToMove?6:-6)))return {};
    if(x.phase!=Phase::Playing && !s.empty())return {};
    while(!s.empty()) {
        const auto k=static_cast<unsigned>(take(s));
        const auto legal=take(s,8);
        if(k>=64 || x.legal[k] || !legal || (legal & (1ULL<<k)) ||
           (x.whiteToMove?x.board[k]<=0:x.board[k]>=0))return {};
        x.legal[k]=legal;
    }
    return x;
}

inline constexpr std::size_t historyHeaderBytes=11, historyMovesPerPacket=80;
static_assert(historyHeaderBytes+3*historyMovesPerPacket<=packetBound);
struct HistoryChunk {
    std::uint32_t match{};
    std::uint16_t first{};
    std::vector<Move> moves;
};
inline std::string encodeHistory(std::uint32_t match,std::size_t first,std::span<const Move> moves) {
    if(!match || first>=maxHistoryPly || moves.empty() || moves.size()>historyMovesPerPacket ||
       moves.size()>maxHistoryPly-first)return {};
    auto s=net::begin(historyPacket);
    put(s,match,4);put(s,first,2);
    for(const Move m:moves) {if(!validMove(m))return {};putMove(s,m);}
    return s;
}
inline std::optional<HistoryChunk> decodeHistory(std::string_view s) {
    if(s.size()<historyHeaderBytes+3 || s.size()>historyHeaderBytes+3*historyMovesPerPacket ||
       (s.size()-historyHeaderBytes)%3 || !net::type(s,historyPacket))return {};
    HistoryChunk chunk;
    chunk.match=static_cast<std::uint32_t>(take(s,4));
    chunk.first=static_cast<std::uint16_t>(take(s,2));
    if(!chunk.match || chunk.first>=maxHistoryPly || s.size()/3>maxHistoryPly-chunk.first)return {};
    chunk.moves.reserve(s.size()/3);
    while(!s.empty()) {
        const auto m=takeMove(s);
        if(!validMove(m))return {};
        chunk.moves.push_back(m);
    }
    return chunk;
}
}
