#pragma once
namespace Poker3D {
// Common gameplay keys and mouse are not an input owner while a room pause
// menu is active or the window is unfocused. Synthetic GLFW releases in those
// states do not count. Consume the first real focused neutral frame, then
// permit a genuinely fresh press. Title/menu/raw dedicated modal handlers
// continue to own their input separately; timers/settlement are unaffected.
class GameplayReleaseFence {
    bool blocked_=false, rearmed_=false;
public:
    template<class Neutral>
    bool sample(bool inRoom,bool focused,bool pauseOpen,Neutral neutral) {
        rearmed_=false;
        if(!inRoom || !focused || pauseOpen) {blocked_=true;return false;}
        if(blocked_) {
            if(neutral()){blocked_=false;rearmed_=true;}
            return false;
        }
        return true;
    }
    bool rearmed() const {return rearmed_;}
};
}
