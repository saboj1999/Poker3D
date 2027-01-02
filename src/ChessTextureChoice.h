#pragma once
// Local cosmetic only. No chess room, wallet, authority, move or wire state.
#include <array>
#include <filesystem>
#include <cstdint>
#include <string>
#include <string_view>
namespace Poker3D::ChessTexture {
enum class Finish : std::uint8_t { Original=0, Reserve, Emerald, Wood };
inline constexpr std::array<std::string_view,4> labels{"House","Reserve","Emerald Salon","Carved Wood"};
inline constexpr std::array<std::string_view,4> prefixes{"house","reserve","emerald","wood"};
inline constexpr unsigned count=labels.size();
inline constexpr bool valid(Finish f){return static_cast<unsigned>(f)<count;}
inline constexpr std::string_view label(Finish f){return valid(f)?labels[static_cast<unsigned>(f)]:labels[0];}
inline std::string modelPath(Finish f,std::string_view name){
    if(!valid(f))return {};
    std::string directory="assets/models/casino-chess-set/";
    return directory+std::string(prefixes[static_cast<unsigned>(f)])+"-"+std::string(name)+"-caldera.glb";
}
inline constexpr std::array<std::string_view,12> pieces{
    "white-pawn","white-knight","white-bishop","white-rook","white-queen","white-king",
    "black-pawn","black-knight","black-bishop","black-rook","black-queen","black-king"
};
inline constexpr unsigned index(int signedPiece){
    return signedPiece>=1&&signedPiece<=6?static_cast<unsigned>(signedPiece-1):
        signedPiece<=-1&&signedPiece>=-6?static_cast<unsigned>(5-signedPiece):pieces.size();
}
struct Pin{Finish finish;const char* path;unsigned bytes;};
inline constexpr std::array<Pin,81> pins{{
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-bishop-caldera.glb",53740u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-king-caldera.glb",71596u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-knight-caldera.glb",64932u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-pawn-caldera.glb",33368u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-queen-caldera.glb",71580u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-black-rook-caldera.glb",75444u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-board-caldera.glb",105572u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-bishop-caldera.glb",53728u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-king-caldera.glb",71584u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-knight-caldera.glb",64920u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-pawn-caldera.glb",33356u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-queen-caldera.glb",71568u},
    {Finish::Reserve,"assets/models/casino-chess-set/reserve-white-rook-caldera.glb",75432u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-dark-brown-joinery.png",82u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-black-walnut.png",58480u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-burgundy-felt.png",82u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-ivory-enamel.png",7942u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-mineral-dark-tile.png",52060u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-mineral-light-tile.png",56874u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-reserve-obsidian-ceramic.png",7169u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-signature-polished-champagne-gold.png",83u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-bishop.png",7113u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-king.png",7782u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-knight.png",7016u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-pawn.png",7232u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-queen.png",7019u},
    {Finish::Reserve,"assets/textures/wh-chess-v005-underside-seal-rook.png",7210u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-bishop-caldera.glb",53736u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-king-caldera.glb",71596u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-knight-caldera.glb",64928u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-pawn-caldera.glb",33364u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-queen-caldera.glb",71580u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-black-rook-caldera.glb",75440u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-board-caldera.glb",105592u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-bishop-caldera.glb",53736u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-king-caldera.glb",71592u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-knight-caldera.glb",64928u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-pawn-caldera.glb",33364u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-queen-caldera.glb",71576u},
    {Finish::Emerald,"assets/models/casino-chess-set/emerald-white-rook-caldera.glb",75440u},
    {Finish::Emerald,"assets/textures/wh-chess-finish-v001-emerald-alabaster.png",6320u},
    {Finish::Emerald,"assets/textures/wh-chess-finish-v001-emerald-graphite.png",6413u},
    {Finish::Emerald,"assets/textures/wh-chess-finish-v001-emerald-jade-tile.png",33362u},
    {Finish::Emerald,"assets/textures/wh-chess-finish-v001-emerald-parchment-tile.png",36342u},
    {Finish::Emerald,"assets/textures/wh-chess-finish-v001-emerald-smoked-walnut.png",34340u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-dark-brown-joinery.png",82u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-reserve-burgundy-felt.png",82u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-signature-polished-champagne-gold.png",83u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-bishop.png",7113u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-king.png",7782u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-knight.png",7016u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-pawn.png",7232u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-queen.png",7019u},
    {Finish::Emerald,"assets/textures/wh-chess-v005-underside-seal-rook.png",7210u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-bishop-caldera.glb",53732u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-king-caldera.glb",71588u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-knight-caldera.glb",64924u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-pawn-caldera.glb",33360u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-queen-caldera.glb",71572u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-black-rook-caldera.glb",75436u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-board-caldera.glb",105560u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-bishop-caldera.glb",53724u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-king-caldera.glb",71584u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-knight-caldera.glb",64916u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-pawn-caldera.glb",33352u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-queen-caldera.glb",71568u},
    {Finish::Wood,"assets/models/casino-chess-set/wood-white-rook-caldera.glb",75428u},
    {Finish::Wood,"assets/textures/wh-chess-finish-v002-carved-maple.png",184274u},
    {Finish::Wood,"assets/textures/wh-chess-finish-v002-carved-walnut.png",184071u},
    {Finish::Wood,"assets/textures/wh-chess-finish-v002-maple-square.png",203212u},
    {Finish::Wood,"assets/textures/wh-chess-finish-v002-oiled-walnut-frame.png",186259u},
    {Finish::Wood,"assets/textures/wh-chess-finish-v002-walnut-square.png",196965u},
    {Finish::Wood,"assets/textures/wh-chess-v005-dark-brown-joinery.png",82u},
    {Finish::Wood,"assets/textures/wh-chess-v005-reserve-burgundy-felt.png",82u},
    {Finish::Wood,"assets/textures/wh-chess-v005-signature-polished-champagne-gold.png",83u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-bishop.png",7113u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-king.png",7782u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-knight.png",7016u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-pawn.png",7232u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-queen.png",7019u},
    {Finish::Wood,"assets/textures/wh-chess-v005-underside-seal-rook.png",7210u},
}};
inline bool filesPresent(Finish finish,const std::filesystem::path& root="."){
    if(!valid(finish))return false;
    if(finish==Finish::Original)return true;
    for(const auto& pin:pins)if(pin.finish==finish){
        std::error_code ec;const auto file=root/pin.path;
        const auto status=std::filesystem::symlink_status(file,ec);
        if(ec||!std::filesystem::is_regular_file(status)||std::filesystem::file_size(file,ec)!=pin.bytes||ec)return false;
    }
    return true;
}
// Release-before-use. Held T on sit, focus regain, or modal close never cycles.
class Edge {
    bool armed_=false,seenFrame_=false;
    std::uint64_t lastFrame_{};
public:
    bool sample(bool down,bool eligible){
        if(!eligible){armed_=false;return false;}
        if(!down){armed_=true;return false;}
        if(!armed_)return false;
        armed_=false;return true;
    }
    bool sampleAt(std::uint64_t frame,bool down,bool eligible){
        if(!seenFrame_||frame!=lastFrame_+1)armed_=false;
        seenFrame_=true;lastFrame_=frame;return sample(down,eligible);
    }
    void reset(){armed_=false;seenFrame_=false;lastFrame_=0;}
};
class Choice {
    Finish active_=Finish::Original;
public:
    Finish active()const{return active_;}
    template<class Apply> bool cycle(Apply apply){
        // A missing variant never displaces the current complete set.
        for(unsigned step=1;step<count;++step){
            const auto candidate=static_cast<Finish>((static_cast<unsigned>(active_)+step)%count);
            if(apply(candidate)){active_=candidate;return true;}
        }
        return false;
    }
};
}
