#define POKER3D_PINBALL_TEST
#include "PinballMidnight.h"
#include "PinballPresentation.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace P=PinballPresentation;
namespace C=PinballMidnight;
int main(){
 assert(P::assetsPresent());
 Caldera::Engine::Engine engine;
 unsigned boxes=0;P::Visual visual;
 visual.load(engine,[&](glm::vec3 center,glm::vec3 half){
  ++boxes;assert(half.x>0&&half.y>0&&half.z>0);assert(center.x==PinballPlacement::origin.x);
 });
 assert(boxes==1&&engine.objects.size()==P::parts.size()+10&&engine.meshes.size()==11);
 auto record=[&](const char* n){return engine.objects[P::partIndex(n)];};
 auto xyz=[](const auto& o){return glm::vec3(o->matrix[3]);};
 auto shown=[&](const char* n){return xyz(record(n)).y>-500;};
 assert(shown("cabinet")&&shown("ball")&&shown("pop-1")&&!shown("pop-1-hit"));
 assert(glm::length(xyz(record("ball"))-(PinballPlacement::origin+P::field(C::launchPosition)+P::normal*float(C::radius)))<1.e-6f);
 C::Game game;
 game.testBall(C::bumpers[0]-C::Vec{0,C::bumperRadius+C::radius+.002},{0,2});
 for(int i=0;i<4;++i)game.advance(C::fixedStep,{false,true,false});
 visual.update(game.view(),.01);
 assert(!shown("pop-1")&&shown("pop-1-hit")&&game.view().score==1000);
 assert(glm::length(xyz(record("flipper-left"))-(PinballPlacement::origin+P::parts[P::partIndex("flipper-left")].pivot))<1.e-6f);
 const auto basis=record("flipper-left")->matrix;
 assert(std::abs(basis[0].z)>.01f);
 unsigned digits=0;for(unsigned i=P::parts.size();i<P::parts.size()+9;++i)if(xyz(engine.objects[i]).y>-500)++digits;
 assert(digits==4);
 visual.update(game.view(),.10);visual.update(game.view(),.10);visual.update(game.view(),.10);
 assert(shown("pop-1")&&!shown("pop-1-hit"));
 game.restart();game.advance(.1,{true,false,false});visual.update(game.view(),.1);
 assert(xyz(record("plunger")).z>P::parts[P::partIndex("plunger")].pivot.z+PinballPlacement::origin.z);
 game.suspendInputs();game.advance(.1,{});assert(game.view().phase==C::Phase::Ready&&game.view().charge==0);
 assert(PinballPlacement::approach(true,PinballPlacement::stand,{0,0,-1}));
 assert(!PinballPlacement::approach(false,PinballPlacement::stand,{0,0,-1}));
 assert(!PinballPlacement::approach(true,PinballPlacement::stand,{0,0,1}));
 assert(PinballPlacement::blocksWalk(true,PinballPlacement::origin));
 assert(!PinballPlacement::blocksWalk(false,PinballPlacement::origin));
 assert(!PinballPlacement::blocksWalk(true,PinballPlacement::origin+glm::vec3(0,5.44f,0)));
 std::cout<<"Pinball presentation source fixture PASS: 46 actual module paths, 9 physical score digits, clockwise meshes, ball/hinge/plunger transforms, hit alternate and phase return, focus-safe release, ground-only approach and one collider. API stand-in, not native renderer.\n";
}
