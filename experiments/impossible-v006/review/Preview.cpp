#include "RecoveryImpossibleUi.h"
#include <iostream>
using namespace Poker3D::RecoveryImpossible;
void line(std::string const&s){std::cout<<s<<'\n';}
void show(Screen s){line(s.title);line(s.headline);line(s.clock);line(s.field);line(s.submit);line(s.promptLabel);for(auto const&o:s.options)line(o);line(s.typed?"1":"0");line(s.enabled?"1":"0");line(s.selected?std::to_string(*s.selected):"-");line(s.notesAvailable?"1":"0");line(s.notesOpen?"1":"0");}
int main(){
 Controller c;Tick t{};View v;v.phase=Phase::MultipleChoice;v.seconds=240;v.attempt=1;v.promptToken=2;v.label=PromptLabel::ReadingRoom;
 v.prompt="A sample reasoning prompt goes here. Which conclusion follows?";v.choices={"First inference","Second inference","Third inference","Fourth inference"};c.receive(v,t);c.select(1);show(c.render(t+std::chrono::seconds(49)));
 v.phase=Phase::Typed;v.seconds=43;v.promptToken=3;v.prompt="A synthetic archive prompt goes here. Enter the name exactly.";v.label=PromptLabel::WhArchive;v.choices={};c.receive(v,t);c.input("Sample response");show(c.render(t));
 v={};v.phase=Phase::Ready;v.studyNotesAvailable=true;c.receive(v,t);show(c.render(t));
 v.phase=Phase::Unavailable;v.retrySeconds=300;c.receive(v,t);show(c.render(t+std::chrono::seconds(18)));
 v.retrySeconds=0;c.receive(v,t);if(!c.openNotes(t))return 1;show(c.render(t));
 c.closeNotes();v.phase=Phase::Failed;v.retrySeconds=300;c.receive(v,t);show(c.render(t));
}
