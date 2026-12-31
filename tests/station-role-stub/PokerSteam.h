#pragma once
// Signature-matched in-process source test transport; deliberately not the live Steam SDK.
#include "CasinoTableWire.h"
#include "ChessWire.h"
#include <functional>
namespace Poker3D::Net {
class SteamRoom {
    bool host_;unsigned slot_;
public:
    SteamRoom* other{};
    std::function<void(unsigned,const CasinoTableWire::Intent&)> cardIntent;
    std::function<void(const CasinoTableWire::State&)> cardState;
    std::function<void(unsigned,const chess::wire::Intent&)> chessIntent;
    std::function<void(const chess::RoomState&)> chessState;
    std::function<void(const chess::wire::HistoryChunk&)> chessHistory;
    SteamRoom(bool h,unsigned p):host_(h),slot_(p){}
    bool isHost()const{return host_;}unsigned slot()const{return slot_;}
    bool mixedEnabled()const{return false;}bool peerReady(unsigned p)const{return p<2;}
    void setCasinoTableHandlers(decltype(cardIntent) i,decltype(cardState) s){cardIntent=std::move(i);cardState=std::move(s);}
    void setChessHandlers(decltype(chessIntent) i,decltype(chessState) s,decltype(chessHistory) h){chessIntent=std::move(i);chessState=std::move(s);chessHistory=std::move(h);}
    bool sendCasinoTableIntent(const CasinoTableWire::Intent& i){
        auto v=CasinoTableWire::decodeIntent(CasinoTableWire::encodeIntent(i));
        if(!other||!v||!other->cardIntent)return false;other->cardIntent(slot_,*v);return true;
    }
    bool sendCasinoTableState(unsigned,const CasinoTableWire::State& s){
        auto v=CasinoTableWire::decodeState(CasinoTableWire::encodeState(s));
        if(!other||!v||!other->cardState)return false;other->cardState(*v);return true;
    }
    bool sendChessIntent(const chess::wire::Intent& i){
        auto v=chess::wire::decodeIntent(chess::wire::encodeIntent(i));
        if(!other||!v||!other->chessIntent)return false;other->chessIntent(slot_,*v);return true;
    }
    bool sendChessState(unsigned,const chess::RoomState& s){
        auto v=chess::wire::decodeState(chess::wire::encodeState(s));
        if(!other||!v||!other->chessState)return false;other->chessState(*v);return true;
    }
    bool sendChessHistory(unsigned,std::uint32_t,std::size_t,std::span<const chess::Move>){return true;}
};
}
