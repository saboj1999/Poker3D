#pragma once
#include "BlackjackCardLayout.h"
#include "CardMotion.h"
#include "CasinoTableWire.h"
#include "BlackjackPresentationGate.h"
#include "TableProps.h"
#include <glm/gtc/matrix_transform.hpp>
#include <optional>

namespace Poker3D {
class BlackjackCardVisuals {
    using Obj=Caldera::Engine::CalderaObject;
    using Pose=BlackjackCards::Pose;
    using MotionPose=CardMotion::Pose;
    static_assert(BlackjackCards::meshCardWidth==tableProps::cardW &&
                  BlackjackCards::meshCardLength==tableProps::cardL);
    using Targets=std::array<CardMotion::Target,108>;
    struct Meshes {std::uint32_t top=INVALID_ID,back=INVALID_ID;};
    struct Layer {
        std::optional<Obj> top,back;
        unsigned code=BlackjackCards::invalid;
        void reset() {
            if(top) top->destroy();
            if(back) back->destroy();
            top.reset();back.reset();code=BlackjackCards::invalid;
        }
    };
    std::array<Meshes,BlackjackCards::faceDown+1> meshes_{};
    std::uint32_t atlas_=INVALID_ID,back_=INVALID_ID,faceUpBase_=INVALID_ID;
    CardDecks::Deck deck_=CardDecks::Deck::Legacy;
    std::array<std::array<Layer,2>,108> layers_{};
    CardMotion::Track<108,CardMotion::CasualTiming> motion_;
    std::uint64_t round_=1,revision_=0;
    std::optional<CasinoTableWire::State> onlineCards_;
    std::array<bool,4> splitBefore_{};
    static MotionPose anchor(Pose p) {return {p.x,p.y,p.z,std::atan2(-p.rightZ,p.rightX)};}
    static constexpr MotionPose shoe{.65f,.808f,-.29f,0};
    static constexpr MotionPose discard{-.65f,.809f,-.29f,0};
    void show(Caldera::Engine::Engine& e,glm::vec3 origin,float dt) {
        motion_.tick(dt);
        for(unsigned i=0;i<layers_.size();++i) {
            const auto pair=motion_.sample(i);
            render(e,layers_[i][0],pair.card,origin);
            render(e,layers_[i][1],pair.collecting,origin);
        }
    }
    static unsigned playerOrder(unsigned seat,unsigned hand,unsigned i) {
        return hand?i+1u:i<2?8u*i+2u*seat:8u+i;
    }

