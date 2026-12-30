#pragma once
#include "HoldemTable.h"
#include "PokerTableHud.h"
#include "PokerResultUi.h"
#include "LocalWallet.h"
#include "CatBadBeat.h"
#include "TurnCue.h"
#include "PokerAudioEvent.h"
#include "AvatarPreview.h"
#include "BetChips.h"
#include "SeatTriggers.h"
#include <Caldera/Core/Window.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <string>

#include "SoloPrizes.h"
#include "SoloExternalPokerWallet.h"
#include "PokerPhase2.h"
#include "NpcPractice.h"

namespace Poker3D {
class HoldemPlay {
public:
    HoldemPlay(Caldera::Engine::Engine& e,Caldera::Core::Window& w,NeutralHud& hud,
               const std::array<SeatTrigger,4>& seats,bool together,bool smoke,TableVisualAnchor layout={},bool deferFirstHand=false)
      :window(w),engine(e),hud_(hud),layout_(layout),table(e,layout),chips(e,layout),anchors(seats),together_(together),smoke_(smoke),waitingForFirstSeat_(deferFirstHand),
       token(std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())) {
        window.setTitleFPSEnabled(false);
        std::cout << "LOCAL PLAY-CHIP HOLD'EM | C check/call, R bet/raise, Up/Down size, F fold, A all-in, N next hand.\n"
                  << (together_ ? "Seat 2 is reserved for Spot; seats 3 and 4 are bots.\n" : "Seats 2-4 are bots.\n") << std::flush;
        if(waitingForFirstSeat_) {updatePeople();table.refreshBankroll(game);}
        else start();
    }
    bool configurePracticePatrons(NpcPractice::Navigate navigate,const std::function<bool(glm::vec3)>& clear,
        std::function<bool(glm::vec3,glm::vec3)> liveStep={},std::optional<glm::vec3> excursion={}) {
        if(together_||smoke_||game.inHand())return false;
        if(!patrons_.configure({0,layout_.origin},std::move(navigate),clear,std::move(liveStep),excursion))return false;
        patrons_.initializeInventory(soloPrizes_.itemAuthority());
        updatePeople();return true;
    }
    const NpcPractice::Roster& practicePatrons()const{return patrons_;}
    void setPatronLifePresentation(std::function<void(const NpcPractice::Patron&,bool)> callback) {
        patronLifePresentation_=std::move(callback);
    }
    ActorHealth::Result receivePatronHealth(const ActorHealth::Event& event) {
        const auto transition=NpcPractice::receiveWithDeparture(patrons_,game,soloPrizes_.itemAuthority(),event);
        if(transition.result!=ActorHealth::Result::Died)return transition.result;
        const auto* p=patrons_.find({static_cast<unsigned>(event.actor.id)});
        // Authoritative departure semantics preserve committed wagers and
        // settle through the same single payout edge as every other move.
        if(transition.handChanged)updateState();
        updatePeople();
        if(patronLifePresentation_)patronLifePresentation_(*p,true);
        return transition.result;
    }
    bool lootPatron(NpcPractice::Id id,std::uint64_t generation,glm::vec3 feet,
                    PrizeSession::Location at,PrizeSession::InstanceId item,std::uint64_t revision) {
        return patrons_.loot(soloPrizes_.itemAuthority(),id,generation,SoloPrizes::localPlayer,
                             feet,at,item,revision);
    }
    // Future real services register through the solo authority, not by
    // reaching into the roster or faking a player interaction.
    bool registerPracticeActivity(NpcActivities::Definition definition,std::span<const unsigned> stools){
        return patrons_.registerBreakActivity(std::move(definition),stools);
    }
    void tick(float dt,const std::function<float(int)>& key,bool controlsEnabled,bool tableSeated,bool mayDeal=true) {
        if(controlsEnabled_!=controlsEnabled || tableSeated_!=tableSeated) {
            controlsEnabled_=controlsEnabled;
            tableSeated_=tableSeated;
            refreshHud();
        }
        if(patrons_.enabled()) {
            std::array<bool,3> alive{};
            for(unsigned i=0;i<alive.size();++i)alive[i]=patrons_.patrons()[i].alive();
            patrons_.tick(dt,tableSeated,game.inHand());updatePeople();
            if(patronLifePresentation_)for(unsigned i=0;i<alive.size();++i)
                if(!alive[i]&&patrons_.patrons()[i].alive())patronLifePresentation_(patrons_.patrons()[i],false);
            if(!tableSeated&&waitingForPatrons_) {waitingForPatrons_=false;refreshHud();}
        }
        const std::array<ChipLook,4> wanted{soloPrizes_.chipLooks().active,ChipLooks::houseDefault,
                                             ChipLooks::houseDefault,ChipLooks::houseDefault};
        if(wanted!=soloChipLooks_) {
            soloChipLooks_=wanted;table.setChipLooks(wanted);table.refreshBankroll(game);
        }
        chips.update(dt);
        if(smoke_) payoutMotionSeen_ |= chips.payoutAnimating();
        table.tick(dt);
        const bool wasPaused=pause>0.f;
        pause -= dt;
        if(wasPaused && pause<=0.f) refreshHud();
        const auto edge=[&](int k,bool& last){const bool pressed=key(k)!=0.f;const bool now=pressed&&!last;last=pressed;return now;};
        const bool check=edge(GLFW_KEY_C,lastCheck), fold=edge(GLFW_KEY_F,lastFold);
        const bool raise=edge(GLFW_KEY_R,lastRaise), all=edge(GLFW_KEY_A,lastAll);
        const bool up=edge(GLFW_KEY_UP,lastUp), down=edge(GLFW_KEY_DOWN,lastDown), next=edge(GLFW_KEY_N,lastNext);
        if(turnNotice_.observe(localActing(),static_cast<int>(game.street)) && !smoke_) playLocalTurnCue();
        if(!game.inHand()) {
            if(mayDeal && controlsEnabled && pause<=0.f && (next || waitingForPatrons_ || (waitingForFirstSeat_ && tableSeated))) {
                if(!patrons_.mayDeal()) {
                    waitingForPatrons_=true;refreshHud();return;
                }
                waitingForPatrons_=false;
                start();
                waitingForFirstSeat_=!game.inHand() && waitingForFirstSeat_;
            }
            return;
        }
        if(pause>0.f) return;
        const int i=game.actor;
        if(i<0) return;
        if(smoke_) { makeMove(i,i==3 && game.street==Street::Preflop ? Action::Fold : game.toCall()>0 ? Action::Call : Action::Check); return; }
        if(i==0) {
            if(!controlsEnabled) return;
            const int limit=game.players[0].bet+game.players[0].stack;
            const int minimum=std::min(game.minRaiseTo(),limit);
            if(up || down) {
                raiseTo=std::clamp(raiseTo+(up?5:-5),minimum,limit);
                title();
            }
            if(fold) makeMove(0,Action::Fold);
            else if(check) makeMove(0,game.toCall()>0 ? Action::Call : Action::Check);
            else if(raise || all) makeMove(0,Action::Raise,all ? limit : raiseTo);
        } else if(together_ && i==1) {
            bridgeAction();
        } else {
            bot(i);
        }
    }
    const Net::Room& roster() const {return people;}
    float hostYaw() const {return people[0].yaw;}
    glm::vec3 hostPosition() const {return layout_.world(anchors[0].anchor);}
    bool hasOwnCards() const {return game.players[0].hole[0].rank>=2 && !game.players[0].folded;}
    bool hasBoardCards() const {return game.boardCount>0;}
    bool handActive() const {return game.inHand();}
    Phase2::Snapshot hudSnapshot() const {
        Phase2::Snapshot s;
        s.handId=static_cast<std::uint32_t>(handNumber_);
        s.street=game.street;s.recipient=0;s.actor=game.actor;s.pot=game.pot();
        s.board=game.board;s.boardCount=game.boardCount;
        s.dealer=game.dealer;s.smallBlind=sb;s.bigBlind=bb;s.toCall=game.toCall();
        s.players[0].stool=0;
        s.players[0].handStool=game.players[0].hole[0].rank>=2?0:-1;
        for(unsigned i=0;i<4;++i)s.committedByStool[i]=game.players[i].committed;
        s.players[0].connected=true;s.players[0].inHand=game.players[0].hole[0].rank>=2;
        s.players[0].folded=game.players[0].folded;s.players[0].payout=game.payouts[0];
        if(!s.players[0].folded)s.ownHole=game.players[0].hole;
        return s;
    }
    PokerResultUi::Context pokerContext() const {return PokerResultUi::project(game);}
    bool chipNear(glm::vec3 point) const {return chips.landingNear(point,.34f);}
    bool takeCatLaugh() {
        if(!complete() || pause>0.f || catChecked_)return false;
        catChecked_=true;
        return catBadBeat(game);
    }
    bool complete() const {return game.street==Street::Complete;}
    bool isLocalTurn() const { return localActing(); }
    bool showTurnNotice() const {return localActing() && turnNotice_.visible();}
    SoloPrizes& soloPrizes() {return soloPrizes_;}
    int localStack() const {return externalWallet_.balance(game.players[0].stack);}
    std::uint64_t pendingPokerChipCeiling() const {
        if(!game.inHand()) return 0;
        std::uint64_t bound=game.pot();
        for(unsigned i=1;i<game.players.size();++i) bound+=game.players[i].stack;
        return bound;
    }
    bool rouletteDebitAllowed(int next) const {
        const auto& local=game.players[0];
        return externalWallet_.canSet(local.stack,next,game.inHand(),local.folded);
    }
    bool applyRouletteBalance(int chips,int tickets) {
        auto& local=game.players[0];
        const auto old=localStack();
        if(tickets<0 || !externalWallet_.set(local.stack,chips,game.inHand(),local.folded)) return false;
        if(old!=chips) {table.refreshBankroll(game);refreshHud();}
        soloPrizes_.applyRouletteTickets(tickets);
        return true;
    }
    ExchangeResult exchangeAtCashier(LocalWallet& wallet, CashierRequest request) {
        auto& player=game.players[0];
        const auto result=wallet.exchange(0,request,player.stack,!game.inHand() && !together_ && !smoke_,
                                          game.inHand()?player.committed:0);
        if(result==ExchangeResult::Applied) {
            // A cashier exchange changes only the stack, not the board or muck.
            table.refreshBankroll(game);
            refreshHud();
        }
        return result;
    }
    bool smokePassed() const {return complete() && game.boardCount==5 &&
        observedBoard==7u && paidPot>0 && game.showdown && payoutMotionSeen_;}
private:
    SoloPrizes soloPrizes_;
    SoloExternalPokerWallet externalWallet_;
    std::array<ChipLook,4> soloChipLooks_=ChipLooks::houseLooks;
    std::uint64_t handNumber_ = 0;
    bool payoutMotionSeen_ = false;
    Caldera::Core::Window& window;
    Caldera::Engine::Engine& engine;
    NeutralHud& hud_;
    const TableVisualAnchor layout_;
    HoldemTable table;
    BetChips chips;
    PokerPresentation::PayoutEdge payoutEdge_;
    LocalTurnNotice turnNotice_;
    bool controlsEnabled_=true;
    bool tableSeated_=true;
    std::array<SeatTrigger,4> anchors;
    Net::Room people{};
    Holdem game;
    bool together_,smoke_,catChecked_=false;
    bool waitingForFirstSeat_=false,waitingForPatrons_=false;
    NpcPractice::Roster patrons_;
    std::function<void(const NpcPractice::Patron&,bool)> patronLifePresentation_;
    std::string token;
    unsigned revision=0,observedBoard=0;
    int sb=-1,bb=-1,raiseTo=0,lastPot=0,paidPot=0;
    float pause=0.f;
    std::array<int,4> priorCommitted{};
    bool lastCheck=false,lastFold=false,lastRaise=false,lastAll=false,lastUp=false,lastDown=false,lastNext=false;
    std::mt19937 bots{std::random_device{}()};
    std::string notice;
    bool localActing() const {return game.inHand() && pause<=0.f && game.actor==0;}
    static constexpr const char* togetherState="holdem-seat2-state.txt";
    static constexpr const char* togetherCommand="holdem-seat2-action.txt";

