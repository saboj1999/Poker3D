#pragma once
#include <array>
#include "PrizeCatalog.h"
#include <cstdint>
#include <map>
#include <optional>
#include <string_view>
#include <utility>

namespace Poker3D {
struct PrizeRequest { std::uint64_t sequence; std::string_view sku; };
enum class PrizeResult {
    Applied, AlreadyApplied, StaleRequest, InvalidRequest, UnknownPrize,
    Unavailable, AlreadyOwned, InsufficientTickets, InventoryFull, Dropped
};

// Single room authority. Each instance is owned by exactly one hotbar or
// backpack cell. Selection refers to a hotbar position, not another copy.
class PrizeSession {
public:
    using PlayerId=std::uint64_t;
    using InstanceId=std::uint64_t;
    struct WorldTransfer {
        InstanceId id; std::string_view sku; std::uint64_t revision;
        std::uint8_t packRemaining{}; // Authority-only; never accepted from a peer packet.
        // Only a new prize may enter the world at revision 1. A held
        // item advances its revision before becoming a thrown world item.
        static constexpr bool isBoothDrop(std::uint64_t rev) {return rev==1;}
        bool boothDrop() const {return isBoothDrop(revision);}
    };
    static constexpr std::size_t slotCount=5, backpackCount=20;
    enum class Region { Hotbar, Backpack };
    struct Location {Region region; std::size_t index;};
private:
    static constexpr std::size_t catalogSize=PrizeCatalog::defs.size();
    struct Receipt {std::uint64_t sequence; std::size_t item; PrizeResult result;};
    static constexpr std::uint8_t packCapacity=10;
    static constexpr std::uint8_t initialUnits(std::size_t catalog) {
        return PrizeCatalog::accessory(static_cast<PrizeKind>(catalog))==PrizeKind::Count ? 0 : packCapacity;
    }
    struct Cell {std::size_t catalog; InstanceId id; std::uint64_t revision=1; std::uint8_t packRemaining{};};
    struct Player {
        std::array<std::optional<Cell>,backpackCount> backpack{};
        std::array<std::optional<Cell>,slotCount> hotbar{};
        std::optional<std::size_t> selected;
        std::optional<Receipt> lastPurchase;
        bool starterGranted=false;
    };
    const std::array<PrizeDefinition,catalogSize> catalog_;
    std::map<PlayerId,Player> players_;
    InstanceId nextId_=1;
    std::size_t itemIndex(std::string_view sku) const {
        for(std::size_t i=0;i<catalogSize;++i) if(catalog_[i].sku==sku) return i;
        return catalogSize;
    }
    static const Cell* find(const Player& p,InstanceId id) {
        for(const auto& c:p.hotbar) if(c&&c->id==id) return &*c;
        for(const auto& c:p.backpack) if(c&&c->id==id) return &*c;
        return nullptr;
    }
    static std::optional<Cell>* firstFree(Player& p) {
        for(auto& c:p.hotbar) if(!c) return &c;
        for(auto& c:p.backpack) if(!c) return &c;
        return nullptr;
    }
    static std::optional<Cell>* location(Player& p,Location at) {
        if(at.region==Region::Hotbar && at.index<slotCount) return &p.hotbar[at.index];
        if(at.region==Region::Backpack && at.index<backpackCount) return &p.backpack[at.index];
        return nullptr;
    }
    std::optional<InstanceId> insert(Player& p,std::size_t catalog) {
        if(catalog>=catalogSize || nextId_==0) return {};
        auto* c=firstFree(p);
        if(!c) return {};
        const auto id=nextId_++;
        *c=Cell{catalog,id,1,initialUnits(catalog)};
        return id;
    }
public:
    explicit PrizeSession(int duckPrice)
        :catalog_([&] {auto catalog=PrizeCatalog::defs;catalog[1].ticketCost=duckPrice;return catalog;}()) {}
    const auto& catalog() const {return catalog_;}
    std::optional<WorldTransfer> describe(PlayerId id,Location at) const {
        const auto p=players_.find(id);
        if(p==players_.end()) return {};
        const std::optional<Cell>* cell=nullptr;
        if(at.region==Region::Hotbar && at.index<slotCount) cell=&p->second.hotbar[at.index];
        if(at.region==Region::Backpack && at.index<backpackCount) cell=&p->second.backpack[at.index];
        if(!cell || !*cell) return {};
        const auto& c=**cell;
        return WorldTransfer{c.id,catalog_[c.catalog].sku,c.revision,c.packRemaining};
    }
    void resetPurchaseSequence(PlayerId id) {
        const auto p=players_.find(id);
        if(p!=players_.end()) p->second.lastPurchase.reset();
    }

