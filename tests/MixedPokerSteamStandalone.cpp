#include "MixedPokerSteamCheck.h"
int main(){
    if(!SteamAPI_Init()||!SteamUtils()||SteamUtils()->GetAppID()!=480)return 2;
    const bool ok=Poker3D::Net::SteamRoom::mixedLoopbackTest();
    SteamAPI_Shutdown();
    return ok?0:1;
}