    void render(Caldera::Engine::Engine& e,Layer& layer,const CardMotion::Sample& sample,glm::vec3 origin) {
        if(!sample.visible()){
            if(layer.top) layer.reset();
            return;
        }
        constexpr char atlas[]="poker3d-holdem-atlas.png", back[]="poker3d-card-back.png";
        const bool hidden=sample.surface!=CardMotion::Surface::Face || sample.face==0 || sample.face>52;
        const unsigned code=hidden?BlackjackCards::faceDown:unsigned(sample.face)-1u;
        if(back_==INVALID_ID) {
            const auto family=CardDecks::resolve(e,deck_,INVALID_ID);
            atlas_=family.ids[CardDecks::Atlas];back_=family.ids[CardDecks::Back];
        }
        auto& m=meshes_.at(code);
        if(m.top==INVALID_ID) {
            tableProps::Batches b;
            if(hidden) {
                // This object has no rank/suit or concealed face on its underside.
                tableProps::card(b,{},0,back,false);
            } else {
                const auto col=code%13,row=code/13;
                const glm::vec4 tile{(152.f*col+1.5f)/2048.f,(212.f*row+1.5f)/1024.f,149.f/2048.f,209.f/1024.f};
                tableProps::card(b,{},0,atlas,false,tile);
                if(faceUpBase_==INVALID_ID) {
                    const auto& base=b.at(back);
                    faceUpBase_=e.addMesh(base.vertices,base.indices);
                }
                m.back=faceUpBase_;
            }
            const auto& top=b.at(hidden?back:atlas);
            m.top=e.addMesh(top.vertices,top.indices);
        }
        auto ensure=[&](std::optional<Obj>& o,std::uint32_t mesh,std::uint32_t tex) {
            if(mesh==INVALID_ID||tex==INVALID_ID) throw std::runtime_error("Blackjack card asset unavailable");
            o.emplace(e.addObject(mesh,tex));
        };
        if(layer.code!=code) {
            layer.reset();
            ensure(layer.top,m.top,hidden?back_:atlas_);
            if(!hidden) ensure(layer.back,m.back,back_);
            layer.code=code;
        }
        const auto& p=sample.pose;
        // Rotate around the card's center, not its lower corner. Keep a lifted
        // clearance over the felt while rolling through the edge-on midpoint.
        const auto offset=BlackjackCards::width*.5f*std::sin(sample.roll);
        auto matrix=glm::translate(glm::mat4(1.f),origin+glm::vec3(p.x,p.y+offset,p.z));
        matrix=glm::rotate(matrix,p.yaw,glm::vec3(0,1,0));
        matrix=glm::rotate(matrix,sample.roll,glm::vec3(0,0,1));
        matrix=glm::scale(matrix,glm::vec3(BlackjackCards::drawScale,1.f,BlackjackCards::drawScale));
        layer.top->setModelMatrix(matrix);
        if(layer.back) layer.back->setModelMatrix(matrix);
    }
public:
    bool settled() const{return revision_ && motion_.settled();}
    bool onlineReady(const CasinoTableWire::State& s)const{return onlineCards_ && BlackjackPresentation::sameCards(*onlineCards_,s) && settled();}
    void setDeck(CardDecks::Deck deck) {
        if(back_!=INVALID_ID && deck!=deck_) throw std::logic_error("Cannot change a loaded blackjack deck");
        deck_=deck;
    }
    void clear() {
        if(!revision_) return;
        for(auto& perCard:layers_) for(auto& layer:perCard) if(layer.top || layer.back) layer.reset();
        motion_.clear();round_=1;revision_=0;splitBefore_={};onlineCards_.reset();
    }
    void sync(Caldera::Engine::Engine& e,glm::vec3 origin,unsigned seat,const BlackjackRound& round,
              bool accepted,bool newRound,float dt) {
        using namespace BlackjackCards;
        if(seat>=seats.size() || round.phase()==BlackjackRound::Phase::Ready) return;
        if(!revision_) motion_.observe({round_,++revision_},{},shoe,discard,CardMotion::Observe::Baseline);
        if(accepted || revision_==1) {
            Targets next{};
            auto set=[&](unsigned index,unsigned code,Pose p,unsigned order) {
                if(code==invalid) return;
                const bool hidden=code==faceDown;
                next.at(index)={hidden?CardMotion::Surface::Back:CardMotion::Surface::Face,
                                static_cast<std::uint8_t>(hidden?0u:code+1u),anchor(p),order};
            };
            const bool split=round.handCount()==2;
            if(newRound) splitBefore_={};
            else if(split && !splitBefore_[seat]) {
                const auto moved=face(round.hand(1).cards[0]);
                if(moved!=invalid) motion_.carryFace(seat*24u+1,seat*24u+12,
                    static_cast<std::uint8_t>(moved+1u));
            }
            splitBefore_[seat]=split;
            for(int h=0;h<round.handCount();++h) {
                const auto& hand=round.hand(h);
                for(int i=0;i<hand.size;++i) {
                    const unsigned n=unsigned(i);
                    set(seat*24u+unsigned(h)*12u+n,face(hand.cards[i]),player(seat,unsigned(h),split,n),
                        h? n+1u : n<2 ? 2u*n : 4u+n-2u);
                }
            }
            for(int i=0;i<round.dealerCardCount();++i) {
                const unsigned n=unsigned(i);
                set(96u+n,face(round.dealerCard(i)),dealer(n),n<2?2u*n+1u:n+2u);
            }
            if(round.phase()==BlackjackRound::Phase::Playing) set(97u,faceDown,dealer(1),3);
            if(newRound && revision_>1) ++round_;
            motion_.observe({round_,++revision_},next,shoe,discard);
        }
        show(e,origin,dt);
    }
    void syncOnline(Caldera::Engine::Engine& e,glm::vec3 origin,const CasinoTableWire::State& s,float dt) {
        namespace CW=CasinoTableWire;
        using namespace BlackjackCards;
        if(s.key.game!=CW::Game::Blackjack) return;
        if(!revision_ || s.round>round_ || (s.round==round_ && s.revision>revision_)) {
            const bool sameRound=revision_ && s.round==round_;
            if(!sameRound) splitBefore_={};
            Targets next{};
            const auto set=[&](unsigned index,std::uint8_t code,Pose p,unsigned order,bool hidden=false) {
                if(!hidden && (code==0 || code>52)) return;
                next[index]={hidden?CardMotion::Surface::Back:CardMotion::Surface::Face,
                    static_cast<std::uint8_t>(hidden?0:code),anchor(p),order};
            };
            for(unsigned seat=0;seat<seats.size();++seat) {
                const auto& h=s.blackjack[seat];
                const bool split=h[1].size!=0;
                if(sameRound && split && !splitBefore_[seat] && h[1].value[0])
                    motion_.carryFace(seat*24u+1,seat*24u+12,h[1].value[0]);
                splitBefore_[seat]=split;
                for(unsigned j=0;j<2;++j) for(unsigned i=0;i<h[j].size && i<12;++i)
                    set(seat*24u+j*12u+i,h[j].value[i],player(seat,j,split,i),playerOrder(seat,j,i));
            }
            if(s.dealerUp) {
                set(96,s.dealerUp,dealer(0),8);
                if(s.phase==CW::Phase::Playing) set(97,0,dealer(1),16,true);
                if(s.phase==CW::Phase::Resolved)
                    for(unsigned i=0;i<s.revealedDealerTail.size && i<11;++i)
                        set(97+i,s.revealedDealerTail.value[i],dealer(i+1),16+i);
            }
            motion_.observe({s.round,s.revision},next,shoe,discard);
            round_=s.round;revision_=s.revision;onlineCards_=s;
        }
        show(e,origin,dt);
    }
    void advanceOnline(Caldera::Engine::Engine& e,glm::vec3 origin,float dt){show(e,origin,dt);}
};
}
