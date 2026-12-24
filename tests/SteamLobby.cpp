#include "LobbyPolicy.h"
#include <iostream>
#include <stdexcept>

int main() {
    using namespace Poker3D::Net;
    const auto need=[](bool v,const char* label){if(!v) throw std::runtime_error(label);};
    try {
        need(launchLobby("+connect_lobby 109775240012345678")==109775240012345678ull,"cold entry");
        need(launchLobby(" -console +connect_lobby \"109775240012345678\" ")==109775240012345678ull,"launch option quoting");
        need(!launchLobby("+connect_lobby -1")&&!launchLobby("+connect_lobby 10oops")&&
            !launchLobby("+connect_lobby")&&!launchLobby("--join 123")&&!launchLobby("+connect_lobby 18446744073709551616"),
            "reject malformed cold entry");
        const auto protocol=lobbyProtocol();
        need(validLobby("poker3d",protocol,"77",77,true,4,4),"admit at capacity");
        need(!validLobby("spacewar",protocol,"77",77,true,2,4)&&!validLobby("poker3d","999","77",77,true,2,4),
            "reject other App 480 game and protocol");
        need(!validLobby("poker3d",protocol,"77",88,true,2,4)&&!validLobby("poker3d",protocol,"77",77,false,2,4),
            "reject migrated or nonfriend host");
        need(!validLobby("poker3d",protocol,"77",77,true,5,4)&&!validLobby("poker3d",protocol,"77",77,true,2,8),
            "reject capacity mismatch");
        Slots seats{{11,0,33}};
        need(availableLobbySlot(seats,11,true,true)==1 && availableLobbySlot(seats,22,true,true)==2,"stable occupied/free");
        need(availableLobbySlot(seats,11,false,true)==capacity && availableLobbySlot(seats,11,true,false)==capacity,
            "reject friend-only or member-only even if previously slotted");
        seats.allowed[1]=22;
        need(availableLobbySlot(seats,44,true,true)==capacity,"full transport");
        std::cout<<"Steam lobby PASS: cold entry, title admission policy, identity, version, capacity.\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
