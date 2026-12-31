#pragma once
#include "BaccaratRules.h"
#include "BaccaratPresentation.h"
#include "CardTableLook.h"
#include "BaccaratChipMotion.h"
#include "CardMotionRenderer.h"
#include "InteractionBounds.h"
#include "InventoryControls.h"
#include "TableProps.h"
#include <glm/gtc/matrix_transform.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Poker3D {
class BaccaratGame {
    using Choice=Baccarat::Choice;
    using Stage=Baccarat::Stage;
    using Rect=InventoryControlsLayout::Rect;
    using Obj=Caldera::Engine::CalderaObject;
    Caldera::Engine::Engine& engine_;
    NeutralHud& hud_;
    InventoryControls controls_;
    glm::vec3 origin_;
    Baccarat::Table table_;
    Baccarat::Shoe shoe_;
    bool smoke_;
    int seat_=-1;
    int displaySeat_=0,amountAt_=0;
    static constexpr auto amounts_=BaccaratPresentation::amounts;
    bool pointerDown_=false,heldPrev_=false,heldNext_=false,heldClear_=false;
    std::array<bool,3> heldChoice_{};
    std::optional<unsigned> pending_;
    Baccarat::ChipMotion chipMotion_;
    struct DeferredChips { CardMotion::Stamp stamp; unsigned seat; Baccarat::ChipMotion::Totals stakes,returns; };
    std::optional<DeferredChips> deferredChips_;
    CardMotion::Stamp onlineProjectionStamp_{};
    std::array<std::array<std::optional<Obj>,2>,Baccarat::ChipMotion::slots> chipObjects_;
    int onlineChipSeat_=-1;
    std::uint64_t onlineChipRound_{},onlineResultRound_{};
    std::array<std::uint32_t,52> cards_{};
    std::array<std::uint32_t,2> chipMesh_{INVALID_ID,INVALID_ID};
    std::array<std::uint32_t,2> chipTexture_{INVALID_ID,INVALID_ID};
    std::uint32_t cardTex_=INVALID_ID,backMesh_=INVALID_ID,backTex_=INVALID_ID;
    const CardDecks::Deck deck_;
    void loadDeck(){
        if(cardTex_!=INVALID_ID) return;
        const auto family=CardDecks::resolve(engine_,deck_,INVALID_ID);
        cardTex_=family.ids[CardDecks::Atlas];backTex_=family.ids[CardDecks::Back];
    }
    CardMotionRenderer<6,CardMotion::BaccaratTiming> cardMotion_;
    std::uint64_t visualRevision_=0,visualRound_=1;
    void drawCards(){
        cardMotion_.draw(engine_,[&](CardMotion::Surface side,std::uint8_t code){
            if(side==CardMotion::Surface::Face) return faceMesh(code);
            constexpr char back[]="poker3d-card-back.png";
            if(backMesh_==INVALID_ID) {
                tableProps::Batches b;
                tableProps::card(b,{},0.f,back,true);
                const auto& batch=b.at(back);
                backMesh_=engine_.addMesh(batch.vertices,batch.indices);
                loadDeck();
            }
            return std::pair{backMesh_,backTex_};
        },[&](glm::vec3 p){return origin_+p;});
    }
    Baccarat::Stakes drawnStakes_{-1,-1,-1};
    int drawnSeat_=-1;
    Stage drawnStage_=Stage::Waiting;
    std::string feedback_;
    static constexpr float feltY=BaccaratPresentation::feltY;
    static constexpr auto bets_=BaccaratPresentation::bets;
    static constexpr std::array<glm::vec3,4> facing_{{
        {-.74564f,0,.07341f},{-.35736f,0,.26038f},{.35736f,0,.26038f},{.74564f,0,.07341f}
    }};
    static constexpr std::array<Rect,3> betButtons_=[] {
        std::array<Rect,3> a{};
        for(unsigned i=0;i<3;++i){const auto r=BaccaratPresentation::betButtons[i];a[i]={r.x,r.y,r.w,r.h};}
        return a;
    }();
    static constexpr Rect less_{BaccaratPresentation::less.x,BaccaratPresentation::less.y,BaccaratPresentation::less.w,BaccaratPresentation::less.h},
        more_{BaccaratPresentation::more.x,BaccaratPresentation::more.y,BaccaratPresentation::more.w,BaccaratPresentation::more.h},
        clear_{BaccaratPresentation::clear.x,BaccaratPresentation::clear.y,BaccaratPresentation::clear.w,BaccaratPresentation::clear.h},
        amount_{BaccaratPresentation::amount.x,BaccaratPresentation::amount.y,BaccaratPresentation::amount.w,BaccaratPresentation::amount.h},
        exit_{BaccaratPresentation::exit.x,BaccaratPresentation::exit.y,BaccaratPresentation::exit.w,BaccaratPresentation::exit.h};

