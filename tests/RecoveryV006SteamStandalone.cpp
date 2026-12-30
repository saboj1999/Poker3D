#define POKER3D_RECOVERY_V006_RUNTIME 1
#include "RecoveryQuizLoopback.h"
int main(){if(!SteamAPI_Init())return 2;const bool ok=Poker3D::Net::SteamRoom::loopbackTest([](auto& room,auto& sockets,const auto& links){return Poker3D::RecoveryQuiz::checkRecoveryV006Loopback(room,sockets,links)&&Poker3D::RecoveryQuiz::checkJointQuizGateLoopback(room,sockets,links);});SteamAPI_Shutdown();return ok?0:1;}
