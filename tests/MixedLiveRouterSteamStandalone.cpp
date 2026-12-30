#include "MixedLiveRouterSteamCheck.h"
int main(){
    if(!SteamAPI_Init()||!SteamUtils()||SteamUtils()->GetAppID()!=480)return 2;
    const bool ok=Poker3D::Net::SteamRoom::mixedLiveRouterTest();
    SteamAPI_Shutdown();return ok?0:1;
}