    static const char* streetName(Street s) {
        switch(s) {
            case Street::Preflop: return "Pre-flop";
            case Street::Flop: return "Flop";
            case Street::Turn: return "Turn";
            case Street::River: return "River";
            case Street::Complete: return "Hand over";
            default: return "Ready";
        }
    }
    static std::string name(Card c) {
        constexpr const char* ranks[]={"?","?","2","3","4","5","6","7","8","9","10","J","Q","K","A"};
        constexpr char suits[]={'c','d','h','s'};
        return c.rank>=2 && c.rank<=14 && c.suit<4 ? std::string(ranks[c.rank])+suits[c.suit] : "--";
    }
    static const char* actionName(Action a) {
        switch(a) {case Action::Check:return "checks";case Action::Call:return "calls";
          case Action::Fold:return "folds";case Action::Raise:return "bets/raises";}
        return "";
    }

    void updatePeople() {
        for(std::size_t i=0;i<anchors.size();++i) {
            const auto p=anchors[i].anchor;
            const auto world=layout_.world({p.x,0.f,p.z});
            people[i]={world.x,world.y,world.z,std::atan2(-p.x,-p.z),1.f,static_cast<std::uint8_t>(Motion::Sit),true};
        }
        if(patrons_.enabled())for(const auto& patron:patrons_.patrons()) {
            const auto p=patron.feet;const auto m=patron.seated()?Motion::Sit:patron.walking()?Motion::Walk:Motion::Idle;
            people[patron.stool]={p.x,p.y,p.z,patron.yaw,patron.seated()?1.f:0.f,static_cast<std::uint8_t>(m),true};
        }
    }
    void start() {
        if(!patrons_.mayDeal())return;
        // A cashier cash-out must not mint a new stack on the next hand.
        if(!together_ && !smoke_) {
            if(game.players[0].stack<=0) return;
            if(!patrons_.enabled() && std::none_of(game.players.begin()+1,game.players.end(),[](const auto& p){return p.stack>0;}))
                for(auto it=game.players.begin()+1;it!=game.players.end();++it) it->stack=1000;
        }
        if(game.players[0].stack<=0 || (together_ && game.players[1].stack<=0) ||
           std::count_if(game.players.begin(),game.players.end(),[](auto p){return p.stack>0;})<2) {
            if(patrons_.enabled())return;
            game=Holdem{}; // Restart the play-money table when a human busts.
        }
        if(!(smoke_ ? game.startHand(4821u) : game.startHand(std::random_device{}(),patrons_.eligible()))) return;
        ++handNumber_;
        catChecked_=false; chips.clear(); table.beginVisualHand(true); priorCommitted={};observedBoard=0;paidPot=0;lastPot=0;
        const auto find=[&](int after){
            for(int n=1;n<=4;++n){const int i=(after+n)%4;if(game.players[i].hole[0].rank>=2)return i;}
            return -1;
        };
        const auto count=std::count_if(game.players.begin(),game.players.end(),[](const auto& p){return p.hole[0].rank>=2;});
        sb=count==2 ? game.dealer : find(game.dealer);
        bb=find(sb);
        updatePeople();
        if(!smoke_) playEffect("deal");
        notice="Blinds posted";
        std::cout << "New hand: D=P" << game.dealer+1 << " SB=P" << sb+1 << " BB=P" << bb+1 << "\n";
        updateState();
    }
    void makeMove(int i,Action action,int total=0) {
        const auto prev=game.street;
        const auto boardBefore=game.boardCount;
        const bool facingBet=std::any_of(game.players.begin(),game.players.end(),
                                         [](const auto& p){return p.bet>0;});
        if(!game.act(i,action,total)) {
            if(i==0){notice="That bet isn't available"; title();}
            else if(i==1 && together_){notice="Seat 2 move rejected"; bridge();}
            return;
        }
        if(!smoke_) {
            playEffect(clipName(tableSound(action,facingBet)));
            if(game.boardCount>boardBefore) playEffect("deal");
            if(game.street==Street::Complete && game.payouts[0]>game.players[0].committed)
                playEffect("win");
        }
        notice="P"+std::to_string(i+1)+" "+actionName(action);
        std::cout << notice << (action==Action::Raise ? " to "+std::to_string(total) : "") << "\n";
        if(game.street!=prev) std::cout << streetName(game.street) << " | board cards " << game.boardCount << "\n";
        updateState();
    }
    void updateState() {
        if(game.boardCount==3) observedBoard|=1;
        if(game.boardCount==4) observedBoard|=2;
        if(game.boardCount==5) observedBoard|=4;
        for(std::size_t i=0;i<anchors.size();++i) {
            const auto committed=game.players[i].committed;
            if(committed>priorCommitted[i]) chips.launch(anchors[i].anchor,committed-priorCommitted[i],soloChipLooks_[i]);
            priorCommitted[i]=committed;
        }
        if(payoutEdge_.observe(handNumber_,game.inHand(),complete())) {
            std::array<glm::vec3,4> seats{};
            for(unsigned i=0;i<seats.size();++i) seats[i]=anchors[i].anchor;
            chips.award(seats,game.payouts,game.showdown,soloChipLooks_);
        }
        lastPot=game.pot();
        if(game.street==Street::Complete) {
            externalWallet_.release(game.players[0].stack);
            if(!together_ && !smoke_) {
                const auto& local=game.players[0];
                soloPrizes_.settleCompletedHand(handNumber_,local.hole[0].rank>=2,game.payouts[0]>local.committed);
            }
            paidPot=0;
            notice.clear();
            for(int i=0;i<4;++i) if(game.payouts[i]>0) {
                paidPot+=game.payouts[i];
                if(!notice.empty()) notice+=" / ";
                notice+="P"+std::to_string(i+1)+" wins "+std::to_string(game.payouts[i]);
            }
            if(notice.empty()) notice="No chips awarded";
            std::cout << notice << "\n";
        }
        if(game.actor>=0) raiseTo=std::min(game.minRaiseTo(),game.players[game.actor].bet+game.players[game.actor].stack);
        pause=smoke_ ? .065f : game.street==Street::Complete ? .75f : .48f;
        ++revision;
        std::array<glm::vec3,4> seatPositions{};
        for(std::size_t i=0;i<anchors.size();++i) seatPositions[i]=anchors[i].anchor;
        table.refresh(game,sb,bb,seatPositions);
        title();
        if(together_) bridge();
        std::cout << std::flush;
    }
    void refreshHud() const {
#ifdef POKER3D_SCREEN_HUD
        const bool done=complete();
        const bool ownTurn=!done && game.actor==0;
        std::string turn=waitingForPatrons_?"Waiting for patrons":ownTurn?"Action: You":game.actor>=0?"Action: Player "+std::to_string(game.actor+1):"Ready to play";
        std::string winners;
        if(done)for(unsigned i=0;i<4;++i)if(game.payouts[i]>0){
            if(!winners.empty())winners+=" / ";
            winners+="Player "+std::to_string(i+1)+" paid "+std::to_string(game.payouts[i]);
        }
        setPokerTableStatus(hud_,"holdem",tableSeated_,done,streetName(game.street),done?paidPot:lastPot,
                            turn,ownTurn,std::move(winners));
        std::vector<PokerHudItem> actions;
        if(tableSeated_ && controlsEnabled_ && (smoke_ || pause<=0.f)) {
            if(done) actions.push_back({"Next hand","N"});
            else if(game.inHand() && ownTurn) {
                const auto& me=game.players[0];
                const int call=game.toCall();
                actions.push_back({PokerPresentation::callLabel(call,me.stack),"C",NeutralHud::Tone::Emphasis});
                actions.push_back({"Fold","F"});
                if(game.canRaise()) {
                    actions.push_back({PokerPresentation::betLabel(me.bet+call>0,raiseTo),"R"});
                    const bool canAdd=raiseTo<me.bet+me.stack,canSubtract=raiseTo>game.minRaiseTo();
                    if(canAdd || canSubtract)actions.push_back({"Size",canAdd&&canSubtract?"Up/Dn":canAdd?"Up":"Down",NeutralHud::Tone::Muted});
                    actions.push_back({"All-in","A"});
                }
            }
        }
        const bool views=tableSeated_ && controlsEnabled_;
        setPokerTableControls(hud_,"holdem",std::move(actions),views&&hasOwnCards(),views&&hasBoardCards(),views,done?"Hand complete":turn);
#endif
    }
    void title() {
        refreshHud();
        std::ostringstream t;
        t << "Hold'em | " << streetName(game.street) << " | ";
        if(game.street==Street::Complete) {
            t << notice << " | N next hand";
        } else {
            t << "Pot " << lastPot << " | You " << name(game.players[0].hole[0]) << ' '
              << name(game.players[0].hole[1]) << " (" << game.players[0].stack << ") | ";
            if(game.actor==0) {
                if(game.toCall()) t << "C call " << game.toCall();
                else t << "C check";
                if(game.canRaise()) t << ", R " << raiseTo;
                t << ", F fold";
            } else if(game.actor>=0) {
                if(together_ && game.actor==1) t << "Waiting for Spot (P2)"; else t << "P" << game.actor+1 << " to act";
            }
        }
        if(hasOwnCards()) t << " | Hold H: hand";
        if(hasBoardCards()) t << " | Hold K: board";
        window.setTitle(t.str().c_str());
    }