    void resetPointer(GLFWwindow* w) {
        pending_.reset();pointerDown_=glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        heldPrev_=heldNext_=heldClear_=true;heldChoice_.fill(true);
    }
    void badge(Rect r,const std::string& s,bool selected=false) {
        controls_.box(r,selected?2:0);
        controls_.label(r,s,0,1.f,true); // light glyphs in both normal and accented boxes
    }
    std::pair<std::uint32_t,std::uint32_t> faceMesh(unsigned code) {
        constexpr char atlas[]="poker3d-holdem-atlas.png";
        const unsigned n=code-1,col=n%13,suit=n/13;
        loadDeck();
        if(cards_.at(n)==INVALID_ID) {
            tableProps::Batches b;
            const glm::vec4 tile{(152.f*col+1.5f)/2048.f,(212.f*suit+1.5f)/1024.f,149.f/2048.f,209.f/1024.f};
            tableProps::card(b,{},0.f,atlas,false,tile);
            const auto& batch=b.at(atlas);cards_[n]=engine_.addMesh(batch.vertices,batch.indices);
        }
        return {cards_[n],cardTex_};
    }
    void drawChips() {
        for(unsigned slot=0;slot<chipObjects_.size();++slot) {
            const auto frame=chipMotion_.sample(slot);
            if(!frame.visible) {
                for(auto& o:chipObjects_[slot]) if(o){o->destroy();o.reset();}
                continue;
            }
            if(chipMesh_[0]==INVALID_ID) {
                tableProps::Batches b;
                tableProps::chip(b,{},0.f,"emerald");
                unsigned i=0;
                for(const auto& [name,batch]:b) {
                    chipMesh_.at(i)=engine_.addMesh(batch.vertices,batch.indices);
                    chipTexture_.at(i++)=engine_.addTexture(name);
                }
            }
            const auto& p=frame.pose;
            const auto place=glm::rotate(glm::translate(glm::mat4(1.f),origin_+glm::vec3(p.x,p.y,p.z)),
                                         p.yaw,glm::vec3(0,1,0));
            for(unsigned i=0;i<2;++i) {
                auto& o=chipObjects_[slot][i];
                if(!o) o.emplace(engine_.addObject(chipMesh_[i],chipTexture_[i]));
                o->setModelMatrix(place);
            }
        }
    }
    void observeChips(CardMotion::Stamp stamp,bool settled,unsigned seat,
                      const Baccarat::ChipMotion::Totals& stakes,const Baccarat::ChipMotion::Totals& returns) {
        Baccarat::ChipMotion::Poses spots{},pocket{};
        for(unsigned i=0;i<spots.size();++i) {
            const auto p=bets_.at(seat)[i]+glm::vec3(0,.002f,0);
            const auto towards=glm::mix(p,seats.at(seat),.29f);
            spots[i]=cardMotion_.pose(p);
            pocket[i]=cardMotion_.pose({towards.x,feltY+.025f,towards.z},.65f);
        }
        chipMotion_.observe(stamp,settled?Baccarat::WagerPhase::Settled:Baccarat::WagerPhase::Open,
            stakes,returns,spots,pocket,{0.f,feltY+.025f,-.29f,.65f},
            unsigned(table_.rules().chipStep),tableProps::chipT);
    }
    void flushDeferredChips() {
        if(!deferredChips_ || !cardsReady()) return;
        const auto result=*deferredChips_;
        deferredChips_.reset();
        observeChips(result.stamp,true,result.seat,result.stakes,result.returns);
    }
    void projectChips(CardMotion::Stamp stamp,bool settled,unsigned seat,
                      const Baccarat::ChipMotion::Totals& stakes,const Baccarat::ChipMotion::Totals& returns) {
        if(deferredChips_ && stamp.round!=deferredChips_->stamp.round) {
            // A missed presentation (e.g. loading a later round) must never replay
            // an old payout on the new felt. Authority already settled it once.
            deferredChips_.reset();chipMotion_.clear();
        }
        if(settled && !cardsReady()) {
            deferredChips_=DeferredChips{stamp,seat,stakes,returns};
            return;
        }
        deferredChips_.reset();
        observeChips(stamp,settled,seat,stakes,returns);
    }
    void refreshVisuals() {
        const auto stage=table_.stage();
        const auto stakes=table_.stakes();
        if(stakes==drawnStakes_ && drawnSeat_==displaySeat_ && stage==drawnStage_) return;
        if(drawnStage_==Stage::Result && stage!=Stage::Result) ++visualRound_;
        drawnStakes_=stakes;drawnSeat_=displaySeat_;drawnStage_=stage;
        Baccarat::ChipMotion::Totals st{},back{};
        for(unsigned i=0;i<st.size();++i){
            st[i]=unsigned(stakes[i]);
            if(stage==Stage::Result) {
                Baccarat::Stakes individual{};
                individual[i]=stakes[i];
                back[i]=unsigned(Baccarat::credit(individual,table_.result().winner,table_.rules()));
            }
        }
        std::array<CardMotion::Target,6> cards{};
        if(stage==Stage::Result) {
            const auto& result=table_.result();
            const auto hand=[&](const Baccarat::Hand& h,unsigned side) {
                for(unsigned i=0;i<h.size;++i){
                    const auto c=h.cards[i];
                    const unsigned rank=c.rank==1 ? 14u : c.rank;
                    const unsigned order=i<2?2*i+side:4+unsigned(side && result.player.size==3);
                    const auto place=BaccaratPresentation::card(side,h.size,i,unsigned(displaySeat_));
                    cards[3*side+i]={CardMotion::Surface::Face,static_cast<std::uint8_t>(1+c.suit*13+rank-2),
                        cardMotion_.pose(place.center,place.yaw),order};
                }
            };
            hand(result.player,0); hand(result.banker,1);
        }
        cardMotion_.observe({visualRound_,++visualRevision_},cards,{.63f,feltY+.001f,-.24f,0},
                            {-.63f,feltY+.001f,-.24f,0});
        projectChips({visualRound_,visualRevision_},stage==Stage::Result,displaySeat_,st,back);
    }
public:
    // v005 approved archive seatFloorOrigin; hand and wager centers use its remapped felt.
    static constexpr auto seats=BaccaratPresentation::seats;
    BaccaratGame(Caldera::Engine::Engine& e,NeutralHud& h,glm::vec3 origin,bool smoke=false,CardDecks::Deck deck=CardDecks::Deck::Legacy)
        :engine_(e),hud_(h),controls_(e,"baccarat.ui."),origin_(origin),
         table_(Baccarat::Rules{}),
         shoe_(smoke?0xBACCAu:std::random_device{}()),smoke_(smoke),deck_(deck){cards_.fill(INVALID_ID);}
    // Only accepted, recipient-specific room projections reach this view.
    template<class State>
    void observeOnlineCards(const State& state,bool resolved,int chair) {
        if(!state.round || !state.revision || (onlineProjectionStamp_.round &&
           (state.round<onlineProjectionStamp_.round || (state.round==onlineProjectionStamp_.round &&
            state.revision<=onlineProjectionStamp_.revision)))) return;
        onlineProjectionStamp_={state.round,state.revision};
        std::array<CardMotion::Target,6> cards{};
        if(resolved) {
            for(unsigned side=0;side<2;++side) {
                const auto& hand=state.baccarat[side];
                for(unsigned i=0;i<std::min<unsigned>(3,hand.size);++i) {
                    const unsigned order=i<2?2*i+side:4+unsigned(side && state.baccarat[0].size==3);
                    const auto place=BaccaratPresentation::card(side,hand.size,i); // shared upright printed-zone facing.
                    cards[3*side+i]={CardMotion::Surface::Face,hand.value[i],
                        cardMotion_.pose(place.center,place.yaw),order};
                }
            }
        }
        cardMotion_.observe({state.round,state.revision},cards,{.63f,feltY+.001f,-.24f,0},
                            {-.63f,feltY+.001f,-.24f,0});
        onlineResultRound_=resolved?state.round:0;
        // Stake values are private; render only this player's accepted online wager.
        // Keep its accepted chair even if they stand before the host settles it.
        const bool hasStakes=std::any_of(state.ownStakes.begin(),state.ownStakes.end(),[](auto n){return n!=0;});
        if(onlineChipRound_!=state.round){onlineChipSeat_=-1;onlineChipRound_=state.round;}
        if(chair>=0 && chair<int(seats.size()) && (onlineChipSeat_<0 || !hasStakes))
            onlineChipSeat_=chair;
        // A first settled snapshot has no previous stakes to animate.
        constexpr std::array<unsigned,3> wireFromNative{{0,2,1}};
        Baccarat::ChipMotion::Totals st{},back{};
        for(unsigned i=0;i<3;++i) {
            st[i]=state.ownStakes[wireFromNative[i]];
            back[i]=state.ownReturns[wireFromNative[i]];
        }
        if(onlineChipSeat_>=0) projectChips({state.round,state.revision},resolved,unsigned(onlineChipSeat_),st,back);
    }
    void clearCards(){
        cardMotion_.clear();chipMotion_.clear();deferredChips_.reset();onlineProjectionStamp_={};
        onlineChipSeat_=-1;onlineChipRound_=onlineResultRound_=0;drawChips();
    }
    void tickCards(float dt){cardMotion_.tick(dt);flushDeferredChips();chipMotion_.tick(dt);drawCards();drawChips();}
    void shutdown() {clearCards();}
    const Baccarat::Table& table() const {return table_;}
    bool active() const {return seat_>=0;}
    glm::vec3 position() const { return origin_+seats.at(active()?seat_:displaySeat_); }
    float heading() const {
        const auto seat=active()?seat_:displaySeat_;
        const auto delta=facing_.at(seat)-seats.at(seat);
        return std::atan2(delta.x,delta.z);
    }
    bool cardsReady()const{return cardMotion_.settled();}
    bool resultPresentationPending()const{return table_.stage()==Stage::Result&&table_.wagered()>0&&!cardsReady();}
    Baccarat::ChipMotion::Sample chipSample(unsigned index)const{return chipMotion_.sample(index);}
    bool onlineResultReady(std::uint64_t round)const{return round&&onlineResultRound_==round&&cardsReady();}
    template<class Camera>float focus(Camera& c,float ratio)const{
        const auto chair=unsigned(active()?seat_:displaySeat_);
        if(table_.stage()==Stage::Result&&cardsReady())return BaccaratPresentation::resultFocus(c,origin_,chair,ratio);
        return BaccaratPresentation::focus(c,origin_,chair,ratio);
    }
    glm::vec3 viewAim() const {return origin_+glm::vec3(0,.795f,.10f);}
    int eligibleSeat(glm::vec3 eye,glm::vec3 look,glm::vec3 feet) const {
        int best=-1;float bestD=1.25f*1.25f+.0001f;
        for(unsigned i=0;i<seats.size();++i){
            const auto at=origin_+seats[i];
            const auto d=glm::vec2(feet.x-at.x,feet.z-at.z);
            const auto distance=glm::dot(d,d);
            if(distance<bestD && CardTableLook::canApproach(eye,look,feet,at)){
                bestD=distance;best=int(i);
            }
        }
        return best;
    }
    void prompt(int seat) {
        hud_.set("baccarat.prompt",seat>=0?"E: Sit at baccarat":"",HudAnchor::Center,0,58.f);
    }
    void enter(int seat,GLFWwindow* w,std::int64_t now) {
        seat_=seat;
        if(table_.stage()==Stage::Waiting) {
            displaySeat_=seat;
            if(!smoke_) table_.openEmpty(now);
        }
        feedback_.clear();prompt(-1);resetPointer(w);
    }
    void suspendPanel(GLFWwindow* w,bool genuinelyNeutral=false) {
        resetPointer(w);
        // Common release fence has observed an actual focused all-up frame.
        // Keep reset safety for all other callers while allowing the first
        // fresh key/click after that neutral frame.
        if(genuinelyNeutral) {
            heldPrev_=heldNext_=heldClear_=false;heldChoice_.fill(false);
        }
        const HudViewport vp(w);
        controls_.begin(vp);controls_.end();
    }
    void leave(GLFWwindow* w) {seat_=-1;suspendPanel(w);}
    template<class Wallet> void advance(std::int64_t now,Wallet&& wallet) {
        const Stage previous=table_.stage();
        if(active()&&previous==Stage::Result)table_.visualResult(now,cardsReady());
        table_.advance(now,wallet,[&]{
            feedback_.clear();return shoe_.next();
        });
        // Held wagers stay on the seat that placed them if a player stands and reseats.
        if(active() && previous!=table_.stage() && table_.stage()==Stage::Waiting) displaySeat_=seat_;
        refreshVisuals();
    }
    template<class Wallet,class Camera>
    bool panel(GLFWwindow* w,const Camera& cam,std::int64_t now,int balance,Wallet&& wallet,std::optional<unsigned> injectedClick={},bool pointer=false,bool focused=false,bool mayWager=true) {
        const HudViewport vp(w);
        if(!vp.hasPointer()) {pending_.reset();return false;}
        double mx=0,my=0;glfwGetCursorPos(w,&mx,&my);
        const auto m=vp.toFramebuffer(mx,my);
        const auto bottom=[&](Rect r){r.y+=BaccaratPresentation::edgeShift(vp.width,vp.height);return r;};
        const auto top=[&](Rect r){r.y-=BaccaratPresentation::edgeShift(vp.width,vp.height);return r;};
        const auto inside=[&](Rect rr){return InventoryControlsLayout::fit(vp,bottom(rr)).contains(m);};
        const auto dst=[&]() -> std::optional<unsigned> {
            if(!table_.open())return inside(exit_)?std::optional<unsigned>{6u}:std::nullopt;
            for(unsigned i=0;i<betButtons_.size();++i) if(inside(betButtons_[i])) return i;
            if(inside(less_)) return 3u;
            if(inside(more_)) return 4u;
            if(inside(clear_)) return 5u;
            if(inside(exit_)) return 6u;
            const float y=1.f-2.f*m.y/float(vp.height);
            const float x=2.f*m.x/float(vp.width)-1.f;
            const float spread=std::tan(glm::radians(cam.fov)*.5f);
            const auto direction=cam.forward+cam.right*(x*spread*float(vp.width)/float(vp.height))+cam.up*(y*spread);
            if(direction.y>=-.001f) return {};
            const auto hit=cam.position+(feltY+origin_.y-cam.position.y)/direction.y*direction-origin_;
            return BaccaratPresentation::pick(hit,unsigned(displaySeat_));
        };
        const auto hover=pointer?dst():std::nullopt;
        const bool down=pointer && glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        std::optional<unsigned> clicked;
        if(down && !pointerDown_) pending_=hover;
        else if(!down && pointerDown_ && pending_) {
            if(hover==pending_) clicked=pending_;
            pending_.reset();
        }
        pointerDown_=down;
        if(injectedClick) clicked=injectedClick;
        auto edge=[&](int key,bool& prev) {
            const bool next=glfwGetKey(w,key)==GLFW_PRESS;
            const bool yes=next&&!prev;prev=next;return yes;
        };
        bool keyPrev=edge(GLFW_KEY_LEFT,heldPrev_);
        bool keyNext=edge(GLFW_KEY_RIGHT,heldNext_);
        bool keyClear=edge(GLFW_KEY_BACKSPACE,heldClear_);
        if(clicked==6u) return true;
        if(table_.open()&&(keyPrev || clicked==3u)) amountAt_=std::max(0,amountAt_-1);
        if(table_.open()&&(keyNext || clicked==4u)) amountAt_=std::min(int(amounts_.size())-1,amountAt_+1);
        const int beforeWager=table_.wagered();
        if(keyClear || clicked==5u)
            feedback_=table_.clear(now,wallet)?"Bets cleared":"No open bets to clear";
        for(unsigned i=0;i<3;++i) {
            if(edge(GLFW_KEY_1+i,heldChoice_[i]) || clicked==i) {
                if(table_.stage()==Stage::Waiting) displaySeat_=seat_;
                const auto choice=static_cast<Choice>(i);
                if(!mayWager) feedback_="Earlier wager settling";
                else if(!table_.open()) feedback_="Bets closed";
                else if(balance+beforeWager-table_.wagered()<int(amounts_[amountAt_])) feedback_="Not enough chips";
                else if(table_.bet(choice,amounts_[amountAt_],now,wallet))
                    feedback_=std::to_string(amounts_[amountAt_])+" chips on "+Baccarat::name(choice);
                else feedback_="Bet unavailable";
            }
        }
        refreshVisuals();
        controls_.begin(vp);
        badge(top({-366,-419,232,48}),"Baccarat",true);
        badge(top({-118,-419,236,48}),"Chips "+std::to_string(balance+beforeWager-table_.wagered()));
        badge(top({130,-419,236,48}),!mayWager?"Earlier wager settling":table_.stage()==Stage::Betting?"Bets close in "+std::to_string(table_.seconds(now))+"s":
             table_.stage()==Stage::Result?(cardsReady()?(table_.paid()?"Result | "+std::to_string(table_.resultSeconds(now))+"s":"Result pending"):"Dealing cards"):"Place a bet");
        if(table_.stage()==Stage::Result&&!cardsReady()){
            badge(top({-366,-355,732,50}),"Dealing cards | Watch the felt",true);
        } else if(table_.stage()==Stage::Result){
            const auto& d=table_.result();
            badge(top({-366,-355,732,50}),std::string(Baccarat::name(d.winner))+(d.winner==Choice::Tie?"":" wins")+
                " | Player "+std::to_string(d.player.total())+" | Banker "+std::to_string(d.banker.total())+
                " | "+(table_.paid()?"Returned "+std::to_string(table_.returned()):"Payout pending"),true);
        } else {
            badge(top({-366,-355,732,45}),table_.wagered()?"Total bet "+std::to_string(table_.wagered()):
                "Player 1:1 | Tie 8:1 | Banker 0.95:1 | 20-chip steps");
            if(!feedback_.empty()) badge(top({-366,-300,360,45}),feedback_);
        }
        for(unsigned i=0;i<3;++i){
            const std::string label=(table_.open()?std::to_string(i+1)+" ":std::string{})+Baccarat::name(static_cast<Choice>(i))+"  "+std::to_string(table_.stakes()[i]);
            badge(bottom(betButtons_[i]),label,hover==i || (table_.stage()==Stage::Result && cardsReady() && Baccarat::idx(table_.result().winner)==i));
        }
        badge(top({10,-300,356,45}),std::string(focused?"B Seat view":"B Focus")+(pointer?" | M Hide cursor":" | M Cursor"),false);
        if(table_.open()) {
            badge(bottom(less_),"Left -20",hover==3u); badge(bottom(amount_),"Stake "+std::to_string(amounts_[amountAt_]),true);
            badge(bottom(more_),"Right +20",hover==4u);badge(bottom(clear_),"Backspace clear",hover==5u);
        }
        badge(bottom(exit_),"Stand",hover==6u);
        controls_.end();
        return false;
    }
};
}
