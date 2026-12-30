#pragma once
// Private payload contract only. The outer machine-tagged message family and
// negotiated PokerWire magic remain pending after the actual #56/#402 release
// order. Never route these bytes through the current live 40/41 handler.
#include "BubbleMultiMachine.h"
#include "BubbleRoomWire.h"
namespace Poker3D::BubbleMultiMachineWire {
using namespace BubbleMultiMachine;
namespace W=BubbleRoomWire;
inline std::string encodeIntent(const RoutedIntent& r){
    if(!validIntent(r))return {};
    const auto payload=W::encodeIntent(r.intent);
    return payload.empty()?std::string{}:std::string(1,char(index(r.machine)))+payload;
}
inline std::optional<RoutedIntent> decodeIntent(std::string_view bytes){
    if(bytes.empty()||bytes.size()>W::transportLimit)return {};
    const auto id=Id(std::uint8_t(bytes.front()));bytes.remove_prefix(1);
    const auto val=W::decodeIntent(bytes);
    if(!val)return {};
    RoutedIntent out{id,*val};
    return validIntent(out)?std::optional<RoutedIntent>{out}:std::nullopt;
}
inline std::string encodeState(const RoutedState& r){
    if(!validState(r))return {};
    const auto payload=W::encodeState(r.state);
    return payload.empty()||payload.size()+1>W::transportLimit?std::string{}:std::string(1,char(index(r.machine)))+payload;
}
inline std::optional<RoutedState> decodeStateFor(std::string_view bytes,Id expected,unsigned recipient,Serial generation){
    if(bytes.empty()||bytes.size()>W::transportLimit||!belongs(expected,generation))return {};
    const auto id=Id(std::uint8_t(bytes.front()));bytes.remove_prefix(1);
    if(id!=expected)return {};
    const auto s=W::decodeStateFor(bytes,recipient,generation);
    if(!s)return {};
    RoutedState out{id,*s};
    return validState(out)?std::optional<RoutedState>{out}:std::nullopt;
}
}
