#define POKER3D_RECOVERY_V006_RUNTIME 1
#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "RecoveryQuizUi.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::RecoveryQuiz;
int main(){Controller c;Input in{};in.permitted=in.focused=in.neutral=in.mayEnter=true;in.open=true;auto request=c.update(in);assert(request.intent&&request.intent->session==0&&request.intent->sequence==1);
 View v{Phase::Ready,true};v.notesCount=148;auto own=Wire::decodeView(Wire::encode(2,v,123,1));assert(own);c.receive(*own,0,1);assert(c.waiting());c.receive(*own,0,2);assert(!c.waiting());
 in.open=false;in.study=true;auto note=c.update(in);assert(note.intent&&note.intent->action==Wire::Action::Notes&&note.intent->session==123&&note.intent->sequence==2);
 v.note="SYNTHETIC placeholder page. No private content.";auto page=Wire::decodeView(Wire::encode(2,v,123,2));assert(page);c.receive(*page,0,2);assert(c.notesPage()==0);
 for(auto [w,h]:{std::pair{640,480},std::pair{720,960},std::pair{1280,720},std::pair{1920,1080}}){auto l=layout(w,h,true,c.view(),false,c.notesPage());assert(l.visible&&l.text.find("SYNTHETIC")!=std::string::npos&&l.body.y+l.body.h<=h&&l.boxes[5].y+l.boxes[5].h<=h);}
 Controller handoff;auto direct=handoff.beginNotesHandoff(true);assert(direct&&direct->intent&&direct->intent->action==Wire::Action::Notes&&!direct->intent->session&&direct->intent->sequence==1&&Wire::decodeIntent(Wire::encode(*direct->intent)));
 auto shared=Wire::decodeView(Wire::encode(2,v,124,1));assert(shared);handoff.receive(*shared,0,1);assert(handoff.waiting());handoff.receive(*shared,0,2);assert(handoff.notesPage()==0&&!handoff.waiting());
 std::cout<<"Recovery V006 common guest UI PASS: current recipient/session only, one direct handoff note request, four responsive dimensions.\n";
}