    void bot(int i) {
        const auto choice=NpcPractice::decide(game,i,bots()%100);
        makeMove(i,choice.action,choice.raiseTo);
    }

    void bridge() const {
        std::ofstream out(togetherState,std::ios::trunc);
        out<<"Session "<<token<<" revision "<<revision<<" | "<<streetName(game.street)<<'\n'
           <<"Turn "<<(game.actor+1)<<" | pot "<<game.pot()<<" | Seat 2 stack "<<game.players[1].stack<<'\n'
           <<"Seat 2 hole "<<name(game.players[1].hole[0])<<" "<<name(game.players[1].hole[1])<<" | board";
        for(unsigned i=0;i<game.boardCount;++i) out<<' '<<name(game.board[i]);
        out<<"\nLast action: "<<notice<<"\n";
        if(game.actor==1) out<<"Use: "<<token<<' '<<revision<<" check|call|fold|raise [street total] | call="
                             <<game.toCall()<<" min raise to="<<game.minRaiseTo()<<" max="
                             <<game.players[1].bet+game.players[1].stack<<" canRaise="<<game.canRaise()<<"\n";
    }
    void bridgeAction() {
        std::error_code ec;
        const auto size=std::filesystem::file_size(togetherCommand,ec);
        if(ec || size==0 || size>120) return;
        std::ifstream in(togetherCommand);
        std::string session, action, extra;
        unsigned rev=0; int amount=0;
        if(!(in>>session>>rev>>action) || session!=token || rev!=revision) return;
        if(action=="raise" && !(in>>amount)) return;
        if(in>>extra) return;
        in.close();
        if(!std::filesystem::remove(togetherCommand,ec) || ec) return;
        if(action=="check")makeMove(1,Action::Check);
        else if(action=="call")makeMove(1,Action::Call);
        else if(action=="fold")makeMove(1,Action::Fold);
        else if(action=="raise")makeMove(1,Action::Raise,amount);
    }
};
} // namespace Poker3D
