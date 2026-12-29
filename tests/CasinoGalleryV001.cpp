#include "CasinoGalleryV001.h"
#include <cassert>
#include <cmath>
#include <iostream>
namespace G=Poker3D::CasinoGalleryV001;
int main(int argc,char** argv){
 assert(G::mounts.size()==5&&G::pins.size()==14&&G::reviewedShell.bytes==905476);
 unsigned scaled=0;for(const auto& m:G::mounts){assert(m.width>0&&m.height>0&&m.depth<=.055001f);if(m.faceScale>1.f){assert(std::abs(m.faceScale-1.15f)<.00001f&&std::abs(m.shellPosition.y-m.height*.5f-1.3095f)<.00001f);++scaled;}}assert(scaled==4);
 assert(argc==3);assert(G::filesPresent(argv[1])==(std::string(argv[2])=="1"));
 std::cout<<"Five exact static mounts; runtime presence gate as expected. PASS\n";
}