    bool owns(PlayerId id,std::string_view sku) const {
        const auto p=players_.find(id);
        const auto item=itemIndex(sku);
        if(p==players_.end()||item==catalogSize) return false;
        for(const auto& c:p->second.hotbar) if(c&&c->catalog==item) return true;
        for(const auto& c:p->second.backpack) if(c&&c->catalog==item) return true;
        return false;
    }
    const PrizeDefinition* carried(PlayerId id,std::size_t cell) const {
        const auto p=players_.find(id);
        if(p==players_.end()||cell>=backpackCount||!p->second.backpack[cell]) return nullptr;
        return &catalog_[p->second.backpack[cell]->catalog];
    }
    std::optional<InstanceId> instanceId(PlayerId id,std::size_t cell) const {
        const auto p=players_.find(id);
        if(p==players_.end()||cell>=backpackCount||!p->second.backpack[cell]) return {};
        return p->second.backpack[cell]->id;
    }
    const PrizeDefinition* slotted(PlayerId id,std::size_t slot) const {
        const auto p=players_.find(id);
        if(p==players_.end()||slot>=slotCount||!p->second.hotbar[slot]) return nullptr;
        return &catalog_[p->second.hotbar[slot]->catalog];
    }
    // Room authority grants/test fixtures, not an untrusted client command.
    std::optional<InstanceId> grantItem(PlayerId id,std::string_view sku) {
        const auto catalog=itemIndex(sku);
        if(!id||catalog==catalogSize) return {};
        return insert(players_[id],catalog);
    }
    bool grantStarter(PlayerId id) {
        if(!id) return false;
        auto& p=players_[id];
        if(p.starterGranted || !insert(p,itemIndex("test-cube"))) return false;
        return p.starterGranted=true;
    }
    // Trusted local/room authority only. A transfer preserves instance identity
    // and pack state and commits only when the recipient has space.
    bool transferOwned(PlayerId from,PlayerId to,Location at,InstanceId expected,std::uint64_t revision) {
        if(!from || !to || from==to || !expected || revision==UINT64_MAX) return false;
        auto source=players_.find(from);
        if(source==players_.end()) return false;
        auto* cell=location(source->second,at);
        if(!cell || !*cell || (*cell)->id!=expected || (*cell)->revision!=revision) return false;
        auto* target=firstFree(players_[to]);
        if(!target) return false;
        *target=**cell; ++(*target)->revision; cell->reset();
        return true;
    }
    bool move(PlayerId id,Location from,Location to) {
        auto p=players_.find(id);
        if(p==players_.end()) return false;
        auto* a=location(p->second,from);
        auto* b=location(p->second,to);
        if(!a||!b) return false;
        std::swap(*a,*b);
        return true;
    }
    bool assign(PlayerId id,std::size_t quick,std::size_t cell) {
        return move(id,{Region::Backpack,cell},{Region::Hotbar,quick});
    }
    std::optional<InstanceId> hotbarId(PlayerId id,std::size_t slot) const {
        const auto p=players_.find(id);
        if(p==players_.end()||slot>=slotCount||!p->second.hotbar[slot]) return {};
        return p->second.hotbar[slot]->id;
    }
    bool remove(PlayerId id,InstanceId instance) {
        auto p=players_.find(id);
        if(p==players_.end()) return false;
        for(auto& c:p->second.hotbar) if(c&&c->id==instance) {c.reset();return true;}
        for(auto& c:p->second.backpack) if(c&&c->id==instance) {c.reset();return true;}
        return false;
    }
    bool unpackHeld(PlayerId player) {
        const auto it=players_.find(player);
        if(it==players_.end() || !it->second.selected) return false;
        auto& held=it->second.hotbar[*it->second.selected];
        if(!held || held->revision==UINT64_MAX) return false;
        const auto accessory=PrizeCatalog::accessory(static_cast<PrizeKind>(held->catalog));
        if(accessory==PrizeKind::Count || !held->packRemaining || !insert(it->second,static_cast<std::size_t>(accessory))) return false;
        --held->packRemaining;
        ++held->revision;
        return true;
    }
    bool consumeOwned(PlayerId player,InstanceId id) {
        const auto it=players_.find(player);
        if(it==players_.end() || !id) return false;
        for(auto& cell:it->second.hotbar) if(cell && cell->id==id) {cell.reset();return true;}
        for(auto& cell:it->second.backpack) if(cell && cell->id==id) {cell.reset();return true;}
        return false;
    }
    std::optional<WorldTransfer> releaseHeld(PlayerId id) {
        auto p=players_.find(id);
        if(p==players_.end()||!p->second.selected) return {};
        auto& held=p->second.hotbar[*p->second.selected];
        if(!held || held->revision==UINT64_MAX) return {};
        const WorldTransfer transfer{held->id,catalog_[held->catalog].sku,held->revision+1,held->packRemaining};
        held.reset();
        return transfer;
    }
    bool receiveWorld(PlayerId id,WorldTransfer transfer) {
        const auto item=itemIndex(transfer.sku);
        if(!id||!transfer.id||transfer.id>=nextId_||item>=catalogSize ||
           !transfer.revision||transfer.revision==UINT64_MAX || transfer.packRemaining>initialUnits(item)) return false;
        for(const auto& [pid,p]:players_) {
            (void)pid;
            if(find(p,transfer.id)) return false;
        }
        auto* c=firstFree(players_[id]);
        if(!c) return false;
        *c=Cell{item,transfer.id,transfer.revision+1,transfer.packRemaining};
        return true;
    }
    std::optional<std::size_t> selectedSlot(PlayerId id) const {
        const auto p=players_.find(id);
        return p==players_.end()?std::nullopt:p->second.selected;
    }
    bool selectSlot(PlayerId id,std::size_t slot) {
        if(!id||slot>=slotCount) return false;
        players_[id].selected=slot;
        return true;
    }
    const PrizeDefinition* held(PlayerId id) const {
        const auto slot=selectedSlot(id);
        return slot?slotted(id,*slot):nullptr;
    }
    ItemAction heldAction(PlayerId id) const {
        const auto* item=held(id);
        return item?item->primaryAction:ItemAction::None;
    }
    std::optional<std::string_view> equipped(PlayerId id) const {
        const auto* item=held(id);
        return item?std::optional<std::string_view>(item->sku):std::nullopt;
    }
    bool equip(PlayerId id,std::string_view sku) {
        if(!owns(id,sku)) return false;
        const auto& p=players_.at(id);
        for(std::size_t q=0;q<slotCount;++q) {
            const auto* item=slotted(id,q);
            if(item&&item->sku==sku) return selectSlot(id,q);
        }
        for(std::size_t i=0;i<backpackCount;++i)
            if(p.backpack[i]&&catalog_[p.backpack[i]->catalog].sku==sku) {
                std::size_t q=0;
                while(q<slotCount && p.hotbar[q]) ++q;
                if(q==slotCount) q=p.selected.value_or(0);
                return assign(id,q,i)&&selectSlot(id,q);
            }
        return false;
    }
    void unequip(PlayerId id) {
        auto p=players_.find(id);
        if(p!=players_.end()) p->second.selected.reset();
    }
    PrizeResult purchase(PlayerId id,PrizeRequest request,int& tickets,bool allowed) {
        return purchase(id,request,tickets,allowed,[](WorldTransfer){return false;});
    }
    template<class Overflow> PrizeResult purchase(PlayerId id,PrizeRequest request,int& tickets,bool allowed,Overflow drop) {
        using R=PrizeResult;
        if(!id||!request.sequence) return R::InvalidRequest;
        const auto item=itemIndex(request.sku);
        if(item==catalogSize || !PrizeCatalog::forSale(static_cast<PrizeKind>(item))) return R::UnknownPrize;
        auto& p=players_[id];
        if(const auto last=p.lastPurchase;last&&request.sequence<=last->sequence) {
            if(request.sequence!=last->sequence||item!=last->item) return R::StaleRequest;
            return last->result==R::Applied || last->result==R::Dropped ? R::AlreadyApplied : last->result;
        }
        const auto cost=catalog_[item].ticketCost;
        auto result=R::Applied;
        if(cost<=0||tickets<0) result=R::InvalidRequest;
        else if(!allowed) result=R::Unavailable;
        else if(tickets<cost) result=R::InsufficientTickets;
        else if(!insert(p,item)) {
            if(nextId_ && !firstFree(p) && drop(WorldTransfer{nextId_,catalog_[item].sku,1,initialUnits(item)})) {
                ++nextId_;tickets-=cost;result=R::Dropped;
            } else result=R::InventoryFull;
        } else tickets-=cost;
        p.lastPurchase=Receipt{request.sequence,item,result};
        return result;
    }
};
}
