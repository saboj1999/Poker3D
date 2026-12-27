#pragma once
namespace Poker3D {
// A modal owner can suppress an input group until a real focused neutral
// sample. Unfocused GLFW key releases do not re-arm gameplay.
class NeutralInputRelease {
    bool blocked_=false;
public:
    void suppress() { blocked_=true; }
    bool ready(bool focused,bool held) {
        if(blocked_ && focused && !held) blocked_=false;
        return !blocked_;
    }
};
}
