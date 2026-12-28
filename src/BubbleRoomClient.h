#pragma once
#include "BubbleRoomHost.h"
#include "CrapsSoloHud.h"
#include "CrapsSoloStation.h"
#include <numeric>

namespace Poker3D::BubbleRoom {
// Input and presentation for the room replica. Only the host decides results,
// eligibility and wallet changes. A reliable intent is never replayed locally.
class ClientControls {
    std::array<bool,13> previous_{};
    std::optional<Serial> pending_;
    Serial generation_{},next_=1;
    Tick pendingUntil_{};
    unsigned bet_{},size_{},page_{};
    bool fence_{};
    static bool betting(Phase p){return p==Phase::Waiting||p==Phase::Betting;}
    static const char* plus(std::int64_t n){return n>0?"+":"";}
    static bool selectable(const OwnState& s,Bet b){
        using namespace CrapsSolo;
        if(index(b)<index(Bet::PassOdds)||s.ownBets[index(b)])return true;
        if(b==Bet::PassOdds||b==Bet::DontOdds)
            return s.display.point&&s.ownBets[index(b==Bet::PassOdds?Bet::Pass:Bet::DontPass)];
        return isComeOdds(b)&&s.ownTravel[index(b)-index(Bet::ComeOdds4)];
    }
    static unsigned unit(const OwnState& s,Bet b){
        using namespace CrapsSolo;
        if(isPlace(b))return placeOdds(betNumber(b)).unit;
        if(isComeOdds(b))return trueOdds(betNumber(b)).unit;
        if(b==Bet::PassOdds||b==Bet::DontOdds)return trueOdds(s.display.point,b==Bet::DontOdds).unit;
        return 1;
    }
    void select(const OwnState& s,bool prev){
        for(unsigned n=0;n<CrapsSolo::betCount;++n){
            bet_=(bet_+CrapsSolo::betCount+(prev?-1:1))%CrapsSolo::betCount;
            if(selectable(s,static_cast<Bet>(bet_)))break;
        }
    }
public:
    bool capture(const std::optional<OwnState>& s) const {
        return fence_||bool(pending_)||(s&&s->stand!=noStand);
    }
    static std::uint64_t stake(const OwnState& s){
        return std::accumulate(s.ownBets.begin(),s.ownBets.end(),std::uint64_t{})+
            std::accumulate(s.ownTravel.begin(),s.ownTravel.end(),std::uint64_t{});
    }
    void reset(){*this={};}
    template<class Send> bool update(CrapsSolo::Keys keys,bool ready,std::optional<unsigned> near,
                                    const std::optional<OwnState>& s,Tick now,Send&& send){
        const auto raw=keys.bits();auto edge=raw;
        for(unsigned i=0;i<edge.size();++i)edge[i]=raw[i]&&!previous_[i];
        previous_=raw;
        if(!keys.enter)fence_=false;
        if(!s)return false;
        if(generation_!=s->token.peerGeneration){
            generation_=s->token.peerGeneration;next_=s->acknowledged+1;pending_.reset();page_=0;
            // A held key from the prior room is not a new action.
            edge={};
        }
        if(pending_&&(s->acknowledged>=*pending_||now>=pendingUntil_))pending_.reset();
        const bool standing=s->stand!=noStand;
        if(!standing)page_=0;
        const auto transmit=[&](Action a,unsigned stand,Bet bet=Bet::Pass,unsigned amount=0){
            if(pending_||next_==0||!send(Intent{s->version,next_,s->token,a,stand,bet,amount}))return false;
            pending_=next_++;pendingUntil_=now+1500;return true;
        };
        if(!standing){
            if(ready&&near&&*near<noStand&&s->occupants[*near]==noStand&&edge[0]){
                fence_=true;return transmit(Action::Claim,*near);
            }
            return false;
        }
        if(edge[0]||edge[1]){
            fence_=keys.enter;
            return ready&&transmit(Action::Leave,s->stand);
        }
        if(!ready)return false;
        if(edge[12]){page_=page_?0:1;return false;}
        if(page_){
            if(edge[8]!=edge[9])
                page_=edge[8]?(page_+CrapsSolo::rulePageCount-2)%CrapsSolo::rulePageCount+1:page_%CrapsSolo::rulePageCount+1;
            return false;
        }
        if(!selectable(*s,static_cast<Bet>(bet_)))bet_=0;
        if(edge[8]!=edge[9])select(*s,edge[8]);
        if(edge[2]!=edge[3]){
            if(edge[2]&&size_+1<CrapsRound::denominations.size())++size_;
            if(edge[3]&&size_)--size_;
        }
        const unsigned actions=unsigned(edge[4])+unsigned(edge[5])+unsigned(edge[6])+unsigned(edge[7])+unsigned(edge[10])+unsigned(edge[11]);
        if(actions!=1)return false;
        if(edge[7]&&s->display.phase==Phase::Shooter&&s->display.shooter==s->stand)return transmit(Action::Shoot,s->stand);
        if(!betting(s->display.phase)||edge[7])return false;
        if(edge[6])return transmit(Action::Undo,s->stand);
        if(edge[4])bet_=CrapsSolo::index(Bet::Pass);
        if(edge[5])bet_=CrapsSolo::index(Bet::DontPass);
        const auto b=static_cast<Bet>(bet_);
        if(edge[11])return transmit(Action::Remove,s->stand,b);
        return transmit(Action::Place,s->stand,b,CrapsRound::denominations[size_]);
    }
    CrapsSoloHud::Text text(const OwnState& s) const {
        using namespace CrapsSolo;
        const auto& v=s.display;
        const auto b=static_cast<Bet>(bet_);
        const unsigned delta=unit(s,b)*CrapsRound::denominations[size_];
        auto status="BUBBLE CRAPS | "+std::string(BubbleSolo::phaseLabel(v.phase))+
            "\n"+(v.point?"POINT "+std::to_string(v.point):"POINT OFF")+
            (v.seconds?" | "+std::to_string(v.seconds)+"s":"")+
            (v.shooter?" | SHOOTER "+std::to_string(*v.shooter+1):"");
        if(v.settledDice)status+="\nDice "+std::to_string(v.settledDice->first)+" + "+std::to_string(v.settledDice->second)+
                                  " = "+std::to_string(v.settledDice->total());
        status+="\nYOU HAVE "+std::to_string(stake(s))+" IN PLAY";
        if(s.ownLast)status+="\nLAST RETURN "+std::to_string(s.ownLast->returned)+" | NET "+plus(s.ownLast->net)+std::to_string(s.ownLast->net);
        if(pending_)status+="\nConfirming...";
        else if(s.acknowledged)status+="\n"+std::string(statusText(s.receipt));
        if(page_)return {status,CrapsSoloHud::postedRules(page_),"LEFT / RIGHT Page   R Back\nTable timer keeps running\nE / ESC Leave"};
        const auto selection=name(b)+(betting(v.phase)?"\nADD "+std::to_string(delta):"\nBETS CLOSED")+
            "  |  HELD "+std::to_string(s.ownBets[bet_]);
        return {status,selection,betting(v.phase)?
            "LEFT / RIGHT Bet   UP / DOWN Size\nB Add   X Take down   BACKSPACE Undo\nR / HELP Rules   E Leave":
            (v.phase==Phase::Shooter&&v.shooter==s.stand?
             "ENTER / ROLL Launch\nR / HELP Rules   E Leave":"R / HELP Rules   E Leave")};
    }
};
}
