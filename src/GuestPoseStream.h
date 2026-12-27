#pragma once
#include "PokerWire.h"
#include <deque>
#include <utility>

namespace Poker3D::Net {
// Ordinary remote snapshots and exterior movement can still skip stale frames.
// Keep the ordered prerequisites for collision-sensitive interior movement, and
// the exact source/destination of scene transfers, on the reliable lane.
class GuestPoseStream {
    std::deque<std::string> checkpoints_;
    Pose last_{};
public:
    static constexpr size_t backlogLimit=96, burstLimit=8, steamBacklogBytes=8192;
    unsigned pending() const {return static_cast<unsigned>(checkpoints_.size());}
    static bool sameRoot(Pose a,Pose b) {return a.x==b.x && a.y==b.y && a.z==b.z;}
    bool needsCheckpoint(Pose next) const {
        return next.scene!=PoseScene::Legacy && (!last_.active || last_.scene!=next.scene ||
               (next.scene==PoseScene::Interior && !sameRoot(last_,next)));
    }
    void observe(Pose next) {last_=next;}
    bool enqueue(Pose next) {
        if(!valid(next) || !next.active || next.scene==PoseScene::Legacy) return false;
        auto packet=encodePose(next);
        if(checkpoints_.empty() || checkpoints_.back()!=packet) {
            if(checkpoints_.size()==backlogLimit) return false;
            checkpoints_.push_back(std::move(packet));
        }
        observe(next);
        return true;
    }
    template<class Send>
    bool flush(Send&& send) {
        for(size_t i=0;i<burstLimit && !checkpoints_.empty();++i) {
            if(!send(checkpoints_.front())) return false;
            checkpoints_.pop_front();
        }
        return checkpoints_.empty();
    }
};
// Retire only positions that were adopted. A cosmetic packet that beats a
// reliable path checkpoint to the host can fail geometry/portal admission;
// its higher message number must not poison those earlier checkpoints.
template<class Permit>
bool acceptGuestPose(std::int64_t message,Pose next,std::int64_t& accepted,Pose& prior,Permit&& permit) {
    if(message<=accepted || !permit(prior,next)) return false;
    prior=next; accepted=message; return true;
}
}
