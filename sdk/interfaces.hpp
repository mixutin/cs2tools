#pragma once
#include <cstdint>

namespace cs2tools::sdk {

class ISchemaSystem;
class IGameEntitySystem;
class IEngineClient;
class IInputSystem;
class IMaterialSystem2;
class ICvar;

struct Interfaces {
    ISchemaSystem*        schema      = nullptr;
    IGameEntitySystem*    entities    = nullptr;
    IEngineClient*        engine      = nullptr;
    IInputSystem*         input       = nullptr;
    IMaterialSystem2*     mats        = nullptr;
    ICvar*                cvar        = nullptr;
    void*                 source2_client = nullptr;
    uintptr_t             local_player_controller_ptr = 0;
    uintptr_t             local_player_pawn_handle_ptr = 0;
    uintptr_t             view_render = 0;
    uintptr_t             entity_system_singleton = 0;
};

Interfaces& ifaces();
bool init_interfaces();

void* create_interface(const wchar_t* module, const char* name);

}
