#include <Caldera/Engine/Caldera.h>
#include "BubbleMultiRuntimeVisual.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace Poker3D;
 assert(!BubbleMultiAssetGate::exact());
 Caldera::Engine::Engine e;BubbleMultiRuntimeVisual::Visual v;
 unsigned bodies=0;bool rejected=false;
 try{v.load(e,[&](auto,auto){++bodies;});}catch(const std::runtime_error&){rejected=true;}
 assert(rejected&&!v.loaded()&&bodies==0&&e.objects.empty()&&e.meshes.empty());
 std::cout<<"Same-size tampering rejected before scene instantiation, 0 colliders/models/glyphs PASS\n";
}
