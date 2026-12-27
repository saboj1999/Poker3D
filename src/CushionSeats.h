#pragma once
#include "InteractionBounds.h"
#include "PrizeCatalog.h"
#include "PrizeSession.h"
#include <array>
#include <optional>

namespace Poker3D {
class CushionSeats {
public:
    enum class Game : unsigned { Poker, Roulette };
    struct Key {
        Game game{};
        unsigned table{},chair{};
        bool operator==(const Key&) const = default;
    };
    using Transfer=PrizeSession::WorldTransfer;
    struct Seat {
        Key key{};
        glm::vec3 top{};
        bool occupied{};
    };
    struct Placed {
        Seat seat{};
        Transfer item;
        bool occupied{};
    };
    static constexpr unsigned capacity=24;
    static constexpr float reach=1.8f;

    // The view ray selects the intended chair; the host independently checks
    // the same stable chair ID, its authoritative occupancy and actor range.
    static bool reachable(const Seat& seat,glm::vec3 feet) {
        const glm::vec3 delta=seat.top-feet;
        return glm::dot(glm::vec2(delta.x,delta.z),glm::vec2(delta.x,delta.z))<=reach*reach &&
            std::abs(delta.y)<1.1f;
    }
    template<class Seats>
    static std::optional<Seat> aim(const Seats& seats,glm::vec3 feet,glm::vec3 eye,glm::vec3 forward) {
        float closest=5.f;
        std::optional<Seat> aimed;
        for(const auto& seat:seats) if(reachable(seat,feet)) {
            if(auto hit=rayBox(eye,forward,seat.top,{.29f,.14f,.29f},closest);hit && *hit<closest) {
                closest=*hit;aimed=seat;
            }
        }
        return aimed;
    }
    const Placed* at(Key key) const {
        for(const auto& entry:entries_) if(entry && entry->seat.key==key) return &*entry;
        return nullptr;
    }
    const auto& entries() const {return entries_;}
    template<class Inventory>
    bool place(const Seat& seat,glm::vec3 feet,bool interior,Inventory& items,PrizeSession::PlayerId actor,
               PrizeSession::InstanceId id,std::uint64_t revision) {
        if(!interior || seat.occupied || !reachable(seat,feet) || at(seat.key)) return false;
        const auto selected=items.selectedSlot(actor);
        if(!selected) return false;
        using L=PrizeSession::Location;
        const auto held=items.describe(actor,L{PrizeSession::Region::Hotbar,*selected});
        if(!held || held->id!=id || held->revision!=revision || !PrizeCatalog::isCushion(PrizeCatalog::kind(held->sku))) return false;
        for(auto& entry:entries_) if(!entry) {
            const auto released=items.releaseHeld(actor);
            if(!released) return false;
            entry.emplace(Placed{seat,*released,false});
            return true;
        }
        return false;
    }
    template<class Inventory>
    bool retrieve(Key key,glm::vec3 feet,bool interior,Inventory& items,PrizeSession::PlayerId actor,
                  PrizeSession::InstanceId id,std::uint64_t revision) {
        if(!interior) return false;
        for(auto& entry:entries_) if(entry && entry->seat.key==key && !entry->occupied && reachable(entry->seat,feet)) {
            if(entry->item.id!=id || entry->item.revision!=revision || !items.receiveWorld(actor,entry->item)) return false;
            entry.reset();return true;
        }
        return false;
    }
    template<class Cue> void observe(Key key,bool occupied,Cue emit) {
        for(auto& entry:entries_) if(entry && entry->seat.key==key) {
            const bool newlyOccupied=occupied && !entry->occupied;
            entry->occupied=occupied;
            if(newlyOccupied) emit(*entry);
            return;
        }
    }
private:
    std::array<std::optional<Placed>,capacity> entries_{};
};
}

