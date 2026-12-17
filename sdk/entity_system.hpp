#pragma once
#include "entity.hpp"
#include <cstdint>

namespace cs2tools::sdk {

constexpr size_t kMaxEntities = 0x4000;
constexpr size_t kEntityChunkCount = 64;
constexpr size_t kEntityChunkSize  = 512;

struct CEntityIdentity {
    CBaseEntity* entity;
    uint32_t     name_string_index;
    uint32_t     flags;
    uint32_t     world_group_id;
    uint32_t     data_object_types;
    const char*  name;
    const char*  designer_name;
    uint8_t      _pad0[0x8];
    CHandle      handle;
    uint32_t     _unused;
    uintptr_t    prev;
    uintptr_t    next;
};

class IGameEntitySystem {
public:
    CBaseEntity* get(uint16_t index) const;
    CBaseEntity* get(CHandle handle) const;
    int highest_index() const;
};

CBaseEntity* entity_from_handle(CHandle h);
CBaseEntity* entity_from_index(uint16_t index);

CCSPlayerController* local_controller();
CCSPlayerPawn*       local_pawn();

}
