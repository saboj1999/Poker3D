#include "../src/RoulettePresentation.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Poker3D;
namespace fs=std::filesystem;
int main() {
    // Run inside an empty temporary fixture directory, never a runtime.
    assert(!fs::exists("assets"));
    constexpr std::array families{"A-heritage","B-deco","C-reserve"};
    constexpr std::array colors{"ivory","red","blue","emerald","violet","charcoal","plum","amber","rose","porcelain"};
    const auto filename=[](const char* folder,const char* color,const char* side) {
        return std::string(folder && *folder ? "chip-looks/" : "")+(folder?folder:"")+
            (folder && *folder?"/":"")+"poker3d-chip-"+color+"-"+side+".png";
    };
    auto write=[&](const std::string& fn) {const auto path=fs::path("assets/textures")/fn;fs::create_directories(path.parent_path());std::ofstream(path).put('x');};
    for(auto family:families) for(auto color:colors) for(auto side:{"face","side"}) write(filename(family,color,side));
    for(unsigned i=0;i<6;++i) for(auto side:{"face","side"}) write(filename("",colors[i],side));
    Caldera::Engine::Engine e;
    ChipLookTextures tex(e);
    unsigned checked=0;
    for(unsigned family=1;family<4;++family) {
        auto look=static_cast<ChipLook>(family);
        assert(tex.ready(look));
        for(unsigned i=0;i<colors.size();++i) {
            const auto pair=tex.getForDenomination(look,ChipLookTextures::denominations[i]);
            assert(e.loaded.at(pair[0])==filename(families[family-1],colors[i],"face"));
            assert(e.loaded.at(pair[1])==filename(families[family-1],colors[i],"side"));
            if(i<6) assert(pair==tex.get(look,i));
            checked+=2;
        }
        assert(tex.get(look,9)==tex.get(look,5)); // no reinterpretation of legacy index
    }
    for(unsigned i=0;i<6;++i) {
        const auto pair=tex.getForDenomination(ChipLook::Standard,ChipLookTextures::denominations[i]);
        assert(e.loaded.at(pair[0])==filename("",colors[i],"face"));
        assert(e.loaded.at(pair[1])==filename("",colors[i],"side"));
        checked+=2;
    }
    for(unsigned i=6;i<10;++i)
        assert(tex.getForDenomination(ChipLook::Standard,ChipLookTextures::denominations[i])==
               tex.getForDenomination(ChipLook::Deco,ChipLookTextures::denominations[i]));
    assert(e.loaded.size()==72);
    assert(tex.getForDenomination(static_cast<ChipLook>(255),500)==tex.getForDenomination(ChipLook::Deco,500));
    bool invalid=false;
    try {tex.getForDenomination(ChipLook::Heritage,501);} catch(const std::invalid_argument&) {invalid=true;}
    assert(invalid);
    // Actual current roulette renderer consumes each actual valid stack code
    // by amount, not by a cosmetic colour bucket. No rule/wire changes.
    Caldera::Engine::Engine rendered;
    RoulettePresentation::Chips display;
    RoulettePresentation::Stakes stakes{};
    constexpr auto rouletteCount=RouletteRound::chipAmounts.size();
    for(unsigned code=1;code<=RouletteRound::chipAmounts.size();++code)
        assert(stakes[0][0].push(code));
    std::array<ChipLook,4> looks{ChipLook::Heritage,ChipLook::Standard,ChipLook::Standard,ChipLook::Standard};
    display.update(rendered,stakes,0,looks);
    assert(display.count()==rouletteCount && rendered.objects.size()==2*rouletteCount);
    for(unsigned i=0;i<rouletteCount;++i) {
        assert(display.denomination(0,0,i)==ChipLookTextures::denominations[i]);
        assert(rendered.loaded.at(rendered.objects[2*i].texture)==filename(families[0],colors[i],"face"));
        assert(rendered.loaded.at(rendered.objects[2*i+1].texture)==filename(families[0],colors[i],"side"));
    }
    looks[0]=ChipLook::Reserve;
    display.update(rendered,stakes,0,looks);
    assert(display.count()==rouletteCount && rendered.objects.size()==2*rouletteCount);
    for(unsigned i=0;i<rouletteCount;++i)
        assert(rendered.loaded.at(rendered.objects[2*i].texture)==filename(families[1],colors[i],"face"));
    // The second playable table uses the same House policy. Reserve sprites
    // remain installed/validated; do not render them at either live table.
    Caldera::Engine::Engine otherTable;
    RoulettePresentation::Chips otherDisplay;
    otherDisplay.update(otherTable,stakes,1,looks);
    assert(otherDisplay.count()==rouletteCount);
    for(unsigned i=0;i<rouletteCount;++i)
        assert(otherTable.loaded.at(otherTable.objects[2*i].texture)==filename(families[1],colors[i],"face"));
    auto malformed=stakes;
    malformed[0][0].packed[0]|=15u;
    display.update(rendered,malformed,0,looks);
    assert(display.count()==rouletteCount && display.denomination(0,0,0)==1);
    // Missing one high side must not invalidate existing family, nor a second
    // high denomination. Missing low family still falls back to Standard.
    fs::remove(fs::path("assets/textures")/filename(families[0],colors[6],"side"));
    Caldera::Engine::Engine partial;
    ChipLookTextures fallback(partial);
    assert(fallback.ready(ChipLook::Heritage));
    assert(fallback.getForDenomination(ChipLook::Heritage,500)==fallback.get(ChipLook::Heritage,5));
    auto other=fallback.getForDenomination(ChipLook::Heritage,1000);
    assert(partial.loaded.at(other[0])==filename(families[0],colors[7],"face"));
    partial.fail=filename(families[2],colors[8],"side");
    assert(fallback.getForDenomination(ChipLook::Reserve,5000)==fallback.get(ChipLook::Reserve,5));
    assert(fallback.ready(ChipLook::Reserve));
    fs::remove(fs::path("assets/textures")/filename(families[1],colors[0],"side"));
    Caldera::Engine::Engine missing;
    ChipLookTextures missingFamily(missing);
    assert(!missingFamily.ready(ChipLook::Deco));
    assert(missingFamily.getForDenomination(ChipLook::Deco,1)==missingFamily.get(ChipLook::Standard,0));
    std::cout<<"High chip exact source filenames: "<<checked<<" face/side mappings; Standard high Deco fallback, legacy indices, missing/failed pairs, malformed value PASS\n";
}
