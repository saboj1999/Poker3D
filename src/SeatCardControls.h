#pragma once
#include <utility>

namespace Poker3D {
// A key held while away must be released before it can open a camera again.
struct SeatCardControls {
    std::pair<bool,bool> update(bool enabled,bool own,bool board) {
        return {filter(enabled,own,ownBlocked_),filter(enabled,board,boardBlocked_)};
    }
private:
    bool ownBlocked_=false, boardBlocked_=false;
    static bool filter(bool enabled,bool held,bool& blocked) {
        if(!held) blocked=false;
        else if(!enabled) blocked=true;
        return enabled && held && !blocked;
    }
};
}
