#pragma once
#include "ArcadeScoreUi.h"
#include "PinballHighScoreBridge.h"
namespace Poker3D::ArcadeHighScores {
// Runtime owner lives on the existing solo pinball update thread. Never created
// for standard Steam / hosted guests; no new transport or network messages.
class SoloPinballScores {
 HostStore store_;std::array<std::unique_ptr<SoloPinballHighScores>,PR::cabinetCount> bridges_;ScoreController ui_;
 std::array<bool,PR::cabinetCount> finishError_{};std::array<uint64_t,PR::cabinetCount> beginTry_{},beginTryReset_{};bool errorArmed_{};ScoreKeys previous_{};
public:
 explicit SoloPinballScores(std::filesystem::path root,Lane lane):store_(std::move(root),lane),ui_(store_,std::string(localSoloOwner),{Variant::MidnightExpress,midnightRelease60Rules,Mode::Solo},BoardKey{Variant::MidnightExpress,1,Mode::Solo}){for(auto& b:bridges_)b=std::make_unique<SoloPinballHighScores>(store_,std::string(localSoloOwner));}
 void open(uint64_t now){ui_.open(now);errorArmed_=false;previous_={};}
 void close(){ui_.close();errorArmed_=false;previous_={};}
 void observe(unsigned cabinet,PN::Session const& game,uint64_t now,bool explicitRetry=false){if(cabinet>=bridges_.size())return;auto const& v=game.view();if(finishError_[cabinet]&&!explicitRetry)return;
  if(v.phase==PinballMidnight::Phase::Ready&&v.ballNumber==1&&v.score==0&&beginTry_[cabinet]&&now==beginTry_[cabinet]&&v.visualReset==beginTryReset_[cabinet])return;
  try{auto receipt=bridges_[cabinet]->observe(game,now);if(receipt)ui_.offer(*receipt);finishError_[cabinet]=false;if(v.phase==PinballMidnight::Phase::Ready){beginTry_[cabinet]=now;beginTryReset_[cabinet]=v.visualReset;}}
  catch(StoreError const&){if(v.phase==PinballMidnight::Phase::GameOver){finishError_[cabinet]=true;errorArmed_=false;}else{ui_.error("SCORES UNAVAILABLE | THIS GAME MAY NOT RECORD");beginTry_[cabinet]=now;beginTryReset_[cabinet]=v.visualReset;}}
 }
 bool captures(unsigned cabinet)const{return ui_.captures()||(cabinet<finishError_.size()&&finishError_[cabinet]);}
 void update(unsigned cabinet,PN::Session const& game,ScoreKeys keys,uint64_t now){if(cabinet>=bridges_.size())return;auto last=previous_;previous_=keys;if(finishError_[cabinet]){if(!keys.focus){errorArmed_=false;return;}if(!errorArmed_){if(!keys.enter&&!keys.escape)errorArmed_=true;return;}if(keys.enter&&!last.enter)observe(cabinet,game,now,true);else if(keys.escape&&!last.escape){bridges_[cabinet]->discardIncomplete();finishError_[cabinet]=false;ui_.error("UNSAVED SCORE DISCARDED");}return;}
  const auto phase=game.view().phase;ui_.update(keys,now,phase==PinballMidnight::Phase::Ready||phase==PinballMidnight::Phase::GameOver);}
 ScorePanel panel(unsigned cabinet)const{if(cabinet<finishError_.size()&&finishError_[cabinet])return {"HIGH SCORE NOT SAVED\n\nSTORAGE UNAVAILABLE\nENTER RETRY | ESC DISCARD UNSAVED SCORE","SCORES UNAVAILABLE",true};return ui_.panel();}
};
}
