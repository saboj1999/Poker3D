#pragma once
#include "ImpossibleLiveRoom.h"
#include "RoomPokerTables.h"
namespace Poker3D::RecoveryImpossible::Fixtures {
inline Bank synthetic(){Bank b;for(unsigned j=0;j<24;++j){std::string stem="Synthetic prompt "+std::to_string(j)+" "+std::string(290,'Q');b.mc.push_back({std::move(stem),{std::string(110,'A'),std::string(110,'B'),std::string(110,'C'),std::string(110,'D'),std::string(110,'E'),std::string(110,'F')},1});}for(unsigned j=0;j<18;++j)b.typed.push_back({"Synthetic typed "+std::to_string(j),{"42"},Match::Exact,{}});return b;}
inline Intent answer(const View&v){Intent i{};i.attempt=v.attempt;i.promptToken=v.promptToken;if(v.phase==Phase::Typed){i.action=Action::Text;i.text="42";}else{i.action=Action::Choice;for(unsigned j=0;j<4;++j)if(v.choices[j]==std::string(110,'B'))i.choice=j;}return i;}
inline bool broke(Phase2::RoomPokerTables& room,unsigned peer){auto w=room.cashierState(peer);return w&&room.submitCashier(peer,{1,ExchangeDirection::BuyChips,w->money},true)==ExchangeResult::Applied&&room.setRouletteChips(peer,100);}
}
