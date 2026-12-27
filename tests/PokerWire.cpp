#include "PokerWire.h"
#include <iostream>
#include <limits>

int main() {
    using namespace Poker3D::Net;
    Slots invites{{11,22,33}};
    if(invites.forPeer(0)!=capacity || invites.forPeer(44)!=capacity) return 1;
    auto priorHello=hello();
    if(static_cast<unsigned char>(hello()[3])!=0x3A) return 17;
    for(char previous : {char(0x2C), char(0x35), char(0x36), char(0x37), char(0x38), char(0x39)}) {
        priorHello[3]=previous;
        if(decodeHello(priorHello) || !otherProtocol(priorHello)) return 16;
    }
    if(!decodeHello(hello()) || decodeHello(hello()+"x") || otherProtocol("junk")) return 16;
    Room host{};
    host[0]={0,0,2,0,0,0,true};
    for(unsigned i=1;i<capacity;++i) {
        const auto slot=invites.forPeer(i*11);
        if(slot!=i) return 2;
        unsigned guest=capacity;
        if(!decodeAssign(assign(slot),guest)||guest!=i) return 3;
        auto input=Pose{float(i),.6f,-2.f,1.f,.75f,5,true};
        if(!decodePose(encodePose(input),host[slot])) return 4;
    }
    Room client{};
    if(!decodeRoom(encodeRoom(host),client)) return 5;
    for(unsigned i=0;i<capacity;++i)
        if(client[i].x!=host[i].x || !client[i].active || client[i].motion!=host[i].motion) return 6;
    host[2]={};
    if(!decodeRoom(encodeRoom(host),client) || client[2].active || !client[3].active) return 7;
    auto badVersion=encodeRoom(host);
    badVersion[3]=1;
    if(decodeRoom(badVersion,client) || decodeRoom(std::string_view(badVersion).substr(0,7),client)) return 8;
    auto badPose=host[1];badPose.y=std::numeric_limits<float>::infinity();
    Pose result{};
    if(decodePose(encodePose(badPose),result) || decodePose(encodePose({}),result)) return 9;
    SeatAuthority seats;
    SeatMap remote{};
    if(!decodeSeats(encodeSeats(seats.seats),remote) || remote!=standingSeats) return 10;
    unsigned seat=capacity;
    if(!decodeSeatRequest(encodeSeatRequest(2),seat) || seat!=2 ||
       !decodeSeatRequest(encodeSeatRequest(capacity),seat) || seat!=capacity) return 11;
    if(!seats.change(3,1) || seats.change(2,1) || seats.change(3,0) || !seats.change(0,2)) return 12;
    if(!decodeSeats(encodeSeats(seats.seats),remote) || remote!=SeatMap{2,capacity,capacity,1}) return 13;
    if(!seats.change(3,capacity) || !seats.change(2,1)) return 14;
    if(!decodeSeats(encodeSeats(seats.seats),remote) || remote!=SeatMap{2,capacity,1,capacity}) return 15;
    std::cout << "Poker wire: four slots, all guest pose echoes, despawn, malformed packets protocol version, seat contention, and seat recovery passed.\n";
}
