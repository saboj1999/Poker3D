#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include "ChessRoom.h"
namespace Poker3D::WorldGameLabels {
inline constexpr float detailRange=12.f;
inline std::string status(bool active,std::optional<unsigned> available={}) {
    if(active)return "ACTIVE";
    if(!available)return {};
    if(!*available)return "Full";
    return std::to_string(*available)+" free";
}
inline std::string chessStatus(const chess::RoomState& s,bool solo) {
    if(!s.match||!s.revision)return {};
    if(s.phase==chess::Phase::Playing)return status(true);
    if(s.phase==chess::Phase::Finished)return "Complete";
    return status(false,solo?unsigned(!s.participants[0]):static_cast<unsigned>(std::count(s.participants.begin(),s.participants.end(),0)));
}
inline std::string label(std::string_view title,std::string_view detail,float distance) {
    std::string text(title);
    if(!detail.empty()&&std::isfinite(distance)&&distance>=0&&distance<=detailRange)text+=" | "+std::string(detail);
    return text;
}
}
