#pragma once
#include "RoomItemWire.h"
#include "PartyToys.h"
#include "PartyCover.h"
#include "InteractionBounds.h"
#include "SoloDuckImpact.h"
#include "WalkController.h"
#include <glm/glm.hpp>
#include <chrono>
#include <map>

namespace Poker3D {
class OnlineItemRoom {
    using D=RoomItemWire::Descriptor;
    using O=RoomItemWire::Op;
    using E=RoomItemWire::Effect;
    using W=RoomItemWire::WorldItem;
    using Player=PrizeSession::PlayerId;
    static constexpr auto syncMsg=static_cast<Net::Msg>(15);
    struct Peer {
        Player player{};
        std::uint64_t command{},inventory{},sentInventory{},sentWorld{},purchaseSequence{};
        PrizeResult purchase=PrizeResult::Unavailable;
    };
    std::optional<PrizeSession> authority_;
    struct TicketAccount { int tickets{}; std::uint64_t hand{}; };
    std::map<Player,TicketAccount> ticketAccounts_;
    int startingTickets_{};
    std::array<Peer,Net::capacity> peers_{};
    RoomItemWire::Inventory local_{};
    RoomItemWire::WorldInbox world_;
    RoomItemWire::EventInbox effects_;
    std::array<W,RoomItemWire::worldLimit> history_{};
    struct DuckFlight { D item; unsigned thrower; Player source; SoloDuckImpact impact; };
    std::array<std::optional<DuckFlight>,RoomItemWire::worldLimit> duckFlights_{};
    PartyToys toys_;
    std::array<D,Net::capacity> pendingPop_{};
    std::array<Net::PoseScene,Net::capacity> popScene_{};
    std::array<PartyToys::Tick,Net::capacity> nextNovelty_{};
    struct HeldPop {D item{};PartyToys::Tick started{};};
    std::array<HeldPop,Net::capacity> heldPop_{};
    std::uint8_t historySize_{};
    static auto toyClock() {
        return static_cast<PartyToys::Tick>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    template<class Room> PartyToys::Targets toyTargets(Room& room) {
        PartyToys::Targets result{};
        for(unsigned i=0;i<result.size();++i) if(bind(room,i)) {
            const auto& p=room.poses()[i];
            result[i]={{p.x,p.y+1.1f,p.z},p.active && p.scene!=Net::PoseScene::Exterior};
        }
        return result;
    }
    static std::string_view boothSku(unsigned choice) {
        return RoomItemWire::sku(static_cast<RoomItemWire::Kind>(choice==255?1:choice));
    }
    std::uint64_t epoch_{}, sequence_{}, worldRevision_=1, eventRevision_{}, outstandingPurchase_{};
    float publication_{}, sync_=.5f;
    std::optional<RoomItemWire::Request> queued_;

    static constexpr PrizeSession::Location locate(unsigned i) {
        return i<PrizeSession::slotCount ? PrizeSession::Location{PrizeSession::Region::Hotbar,i} :
              PrizeSession::Location{PrizeSession::Region::Backpack,i-PrizeSession::slotCount};
    }
    static constexpr unsigned linear(PrizeSession::Location where) {
        const auto i=where.index+(where.region==PrizeSession::Region::Backpack?PrizeSession::slotCount:0);
        if((where.region==PrizeSession::Region::Backpack && where.index<PrizeSession::backpackCount) ||
           (where.region==PrizeSession::Region::Hotbar && where.index<PrizeSession::slotCount)) return static_cast<unsigned>(i);
        return RoomItemWire::noSlot;
    }
    static D desc(const PrizeSession::WorldTransfer& x) {return {x.id,x.revision,RoomItemWire::kind(x.sku)};}
    D describe(Player player,unsigned slot) const {
        if(slot>=RoomItemWire::totalSlots) return {};
        const auto r=authority_->describe(player,locate(slot));
        return r?desc(*r):D{};
    }
    static const PrizeDefinition* name(const D& d) {
        const auto at=std::find_if(prizes.begin(),prizes.end(),[&](const auto& v) {
            return v.sku==RoomItemWire::sku(d.kind);
        });
        return !d.id||at==prizes.end()?nullptr:&*at;
    }
    bool queue(O op,D a={},unsigned from=255,unsigned to=255,D b={},std::array<float,3> aim={}) {
        if(!epoch_ || queued_) return false;
        queued_=RoomItemWire::Request{epoch_,++sequence_,op,static_cast<std::uint8_t>(from),
               static_cast<std::uint8_t>(to),a.id,b.id,a.revision,b.revision,aim};
        return true;
    }
    template<class Room> bool bind(Room& room,unsigned slot) {
        if(slot>=peers_.size() || !room.peerReady(slot)) return false;
        const auto player=room.authenticatedPeer(slot);
        if(!player) return false;
        auto& peer=peers_[slot];
        if(peer.player!=player) {
            peer=Peer{}; peer.player=player;toys_.reset(slot);pendingPop_[slot]={};heldPop_[slot]={};nextNovelty_[slot]=0;
            authority_->grantStarter(player);
            ticketAccounts_.try_emplace(player,TicketAccount{startingTickets_});
            ++peer.inventory;
        }
        return true;
    }
    RoomItemWire::Inventory snapshot(const Peer& peer) const {
        RoomItemWire::Inventory state;
        state.stamp={epoch_,peer.inventory};
        state.tickets=static_cast<unsigned>(ticketAccounts_.at(peer.player).tickets);
        state.boothResult=peer.purchase;
        state.boothSequence=peer.purchaseSequence;
        state.selected=static_cast<std::uint8_t>(authority_->selectedSlot(peer.player).value_or(RoomItemWire::noSlot));
        for(unsigned i=0;i<state.cells.size();++i) state.cells[i]=describe(peer.player,i);
        return state;
    }
    template<class World> void captureWorld(World& world) {
        historySize_=0;
        for(unsigned i=0;i<world.items().size() && historySize_<history_.size();++i) {
            if(const auto bounds=world.bounds(i)) {
                const auto p=bounds->center;
                history_[historySize_++]={desc(world.items()[i]->transfer),p.x,p.y,p.z};
            }
        }
        std::sort(history_.begin(),history_.begin()+historySize_,[](const auto& a,const auto& b){return a.item.id<b.item.id;});
    }
    template<class Room,class Cue>
    void publishEffect(Room& room,D item,unsigned actor,E effect,Cue cue,glm::vec2 displacement={},unsigned hp=0,glm::vec3 at={},Net::PoseScene scene={}) {
        const auto cm=[](float value) { return static_cast<std::int8_t>(std::clamp(value*100.f,-30.f,30.f)); };
        const RoomItemWire::Event event{{epoch_,++eventRevision_},item,static_cast<std::uint8_t>(actor),effect,
            cm(displacement.x),cm(displacement.y),static_cast<std::uint8_t>(hp),{at.x,at.y,at.z},scene};
        const auto packet=RoomItemWire::encodeEvent(event);
        if(packet.empty()) return;
        for(unsigned i=1;i<peers_.size();++i) if(room.peerReady(i)) room.sendTableState(i,packet);
        cue(event);
    }
    template<class Room,class World,class Cue>
    void apply(Room& room,World& world,unsigned slot,RoomItemWire::Request r,float w,float d,
               std::uint32_t mesh,glm::vec3 booth,Cue cue) {
        if(!bind(room,slot) || r.epoch!=epoch_) return;
        auto& peer=peers_[slot];
        if(r.sequence<=peer.command) return;
        peer.command=r.sequence;
        const auto player=peer.player;
        const auto matches=[&](unsigned cell,auto id,auto revision) {
            const auto c=describe(player,cell);
            return c.id==id && c.revision==revision;
        };
        const auto sel=authority_->selectedSlot(player);
        const auto pose=room.poses()[slot];
        if(pose.scene==Net::PoseScene::Exterior &&
           r.operation!=O::Select && r.operation!=O::Move) return;
        const glm::vec3 hand{pose.x,pose.y+1.12f,pose.z};
        D changed;
        std::optional<E> effect;
        switch(r.operation) {
        case O::Select:
            if(!matches(r.from,r.item,r.revision) || !authority_->selectSlot(player,r.from)) return;
            break;
        case O::Move:
            if(!matches(r.from,r.item,r.revision) || !matches(r.to,r.other,r.otherRevision) ||
               !authority_->move(player,locate(r.from),locate(r.to))) return;
            break;
        case O::Throw: {
            if(!pose.active || !sel || !matches(static_cast<unsigned>(*sel),r.item,r.revision)) return;
            changed=describe(player,static_cast<unsigned>(*sel));
            if(changed.kind==RoomItemWire::Kind::Grenade) return;
            if(!RoomItemWire::detail::validAim(r.aim)) return;
            // The client requests its view direction only. Host owns the hand
            // origin, normalization, ownership, motion and collision outcomes.
            if(!world.throwHeld(*authority_,player,hand,{r.aim[0],r.aim[1],r.aim[2]},w,d,mesh)) return;
            ++changed.revision;
            if(changed.kind==RoomItemWire::Kind::RubberDuck) {
                for(unsigned i=0;i<world.items().size() && i<duckFlights_.size();++i) {
                    if(!world.items()[i] || desc(world.items()[i]->transfer)!=changed) continue;
                    if(const auto at=world.bounds(i))
                        duckFlights_[i].emplace(DuckFlight{changed,slot,player,SoloDuckImpact{at->center}});
                    break;
                }
            }
            effect=E::Throw; ++worldRevision_; captureWorld(world);
            break;
        }
        case O::Pickup: {
            if(!pose.active) return;
            for(unsigned i=0;i<world.items().size();++i) {
                const auto& item=world.items()[i]; if(!item || item->transfer.id!=r.item || item->transfer.revision!=r.revision) continue;
                const auto bounds=world.bounds(i);
                if(!bounds || glm::distance(bounds->center,hand)>1.90f) return;
                changed=desc(item->transfer);
                using Pickup=decltype(world.pickup(i,*authority_,player));
                if(world.pickup(i,*authority_,player)!=Pickup::Applied) return;
                ++changed.revision;
                if(i<duckFlights_.size()) duckFlights_[i].reset();
                effect=E::Pickup; ++worldRevision_; captureWorld(world);
                break;
            }
            if(!effect) return;
            break;
        }
        case O::ArmGrenade:
            if(!pose.active || !sel || pendingPop_[slot].id || heldPop_[slot].item.id ||
               !matches(static_cast<unsigned>(*sel),r.item,r.revision)) return;
            changed=describe(player,static_cast<unsigned>(*sel));
            if(changed.kind!=RoomItemWire::Kind::Grenade) return;
            heldPop_[slot]={changed,toyClock()};
            break;
        case O::Pistol: case O::Grenade: {
            if(!pose.active || !sel || !matches(static_cast<unsigned>(*sel),r.item,r.revision)) return;
            changed=describe(player,static_cast<unsigned>(*sel));
            const auto targets=toyTargets(room);
            const glm::vec3 aim(r.aim[0],r.aim[1],r.aim[2]);
            if(r.operation==O::Pistol && changed.kind==RoomItemWire::Kind::Pistol) {
                if(!toys_.fire(slot,toyClock(),hand,aim,targets,[&](unsigned target,unsigned hp) {
                    publishEffect(room,changed,target,E::PartyHit,cue,{},hp);
                },[&](glm::vec3 from,glm::vec3 aimDir,float reach){
                    return PartyCover::blocked(from,aimDir,reach,pose.scene==Net::PoseScene::Interior);
                })) return;
                publishEffect(room,changed,slot,E::PistolFx,cue,{},0,hand+aim*.45f,pose.scene);
            } else if(r.operation==O::Grenade && changed.kind==RoomItemWire::Kind::Grenade) {
                const auto& arm=heldPop_[slot];
                const auto stamp=toyClock();
                if(changed!=arm.item || stamp<arm.started+PartyToys::armMin || stamp>=arm.started+PartyToys::cookTime ||
                   !toys_.tossGrenade(slot,arm.started,hand)) return;
                if(!world.throwHeld(*authority_,player,hand,aim,w,d,mesh)) {toys_.cancel(slot);return;}
                ++changed.revision;
                heldPop_[slot]={};pendingPop_[slot]=changed;popScene_[slot]=pose.scene;
                effect=E::Throw;++worldRevision_;captureWorld(world);
            } else return;
            break;
        }
        case O::Use: {
            if(!pose.active || !sel || !matches(static_cast<unsigned>(*sel),r.item,r.revision)) return;
            const auto action=authority_->heldAction(player);
            changed=describe(player,static_cast<unsigned>(*sel));
            if(action==ItemAction::Squeak) effect=E::DuckSqueak;
            else if(action==ItemAction::Unpack) {
                if(!authority_->unpackHeld(player)) return;
            } else if(action==ItemAction::Novelty || action==ItemAction::Spray || action==ItemAction::Confetti) {
                const auto ms=toyClock();
                if(ms<nextNovelty_[slot]) return;
                nextNovelty_[slot]=ms+375;
                publishEffect(room,changed,slot,E::NoveltyFx,cue,{},0,hand,pose.scene);
                if(action==ItemAction::Confetti && !authority_->consumeOwned(player,changed.id)) return;
            } else return;
            break;
        }
        case O::Buy: case O::Equip: case O::Unequip: {
            const bool near=pose.active && std::abs(pose.y)<.35f && room.seatFor(slot)>=Net::capacity &&
                glm::distance(glm::vec3(hand.x,booth.y,hand.z),booth)<=2.25f;
            if(r.operation==O::Buy) {
                peer.purchase=authority_->purchase(player,{r.sequence,boothSku(r.from)},ticketAccounts_.at(player).tickets,near);
                peer.purchaseSequence=r.sequence;
            } else if(!near) return;
            else if(r.operation==O::Equip) {if(!authority_->equip(player,boothSku(r.from))) return;}
            else authority_->unequip(player);
            break;
        }
        }
        ++peer.inventory;
        if(effect) publishEffect(room,changed,slot,*effect,cue);
    }
public:
    void begin(bool host,int startingTickets=0) {
        ticketAccounts_.clear();
        startingTickets_=host?std::max(0,startingTickets):0;
        authority_.reset(); toys_={};pendingPop_={};heldPop_={};nextNovelty_={}; peers_={}; local_={}; world_={}; effects_={}; history_={}; duckFlights_={};
        epoch_=sequence_=eventRevision_=outstandingPurchase_=0; worldRevision_=1;
        publication_=0; sync_=.5f; historySize_=0; queued_.reset();
        if(host) {
            authority_.emplace(3);
            epoch_=static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
            if(!epoch_) epoch_=1;
        }
    }
    void departed(unsigned slot) {
        if(slot>=peers_.size() || !authority_) return;
        auto& peer=peers_[slot];
        authority_->resetPurchaseSequence(peer.player);
        peer.command=peer.purchaseSequence=peer.sentInventory=peer.sentWorld=0;
        peer.purchase=PrizeResult::Unavailable;
        ++peer.inventory;
    }
    template<class Room> void award(Room& room,unsigned slot,std::uint64_t hand,bool win) {
        if(!authority_ || !bind(room,slot) || !hand) return;
        auto& p=peers_[slot];
        auto& account=ticketAccounts_.at(p.player);
        if(hand<=account.hand) return;
        account.hand=hand;
        account.tickets+=std::min((std::numeric_limits<int>::max)()-account.tickets,win?3:1);
        ++p.inventory;
    }
    const auto& inventory() const {return *this;}
    auto& itemAuthority() {return *this;}
    static constexpr const auto& prizes=PrizeCatalog::defs;
    static const auto& catalog() { return prizes; }
    const PrizeDefinition* carried(Player,std::size_t i) const {return i<PrizeSession::backpackCount?name(local_.cells[i+5]):nullptr;}
    const PrizeDefinition* slotted(Player,std::size_t i) const {return i<PrizeSession::slotCount?name(local_.cells[i]):nullptr;}
    std::optional<RoomItemWire::Id> instanceId(Player,std::size_t i) const {
        return i<PrizeSession::backpackCount && local_.cells[i+5].id ? std::optional{local_.cells[i+5].id}:std::nullopt;
    }
    std::optional<RoomItemWire::Id> hotbarId(Player,std::size_t i) const {
        return i<PrizeSession::slotCount && local_.cells[i].id ? std::optional{local_.cells[i].id}:std::nullopt;
    }
    std::optional<std::size_t> selectedSlot(Player) const {
        return local_.selected<PrizeSession::slotCount?std::optional<std::size_t>(local_.selected):std::nullopt;
    }
    bool selectSlot(Player,std::size_t i) { return selectSlot(i); }
    bool selectSlot(std::size_t i) {
        return i<PrizeSession::slotCount && queue(O::Select,local_.cells[i],static_cast<unsigned>(i));
    }
    bool move(Player,PrizeSession::Location a,PrizeSession::Location b) {
        const auto from=linear(a),to=linear(b);
        return from<local_.cells.size() && to<local_.cells.size() && from!=to &&
               (local_.cells[from].id || local_.cells[to].id) && queue(O::Move,local_.cells[from],from,to,local_.cells[to]);
    }
    bool assign(std::size_t slot,std::size_t cell) {
        return move(0,{PrizeSession::Region::Backpack,cell},{PrizeSession::Region::Hotbar,slot});
    }
    const PrizeDefinition* held(Player id) const {const auto i=selectedSlot(id); return i?slotted(id,*i):nullptr;}
    template<class Room> Net::EquippedVisual publicEquipped(const Room& room,unsigned slot) const {
        if(!authority_ || slot>=peers_.size() || !room.peerReady(slot)) return {};
        const auto player=room.authenticatedPeer(slot);
        if(!player || player!=peers_[slot].player) return {};
        const auto* held=authority_->held(player);
        if(!held) return {};
        return Net::visualFor(PrizeCatalog::kind(held->sku));
    }
    ItemAction heldAction(Player id) const {const auto* p=held(id); return p?p->primaryAction:ItemAction::None;}
    bool owns(Player,std::string_view sku) const {
        for(auto c:local_.cells) if(c.id && RoomItemWire::sku(c.kind)==sku) return true;
        return false;
    }
    std::optional<std::string_view> equipped(Player id) const {
        const auto* p=held(id); return p?std::optional{p->sku}:std::nullopt;
    }
    static bool supportedPrize(std::string_view sku) { return PrizeCatalog::forSale(PrizeCatalog::kind(sku)); }
    bool equip(std::string_view sku) {return supportedPrize(sku) && queue(O::Equip,{},static_cast<unsigned>(RoomItemWire::kind(sku)));}
    void unequip() {queue(O::Unequip);}
    unsigned hostTickets(unsigned peer) const {
        if(peer>=peers_.size()) return 0;
        const auto found=ticketAccounts_.find(peers_[peer].player);
        return found==ticketAccounts_.end()?0:static_cast<unsigned>(found->second.tickets);
    }
    unsigned tickets() const {return local_.tickets;}
    std::optional<unsigned> syncedTickets() const {
        if(!local_.stamp.epoch || !local_.stamp.revision) return {};
        return local_.tickets;
    }
    PrizeResult buy(PrizeRequest request,bool allowed) {
        if(allowed && !outstandingPurchase_ && supportedPrize(request.sku) && queue(O::Buy,{},static_cast<unsigned>(RoomItemWire::kind(request.sku)))) outstandingPurchase_=sequence_;
        return PrizeResult::Unavailable;
    }
    bool purchasePending() const {return outstandingPurchase_!=0;}
    std::optional<PrizeResult> takePurchaseResult() {
        if(!outstandingPurchase_ || local_.boothSequence!=outstandingPurchase_) return {};
        outstandingPurchase_=0; return local_.boothResult;
    }
    void throwHeld(glm::vec3 forward) {
        const auto magnitude=glm::length(forward);
        if(!held(0) || !std::isfinite(magnitude) || magnitude<.001f) return;
        forward/=magnitude;
        queue(O::Throw,local_.cells[local_.selected],255,255,{}, {forward.x,forward.y,forward.z});
    }
    void armToy() {
        if(heldAction(0)==ItemAction::Grenade) queue(O::ArmGrenade,local_.cells[local_.selected]);
    }
    void useToy(ItemAction action,glm::vec3 aim) {
        const float magnitude=glm::length(aim);
        if(!held(0) || !std::isfinite(magnitude) || magnitude<.001f) return;
        aim/=magnitude;
        queue(action==ItemAction::Pistol?O::Pistol:O::Grenade,local_.cells[local_.selected],255,255,{}, {aim.x,aim.y,aim.z});
    }
    void useHeld() {if(held(0)) queue(O::Use,local_.cells[local_.selected]);}
    void pickup(D item) {queue(O::Pickup,item);}
    template<class Visitor> void visitWorld(Visitor visitor) const {
        if(authority_)
            for(unsigned i=0;i<historySize_;++i) visitor(history_[i]);
        else for(unsigned i=0;i<world_.size();++i) visitor(world_.items()[i]);
    }
    template<class Visitor> void visitPickupBounds(Visitor visitor) const {
        visitWorld([&](const auto& item) {
            visitor(item.item,InteractionBounds{{item.x,item.y,item.z},looseItemHalf});
        });
    }
    std::optional<D> aim(glm::vec3 eye,glm::vec3 forward,glm::vec3 hand) const {
        std::optional<D> target; float front=4.5f;
        visitPickupBounds([&](const auto& item,const InteractionBounds& b) {
            if(item.kind!=RoomItemWire::Kind::Grenade && glm::distance(b.center,hand)<=1.90f)
                if(const auto hit=b.hit(eye,forward,front);hit && *hit<front) {front=*hit;target=item;}
        });
        return target;
    }
    template<class Room,class World,class Cue>
    bool fromPeer(Room& room,World& world,unsigned peer,std::string_view bytes,float w,float d,
                  std::uint32_t mesh,glm::vec3 booth,Cue cue) {
        if(!authority_) return false;
        auto payload=bytes;
        if(Net::type(payload,syncMsg) && payload.empty()) {
            if(bind(room,peer)) peers_[peer].sentInventory=peers_[peer].sentWorld=0;
            return true;
        }
        RoomItemWire::Request r;
        if(!RoomItemWire::decodeRequest(bytes,r)) return false;
        apply(room,world,peer,r,w,d,mesh,booth,cue); return true;
    }
    template<class Cue> bool fromHost(std::string_view bytes,Cue cue) {
        if(authority_) return false;
        RoomItemWire::Inventory s; RoomItemWire::WorldPage p; RoomItemWire::Event e;
        if(RoomItemWire::decodeInventory(bytes,s)) {
            if(!epoch_) {epoch_=s.stamp.epoch;world_.begin(epoch_);effects_.begin(epoch_);}
            if(s.stamp.epoch==epoch_ && s.stamp.revision>local_.stamp.revision) local_=s;
            return true;
        }
        if(RoomItemWire::decodeWorldPage(bytes,p)) {world_.accept(p);return true;}
        if(RoomItemWire::decodeEvent(bytes,e)) {if(effects_.accept(e)) cue(e);return true;}
        return false;
    }
    // Host-only cosmetic contact, seeded by a verified throw and sampled from the actual body.
    template<class Room,class World,class Cue>
    void stepDuckImpacts(Room& room,World& world,std::array<SoloDuckImpact::AvatarTarget,4> targets,
                         float itemHalf,Cue cue,float halfWidth=4.5f,float halfDepth=4.f,std::optional<glm::vec3> secondTable={}) {
        if(!authority_) return;
        for(unsigned i=0;i<targets.size();++i) targets[i].active=targets[i].active && bind(room,i);
        for(unsigned i=0;i<world.items().size() && i<duckFlights_.size();++i) {
            auto& flight=duckFlights_[i];
            if(!flight) continue;
            const auto& native=world.items()[i];
            if(!native || desc(native->transfer)!=flight->item || !room.peerReady(flight->thrower) ||
               room.authenticatedPeer(flight->thrower)!=flight->source) { flight.reset(); continue; }
            if(const auto sample=world.bounds(i))
                flight->impact.step(sample->center,itemHalf,targets,[&](unsigned target,bool seated,glm::vec3 strike) {
                    glm::vec2 displacement{};
                    if(!seated) {
                        const glm::vec2 flat(strike.x,strike.z);
                        if(glm::length(flat)>.002f) {
                            WalkController collision{targets[target].feet,halfWidth,halfDepth};
                            collision.secondTable=secondTable;
                            displacement=collision.shove(glm::normalize(flat)*.30f);
                        }
                    }
                    publishEffect(room,flight->item,target,seated ? E::DuckHitSeated : E::DuckHitStanding,cue,displacement);
                },flight->thrower);
        }
    }
    template<class Room,class World,class Cue>
    void tick(Room& room,World& world,float dt,float w,float d,std::uint32_t mesh,glm::vec3 booth,Cue cue) {
        if(queued_) {
            const auto req=*queued_; queued_.reset();
            if(authority_) apply(room,world,0,req,w,d,mesh,booth,cue);
            else if(!room.sendTableIntent(RoomItemWire::encodeRequest(req)) && req.operation==O::Buy) outstandingPurchase_=0;
        }
        if(!authority_) {
            if(!epoch_ && (sync_+=std::clamp(dt,0.f,.1f))>=.5f)
                if(room.sendTableIntent(Net::begin(syncMsg))) sync_=0;
            return;
        }
        const auto targets=toyTargets(room);
        const auto clock=toyClock();
        for(unsigned owner=0;owner<heldPop_.size();++owner) {
            const auto arm=heldPop_[owner];
            if(!arm.item.id || clock<arm.started+PartyToys::cookTime || !bind(room,owner)) continue;
            heldPop_[owner]={};
            if(!authority_->consumeOwned(peers_[owner].player,arm.item.id)) continue;
            ++peers_[owner].inventory;
            const auto pose=room.poses()[owner];
            if(pose.active && pose.scene!=Net::PoseScene::Exterior)
                publishEffect(room,arm.item,owner,E::GrenadeFx,cue,{},0,{pose.x,pose.y+1.12f,pose.z},pose.scene);
            toys_.popHeld(owner,[&](unsigned target,unsigned hp) {
                publishEffect(room,arm.item,target,E::PartyHit,cue,{},hp);
            });
        }
        if constexpr(requires {
            world.grenadePosition(RoomItemWire::Id{});
            world.removeGrenade(RoomItemWire::Id{});
            world.purgeUntrackedGrenade([](auto){return false;});
        }) {
            world.purgeUntrackedGrenade([&](auto id) {
                return std::any_of(pendingPop_.begin(),pendingPop_.end(),[&](const auto& x){return x.id==id;});
            });
            for(unsigned owner=0;owner<pendingPop_.size();++owner) if(pendingPop_[owner].id) {
                if(const auto at=world.grenadePosition(pendingPop_[owner].id)) toys_.moveGrenade(owner,*at);
                else {toys_.cancel(owner);pendingPop_[owner]={};}
            }
            toys_.step(toyClock(),targets,[&](unsigned owner,unsigned target,unsigned hp) {
                if(pendingPop_[owner].id) publishEffect(room,pendingPop_[owner],target,E::PartyHit,cue,{},hp);
            },[&](unsigned owner) {
                if(const auto at=world.grenadePosition(pendingPop_[owner].id))
                    publishEffect(room,pendingPop_[owner],owner,E::GrenadeFx,cue,{},0,*at,popScene_[owner]);
                world.removeGrenade(pendingPop_[owner].id);pendingPop_[owner]={};
                ++worldRevision_;captureWorld(world);
            });
        }
        if((publication_+=std::clamp(dt,0.f,.1f))>=.05f) {
            publication_=0;
            const auto prior=history_; const auto size=historySize_;
            captureWorld(world);
            if(size!=historySize_ || !std::equal(history_.begin(),history_.begin()+historySize_,prior.begin())) ++worldRevision_;
        }
        for(unsigned i=0;i<peers_.size();++i) if(bind(room,i)) {
            auto& p=peers_[i];
            if(!i) {
                if(p.inventory>local_.stamp.revision) local_=snapshot(p);
                continue;
            }
            if(p.sentInventory!=p.inventory)
                if(room.sendTableState(i,RoomItemWire::encodeInventory(snapshot(p)))) p.sentInventory=p.inventory;
            if(p.sentInventory!=p.inventory || p.sentWorld==worldRevision_) continue;
            bool ok=true;
            for(unsigned first=0;first<historySize_ || first==0;first+=RoomItemWire::pageSize) {
                RoomItemWire::WorldPage page{{epoch_,worldRevision_},historySize_,
                    static_cast<std::uint8_t>(first/RoomItemWire::pageSize),
                    static_cast<std::uint8_t>(std::min(unsigned(RoomItemWire::pageSize),historySize_-first))};
                std::copy_n(history_.begin()+first,page.count,page.items.begin());
                ok=room.sendTableState(i,RoomItemWire::encodeWorldPage(page))&&ok;
            }
            if(ok) p.sentWorld=worldRevision_;
        }
    }
};
} // namespace Poker3D
