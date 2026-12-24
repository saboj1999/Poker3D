#include "PokerMenus.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
void require(bool value) { if (!value) std::exit(1); }
int main() {
    std::uint64_t id=42;
    require(parseMenuSteamId("76561197960265731",id));
    require(id==76561197960265731ull);
    require(!parseMenuSteamId("76561197960265728",id));
    require(id==76561197960265731ull);
    require(!parseMenuSteamId("7656119796026573x",id));
    require(!parseMenuSteamId(" 76561197960265731",id));
    require(!parseMenuSteamId("1234567",id));
    std::vector<std::uint64_t> ids;
    require(validateMenuSteamIds({"76561197960265731","","76561197960265732"},true,ids)==MenuIdError::None);
    require(ids==std::vector<std::uint64_t>{76561197960265731ull,76561197960265732ull});
    require(validateMenuSteamIds({"76561197960265731","76561197960265731",""},true,ids)==MenuIdError::Duplicate && ids.empty());
    require(validateMenuSteamIds({"","",""},true,ids)==MenuIdError::Missing && ids.empty());
    require(validateMenuSteamIds({"76561197960265732","",""},false,ids)==MenuIdError::None && ids.size()==1);
    require(validateMenuSteamIds({"76561197960265732","bad",""},true,ids)==MenuIdError::Invalid && ids.empty());
    std::cout << "PASS: SteamID parsing, distinct invitations, optional blanks, invalid/empty rejection.\n";
}