#pragma once
#include "NpcPractice.h"
#include "PokerPhase2.h"
#include "NpcWalletRegistry.h"
#include <set>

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
// Select dealt identities for cards and payout presentation, but never
// overwrite the actual physical seat map used by the authority.
inline std::array<std::string,4> participantLabels(const View& view){
    std::array<std::string,4> names{};
    for(unsigned i=0;i<names.size();++i){
        const auto who=view.handParticipants[i]?view.handParticipants[i]:view.participants[i];
        names[i]=who.kind==Kind::Npc?"NPC Patron":who.kind==Kind::Human?
            "Player "+std::to_string(who.id+1):"Seat "+std::to_string(i+1);
    }
    return names;
}
inline Phase2::Snapshot cardPresentation(const View& view){
    auto state=view.poker;
    for(auto& p:state.players)if(p.inHand&&Phase2::validPeer(p.handStool))p.stool=p.handStool;
    return state;
}
class Authority {
    struct Binding {Identity who{};bool connected{};int stool=-1;};
    Phase2::RoomBankroll& humans_;
    const PokerTableLayout layout_;
    std::array<Binding,Phase2::capacity> bindings_{};
    std::array<std::uint32_t,Net::capacity> liveGeneration_{},lastGeneration_{};
    std::array<bool,Net::capacity> queuedLeave_{};
    Identity npc_{};
    std::map<unsigned,Identity> registeredNpcs_;
    std::set<unsigned> suspendedNpcs_;
    bool npcLifeActive_{};
    std::uint32_t lastNpcGeneration_{};
    std::array<Identity,Phase2::capacity> dealt_{};
    std::uint32_t publishedResult_{};
    NpcWallet::Registry localNpcWallet_;
    NpcWallet::Registry& npcWallet_;
    std::optional<NpcWallet::Lease> npcLease_;
    int unused_{};
    static NpcWallet::Key walletKey(Identity who){return {who.id,who.generation};}
    bool releaseNpcLease(){
        if(!npcLease_)return true;
        if(!npcWallet_.release(*npcLease_))return false;
        npcLease_.reset();return true;
    }
    Phase2::HostTable table_;
    int find(Identity who)const{
        if(!who)return -1;
        for(int i=0;i<Phase2::capacity;++i)if(bindings_[i].who==who)return i;
        return -1;
    }
    int& stack(int i) {
        const auto who=bindings_.at(i).who;
        if(who.kind==Kind::Human)return humans_.chips.at(who.id);
        if(who.kind==Kind::Npc&&npcLease_&&npcLease_->actor==walletKey(who))if(auto* balance=npcWallet_.pokerPort(*npcLease_))return *balance;
        return unused_;
    }
    bool live(Identity who)const{
        if(!who)return false;
        if(who.kind==Kind::Npc){
            if(who==npc_)return npcLifeActive_;
            const auto it=registeredNpcs_.find(who.id);
            return it!=registeredNpcs_.end()&&it->second==who&&!suspendedNpcs_.contains(who.id)&&bool(npcWallet_.balance(walletKey(who)));
        }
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
        if(!table_.active()){
            const auto state=table_.snapshot(-1);
            if(!state.handId||state.handId==publishedResult_)for(int i=first;i<past;++i)
                if(bindings_[i].connected&&bindings_[i].stool<0&&bindings_[i].who.kind==Kind::Human&&bindings_[i].who.id!=0)return i;
        }
        return -1;
    }
    bool attach(Identity who,int index,int stool) {
        if(index<0||!live(who))return false;
        if(bindings_[index].connected){
            if(bindings_[index].stool>=0||table_.active()||bindings_[index].who.kind!=Kind::Human||bindings_[index].who.id==0)return false;
            if(!depart(bindings_[index].who))return false;
        }
        bindings_[index]={who,true,stool};sync();return true;
    }
    bool claim(Identity who,int stool){
        if(!live(who)||!Phase2::validPeer(stool))return false;
        int index=find(who);
        if(index>=0 && !bindings_[index].connected && table_.active())return false;
        if(index<0)index=available(who);
        if(index<0||!table_.permitsSeatClaim(index,stool))return false;
        for(int i=0;i<Phase2::capacity;++i)
            if(i!=index&&bindings_[i].connected&&bindings_[i].stool==stool)return false;
        if(!bindings_[index].connected||bindings_[index].who!=who)return attach(who,index,stool);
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
    explicit Authority(Phase2::RoomBankroll& humans,PokerTableLayout layout,NpcWallet::Registry* shared=nullptr)
        :humans_(humans),layout_(layout),npcWallet_(shared?*shared:localNpcWallet_),table_(Phase2::HostTable::ChipPort([this](int i)->int&{return stack(i);})){}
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
        if(!npcWallet_.ensure(walletKey(who),initialChips))return false;
        npc_=who;npcLifeActive_=true;lastNpcGeneration_=who.generation;return true;
    }
    // Register already-enrolled room accounts, never mint a second stack.
    bool registerNpc(Identity who){
        if(who.kind!=Kind::Npc||!who||who.id==npc_.id||!npcWallet_.balance(walletKey(who)))return false;
        return registeredNpcs_.emplace(who.id,who).second;
    }
    // A walking or otherwise non-leased patron can renew without changing
    // any table escrow or active dealt identity. A stale registration cannot
    // re-admit after its exact wallet generation is replaced.
    bool renewIdleRegisteredNpc(Identity prior,Identity next){
        const auto it=registeredNpcs_.find(prior.id);
        if(it==registeredNpcs_.end()||it->second!=prior||next.kind!=Kind::Npc||
           next.id!=prior.id||next.generation<=prior.generation||suspendedNpcs_.contains(prior.id)||
           npcWallet_.active(walletKey(prior)))return false;
        const int i=find(prior);if(i>=0&&(bindings_[i].connected||table_.active()))return false;
        if(!npcWallet_.renew(walletKey(prior),walletKey(next)))return false;
        it->second=next;return true;
    }
    bool npcLive(Identity who)const{return who.kind==Kind::Npc&&live(who);}
    // Neutral extra lifecycle seam: remove physical occupancy/action rights
    // immediately, keep dealt identity and exact wallet lease until published.
    bool suspendRegisteredNpc(Identity who){
        if(who==npc_||!npcLive(who))return false;const int i=find(who);
        if(i>=0&&bindings_[i].connected&&!depart(who))return false;
        suspendedNpcs_.insert(who.id);completeQueuedLeaves();return true;
    }
    bool retireSettledNpc(Identity who){
        const auto it=registeredNpcs_.find(who.id);if(it==registeredNpcs_.end()||it->second!=who||!suspendedNpcs_.contains(who.id)||table_.active())return false;
        const auto state=table_.snapshot(-1);if(state.handId&&state.handId!=publishedResult_)return false;
        const int i=find(who);if(i>=0&&bindings_[i].connected)return false;
        if(npcLease_&&npcLease_->actor==walletKey(who)&&!releaseNpcLease())return false;
        if(i>=0)bindings_[i]={};sync();return true;
    }
    bool resumeRegisteredNpc(Identity prior,Identity next){
        if(next.kind!=Kind::Npc||next.id!=prior.id||next.generation<=prior.generation||!retireSettledNpc(prior)||!npcWallet_.renew(walletKey(prior),walletKey(next)))return false;
        registeredNpcs_[prior.id]=next;suspendedNpcs_.erase(prior.id);return true;
    }
    Identity npcIdentity()const{return npc_;}
    bool npcLifeActive()const{return npcLifeActive_;}
    bool authenticatedHuman(Identity human)const{return human.kind==Kind::Human && live(human);}
    // Host-only neutral lifecycle departure. Keep the old identity and chip
    // account through the existing hand settlement; only its physical seat
    // and action eligibility are released.
    bool suspendNpcLife(Identity who) {
        if(who!=npc_||!who||!npcLifeActive_)return false;
        const int i=find(who);
        if(i>=0 && bindings_[i].connected && !depart(who))return false;
        npcLifeActive_=false;completeQueuedLeaves();return true;
    }
    bool resumeNpcLife(Identity prior,Identity next) {
        if(prior!=npc_||!prior||npcLifeActive_||table_.active()||
           next.kind!=Kind::Npc||!next||next.id!=prior.id||
           next.generation<=prior.generation||next.generation<=lastNpcGeneration_)return false;
        const auto state=table_.snapshot(-1);
        if(state.handId && state.handId!=publishedResult_)return false;
        const int i=find(prior);
        if(i>=0 && bindings_[i].connected)return false;
        if((npcLease_&&npcLease_->actor==walletKey(prior)&&!releaseNpcLease())||!npcWallet_.renew(walletKey(prior),walletKey(next)))return false;
        if(i>=0)bindings_[i]={};
        npc_=next;npcLifeActive_=true;lastNpcGeneration_=next.generation;
        sync();return true; // existing NPC bankroll never reset
    }
    bool participatesHuman(unsigned peer,std::uint32_t generation)const{
        const auto who=Identity::human(peer,generation);const int i=find(who);
        return live(who)&&i>=0&&table_.participates(i);
    }
    bool permitsHumanSeat(unsigned peer,std::uint32_t generation,int stool)const{
        const auto who=Identity::human(peer,generation);
        if(!live(who)||!Phase2::validPeer(stool))return false;
        int i=find(who);if(i<0)i=available(who);
        if(i<0||!table_.permitsSeatClaim(i,stool))return false;
        for(int j=0;j<Phase2::capacity;++j)
            if(i!=j&&bindings_[j].connected&&bindings_[j].stool==stool)return false;
        return true;
    }
    int physicalHumanStool(unsigned peer,std::uint32_t generation)const{
        const auto who=Identity::human(peer,generation);const int i=find(who);
        return live(who)&&i>=0&&bindings_[i].connected?bindings_[i].stool:-1;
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
    bool npcHumanPresent()const{return realSeated();}
    int npcPhysicalStool(Identity who)const{
        const auto i=find(who);return npcLive(who)&&i>=0&&bindings_[i].connected?bindings_[i].stool:-1;
    }
    bool permitsNpcSeat(Identity who,int stool)const{
        if(!npcLive(who)||npcLease_||!Phase2::validPeer(stool)||table_.active()||
           !npcWallet_.available(walletKey(who))||npcWallet_.balance(walletKey(who)).value_or(Phase2::maxChips)>Phase2::maxChips/2)return false;
        int i=find(who);
        if(i<0)i=available(who);
        if(i<0||!table_.permitsSeatClaim(i,stool))return false;
        for(int j=0;j<Phase2::capacity;++j)
            if(j!=i&&bindings_[j].connected&&bindings_[j].stool==stool)return false;
        return true;
    }
    bool claimNpc(Identity who,int stool,glm::vec3 feet){
        if(!permitsNpcSeat(who,stool)||!layout_.acceptsClaim(unsigned(stool),feet))return false;
        npcLease_=npcWallet_.acquire(walletKey(who),NpcWallet::Venue::Poker2);
        if(!npcLease_)return false;
        if(claim(who,stool))return true;
        releaseNpcLease();return false;
    }
    bool standNpc(Identity who) {
        const int i=find(who);
        return npcLive(who)&&i>=0&&!table_.active()&&!table_.participates(i)&&
            (!table_.snapshot(-1).handId||table_.snapshot(-1).handId==publishedResult_)&&npcLease_&&npcLease_->actor==walletKey(who)&&npcWallet_.owns(*npcLease_)&&
            depart(who)&&releaseNpcLease();
    }
    bool retireNpc(Identity who) {
        const int i=find(who);
        if(who!=npc_||!who||(i>=0&&table_.participates(i)))return false;
        if(npcLease_&&npcLease_->actor==walletKey(who)&&(table_.active()||(table_.snapshot(-1).handId&&table_.snapshot(-1).handId!=publishedResult_)))return false;
        depart(who);if(npcLease_&&npcLease_->actor==walletKey(who)&&!releaseNpcLease())return false;npc_={};npcLifeActive_=false;return true;
    }
    bool begin(std::uint32_t seed){
        if(!realSeated()||!table_.start(0,seed))return false;
        recordDeal();return true;
    }
    void suspendAutoStart(){table_.suspendAutoStart();}
    void armFullRoomCooldown(Phase2::HostTable::Clock::time_point now){if(realSeated())table_.armFullRoomCooldown(now);}
    bool update(Phase2::HostTable::Clock::time_point now,std::optional<std::uint32_t> seed={},bool everyoneSeated=false){
        if(!realSeated()){table_.suspendAutoStart();return false;}
        if(!table_.updateAutoStart(now,seed,everyoneSeated))return false;
        recordDeal();return true;
    }
    bool active()const{return table_.active();}
    void markResultPublished(std::uint32_t hand){
        if(!table_.active()&&table_.snapshot(-1).handId==hand)publishedResult_=hand;
    }
    std::optional<bool> prizeWin(unsigned peer,std::uint32_t generation)const{
        const auto who=Identity::human(peer,generation);const int i=find(who);
        return live(who)&&i>=0?table_.prizeWin(i):std::nullopt;
    }
    bool submitReady(unsigned peer,std::uint32_t generation,NextHand::Request request){
        const auto who=Identity::human(peer,generation);const int i=find(who);
        return live(who)&&i>=0&&table_.submitReady(i,request);
    }
    NextHand::Status nextHandStatus(unsigned peer,std::uint32_t generation,unsigned table)const{
        const auto who=Identity::human(peer,generation);const int i=find(who);
        auto status=live(who)&&i>=0?table_.nextHandStatus(i,table):NextHand::Status{};
        status.table=table;status.recipient=peer;return status;
    }
    void npcReady(unsigned table){
        if(!npcLease_)return;const auto who=Identity::npc(npcLease_->actor.id,npcLease_->actor.generation);
        const int i=find(who);
        if(i<0||!npcLive(who))return;
        const auto status=table_.nextHandStatus(i,table);
        if(status.open&&!status.voted&&status.localEligible)table_.submitReady(i,{table,status.hand,status.epoch});
    }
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
    bool canExternalChips(unsigned peer,std::uint32_t generation,int value)const{
        const auto who=Identity::human(peer,generation);
        if(!live(who)||value<0||value>Phase2::maxChips)return false;
        const int i=find(who);
        return i<0||(!(value<humans_.chips[peer]&&bindings_[i].stool>=0)&&table_.canApplyExternalStackChange(i,value));
    }
    bool applyExternalDelta(unsigned peer,std::uint32_t generation,int value){
        if(!canExternalChips(peer,generation,value))return false;
        const int i=find(Identity::human(peer,generation));
        return i<0||table_.applyExternalStackChange(i,value);
    }
    void externalBalanceChanged(unsigned peer,std::uint32_t generation){
        const int i=find(Identity::human(peer,generation));
        if(i>=0)table_.externalBalanceChanged(i);
    }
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
    int npcBalance()const{return npcWallet_.balance(walletKey(npc_)).value_or(0);}
    const Holdem& completedGame()const{return table_.completedGame();}
};
}
