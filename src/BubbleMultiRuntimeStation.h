#pragma once
#include "BubbleMultiMachineSolo.h"
#include "BubbleMultiFocus.h"
#include "CrapsSoloStation.h"
#include "CrapsSoloHud.h"
namespace Poker3D::BubbleMultiRuntimeStation {
namespace F=BubbleMultiFocus;namespace M=BubbleMultiMachine;namespace P=BubbleMultiPlacement;
using Seat=F::Seat;using Id=M::Id;using Tick=M::Tick;using Bet=M::Bet;
inline std::optional<Seat> near(bool installed,glm::vec3 feet) {
    if(!installed)return {};
    for(Id id:{Id::Crown,Id::Personal})for(unsigned i=0;i<M::seatCount(id);++i)
        if(P::near(id,true,i,feet))return Seat{id,i};
    return {};
}
enum class ModalAction{None,Previous,Next,Close};
struct Input {CrapsSolo::Keys keys;bool focused{},permitted{},pointerDown{};glm::vec2 ndc{};ModalAction modalAction=ModalAction::None;};
// Capture walking/UI controls across the exit frame and focus loss until a
// genuinely focused neutral frame. No held action can become a new world edge.
class CaptureFence {
    bool pending_{};
public:
    bool pending()const{return pending_;}
    bool update(bool owned,bool focused,bool rawPressed){
        if(owned){pending_=true;return true;}
        if(!pending_)return false;
        if(focused&&!rawPressed)pending_=false;
        return true;
    }
};
template<class Wallet>class Station {
    M::SoloBank<Wallet> bank_;
    F::Session focus_;
    std::optional<Seat> seat_;
    std::optional<F::View> restored_;
    std::array<bool,13> previous_{};
    bool previousPointer_{},neutralRequired_{},enterFence_{};
    unsigned denomination_=1,rulePage_{};
    Bet selected_=Bet::Pass;
    std::string notice_;
    void leave(Tick now,bool enter){
        if(seat_)bank_.leave(seat_->machine,now);
        seat_.reset();restored_=focus_.restore();rulePage_=0;enterFence_=enter;
    }
public:
    explicit Station(Wallet& wallet):bank_(wallet){}
    bool active()const{return seat_.has_value();}
    bool busy()const{return bank_.busy();}
    bool consumeEnter()const{return active()||enterFence_||neutralRequired_;}
    std::optional<Seat> seat()const{return seat_;}
    std::optional<F::View> view(float aspect)const{return focus_.resize(aspect);}
    std::optional<F::View> takeRestored(){auto out=restored_;restored_.reset();return out;}
    std::optional<BubbleSolo::PublicView> publicView(Id id)const{return bank_.view(id);}
    const CrapsSolo::Rules* state(Id id)const{return bank_.state(id);}
    unsigned rulePage()const{return rulePage_;}
    unsigned amount()const{return CrapsRound::denominations[denomination_];}
    std::string_view title()const{return seat_&&seat_->machine==Id::Personal?"PERSONAL BUBBLE":"CROWN BUBBLE";}
    auto text()const{
        if(!seat_)return CrapsSoloHud::Text{};
        const auto& round=*bank_.state(seat_->machine);const auto v=*bank_.view(seat_->machine);
        auto t=CrapsSoloHud::active(round,amount(),notice_,selected_,rulePage_);
        const auto lines=BubbleMultiPresentation::publicLines(v);
        t.status=std::string(title())+" | "+lines[0]+"\n"+lines[1]+" | "+lines[2]+
          "\nLIVE "+std::to_string(round.total())+"  LAST RETURN "+std::to_string(round.report().returned)+
          " NET "+std::to_string(round.report().net)+(notice_.empty()?"":"\n"+notice_);
        if(rulePage_){
            auto replace=[&](std::string_view old,std::string_view next){if(auto at=t.selection.find(old);at!=std::string::npos)t.selection.replace(at,old.size(),next);};
            replace("Take down anytime; no new at point","Take down while open; no new at point");
            replace("Take down anytime; whole chips","Take down while open; whole chips");
            replace("Linked base required; X take down","Linked base; take down while open");
            t.controls="LEFT / RIGHT Page   R / HELP Back\nTimer continues while reading\nE / ESC / LEAVE Exit";
        }else if(v.phase==BubbleSolo::Phase::Waiting || v.phase==BubbleSolo::Phase::Betting){
            t.controls="LEFT / RIGHT Bet   UP / DOWN Size\nB Add bet   X Take down   BACKSPACE Undo\nR / HELP Rules   E / ESC / LEAVE Exit";
            if(v.phase==BubbleSolo::Phase::Waiting&&round.point()&&!round.hasWagers())t.controls+="\nENTER Free point continuation";
        }else{
            if(auto at=t.selection.find("ADD ");at!=std::string::npos){
                auto end=t.selection.find("  |",at);if(end!=std::string::npos)t.selection.replace(at,end-at,"BET LOCKED");
            }
            for(auto phrase:{"X takes this bet down","X take down","ENTER: free point roll"})if(auto at=t.selection.find(phrase);at!=std::string::npos)
                t.selection.replace(at,std::char_traits<char>::length(phrase),"Changes closed");
            t.controls=v.phase==BubbleSolo::Phase::Shooter&&v.shooter==seat_->station?
               "ENTER / ROLL Launch\nBets closed; machine rolls at timeout":
               v.phase==BubbleSolo::Phase::Rolling?"Dice rolling; bets locked":
               v.phase==BubbleSolo::Phase::Fault?"Machine fault; escrow retained":"Result | next window after display";
            t.controls+="\nR / HELP Rules   E / ESC / LEAVE Exit";
        }
        return t;
    }
    // Caller owns physical walking/avatar, other-game escrow, modality and
    // actual viewport. It must continue ticking even while no seat is active.
    template<class Draw>void update(Input in,Tick now,glm::vec3 feet,glm::vec3 forward,const F::View& camera,bool installed,Draw&& draw) {
        bank_.tick(now,std::forward<Draw>(draw));
        auto raw=in.keys.bits(),edge=raw;const bool freshClick=in.pointerDown&&!previousPointer_;
        for(unsigned i=0;i<raw.size();++i)edge[i]=raw[i]&&!previous_[i];
        previous_=raw;previousPointer_=in.pointerDown;
        if(in.focused&&!in.keys.enter)enterFence_=false;
        if(!in.focused){neutralRequired_=true;if(active())leave(now,in.keys.enter);return;}
        if(neutralRequired_){
            if(!in.pointerDown&&std::none_of(raw.begin(),raw.end(),[](bool x){return x;}))neutralRequired_=false;
            return;
        }
        const auto at=near(installed,feet);
        if(active()){
            if(!in.permitted || at!=seat_ || edge[0]||edge[1]){leave(now,in.keys.enter);return;}
        }else{
            if(in.permitted&&at&&edge[0]&&P::aimed(at->machine,installed,at->station,feet,forward)&&
               F::compose(*at,camera.ratio)&&bank_.enter(at->machine,at->station,now,true)){
                seat_=at;focus_.engage(*at,camera,camera.ratio);enterFence_=true;notice_="Choose a bet";
            }
            return;
        }
        if(freshClick&&rulePage_){
            // Intentional rules overlay owns the entire pointer. Physical
            // Help/Roll/Leave behind it can never receive the click.
            if(in.modalAction==ModalAction::Close){rulePage_=0;return;}
            if(in.modalAction==ModalAction::Previous){rulePage_=(rulePage_+CrapsSolo::rulePageCount-2)%CrapsSolo::rulePageCount+1;return;}
            if(in.modalAction==ModalAction::Next){rulePage_=rulePage_%CrapsSolo::rulePageCount+1;return;}
            return;
        }
        if(freshClick&&!rulePage_){
            if(auto hit=focus_.pick(*seat_,camera,in.ndc,true)){
                if(hit->role==BubbleMultiPresentation::Role::Leave){leave(now,in.keys.enter);return;}
                if(hit->role==BubbleMultiPresentation::Role::Help)edge[12]=true;
                if(hit->role==BubbleMultiPresentation::Role::Roll)edge[7]=true;
            }
        }
        if(edge[12]){rulePage_=rulePage_?0:1;return;}
        if(rulePage_){
            if(edge[8]!=edge[9])rulePage_=edge[8]?(rulePage_+CrapsSolo::rulePageCount-2)%CrapsSolo::rulePageCount+1:rulePage_%CrapsSolo::rulePageCount+1;
            return;
        }
        const auto id=seat_->machine;const auto& round=*bank_.state(id);
        auto menu=round.menu();auto it=std::find(menu.begin(),menu.end(),selected_);
        if(it==menu.end()){selected_=menu.front();it=menu.begin();}
        if(edge[8]!=edge[9]){const auto n=unsigned(it-menu.begin());selected_=menu[edge[8]?(n+menu.size()-1)%menu.size():(n+1)%menu.size()];}
        if(edge[2]&&!edge[3]&&denomination_+1<CrapsRound::denominations.size())++denomination_;
        if(edge[3]&&!edge[2]&&denomination_)--denomination_;
        if(unsigned(edge[4])+unsigned(edge[5])+unsigned(edge[6])+unsigned(edge[7])+unsigned(edge[10])+unsigned(edge[11])!=1)return;
        if(edge[4])selected_=Bet::Pass;if(edge[5])selected_=Bet::DontPass;
        if(edge[7]){
            notice_=bank_.shoot(id,seat_->station,now)?"Roll accepted":
              bank_.freePoint(id,now)?"Free continuation; no chips at risk":"Wait for your shooter window";
            return;
        }
        auto r=edge[6]?bank_.undo(id,now,round.version()):edge[11]?bank_.remove(id,now,round.version(),selected_):bank_.add(id,now,round.version(),selected_,amount());
        notice_=CrapsSolo::statusText(r);
    }
};
}
