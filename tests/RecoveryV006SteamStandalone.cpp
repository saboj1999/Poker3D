#define POKER3D_RECOVERY_V006_RUNTIME 1
#include "RecoveryQuizLoopback.h"
int main(){if(!SteamAPI_Init())return 2;const bool ok=Poker3D::Net::SteamRoom::loopbackTest(Poker3D::RecoveryQuiz::checkRecoveryV006Loopback);SteamAPI_Shutdown();return ok?0:1;}
