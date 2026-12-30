#include "ArcadePinballSolo.h"
#include <cassert>
#include <iostream>
#include <filesystem>
using namespace Poker3D::ArcadeHighScores;
namespace PN=Poker3D::PinballNativeEvents;
namespace PM=Poker3D::PinballMidnight;
int main(int argc,char** argv){
    assert(argc==2);
    const auto root=std::filesystem::absolute(argv[1]).lexically_normal();
    assert(!std::filesystem::exists(root)); // never inspect or modify an existing real profile
    HostStore store(root,Lane::Test);
    const auto now=1700000000ULL;const auto owner=std::string(localSoloOwner);
    BoardKey current{Variant::MidnightExpress,midnightV006Rules,Mode::Solo},old{Variant::MidnightExpress,2,Mode::Solo};
    auto tid=store.begin(old,owner);auto oldReceipt=store.complete(tid,owner,123456,now);
    assert(oldReceipt.status==Status::Pending&&store.claim(tid,owner,"OLD",now+1).status==Status::Saved);
    SoloPinballHighScores bridge(store,owner);PN::Session session;assert(session.open());assert(!bridge.observe(session,now+2));
    for(unsigned ball=0;ball<3;++ball){
        session.advanceInput(.01,{});for(int i=0;i<8;++i)session.advanceInput(.1,{true,false,false});
        session.advanceInput(.01,{});const auto launch=*session.commands().launch;
        assert(session.acknowledgeLaunch(launch.stamp,launch.sequence)==PN::Receipt::Applied);
        assert(session.contact({session.commands().stamp,1,PN::Part::PopBumper,0,PN::Edge::Begin})==PN::Receipt::Applied);
        assert(session.contact({session.commands().stamp,2,PN::Part::Drain,0,PN::Edge::Begin})==PN::Receipt::Applied);
        if(ball<2)assert(!bridge.observe(session,now+3+ball));
    }
    assert(session.view().phase==PM::Phase::GameOver);
    const auto result=bridge.observe(session,now+6);assert(result&&result->status==Status::Pending&&result->board==current&&result->score==session.view().score&&result->score>0);
    assert(!bridge.observe(session,now+6));
    ScoreController ui(store,owner,current,old);ui.open(now+7);assert(ui.captures());
    ScoreKeys k;k.enter=true;ui.update(k,now+8,true);assert(ui.pending()); // held on entry cannot submit
    k={};ui.update(k,now+9,true);k.letters[0]=true;ui.update(k,now+10,true);k={};ui.update(k,now+11,true);k.letters[1]=true;ui.update(k,now+12,true);k={};ui.update(k,now+13,true);k.letters[2]=true;ui.update(k,now+14,true);k={};ui.update(k,now+15,true);k.enter=true;ui.update(k,now+16,true);assert(!ui.pending());
    HostStore reopened(root,Lane::Test);const auto scores=reopened.leaderboard(current,now+17);assert(scores.size()==1&&scores[0].initials=="ABC"&&scores[0].score==result->score);
    const auto past=reopened.leaderboard(old,now+17);assert(past.size()==1&&past[0].score==123456&&past[0].initials=="OLD");
    assert(!std::filesystem::exists(root/"WhiteHouse"/"ArcadeScores"/"live"));
    auto bad=std::string(64,'f');bool rejected=false;try{reopened.claim(result->ticket,bad,"BAD",now+17);}catch(StoreError const& e){rejected=e.code==Error::NotAuthorized;}assert(rejected);
    auto expired=reopened.begin(current,owner);auto exp=reopened.complete(expired,owner,999999,now+20);assert(exp.status==Status::Pending);assert(reopened.claim(expired,owner,"XYZ",now+20+claimSeconds).status==Status::Expired);
    std::cout<<"Arcade scoreboard: actual 3-ball native session; exact V006 rules; persisted ABC; prior rules isolated; release fence, duplicate, owner and expiry PASS\n";
}
