#pragma once
#include "RecoveryImpossible.h"
namespace Poker3D::RecoveryImpossible {
// Presentation only. The host has already credited exactly 5000 chips before
// an authenticated Passed View exists. No UI animation can initiate settlement.
enum class CelebrationStyle {Audit,Register,Portrait};
struct Celebration {bool active{};CelebrationStyle style{};unsigned stage{};std::string headline,subtitle,amount,skip;};
inline constexpr auto celebrationLength=std::chrono::milliseconds(4200);
class CelebrationController {
 std::set<std::uint64_t> seen_{};Tick began_{};bool active_{};CelebrationStyle style_{};
public:
 void receive(View const& v,Tick now){
  if(v.phase!=Phase::Passed||v.chipsAwarded!=Reward||!v.receiptToken){active_=false;return;}
  if(!seen_.insert(v.receiptToken).second)return;
  began_=now;active_=true;style_=CelebrationStyle(v.receiptToken%3);
 }
 void skip(){active_=false;}
 Celebration render(Tick now)const{Celebration c;if(!active_||now<began_||now-began_>=celebrationLength)return c;c.active=true;c.style=style_;auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-began_).count();c.stage=ms<500?0:ms<1400?1:ms<2700?2:3;c.amount="+5,000 CHIPS";c.skip="E / ENTER  SKIP";switch(c.style){case CelebrationStyle::Audit:c.headline="THE HOUSE HAS MADE A MISTAKE";c.subtitle=c.stage<2?"EMERGENCY AUDIT":"FILE UNDER: NEVER AGAIN";break;case CelebrationStyle::Register:c.headline="WE WOULD RATHER NOT DISCUSS THIS";c.subtitle=c.stage<2?"EMERGENCY RECEIPT":"TELL NO ONE.";break;case CelebrationStyle::Portrait:c.headline="THE FOUNDER NEVER BUDGETED FOR THIS";c.subtitle=c.stage<2?"THE HOUSE ALWAYS REMEMBERS":"NOT IN THE ANNUAL REPORT.";break;}return c;}
};
}
