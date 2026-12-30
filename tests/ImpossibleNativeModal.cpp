#include "ImpossibleNativeModal.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::RecoveryImpossible;
struct GLFWwindow{};
namespace{std::array<int,GLFW_KEY_LAST+1> keys{};GLFWcharfun callback{};}
extern "C" {
int glfwGetKey(GLFWwindow*,int k){return keys.at(k);}
int glfwGetMouseButton(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetInputMode(GLFWwindow*,int){return GLFW_CURSOR_DISABLED;}
GLFWcharfun glfwSetCharCallback(GLFWwindow*,GLFWcharfun f){auto old=callback;callback=f;return old;}
const char* glfwGetClipboardString(GLFWwindow*){return "42";}
}
int main(){GLFWwindow window;NativeModal ui;auto now=Clock::now();auto update=[&](bool focus=true){return ui.update(&window,true,true,focus,now);};
 keys[GLFW_KEY_U]=GLFW_PRESS;auto first=update();assert(first.request&&first.request->sequence==1&&first.request->nonce==0&&first.request->intent.action==Action::Poll&&ui.capture()&&callback);
 ui.receive({1,1,99,{Phase::Ready}},0,now);assert(!update().request); // wrong recipient blocked
 ui.receive({0,1,99,{Phase::Ready}},0,now);keys[GLFW_KEY_U]=GLFW_RELEASE;assert(!update().request);keys[GLFW_KEY_ENTER]=GLFW_PRESS;auto start=update();assert(start.request&&start.request->sequence==2&&start.request->nonce==99&&start.request->intent.action==Action::Start);
 View mc{};mc.phase=Phase::MultipleChoice;mc.seconds=240;mc.attempt=3;mc.promptToken=4;mc.prompt="Synthetic";mc.choices={"A","B","C","D"};ui.receive({0,2,99,mc},0,now);assert(!update().request);keys[GLFW_KEY_ENTER]=GLFW_RELEASE;assert(!update().request);keys[GLFW_KEY_2]=GLFW_PRESS;assert(!update().request);keys[GLFW_KEY_2]=GLFW_RELEASE;update();keys[GLFW_KEY_ENTER]=GLFW_PRESS;auto choice=update();assert(choice.request&&choice.request->intent.action==Action::Choice&&choice.request->intent.choice==1&&choice.request->intent.promptToken==4);
 View typed{};typed.phase=Phase::Typed;typed.seconds=240;typed.attempt=3;typed.promptToken=5;typed.prompt="Synthetic typed";ui.receive({0,3,99,typed},0,now);keys[GLFW_KEY_ENTER]=GLFW_RELEASE;update();callback(&window,'4');callback(&window,'2');callback(&window,0x1000);keys[GLFW_KEY_ENTER]=GLFW_PRESS;auto text=update();assert(text.request&&text.request->intent.action==Action::Text&&text.request->intent.text=="42"&&text.request->intent.promptToken==5);
 auto cancel=update(false);assert(cancel.request&&cancel.request->intent.action==Action::Cancel&&cancel.capture==true&&!ui.open()&&ui.capture()&&!callback);keys[GLFW_KEY_ENTER]=GLFW_RELEASE;assert(update().consume);assert(!ui.capture());
 NativeModal notes;keys.fill(GLFW_RELEASE);keys[GLFW_KEY_U]=GLFW_PRESS;auto opened=notes.update(&window,true,true,true,now);assert(opened.request&&opened.request->intent.action==Action::Poll);
 View ready{};ready.phase=Phase::Ready;ready.studyNotesAvailable=true;notes.receive({0,1,101,ready},0,now);keys[GLFW_KEY_U]=GLFW_RELEASE;notes.update(&window,true,true,true,now);
 keys[GLFW_KEY_N]=GLFW_PRESS;auto handoff=notes.update(&window,true,true,true,now);assert(handoff.openSharedNotes&&handoff.request&&handoff.request->intent.action==Action::Cancel&&!notes.open()&&notes.capture()&&!callback);
 keys[GLFW_KEY_N]=GLFW_RELEASE;notes.update(&window,true,true,true,now);assert(!notes.capture());
 std::cout<<"Native Impossible modal synthetic input: recipient, nonce, held Enter release, typed ASCII, focus cancel, neutral Notes handoff PASS\n";}
