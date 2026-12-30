#pragma once
#include "BubbleMultiRuntimeStation.h"
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
namespace Poker3D::BubbleMultiRuntimeHud {
using Box=HudStyleLayout::Box;
namespace F=BubbleMultiFocus;namespace P=BubbleMultiPlacement;namespace V=BubbleMultiPresentation;
struct Rect{float x{},y{},r{},b{};bool overlaps(Rect q)const{return x<q.r&&q.x<r&&y<q.b&&q.y<b;}};
inline Rect rect(Box b){return {b.x,b.y,b.x+b.w,b.y+b.h};}
inline Rect expand(Rect r,float d){return {r.x-d,r.y-d,r.r+d,r.b+d};}
inline Rect projectBounds(const F::View& view,std::span<const glm::vec3> points,int w,int h){
 Rect r{1.e8f,1.e8f,-1.e8f,-1.e8f};
 for(auto p:points){auto q=PlayView::project(view.basis,p,view.lens,view.ratio);float x=(q.x+1)*w*.5f,y=(1-q.y)*h*.5f;
   r.x=std::min(r.x,x);r.y=std::min(r.y,y);r.r=std::max(r.r,x);r.b=std::max(r.b,y);}
 return r;
}
inline std::vector<Rect> reserves(F::Seat seat,const F::View& view,int w,int h){
 std::vector<Rect> out;
 Rect faces{1.e8f,1.e8f,-1.e8f,-1.e8f},dice=faces;
 auto append=[](Rect& a,Rect b){a.x=std::min(a.x,b.x);a.y=std::min(a.y,b.y);a.r=std::max(a.r,b.r);a.b=std::max(a.b,b.b);};
 for(const auto& f:V::faces)if(f.machine==seat.machine&&f.station==seat.station){
  std::array<glm::vec3,4> p{P::origin(seat.machine)+f.tl,P::origin(seat.machine)+f.tr,P::origin(seat.machine)+f.bl,P::origin(seat.machine)+f.br};
  append(faces,projectBounds(view,p,w,h));
 }
 for(const auto& d:V::dice)if(d.machine==seat.machine){
  auto p=PlayView::corners({P::origin(seat.machine)+d.settled-glm::vec3(.11f),P::origin(seat.machine)+d.settled+glm::vec3(.11f)});
  append(dice,projectBounds(view,p,w,h));
 }
 out.push_back(expand(faces,6));out.push_back(expand(dice,6));
 // Wallet + HP/stamina use their original top-right scale. Reserve the whole
 // column, including max wallet digits, instead of moving unrelated HUDs.
 const auto z=HudViewport::scale(w,h);
 out.push_back({w-328.f*z-6,0,float(w),360.f*z+6});
 return out;
}
inline std::string wrap(std::string_view s,float allowed,bool deco){
 std::string out;
 float row=0;
 for(std::size_t i=0;i<s.size();){
  if(s[i]=='\n'){out+='\n';row=0;++i;continue;}
  if(s[i]==' '){++i;continue;}
  const auto end=s.find_first_of(" \n",i);
  auto token=s.substr(i,end==s.npos?s.size()-i:end-i);i=end==s.npos?s.size():end;
  const float len=HudStyleLayout::textWidth(token,deco),gap=row?HudStyleLayout::advance(' ',deco):0;
  if(len>allowed)return {}; // never split readable control words into fragments
  if(row&&row+gap+len>allowed){out+='\n';row=0;}
  if(row){out+=' ';row+=gap;}
  for(char c:token){
    const auto a=HudStyleLayout::advance(c,deco);
    if(row&&row+a>allowed){out+='\n';row=0;}
    out+=c;row+=a;
  }
 }
 return out;
}
struct Card {std::string text;Box box{};};
inline Card measure(std::string_view text,float maxWidth,float scale,bool deco){
 auto wrapped=wrap(text,maxWidth/scale-48.f,deco);if(wrapped.empty())return {};
 float longest=0,row=0;unsigned rows=1;
 for(char c:wrapped){if(c=='\n'){longest=std::max(longest,row);row=0;++rows;}else row+=HudStyleLayout::advance(c,deco);}
 return {std::move(wrapped),{0,0,(std::max(row,longest)+48.f)*scale,(60.f+24.f*(rows-1))*scale,scale}};
}
inline bool clear(Rect r,std::span<const Rect> blocks){return std::none_of(blocks.begin(),blocks.end(),[&](Rect b){return r.overlaps(b);});}
inline std::vector<Card> candidates(std::string_view text,std::span<const Rect> blocks,int w,int h,float scale,bool deco,bool controls=false){
 constexpr float margin=6.f;
 std::vector<float> xs{margin},ys{margin},rs{w-margin},bs{h-margin};
 for(auto r:blocks){if(r.r>=margin&&r.r<w-margin)xs.push_back(r.r);if(r.b>=margin&&r.b<h-margin)ys.push_back(r.b);
  if(r.x>margin&&r.x<=w-margin)rs.push_back(r.x);if(r.y>margin&&r.y<=h-margin)bs.push_back(r.y);}
 std::vector<Card> out;
 for(float x:xs)for(float y:ys)for(float right:rs)for(float bottom:bs){
   if(right-x<90*scale||bottom-y<60*scale)continue;
   const Rect area{x,y,right,bottom};if(!clear(area,blocks))continue;
   auto c=measure(text,right-x,scale,deco);
   if(c.text.empty()||c.box.w>right-x+.001f||c.box.h>bottom-y+.001f)continue;
   if(controls&&(c.box.w<std::min(w*.3f,220.f*scale)&&c.text.size()>35))continue;
   if(controls&&std::count(c.text.begin(),c.text.end(),'\n')>4)continue;
   for(float X:{x,right-c.box.w})for(float Y:{y,bottom-c.box.h}){
      c.box.x=X;c.box.y=Y;if(clear(rect(c.box),blocks))out.push_back(c);
   }
 }
 // Prefer compact top/left cards but retain alternatives on distinct flanks.
 std::sort(out.begin(),out.end(),[](const Card& a,const Card& b){
   auto score=[](const Card& c){return c.box.h*2+c.box.y*.15f+c.box.x*.015f;};return score(a)<score(b);
 });
 std::vector<Card> unique;
 for(auto& c:out)if(std::none_of(unique.begin(),unique.end(),[&](const Card& old){return old.box==c.box&&old.text==c.text;})){
     unique.push_back(std::move(c));if(unique.size()==48)break;
 }
 return unique;
}
struct Layout {
 std::vector<Card> cards;bool intentionalModal{},valid{};
 int width{},height{};
 bool matches(int w,int h)const{return valid&&w==width&&h==height;}
 BubbleMultiRuntimeStation::ModalAction modal(float x,float y)const{
    using A=BubbleMultiRuntimeStation::ModalAction;
    if(!intentionalModal||cards.size()!=4)return A::None;
    for(unsigned i=1;i<4;++i)if(cards[i].box.contains(x,y))return static_cast<A>(i);
    return A::None;
 }
 bool blocks(float x,float y)const{
  if(!valid||intentionalModal)return true;
  return std::any_of(cards.begin(),cards.end(),[&](const Card& c){return c.box.contains(x,y);});
 }
};
template<class Wallet>Layout compose(const BubbleMultiRuntimeStation::Station<Wallet>& s,const F::View& view,int w,int h,bool deco){
 Layout out;out.width=w;out.height=h;if(!s.active()||w<1||h<1)return out;
 const auto text=s.text();const auto id=s.seat()->machine;const auto& round=*s.state(id);const auto state=*s.publicView(id);
 const float preferred=std::max(.85f,HudViewport::scale(w,h)*1.05f);
 if(s.rulePage()){
   // Intentional read-only modal: click-through is blocked across the whole
   // focused area; keyboard Left/Right/R/Esc remains explicit. Never pretend
   // an obscured physical Roll/Leave can be clicked.
   auto rules=text.selection+"\nTimer continues; no bet or roll while reading.";
   const auto scale=std::max(.75f,std::min(preferred,w/600.f));
   auto body=measure(rules,w*.91f,scale,deco);
   if(body.box.h>h*.72f)body=measure(rules,w*.91f,.75f,deco);
   std::array<Card,3> buttons{measure("Prev [Left]",w*.30f,.80f,deco),
       measure("Next [Right]",w*.30f,.80f,deco),measure("Close [R]",w*.30f,.80f,deco)};
   float width=8,height=0;for(const auto& b:buttons){width+=b.box.w;height=std::max(height,b.box.h);}
   const float total=body.box.h+height+6;
   if(total>h-12||width>w-12||body.box.w>w-12)return out;
   body.box.x=(w-body.box.w)*.5f;body.box.y=(h-total)*.5f;
   const float y=body.box.y+body.box.h+6;float x=(w-width)*.5f;
   out.cards.push_back(std::move(body));
   for(auto& b:buttons){b.box.x=x;b.box.y=y;x+=b.box.w+4;out.cards.push_back(std::move(b));}
   out.intentionalModal=out.valid=true;return out;
 }
 auto selected=text.selection.substr(0,text.selection.find('\n',text.selection.find('\n')+1));
 std::string summary=std::string(s.title())+"\nLIVE "+std::to_string(round.total())+" | RETURN "+std::to_string(round.report().returned)+
    "\nNET "+std::to_string(round.report().net)+"\n"+selected;
 const auto n=text.status.find('\n',text.status.find(" NET "));if(n!=std::string::npos)summary+=text.status.substr(n);
 std::string controls;
 using Phase=BubbleSolo::Phase;
 if(state.phase==Phase::Waiting||state.phase==Phase::Betting){
  controls="Left/Right bet | Up/Down size | B add | X remove\nBackspace undo | R Help | E Leave";
  if(state.phase==Phase::Waiting&&round.point()&&!round.hasWagers())controls+=" | Enter free roll";
 }else if(state.phase==Phase::Shooter&&state.shooter==s.seat()->station)
  controls="Enter / Roll: launch\nAuto rolls at timeout | R help | E leave";
 else if(state.phase==Phase::Rolling)controls="Dice rolling | R help | E leave";
 else if(state.phase==Phase::Fault)controls="Fault: escrow held | R help | E leave";
 else controls="Result | R help | E leave";
 const auto reserved=reserves(*s.seat(),view,w,h);
 // Test the two panels against exact projected bounds, each other and wallet.
 // Readability floor 12px glyphs, with larger text on high-DPI viewports.
 for(float scale:{preferred,std::max(.75f,preferred*.88f),.75f}){
   for(auto status:candidates(summary,reserved,w,h,scale,deco)){
     auto blocked=reserved;blocked.push_back(expand(rect(status.box),4));
     auto b=candidates(controls,blocked,w,h,scale,deco,true);
     if(!b.empty()){out.cards={std::move(status),std::move(b.front())};out.valid=true;return out;}
   }
   for(auto control:candidates(controls,reserved,w,h,scale,deco,true)){
     auto blocked=reserved;blocked.push_back(expand(rect(control.box),4));
     auto b=candidates(summary,blocked,w,h,scale,deco);
     if(!b.empty()){out.cards={std::move(b.front()),std::move(control)};out.valid=true;return out;}
   }
 }
 return out; // caller disables pointer on an unsupported viewport
}
inline constexpr std::array<const char*,4> keys{"bubblemulti.status","bubblemulti.controls","bubblemulti.next","bubblemulti.close"};
inline void clear(NeutralHud& h){for(auto key:keys)h.remove(key);}
inline void draw(NeutralHud& h,const Layout& l){
 for(unsigned i=0;i<keys.size();++i){
   if(l.valid&&i<l.cards.size())h.setRuleBox(keys[i],l.cards[i].text,l.cards[i].box,NeutralHud::Tone::Normal);
   else h.remove(keys[i]);
 }
}
// Projection and text are stable between gameplay transitions; don't run the
// placement search continuously on unchanged 3D frames.
class Cache {
 std::optional<F::Seat> seat_;
 int width_{},height_{};bool deco_{};
 std::string text_;
 Layout layout_;
public:
 template<class Wallet>const Layout& get(const BubbleMultiRuntimeStation::Station<Wallet>& s,const F::View& view,int w,int h,bool deco){
   const auto t=s.text();auto key=t.status+"\n"+t.selection+"\n"+t.controls;
   if(seat_!=s.seat()||width_!=w||height_!=h||deco_!=deco||text_!=key){
      seat_=s.seat();width_=w;height_=h;deco_=deco;text_=std::move(key);layout_=compose(s,view,w,h,deco);
   }
   return layout_;
 }
};
}
#endif
