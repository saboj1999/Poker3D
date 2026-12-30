#pragma once
#include "NpcPractice.h"
#include "PokerPhase2.h"

namespace Poker3D::MixedPoker {
// This is a table-authority adapter, not an authenticated network endpoint.
// A Human is a transport slot AND its host-owned connection generation.
// An NPC has its own namespace; table-local indices are never used as peer IDs.
enum class Kind : std::uint8_t { None, Human, Npc };
struct Identity {
    Kind kind=Kind::None;
    std::uint32_t id{},generation{};
    bool operator==(const Identity&) const=default;
    static constexpr Identity human(unsigned peer,std::uint32_t generation){return {Kind::Human,peer,generation};}
    static constexpr Identity npc(unsigned id,std::uint32_t generation){return {Kind::Npc,id,generation};}
    constexpr bool valid()const {
        switch(kind){
            case Kind::None:return id==0&&generation==0;
            case Kind::Human:return id<Net::capacity&&generation!=0;
            case Kind::Npc:return id!=0&&generation!=0;
        }
        return false;
    }
    constexpr explicit operator bool()const{return kind!=Kind::None&&valid();}
};
struct View {
    Identity viewer;
    std::array<Identity,Phase2::capacity> participants{};
    std::array<Identity,Phase2::capacity> handParticipants{};
    std::array<int,Phase2::capacity> physicalStools{-1,-1,-1,-1};
    bool viewerLeaveQueued{};
    Phase2::Snapshot poker;
};
class Authority {
    struct Binding {Identity who{};bool connected{};int stool=-1;};
    Phase2::RoomBankroll& humans_;
    const PokerTableLayout layout_;
    std::array<Binding,Phase2::capacity> bindings_{};
    std::array<std::uint32_t,Net::capacity> liveGeneration_{},lastGeneration_{};
    std::array<bool,Net::capacity> queuedLeave_{};
    Identity npc_{};
    std::uint32_t lastNpcGeneration_{};
    std::array<Identity,Phase2::capacity> dealt_{};
    int npcChips_{},unused_{};
    Phase2::HostTable table_;
    int find(Identity who)const{
        if(!who)return -1;
        for(int i=0;i<Phase2::capacity;++i)if(bindings_[i].who==who)return i;
        return -1;
    }
    int& stack(int i) {
        const auto who=bindings_.at(i).who;
        if(who.kind==Kind::Human)return humans_.chips.at(who.id);
        if(who.kind==Kind::Npc&&who==npc_)return npcChips_;
        return unused_;
    }
    bool live(Identity who)const{
        if(!who)return false;
        if(who.kind==Kind::Npc)return who==npc_;
        return liveGeneration_[who.id]==who.generation;
    }
    void sync(){
        std::array<bool,Phase2::capacity> connected{};
        std::array<int,Phase2::capacity> stools{};stools.fill(-1);
        for(int i=0;i<Phase2::capacity;++i){
            connected[i]=bindings_[i].connected;
            if(connected[i])stools[i]=bindings_[i].stool;
        }
        table_.sync(connected,stools);
    }
    int available(Identity who)const{
        // Host owns the old core's administrative position zero even when
        // standing. Nobody else, including NPCs, is admitted into that index.
        const int first=who.kind==Kind::Human&&who.id==0?0:1;
        const int past=first==0?1:Phase2::capacity;
        for(int i=first;i<past;++i) if(!bindings_[i].connected &&
            (!bindings_[i].who || !table_.active()))return i;
        return -1;
    }
    bool attach(Identity who,int index,int stool) {
        if(index<0||!live(who)||bindings_[index].connected)return false;
        bindings_[index]={who,true,stool};sync();return true;
    }
    bool claim(Identity who,int stool){
        if(!live(who)||!Phase2::validPeer(stool))return false;
        int index=find(who);
        if(index>=0 && !bindings_[index].connected)return false;
        if(index<0)index=available(who);
        if(index<0||!table_.permitsSeatClaim(index,stool))return false;
        for(int i=0;i<Phase2::capacity;++i)
            if(i!=index&&bindings_[i].connected&&bindings_[i].stool==stool)return false;
        if(!bindings_[index].connected)return attach(who,index,stool);
        if(bindings_[index].stool>=0)return false;
        bindings_[index].stool=stool;sync();return true;
    }
    bool leave(Identity who){
        const int index=find(who);
        if(index<0||!live(who)||!bindings_[index].connected||bindings_[index].stool<0)return false;
        bindings_[index].stool=-1;sync();return true;
    }
    bool depart(Identity who) {
        const int index=find(who);
        if(index<0||!bindings_[index].connected)return false;
        // Retain the binding until the live hand is over; stale commands
        // cannot target a newly authenticated human using an old seat index.
        table_.peerDisconnected(index);
        bindings_[index].connected=false;bindings_[index].stool=-1;sync();return true;
    }
    void recordDeal(){
        const auto snap=table_.snapshot(-1);dealt_={};
        for(int i=0;i<Phase2::capacity;++i)if(snap.players[i].inHand)dealt_[i]=bindings_[i].who;
    }
    void completeQueuedLeaves(){
        if(table_.active())return;
        for(unsigned peer=0;peer<Net::capacity;++peer)if(queuedLeave_[peer]){
            queuedLeave_[peer]=false;
            if(liveGeneration_[peer])leave(Identity::human(peer,liveGeneration_[peer]));
        }
    }
    bool realSeated()const{
        return std::any_of(bindings_.begin(),bindings_.end(),[](const Binding& b){
            return b.connected&&b.who.kind==Kind::Human&&b.stool>=0;
        });
    }
public:
    explicit Authority(Phase2::RoomBankroll& humans,PokerTableLayout layout)
        :humans_(humans),layout_(layout),table_(Phase2::HostTable::ChipPort([this](int i)->int&{return stack(i);})){}
    Authority(const Authority&)=delete;
    Authority& operator=(const Authority&)=delete;
    // Transport invokes this after authentication; no client chooses a
    // generation, virtual index, human balance or NPC identity.
    bool connectHuman(unsigned peer,std::uint32_t generation) {
        const auto who=Identity::human(peer,generation);
        if(!who||liveGeneration_[peer]||generation<=lastGeneration_[peer])return false;
        if(peer==0&&available(who)!=0)return false;
        liveGeneration_[peer]=lastGeneration_[peer]=generation;
        if(peer==0)return attach(who,0,-1);
        return true; // guest may spectate even when all stools occupied
    }
    bool disconnectHuman(unsigned peer,std::uint32_t generation) {
        const auto who=Identity::human(peer,generation);
        if(!live(who))return false;
        depart(who);liveGeneration_[peer]=0;queuedLeave_[peer]=false;completeQueuedLeaves();return true;
    }
    bool enrollNpc(Identity who,int initialChips) {
        if(npc_||who.kind!=Kind::Npc||!who||who.generation<=lastNpcGeneration_||initialChips<0||initialChips>Phase2::maxChips/2)return false;
        npc_=who;lastNpcGeneration_=who.generation;npcChips_=initialChips;return true;
    }
    bool claimHuman(unsigned peer,std::uint32_t generation,int stool) {
        return claim(Identity::human(peer,generation),stool);
    }
    bool standHuman(unsigned peer,std::uint32_t generation) {
        if(!leave(Identity::human(peer,generation)))return false;
        queuedLeave_[peer]=false;return true;
    }
    bool queueHumanLeave(unsigned peer,std::uint32_t generation,bool enabled){
        const auto who=Identity::human(peer,generation);const int i=find(who);
        if(!live(who)||i<0||bindings_[i].stool<0||!table_.participates(i)||queuedLeave_[peer]==enabled)return false;
        queuedLeave_[peer]=enabled;table_.externalBalanceChanged(i);return true;
    }
    // These operations are never on an untrusted intent path.
    bool claimNpc(Identity who,int stool,glm::vec3 feet){
        return who.kind==Kind::Npc&&Phase2::validPeer(stool)&&layout_.acceptsClaim(unsigned(stool),feet)&&claim(who,stool);
    }
    bool standNpc(Identity who) {
        const int i=find(who);
        return who.kind==Kind::Npc&&i>=0&&!table_.participates(i)&&leave(who);
    }
    bool retireNpc(Identity who) {
        const int i=find(who);
        if(who!=npc_||!who||(i>=0&&table_.participates(i)))return false;
        depart(who);npc_={};return true;
    }
    bool begin(std::uint32_t seed){
        if(!realSeated()||!table_.start(0,seed))return false;
        recordDeal();return true;
    }
    bool update(Phase2::HostTable::Clock::time_point now,std::uint32_t seed){
        if(!realSeated()){table_.suspendAutoStart();return false;}
        if(!table_.updateAutoStart(now,seed,false))return false;
        recordDeal();return true;
    }
    bool active()const{return table_.active();}
    bool submitHuman(unsigned peer,std::uint32_t generation,const Phase2::ActionRequest& action){
        const auto who=Identity::human(peer,generation);
        const int i=find(who);
        if(!live(who)||i<0||!bindings_[i].connected||!table_.submit(i,action))return false;
        completeQueuedLeaves();return true;
    }
    bool tickNpc(unsigned luck) {
        const auto publicView=table_.snapshot(-1);
        const int i=publicView.actor;
        if(!table_.active()||!Phase2::validPeer(i)||bindings_[i].who.kind!=Kind::Npc||
           !live(bindings_[i].who)||!bindings_[i].connected||bindings_[i].stool<0)return false;
        const auto choice=NpcPractice::decide(table_.completedGame(),bindings_[i].stool,luck);
        if(!table_.submit(i,{publicView.revision,choice.action,choice.raiseTo}))return false;
        completeQueuedLeaves();return true;
    }
    // This method is an authority adapter seam for room-wide wallet routing,
    // not a client request or an independent cash ledger. Existing poker
    // reservation and external-delta rules remain authoritative.
    bool applyExternalChips(unsigned peer,std::uint32_t generation,int value){
        const auto who=Identity::human(peer,generation);
        if(!live(who)||value<0||value>Phase2::maxChips)return false;
        const int i=find(who);
        if(i>=0){
            if(value<humans_.chips[peer]&&bindings_[i].stool>=0)return false;
            if(!table_.applyExternalStackChange(i,value))return false;
        }
        humans_.chips[peer]=value;
        if(i>=0)table_.externalBalanceChanged(i);
        return true;
    }
    std::optional<View> snapshotHuman(unsigned peer,std::uint32_t generation)const{
        const auto who=Identity::human(peer,generation);
        if(!live(who))return {};
        View view;view.viewer=who;
        for(int i=0;i<Phase2::capacity;++i){view.participants[i]=bindings_[i].who;view.physicalStools[i]=bindings_[i].stool;}
        view.viewerLeaveQueued=queuedLeave_[peer];
        view.handParticipants=dealt_;view.poker=table_.snapshot(find(who));
        return view;
    }
    int npcBalance()const{return npcChips_;}
    const Holdem& completedGame()const{return table_.completedGame();}
};
}
