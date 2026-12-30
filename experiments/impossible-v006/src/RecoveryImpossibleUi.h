#pragma once
#include "RecoveryImpossibleCelebration.h"
namespace Poker3D::RecoveryImpossible {
// Front-end model consumes only public View. It cannot score or credit anything.
struct Screen {std::string title="BROKE? LOST? / IMPOSSIBLE",headline,clock,field,submit,promptLabel;std::array<std::string,4> options{};std::optional<unsigned> selected;bool typed{},enabled{},menu{},notesAvailable{},notesOpen{},needsPoll{};Celebration celebration{};};
inline std::string minsec(unsigned sec){return std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60);}
class Controller {
 View v_{};Tick received_{};std::optional<unsigned> selected_;std::string field_;bool waiting_{},notesOpen_{};CelebrationController celebration_;
public:
 void receive(View v,Tick now){if(v.phase==Phase::Passed&&(v.chipsAwarded!=Reward||!v.receiptToken))v={};if(v.attempt!=v_.attempt||v.promptToken!=v_.promptToken){selected_.reset();field_.clear();}if(!v.studyNotesAvailable||v.phase==Phase::MultipleChoice||v.phase==Phase::Typed)notesOpen_=false;celebration_.receive(v,now);v_=std::move(v);received_=now;waiting_=false;}
 void select(unsigned option){if(!waiting_&&v_.phase==Phase::MultipleChoice&&option<4)selected_=option;}
 void input(std::string_view s){if(!waiting_&&v_.phase==Phase::Typed&&s.size()<=96&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<=126;}))field_=std::string(s);}
 bool openNotes(Tick now){auto s=render(now);if(!s.notesAvailable||s.celebration.active||waiting_)return false;notesOpen_=true;return true;}
 void closeNotes(){notesOpen_=false;}
 unsigned remaining(Tick now,unsigned initial)const{auto elapsed=now>=received_?std::chrono::duration_cast<std::chrono::seconds>(now-received_).count():0;return elapsed>=initial?0:initial-static_cast<unsigned>(elapsed);}
 Screen render(Tick now)const{Screen s;s.celebration=celebration_.render(now);if(s.celebration.active){s.headline=s.celebration.headline;s.field=s.celebration.amount;s.submit=s.celebration.skip;s.enabled=true;return s;}s.notesAvailable=v_.studyNotesAvailable&&v_.phase!=Phase::MultipleChoice&&v_.phase!=Phase::Typed;
 if(notesOpen_&&s.notesAvailable){s.title="BROKE? LOST? / READING ROOM";s.headline="HOUSE STUDY NOTES";s.submit="RETURN";s.enabled=true;s.notesOpen=true;s.menu=true;return s;}
 switch(v_.phase){case Phase::MultipleChoice:case Phase::Typed:s.headline=v_.prompt;s.promptLabel=v_.label==PromptLabel::WhArchive?"WH ARCHIVE":v_.label==PromptLabel::ReadingRoom?"READING ROOM":"";s.clock=minsec(remaining(now,v_.seconds));s.options=v_.choices;s.typed=v_.phase==Phase::Typed;s.field=field_;s.selected=selected_;s.submit="SUBMIT";s.enabled=!waiting_&&remaining(now,v_.seconds)>0&&(s.typed?validTypedInput(field_):selected_.has_value());break;case Phase::Passed:s.headline="CHALLENGE PASSED";s.field="5,000 CHIPS CREDITED";s.submit="RETURN";s.menu=true;s.enabled=true;break;case Phase::Failed:s.headline="CHALLENGE FAILED";s.field="0 CHIPS CREDITED";s.submit="RETURN";s.menu=true;s.enabled=true;break;default:s.headline="IMPOSSIBLE";auto retry=remaining(now,v_.retrySeconds);s.field=retry?"Impossible available in "+minsec(retry):"";s.needsPoll=v_.retrySeconds&&!retry;s.submit="BEGIN";s.enabled=v_.phase==Phase::Ready&&!v_.retrySeconds;s.menu=true;break;}return s;}
 std::optional<Intent> submit(Tick now){auto s=render(now);if(!s.enabled||waiting_)return{};if(s.celebration.active){celebration_.skip();return{};}if(s.notesOpen){notesOpen_=false;return{};}Intent i{};if(v_.phase==Phase::Passed||v_.phase==Phase::Failed)i.action=Action::Menu;else if(v_.phase==Phase::Ready)i.action=Action::Start;else{ i.action=s.typed?Action::Text:Action::Choice;i.attempt=v_.attempt;i.promptToken=v_.promptToken;if(s.typed)i.text=field_;else i.choice=*selected_;}waiting_=true;return i;}
 Intent cancel(){notesOpen_=false;celebration_.skip();waiting_=true;Intent i;i.action=Action::Cancel;return i;}
 // Closing the modal must call cancel and preserve existing focus/input-release fence.
};
}
