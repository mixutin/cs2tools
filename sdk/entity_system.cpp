#include "entity_system.hpp"
#include "interfaces.hpp"
#include <cstdint>

namespace cs2tools::sdk {

namespace {

struct ChunkEntry {
    CEntityIdentity* identity;
    uint8_t _pad[0x70 - sizeof(void*)];
};

CBaseEntity* lookup(const IGameEntitySystem* sys, uint16_t index) {
    if (!sys || index >= kMaxEntities) return nullptr;
    const auto* base = reinterpret_cast<const uint8_t*>(sys);
    const uintptr_t chunk_base = *reinterpret_cast<const uintptr_t*>(base + 0x10);
    if (!chunk_base) return nullptr;

    const size_t chunk_idx = index / kEntityChunkSize;
    const size_t slot      = index % kEntityChunkSize;

    const auto chunks = reinterpret_cast<const uintptr_t*>(chunk_base);
    const uintptr_t chunk = chunks[chunk_idx];
    if (!chunk) return nullptr;

    const auto* slots = reinterpret_cast<const ChunkEntry*>(chunk + 0x40);
    const auto* id = slots[slot].identity;
    if (!id) return nullptr;
    return id->entity;
}

}

CBaseEntity* IGameEntitySystem::get(uint16_t index) const {
    return lookup(this, index);
}

CBaseEntity* IGameEntitySystem::get(CHandle h) const {
    if (!h.valid()) return nullptr;
    CBaseEntity* e = lookup(this, h.index());
    if (!e) return nullptr;
    return e;
}

int IGameEntitySystem::highest_index() const {
    const auto* base = reinterpret_cast<const uint8_t*>(this);
    return *reinterpret_cast<const int*>(base + 0x1510);
}

CBaseEntity* entity_from_handle(CHandle h) {
    auto* sys = ifaces().entities;
    return sys ? sys->get(h) : nullptr;
}

CBaseEntity* entity_from_index(uint16_t idx) {
    auto* sys = ifaces().entities;
    return sys ? sys->get(idx) : nullptr;
}

CCSPlayerController* local_controller() {
    const uintptr_t slot = ifaces().local_player_controller_ptr;
    if (!slot) return nullptr;
    return *reinterpret_cast<CCSPlayerController**>(slot);
}

CCSPlayerPawn* local_pawn() {
    auto* ctrl = local_controller();
    if (!ctrl) return nullptr;
    auto h = ctrl->pawn_handle();
    if (!h.valid()) return nullptr;
    return reinterpret_cast<CCSPlayerPawn*>(entity_from_handle(h));
}

}
