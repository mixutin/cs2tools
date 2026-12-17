#include "entry.hpp"
#include "log.hpp"
#include "unload.hpp"
#include "mem/module.hpp"
#include "sdk/interfaces.hpp"
#include "sdk/schema.hpp"
#include "sdk/offsets.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/view.hpp"
#include "sdk/usercmd.hpp"
#include "hooks/hook_manager.hpp"
#include <atomic>
#include <chrono>
#include <thread>

namespace cs2tools::core {

static std::atomic<HINSTANCE> g_self{ nullptr };
static std::atomic<bool> g_running{ false };

HINSTANCE self_module() { return g_self.load(std::memory_order_acquire); }

static bool wait_for_modules() {
    using namespace std::chrono_literals;
    for (int i = 0; i < 600; ++i) {
        if (mem::get_module(L"client.dll") &&
            mem::get_module(L"engine2.dll") &&
            mem::get_module(L"schemasystem.dll") &&
            mem::get_module(L"tier0.dll")) {
            return true;
        }
        std::this_thread::sleep_for(100ms);
    }
    return false;
}

static void stage_scan_tick() {
    auto* pawn = sdk::local_pawn();
    if (!pawn) return;
    char line[160];
    const auto& o = pawn->scene_node()->abs_origin();
    std::snprintf(line, sizeof(line),
        "local hp=%d team=%u pos=%.1f,%.1f,%.1f",
        pawn->health(), (unsigned)pawn->team(), o.x, o.y, o.z);
    log::ring().push(line);
}

DWORD WINAPI entry(LPVOID module_base) {
    g_self.store(reinterpret_cast<HINSTANCE>(module_base), std::memory_order_release);
    g_running.store(true, std::memory_order_release);

    log::ring().push("cs2tools core up");

    if (!wait_for_modules()) {
        log::ring().push("modules missing, bailing");
        unload_now();
        return 0;
    }
    log::ring().push("modules present");

    if (!sdk::init_interfaces()) {
        log::ring().push("interfaces failed");
        unload_now();
        return 0;
    }

    if (!sdk::Schema::get().init()) {
        log::ring().push("schema init failed");
        unload_now();
        return 0;
    }

    if (!sdk::resolve_offsets()) {
        log::ring().push("offset resolution incomplete, continuing");
    }

    if (!sdk::init_view()) {
        log::ring().push("view matrix not resolved, ESP disabled");
    }

    if (!sdk::usercmd::init()) {
        log::ring().push("CCSGOInput singleton not resolved, button write disabled");
    }

    if (!hooks::init_all()) {
        log::ring().push("hook install failed");
        unload_now();
        return 0;
    }

    log::ring().push("phase 3 online");

    auto last_debug = std::chrono::steady_clock::now();
    while (g_running.load(std::memory_order_acquire)) {
        if (GetAsyncKeyState(VK_END) & 0x8000) {
            log::ring().push("END pressed, unloading");
            g_running.store(false, std::memory_order_release);
            break;
        }
        const auto now = std::chrono::steady_clock::now();
        if (now - last_debug > std::chrono::seconds(2)) {
            stage_scan_tick();
            last_debug = now;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    hooks::shutdown_all();
    log::ring().push("hooks torn down");

    unload_now();
    return 0;
}

}
