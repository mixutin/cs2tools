#include "interfaces.hpp"
#include "mem/module.hpp"
#include "mem/pattern.hpp"
#include "core/log.hpp"
#include <windows.h>
#include <cstring>

namespace cs2tools::sdk {

namespace {

struct InterfaceReg {
    void* (*create)();
    const char* name;
    InterfaceReg* next;
};

using CreateInterfaceFn = void*(*)(const char* name, int* ret);

void* lookup_from_module(HMODULE mod, const char* name) {
    auto fn = reinterpret_cast<CreateInterfaceFn>(GetProcAddress(mod, "CreateInterface"));
    if (!fn) return nullptr;
    int ret = 0;
    return fn(name, &ret);
}

void* best_match(HMODULE mod, const char* prefix) {
    if (!mod) return nullptr;
    auto* reg_export = reinterpret_cast<uint8_t*>(GetProcAddress(mod, "CreateInterface"));
    if (!reg_export) return nullptr;

    const int32_t disp = *reinterpret_cast<int32_t*>(reg_export + 3);
    auto** list_head = reinterpret_cast<InterfaceReg**>(reg_export + 7 + disp);
    if (!list_head || !*list_head) return lookup_from_module(mod, prefix);

    const size_t plen = std::strlen(prefix);
    for (InterfaceReg* r = *list_head; r; r = r->next) {
        if (!r->name) continue;
        if (std::strncmp(r->name, prefix, plen) == 0) {
            return r->create ? r->create() : nullptr;
        }
    }
    return lookup_from_module(mod, prefix);
}

Interfaces g_ifaces;

}

Interfaces& ifaces() { return g_ifaces; }

void* create_interface(const wchar_t* module, const char* name) {
    HMODULE m = GetModuleHandleW(module);
    if (!m) return nullptr;
    return lookup_from_module(m, name);
}

bool init_interfaces() {
    HMODULE schema_mod   = GetModuleHandleW(L"schemasystem.dll");
    HMODULE client_mod   = GetModuleHandleW(L"client.dll");
    HMODULE engine_mod   = GetModuleHandleW(L"engine2.dll");
    HMODULE input_mod    = GetModuleHandleW(L"inputsystem.dll");
    HMODULE mats_mod     = GetModuleHandleW(L"materialsystem2.dll");
    HMODULE tier0_mod    = GetModuleHandleW(L"tier0.dll");

    g_ifaces.schema         = reinterpret_cast<ISchemaSystem*>(best_match(schema_mod,  "SchemaSystem_"));
    g_ifaces.engine         = reinterpret_cast<IEngineClient*>(best_match(engine_mod,  "Source2EngineToClient"));
    g_ifaces.input          = reinterpret_cast<IInputSystem*>(best_match(input_mod,    "InputSystemVersion"));
    g_ifaces.mats           = reinterpret_cast<IMaterialSystem2*>(best_match(mats_mod,  "MaterialUtils_"));
    g_ifaces.cvar           = reinterpret_cast<ICvar*>(best_match(tier0_mod, "VEngineCvar"));
    g_ifaces.source2_client = best_match(client_mod, "Source2Client00");

    using cs2tools::mem::scan_module;
    uintptr_t ents = scan_module(L"client.dll",
        "48 89 35 ?? ?? ?? ?? 48 89 46 50");
    if (!ents) {
        ents = scan_module(L"client.dll",
            "48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9 74 ?? 48 8B 01");
    }
    if (ents) {
        const int32_t disp = *reinterpret_cast<int32_t*>(ents + 3);
        g_ifaces.entity_system_singleton = ents + 7 + disp;
        g_ifaces.entities = *reinterpret_cast<IGameEntitySystem**>(g_ifaces.entity_system_singleton);
    }

    uintptr_t local_ctrl = scan_module(L"client.dll",
        "48 8B 05 ?? ?? ?? ?? 48 85 C0 74 ?? 48 8B 80 ?? ?? ?? ?? C3");
    if (local_ctrl) {
        const int32_t disp = *reinterpret_cast<int32_t*>(local_ctrl + 3);
        g_ifaces.local_player_controller_ptr = local_ctrl + 7 + disp;
    }

    uintptr_t local_pawn = scan_module(L"client.dll",
        "48 8B 15 ?? ?? ?? ?? 48 85 D2 74 ?? 48 8B 82");
    if (local_pawn) {
        const int32_t disp = *reinterpret_cast<int32_t*>(local_pawn + 3);
        g_ifaces.local_player_pawn_handle_ptr = local_pawn + 7 + disp;
    }

    using core::log::ring;
    char buf[160];
    std::snprintf(buf, sizeof(buf),
        "iface schema=%p engine=%p ents=%p ctrl=%p",
        (void*)g_ifaces.schema, (void*)g_ifaces.engine,
        (void*)g_ifaces.entities, (void*)g_ifaces.local_player_controller_ptr);
    ring().push(buf);

    return g_ifaces.schema && g_ifaces.engine;
}

}
