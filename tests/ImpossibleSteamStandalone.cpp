#include "ImpossibleSteamCheck.h"
int main(){if(!SteamAPI_Init())return 2;bool ok=Poker3D::Net::SteamRoom::impossibleLoopbackTest();SteamAPI_Shutdown();return ok?0:1;}
