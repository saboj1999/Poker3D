#pragma once
#include "ImpossibleWire.h"
#include "../experiments/impossible-v006/src/RecoveryImpossibleUi.h"
#include "RecoveryQuizUi.h"
#include <GLFW/glfw3.h>
namespace Poker3D::RecoveryImpossible {
// Input/controller owned by the native room thread. No authority or wallet.
class NativeModal {
    Controller controller_;bool open_{},fence_{},armed_{},savedCaptured_{};
    std::uint32_t sequence_{},ack_{};std::uint64_t nonce_{};Tick lastSent_{};
    std::array<bool,GLFW_KEY_LAST+1> previous_{};std::string typed_;unsigned notesPage_{};
    GLFWwindow* window_{};GLFWcharfun previousChar_{};
    static inline NativeModal* attached_{};
    static void character(GLFWwindow*,unsigned cp){if(attached_&&attached_->open_&&attached_->armed_&&cp>=32&&cp<=126&&attached_->typed_.size()<96&&attached_->controller_.render(Clock::now()).typed&&attached_->ack_==attached_->sequence_){attached_->typed_.push_back(static_cast<char>(cp));attached_->controller_.input(attached_->typed_);}}
    void attach(GLFWwindow* w){if(window_||attached_)return;window_=w;attached_=this;previousChar_=glfwSetCharCallback(w,character);}
    void detach(){if(window_){glfwSetCharCallback(window_,previousChar_);window_=nullptr;previousChar_=nullptr;}if(attached_==this)attached_=nullptr;}
    bool edge(int key,bool raw){const bool result=raw&&!previous_[key];previous_[key]=raw;return result;}
    void rebase(GLFWwindow* w){for(unsigned k=GLFW_KEY_SPACE;k<previous_.size();++k)previous_[k]=glfwGetKey(w,int(k))==GLFW_PRESS;}
    std::optional<Wire::Request> send(Intent i,Tick now){if(sequence_==(std::numeric_limits<std::uint32_t>::max)()||(!nonce_&&(sequence_||i.action!=Action::Poll)))return{};lastSent_=now;return Wire::Request{++sequence_,nonce_,std::move(i)};}
    static bool neutral(GLFWwindow*w,int except=-1){for(int k=GLFW_KEY_SPACE;k<=GLFW_KEY_LAST;++k)if(k!=except&&glfwGetKey(w,k)==GLFW_PRESS)return false;for(int b=0;b<=GLFW_MOUSE_BUTTON_LAST;++b)if(glfwGetMouseButton(w,b)==GLFW_PRESS)return false;return true;}
public:
    struct Result{bool consume{};std::optional<bool> capture;std::optional<Wire::Request> request;};
    ~NativeModal(){if(attached_==this)attached_=nullptr;}
    bool capture()const{return open_||fence_;}bool open()const{return open_;}bool savedCaptured()const{return savedCaptured_;}
    void sendFailed(){if(sequence_>ack_)--sequence_;detach();open_=false;fence_=true;armed_=false;}
    void resetConnection(){detach();open_=false;fence_=true;armed_=false;sequence_=ack_=0;nonce_=0;controller_=Controller{};typed_.clear();}
    void receive(const Wire::OwnView& o,unsigned slot,Tick now){if(o.recipient!=slot||o.sequence!=sequence_||o.sequence<=ack_||(!nonce_&&o.sequence!=1)||(nonce_&&o.nonce!=nonce_))return;nonce_=o.nonce;ack_=o.sequence;controller_.receive(o.view,now);const auto field=controller_.render(now).field;typed_=controller_.render(now).typed?field:std::string{};}
    Result update(GLFWwindow*w,bool permit,bool mayEnter,bool focused,Tick now){
        Result out;auto key=[&](int k){return glfwGetKey(w,k)==GLFW_PRESS;};const bool toggle=edge(GLFW_KEY_U,key(GLFW_KEY_U));
        if(open_&&(!permit||!focused)){if(nonce_)out.request=send(controller_.cancel(),now);detach();open_=false;armed_=false;fence_=true;out.capture=savedCaptured_;rebase(w);}
        else if(!open_&&!fence_&&permit&&mayEnter&&focused&&toggle&&neutral(w,GLFW_KEY_U)){
            open_=true;armed_=false;savedCaptured_=glfwGetInputMode(w,GLFW_CURSOR)!=GLFW_CURSOR_NORMAL;out.capture=false;attach(w);rebase(w);typed_.clear();notesPage_=0;
            if(ack_==sequence_)out.request=send(Intent{Action::Poll},now);
        }else if(open_){
            if(!armed_){if(neutral(w))armed_=true;rebase(w);}
            else{
                const bool esc=edge(GLFW_KEY_ESCAPE,key(GLFW_KEY_ESCAPE)),enter=edge(GLFW_KEY_ENTER,key(GLFW_KEY_ENTER))|edge(GLFW_KEY_KP_ENTER,key(GLFW_KEY_KP_ENTER));
                const auto screen=controller_.render(now);
                if(esc){if(screen.notesOpen){controller_.closeNotes();armed_=false;}else{if(nonce_)out.request=send(controller_.cancel(),now);detach();open_=false;armed_=false;fence_=true;out.capture=savedCaptured_;rebase(w);}}
                else if(ack_==sequence_){
                    if(edge(GLFW_KEY_N,key(GLFW_KEY_N))&&screen.notesAvailable&&controller_.openNotes(now)){notesPage_=0;armed_=false;}
                    else if(screen.notesOpen){if(edge(GLFW_KEY_LEFT,key(GLFW_KEY_LEFT))&&notesPage_>0)--notesPage_;if(edge(GLFW_KEY_RIGHT,key(GLFW_KEY_RIGHT))&&notesPage_+1<RecoveryQuiz::studyPages.size())++notesPage_;if(enter){controller_.closeNotes();armed_=false;}}
                    else{
                        for(unsigned i=0;i<4;++i)if(edge(GLFW_KEY_1+int(i),key(GLFW_KEY_1+int(i)))&&!screen.typed)controller_.select(i);
                        if(screen.typed){if(edge(GLFW_KEY_BACKSPACE,key(GLFW_KEY_BACKSPACE))&&!typed_.empty()){typed_.pop_back();controller_.input(typed_);}
                            if(edge(GLFW_KEY_V,key(GLFW_KEY_V))&&(key(GLFW_KEY_LEFT_CONTROL)||key(GLFW_KEY_RIGHT_CONTROL))){if(const char* clip=glfwGetClipboardString(w)){std::string_view v(clip);if(validTypedInput(v)){typed_=std::string(v);controller_.input(typed_);}}}}
                        if(enter)if(auto intent=controller_.submit(now)){out.request=send(std::move(*intent),now);armed_=false;}
                        if(!out.request&&screen.needsPoll)out.request=send(Intent{Action::Poll},now);
                    }
                }
            }
            if(open_&&!out.request&&ack_==sequence_&&now-lastSent_>=std::chrono::seconds(1))out.request=send(Intent{Action::Poll},now);
        }
        out.consume=capture();if(fence_&&focused&&neutral(w)&&!out.capture)fence_=false;return out;
    }
#ifdef POKER3D_SCREEN_HUD
    void draw(NeutralHud& hud,const HudViewport& vp,Tick now){
        constexpr const char* id="impossible.panel";hud.remove(id);if(!open_||!vp.valid()){hud.draw(vp.width,vp.height,false);return;}
        const auto s=controller_.render(now);std::string text=s.title+"\n\n";
        if(ack_!=sequence_)text+="Checking with the room...";
        else if(s.notesOpen){text+="STUDY NOTES "+std::to_string(notesPage_+1)+"/"+std::to_string(RecoveryQuiz::studyPages.size())+"\n\n";auto lines=RecoveryQuiz::studyPages[notesPage_];while(!lines.empty()){const auto end=lines.find('\n');text+=RecoveryQuiz::wrapQuestion(lines.substr(0,end),vp.width<850?45:65);if(end==std::string_view::npos)break;text+='\n';lines.remove_prefix(end+1);}text+="\n\nLeft / Right pages   Esc return";}
        else{if(!s.enabled&&!s.notesAvailable&&s.clock.empty()&&s.field.empty())text+="Unavailable on this host\n\n";if(!s.clock.empty())text+=s.clock+"  "+s.promptLabel+"\n\n";text+=RecoveryQuiz::wrapQuestion(s.headline,vp.width<850?45:65);if(s.celebration.active)text+="\n"+s.celebration.subtitle;if(!s.field.empty())text+="\n\n"+RecoveryQuiz::wrapQuestion(s.field,vp.width<850?45:65);for(unsigned i=0;i<4;++i)if(!s.options[i].empty())text+="\n\n"+std::string(s.selected==i?"> ":"  ")+std::to_string(i+1)+"  "+RecoveryQuiz::wrapQuestion(s.options[i],vp.width<850?42:62);if(s.typed)text+="\n\nType answer (ASCII, max 96)";if(s.enabled)text+="\n\nEnter  "+s.submit;if(s.notesAvailable)text+="\nN  Study notes";text+="\nEsc  Close";}
        auto box=HudStyleLayout::box(text,HudAnchor::Center,0,0,vp.width,vp.height,0,hud.usesDecoTypography());if(box.scale>0){float dw=box.w/box.scale,dh=box.h/box.scale;float scale=std::min({std::max(box.scale,1.25f),float(vp.width)*.90f/dw,float(vp.height)*.88f/dh});box={(vp.width-dw*scale)*.5f,(vp.height-dh*scale)*.5f,dw*scale,dh*scale,scale};hud.setRuleBox(id,text,box,NeutralHud::Tone::Normal);}hud.draw(vp.width,vp.height,true);
    }
#endif
};
}
