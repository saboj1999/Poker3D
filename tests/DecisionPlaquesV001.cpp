#include "../src/CasinoDecisionPlaques.h"
#include <cassert>
#include <fstream>
#include <iostream>
namespace D=Poker3D::CasinoDecisionPlaques;
int main(int argc,char** argv){
 assert(argc==2);
 std::filesystem::path root=argv[1];
 auto file=[&](const char* p,std::uintmax_t size){auto f=root/p;std::filesystem::create_directories(f.parent_path());std::ofstream out(f,std::ios::binary);assert(size);out.seekp(size-1);out.put(0);};
 assert(!D::filesPresent(root));file(D::assets[0].path,D::assets[0].bytes);
 bool failed=false;try {D::filesPresent(root);}catch(const std::runtime_error&) {failed=true;}assert(failed);
 for(auto& a:D::assets) file(a.path,a.bytes);
 for(auto n:{496316u,839600u,905476u}) {file("assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",n);assert(D::filesPresent(root));}
 file("assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb",3);
 failed=false;try{D::filesPresent(root);}catch(const std::runtime_error&){failed=true;}assert(failed);
 for(auto& mount:D::mounts) {assert(mount.shellPosition.y>1.87f&&mount.shellPosition.y<1.89f);}
 std::cout<<"Decision plaque optional runtime/partial rejection and all three audited shell lengths PASS\n";
}
