#pragma once
#include "CrapsRound.h"
#include <string>
#include <vector>

namespace Poker3D::CrapsSolo {
using CrapsRound::Status;using CrapsRound::Dice;using CrapsRound::Version;
using CrapsRound::Ledger;using CrapsRound::Side;using CrapsRound::Result;
inline constexpr std::array<unsigned,6> numbers{4,5,6,8,9,10};
enum class Bet : unsigned { Pass,DontPass,Come,Field,Place4,Place5,Place6,Place8,Place9,Place10,
                            PassOdds,DontOdds,ComeOdds4,ComeOdds5,ComeOdds6,ComeOdds8,ComeOdds9,ComeOdds10,Count };
inline constexpr unsigned index(Bet b){return static_cast<unsigned>(b);}
inline constexpr unsigned betCount=index(Bet::Count);
inline constexpr unsigned rulePageCount=7;
inline constexpr bool valid(Bet b){return index(b)<betCount;}
inline constexpr bool isPlace(Bet b){return index(b)>=index(Bet::Place4)&&index(b)<=index(Bet::Place10);}
inline constexpr bool isComeOdds(Bet b){return index(b)>=index(Bet::ComeOdds4)&&index(b)<=index(Bet::ComeOdds10);}
inline constexpr unsigned betNumber(Bet b){return isPlace(b)?numbers[index(b)-index(Bet::Place4)]:isComeOdds(b)?numbers[index(b)-index(Bet::ComeOdds4)]:0;}
inline constexpr std::optional<unsigned> numberIndex(unsigned n){
 for(unsigned i=0;i<numbers.size();++i)if(numbers[i]==n)return i;return {};
}
struct Ratio {unsigned win,unit;};
inline constexpr Ratio trueOdds(unsigned n,bool lay=false){
 if(n==4||n==10)return lay?Ratio{1,2}:Ratio{2,1};
 if(n==5||n==9)return lay?Ratio{2,3}:Ratio{3,2};
 if(n==6||n==8)return lay?Ratio{5,6}:Ratio{6,5};
 return {0,0};
}
inline constexpr Ratio placeOdds(unsigned n){
 if(n==4||n==10)return {9,5};
 if(n==5||n==9)return {7,5};
 if(n==6||n==8)return {7,6};
 return {0,0};
}
inline constexpr unsigned fieldPay(unsigned n){return n==2||n==12?2:n==3||n==4||n==9||n==10||n==11?1:0;}
inline constexpr std::uint64_t profit(std::uint32_t stake,Ratio odds){
 return odds.unit?std::uint64_t(stake/odds.unit)*odds.win:0;
}
inline std::string name(Bet b){
 if(isPlace(b))return "Place "+std::to_string(betNumber(b));
 if(isComeOdds(b))return "Come "+std::to_string(betNumber(b))+" odds";
 switch(b){case Bet::Pass:return "Pass line";case Bet::DontPass:return "Don't pass";case Bet::Come:return "Come";
 case Bet::Field:return "Field";case Bet::PassOdds:return "Pass odds";case Bet::DontOdds:return "Don't odds";default:return "Unavailable";}
}
struct Report {
 std::uint64_t returned{},resolvedStake{},profit{};
 std::int64_t net{};
 bool autoRemoved{},cancelled{};
};
class Rules {
 std::array<std::uint32_t,betCount> bets_{};
 std::array<std::uint32_t,6> traveled_{};
 struct Action {Bet bet;std::uint32_t amount;};
 std::array<Action,CrapsRound::maxActions> actions_{};
 unsigned used_{};
 Version version_{};
 unsigned point_{};
 Dice dice_{};
 Report report_{};
 CrapsRound::LastResult last_{};
 std::uint32_t& raw(Bet b){return bets_[index(b)];}
 bool canBump(bool next=false)const{return version_.revision!=UINT64_MAX&&(!next||version_.round!=UINT64_MAX);}
 void bump(bool next=false){++version_.revision;if(next)++version_.round;}
 static bool fits(std::uint64_t chips,std::uint64_t other,std::uint64_t mine){return chips<=CrapsRound::chipLimit&&other<=CrapsRound::chipLimit-chips&&mine<=CrapsRound::chipLimit-chips-other;}
 static Status identity(const Ledger& l,bool eligible){if(l[0].generation!=1)return Status::GenerationMismatch;if(eligible&&!l[0].acceptsBet)return Status::Unavailable;return Status::Applied;}
 Ratio ratio(Bet b)const{
    if(isPlace(b))return placeOdds(betNumber(b));
    if(isComeOdds(b))return trueOdds(betNumber(b));
    if(b==Bet::PassOdds||b==Bet::DontOdds)return trueOdds(point_,b==Bet::DontOdds);
    if(b==Bet::Field)return {2,1};
    return {1,1};
 }
 void clearActions(){used_=0;}
public:
 Version version()const{return version_;}
 unsigned point()const{return point_;}
 Dice lastDice()const{return dice_;}
 const Report& report()const{return report_;}
 const CrapsRound::LastResult& lastResult()const{return last_;}
 std::uint32_t amount(Bet b)const{return valid(b)?bets_[index(b)]:0;}
 std::uint32_t come(unsigned n)const{auto i=numberIndex(n);return i?traveled_[*i]:0;}
 std::uint64_t total()const{std::uint64_t t=0;for(auto a:bets_)t+=a;for(auto a:traveled_)t+=a;return t;}
 std::optional<CrapsRound::Stake> stake(unsigned seat)const{if(seat!=0)return {};return CrapsRound::Stake{hasWagers()?1ull:0ull,amount(Bet::Pass),amount(Bet::DontPass)};}
 bool hasWagers()const{return total()!=0;}
 std::uint64_t reservedGross(unsigned seat)const{
    if(seat)return 0;std::uint64_t t=0;
    for(unsigned i=0;i<betCount;++i){const auto s=bets_[i];t+=s+profit(s,ratio(static_cast<Bet>(i)));}
    for(auto s:traveled_)t+=2ull*s;return t;
 }
 unsigned unit(Bet b)const{return valid(b)?ratio(b).unit:0;}
 bool allowed(Bet b)const{
    if(!valid(b))return false;if(b==Bet::Pass||b==Bet::DontPass)return !point_;
    if(b==Bet::Come)return point_!=0;
    if(b==Bet::PassOdds)return point_&&amount(Bet::Pass);
    if(b==Bet::DontOdds)return point_&&amount(Bet::DontPass);
    if(isComeOdds(b))return come(betNumber(b))!=0;
    return true;
 }
 bool removable(Bet b)const{
    if(!amount(b))return false;
    if(b==Bet::Pass)return point_==0;
    return true; // Don't Pass may be withdrawn, Come only while not traveled.
 }
 std::vector<Bet> menu()const{
    std::vector<Bet> active;
    for(unsigned i=0;i<betCount;++i){const auto b=static_cast<Bet>(i);if(i<index(Bet::PassOdds)||allowed(b)||amount(b))active.push_back(b);}
    return active;
 }
 std::string help(Bet b)const{
    if(b==Bet::Pass)return point_?"Contract locked until point or 7":"7/11 win; 2/3/12 lose";
    if(b==Bet::DontPass)return point_?"7 wins; point loses":"2/3 win; 12 pushes; 7/11 lose";
    if(b==Bet::Come)return point_?"7/11 win; 2/3/12 lose; else travels":"Available when point is ON";
    if(b==Bet::Field)return "2/12 pay 2:1; 3/4/9/10/11 pay 1:1";
    if(isPlace(b)){
       auto r=ratio(b);return std::to_string(r.win)+":"+std::to_string(r.unit)+(point_?" before 7; stays up":" OFF on come-out; stays up");
    }
    auto r=ratio(b);if(!r.unit)return "Needs established line";
    return std::to_string(r.win)+":"+std::to_string(r.unit)+(isComeOdds(b)&&!point_?" OFF on come-out":" true odds");
 }
 Status place(Version expected,unsigned seat,std::uint64_t generation,Side s,std::uint32_t chip,Ledger& l){
    if(!CrapsRound::validSide(s))return Status::Invalid;
    return placeBet(expected,seat,generation,s==Side::Pass?Bet::Pass:Bet::DontPass,chip,l);
 }
 Status placeBet(Version expected,unsigned seat,std::uint64_t generation,Bet b,std::uint32_t chip,Ledger& l){
    if(expected!=version_)return Status::Stale;
    if(seat||generation!=1||!valid(b)||!CrapsRound::validAmount(chip))return Status::Invalid;
    if(!allowed(b))return Status::Locked;
    if(!canBump()||used_>=actions_.size())return Status::Unavailable;
    if(auto s=identity(l,true);s!=Status::Applied)return s;
    const std::uint64_t n=std::uint64_t(chip)*unit(b);
    if(!n||n>l[0].chips)return Status::Insufficient;
    auto next=*this;next.raw(b)+=static_cast<std::uint32_t>(n);
    if(!fits(l[0].chips-n,l[0].otherGross,next.reservedGross(0)))return Status::BalanceLimit;
    next.actions_[next.used_++]={b,static_cast<std::uint32_t>(n)};next.bump();
    l[0].chips-=static_cast<std::uint32_t>(n);*this=next;return Status::Applied;
 }
 Status undo(Version expected,unsigned seat,std::uint64_t generation,Ledger& l){
    if(expected!=version_)return Status::Stale;
    if(seat||generation!=1)return Status::Invalid;
    if(auto s=identity(l,true);s!=Status::Applied)return s;
    if(!used_)return point_?Status::Locked:Status::Empty;
    if(!canBump())return Status::Unavailable;
    auto next=*this;auto a=next.actions_[--next.used_];
    if(next.amount(a.bet)<a.amount)return Status::Unavailable;
    next.raw(a.bet)-=a.amount;
    if(!fits(std::uint64_t(l[0].chips)+a.amount,l[0].otherGross,next.reservedGross(0)))return Status::BalanceLimit;
    next.bump();l[0].chips+=a.amount;*this=next;return Status::Applied;
 }
 Status takeDown(Version expected,Bet b,Ledger& l){
    if(expected!=version_)return Status::Stale;if(!valid(b))return Status::Invalid;
    if(auto s=identity(l,true);s!=Status::Applied)return s;
    if(!amount(b))return Status::Empty;if(!removable(b))return Status::Locked;if(!canBump())return Status::Unavailable;
    auto next=*this;std::uint64_t refund=next.amount(b);next.raw(b)=0;
    if(b==Bet::DontPass){refund+=next.amount(Bet::DontOdds);next.raw(Bet::DontOdds)=0;}
    // Remove only actions targeting refunded bets; other pre-roll undo history survives.
    unsigned k=0;for(unsigned i=0;i<next.used_;++i){auto a=next.actions_[i];if(a.bet!=b&&!(b==Bet::DontPass&&a.bet==Bet::DontOdds))next.actions_[k++]=a;}next.used_=k;
    if(!fits(std::uint64_t(l[0].chips)+refund,l[0].otherGross,next.reservedGross(0)))return Status::BalanceLimit;
    next.bump();l[0].chips+=static_cast<std::uint32_t>(refund);*this=next;return Status::Applied;
 }
 Status hostRoll(Version expected,Dice d,Ledger& l){return resolve(expected,d,l,false);}
 // Shared-room authority samples one outcome, even for empty observing seats.
 Status hostSharedRoll(Version expected,Dice d,Ledger& l){return resolve(expected,d,l,true);}
 static Rules joinSharedPoint(unsigned point){Rules r;if(CrapsRound::validPoint(point))r.point_=point;return r;}
private:
 Status resolve(Version expected,Dice d,Ledger& l,bool shared){
    if(expected!=version_)return Status::Stale;
    if(!d.valid())return Status::Invalid;
    // Field-only loss or take-down can leave an established point without
    // escrow. An explicit free continuation may resolve that point; a wholly
    // idle come-out still requires a bet. No automatic roll or payment.
    if(!shared&&!hasWagers()&&!point_)return Status::Empty;
    if(auto s=identity(l,false);s!=Status::Applied)return s;
    const auto main=CrapsRound::decide(point_,d);if(!main||!canBump(main->resolved()))return Status::Unavailable;
    if(!fits(l[0].chips,l[0].otherGross,reservedGross(0)))return Status::BalanceLimit;
    auto next=*this;next.report_={};next.dice_=d;auto& r=next.report_;
    const unsigned n=d.total();const bool on=point_!=0;
    auto settle=[&](std::uint32_t& s,Result result,Ratio odds){if(!s||result==Result::Pending)return;
       const auto credit=result==Result::Win?std::uint64_t(s)+profit(s,odds):result==Result::Push?s:0;
       r.returned+=credit;r.resolvedStake+=s;s=0;};
    const auto previousPass=amount(Bet::Pass),previousDont=amount(Bet::DontPass);
    settle(next.raw(Bet::Pass),main->pass,{1,1});settle(next.raw(Bet::DontPass),main->dont,{1,1});
    settle(next.raw(Bet::PassOdds),main->pass,ratio(Bet::PassOdds));
    settle(next.raw(Bet::DontOdds),main->dont,ratio(Bet::DontOdds));
    const auto fp=fieldPay(n);settle(next.raw(Bet::Field),fp?Result::Win:Result::Lose,{fp,1});
    // Previously traveled come contracts resolve first. Come odds are OFF
    // on the table come-out; if their base resolves, return odds unchanged.
    for(unsigned i=0;i<numbers.size();++i){
       const auto res=n==numbers[i]?Result::Win:n==7?Result::Lose:Result::Pending;
       settle(next.traveled_[i],res,{1,1});auto b=static_cast<Bet>(index(Bet::ComeOdds4)+i);
       settle(next.raw(b),!on&&res!=Result::Pending?Result::Push:res,ratio(b));
    }
    // Fresh COME bets behave as a separate come-out, then travel to their point.
    auto& comeBet=next.raw(Bet::Come);
    if(comeBet){
       const auto c=CrapsRound::decide(0,d);
       if(c->resolved())settle(comeBet,c->pass,{1,1});
       else {auto i=numberIndex(n);if(!i)return Status::Invalid;next.traveled_[*i]+=comeBet;comeBet=0;}
    }
    // Place bets are off on come-out, pay on their number and stay up.
    std::optional<Bet> repeat;
    for(unsigned i=0;i<numbers.size();++i){auto b=static_cast<Bet>(index(Bet::Place4)+i);auto& s=next.raw(b);
       if(!on||!s)continue;if(n==7)settle(s,Result::Lose,{1,1});
       else if(n==numbers[i]){r.returned+=profit(s,ratio(b));repeat=b;}
    }
    next.point_=main->point;next.clearActions();
    // To keep an already-admitted repeated place win exact at the wallet cap,
    // automatically take only that winning place bet down if leaving it up
    // would exceed reserved exposure. No rounding, clipping or lost credit.
    if(!fits(std::uint64_t(l[0].chips)+r.returned,l[0].otherGross,next.reservedGross(0))&&repeat){
       const auto b=*repeat;const auto s=next.amount(b);r.returned+=s;r.resolvedStake+=s;next.raw(b)=0;r.autoRemoved=true;
    }
    if(!fits(std::uint64_t(l[0].chips)+r.returned,l[0].otherGross,next.reservedGross(0)))return Status::BalanceLimit;
    r.net=static_cast<std::int64_t>(r.returned)-static_cast<std::int64_t>(r.resolvedStake);
    r.profit=r.net>0?static_cast<std::uint64_t>(r.net):0;
    next.last_={version_.round,d,main->pass,main->dont,{},false};
    next.last_.payouts[0]={1,previousPass,previousDont,r.returned,r.net};
    next.bump(main->resolved());l[0].chips+=static_cast<std::uint32_t>(r.returned);*this=next;return Status::Applied;
 }
public:
 Status hostCancel(Version expected,Ledger& l){
    if(expected!=version_)return Status::Stale;if(!hasWagers())return Status::Empty;
    if(auto s=identity(l,false);s!=Status::Applied)return s;
    if(!canBump(true))return Status::Unavailable;
    const auto refund=total();if(!fits(std::uint64_t(l[0].chips)+refund,l[0].otherGross,0))return Status::BalanceLimit;
    l[0].chips+=static_cast<std::uint32_t>(refund);report_={refund,refund,0,0,false,true};
    last_={version_.round,{},Result::Push,Result::Push,{},true};last_.payouts[0]={1,amount(Bet::Pass),amount(Bet::DontPass),refund,0};
    bets_={};traveled_={};point_=0;dice_={};clearActions();bump(true);return Status::Applied;
 }
};
}
