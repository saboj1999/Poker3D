#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace Poker3D::ArcadeHighScores {
enum class Variant : uint8_t { MidnightExpress=1, SinkABall, GoldenReturn, SkylineCircuit, HouseMouse, MidnightSquadron, VaultBreaker };
enum class Mode : uint8_t { Solo=1, Host=2 };
struct BoardKey {
    Variant variant{};
    uint16_t rules{};  // semantic scoring revision, NEVER release/build/asset version
    Mode mode{};
    bool operator==(const BoardKey&) const = default;
};
constexpr std::size_t topLimit=10;
constexpr std::size_t recordLimit=100000;
constexpr uint64_t claimSeconds=300;
constexpr uint64_t maxTimestamp=4102444800ULL; // 2100-01-01 UTC
inline bool valid(BoardKey key) {
    const auto id=static_cast<unsigned>(key.variant);
    return id>=1 && id<=7 && key.rules>0 && (key.mode==Mode::Solo || key.mode==Mode::Host);
}
inline uint64_t scoreLimit(BoardKey key) {
    if(!valid(key))return 0;
    // The actual existing Midnight contract caps an entire solo session but
    // sums separately capped ball scores in an online room. Keep boards distinct.
    if(key.variant==Variant::MidnightExpress)
        return key.mode==Mode::Solo ? 999999999ULL : 2999999997ULL;
    if(key.variant==Variant::HouseMouse&&key.rules==1)return 9999999ULL;
    // Future variants must pin their effective engine contract before adapter activation.
    return 9999999999ULL;
}
inline std::string_view label(Variant v) {
    switch(v) {
    case Variant::MidnightExpress:return "MIDNIGHT EXPRESS";
    case Variant::SinkABall:return "SINK-A-BALL";
    case Variant::GoldenReturn:return "GOLDEN RETURN";
    case Variant::SkylineCircuit:return "SKYLINE CIRCUIT";
    case Variant::HouseMouse:return "HOUSE MOUSE";
    case Variant::MidnightSquadron:return "MIDNIGHT SQUADRON";
    case Variant::VaultBreaker:return "VAULT BREAKER";
    }
    return "";
}
inline bool hexId(std::string_view s) {
    return s.size()==32 && std::all_of(s.begin(),s.end(),[](char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline bool ownerId(std::string_view s) {
    return s.size()==64 && std::all_of(s.begin(),s.end(),[](char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline std::optional<std::string> initials(std::string_view input) {
    if(input.size()!=3)return {};
    std::string out(input);
    for(char& c:out) {
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(c<'A'||c>'Z')return {};
    }
    return out;
}
enum class Status : uint8_t { NotQualified=1, Pending, Saved, Cancelled, Expired };
struct PublicScore { std::string initials; uint64_t score{}, utcSeconds{}; };
struct Receipt {
    std::string ticket; BoardKey board; uint64_t score{},utcSeconds{},expires{};
    Status status{}; bool fresh{}; std::optional<std::size_t> rank;
};
enum class Error { Invalid, NotAuthorized, Missing, Busy, Corrupt, Capacity, Io };
class StoreError : public std::runtime_error {
public:
    Error code;
    explicit StoreError(Error e,const char* message):std::runtime_error(message),code(e){}
};
enum class Lane { Live, Test };
std::filesystem::path defaultDataRoot(); // outside build; fails closed if no user-data location
class HostStore {
public:
    // Caller must use an absolute user-data root, not the game install directory.
    // Lane::Test is physically separate, so test fixtures never pollute live highscores.
    explicit HostStore(std::filesystem::path userDataRoot,Lane lane);
    // TRUSTED GAME ADAPTER ONLY. Never dispatch begin/complete on a client packet.
    // owner is a host-resolved 256-bit opaque principal, not a name/seat/IP.
    std::string begin(BoardKey key,std::string_view owner);
    Receipt complete(std::string_view run,std::string_view trustedOwner,uint64_t authoritativeFinalScore,uint64_t utcNow);
    void abandon(std::string_view run,std::string_view trustedOwner); // incomplete game, no result
    // Remote request may carry ONLY the ticket + initials/cancel. Owner must
    // come from authenticated transport, score/key/time never from that request.
    Receipt claim(std::string_view ticket,std::string_view authenticatedOwner,std::string_view entered,uint64_t utcNow);
    Receipt cancel(std::string_view ticket,std::string_view authenticatedOwner,uint64_t utcNow);
    std::vector<Receipt> resume(std::string_view authenticatedOwner,uint64_t utcNow);
    std::vector<PublicScore> leaderboard(BoardKey key,uint64_t utcNow) const;
private:
    struct Run { BoardKey key; std::string owner; };
    std::filesystem::path dir_;
    Lane lane_;
    std::map<std::string,Run> active_;
};
enum class InitialInput { Left,Right,Up,Down,Confirm,Cancel };
enum class EntryState { Editing,Confirm,Cancelled };
class InitialEditor {
    std::array<char,3> letters_{{'A','A','A'}};
    unsigned cursor_{};
    EntryState state_{EntryState::Editing};
public:
    unsigned cursor()const{return cursor_;}
    EntryState state()const{return state_;}
    std::string value()const{return {letters_.begin(),letters_.end()};}
    void key(InitialInput input) {
        if(state_!=EntryState::Editing)return;
        auto& c=letters_[cursor_];
        switch(input) {
        case InitialInput::Left:cursor_=(cursor_+2)%3;break;
        case InitialInput::Right:cursor_=(cursor_+1)%3;break;
        case InitialInput::Up:c=c=='Z'?'A':char(c+1);break;
        case InitialInput::Down:c=c=='A'?'Z':char(c-1);break;
        case InitialInput::Confirm:state_=EntryState::Confirm;break;
        case InitialInput::Cancel:state_=EntryState::Cancelled;break;
        }
    }
    bool type(char c) {
        if(state_!=EntryState::Editing)return false;
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(c<'A'||c>'Z')return false;
        letters_[cursor_]=c;if(cursor_<2)++cursor_;return true;
    }
};
}
