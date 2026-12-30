#pragma once
// Private source projection. Caller must establish the authenticated seat;
// this class deliberately cannot send wagers or control the walking avatar.
#include "BubbleMultiPresentation.h"
#include "PlayView.h"
namespace Poker3D::BubbleMultiFocus {
namespace P=BubbleMultiPlacement; namespace V=BubbleMultiPresentation;
using V::Id;
struct Seat {Id machine;unsigned station; bool operator==(const Seat&)const=default;};
inline bool valid(Seat s){return (s.machine==Id::Crown||s.machine==Id::Personal)&&s.station<BubbleMultiMachine::seatCount(s.machine);}
struct View {PlayView::Basis basis;float lens;float ratio;};
inline std::optional<View> compose(Seat s,float ratio) {
    if(!valid(s)||!std::isfinite(ratio)||ratio<=0)return {};
    const auto origin=P::origin(s.machine),facing=P::facing(s.machine,s.station);
    const auto eye=P::stand(s.machine,s.station)+glm::vec3(0,s.machine==Id::Personal?1.78f:1.62f,0);
    const auto basis=PlayView::look(eye,origin+glm::vec3(0,s.machine==Id::Personal?1.30f:1.22f,0)-facing*.35f);
    std::vector<glm::vec3> bounds;
    for(const auto& f:V::faces)if(f.machine==s.machine&&f.station==s.station)
      for(auto p:{f.tl,f.tr,f.bl,f.br})bounds.push_back(origin+p);
    // Actual settled die pivots with a conservative 110mm die/pip envelope.
    for(const auto& d:V::dice)if(d.machine==s.machine)
      for(auto p:PlayView::corners({d.settled-glm::vec3(.11f),d.settled+glm::vec3(.11f)}))bounds.push_back(origin+p);
    return View{basis,PlayView::fov(basis,bounds,ratio,32.f,.88f,.88f),ratio};
}
// Save/restore exact relaxed camera (including original mouse look/FOV).
// Switching authenticated seat does not overwrite that original snapshot.
class Session {
    std::optional<View> relaxed_;
    std::optional<Seat> seat_;
public:
    std::optional<View> engage(Seat s,const View& current,float ratio){
      auto desired=compose(s,ratio);if(!desired)return {};
      if(!relaxed_)relaxed_=current;seat_=s;return desired;
    }
    std::optional<View> resize(float ratio)const{return seat_?compose(*seat_,ratio):std::nullopt;}
    std::optional<View> restore(){auto old=relaxed_;relaxed_.reset();seat_.reset();return old;}
    std::optional<V::Hit> pick(Seat s,const View& current,glm::vec2 ndc,bool inputAllowed)const{
      if(!inputAllowed||!seat_||*seat_!=s||!valid(s)||!std::isfinite(ndc.x)||!std::isfinite(ndc.y)||
        std::abs(ndc.x)>1||std::abs(ndc.y)>1)return {};
      auto expected=compose(s,current.ratio);
      if(!expected||current.lens!=expected->lens||
        glm::distance(current.basis.eye,expected->basis.eye)>.0001f||
        glm::distance(current.basis.forward,expected->basis.forward)>.0001f||
        glm::distance(current.basis.up,expected->basis.up)>.0001f||
        glm::distance(current.basis.right,expected->basis.right)>.0001f)return {};
      return V::pick(s.machine,s.station,current.basis.eye,PlayView::ray(current.basis,ndc,current.lens,current.ratio));
    }
};
}
