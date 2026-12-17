#include "usercmd.hpp"
#include "mem/pattern.hpp"
#include "core/log.hpp"

#include <windows.h>
#include <cstdio>
#include <cstdint>

namespace cs2tools::sdk::usercmd {

namespace {

constexpr int32_t kInputHistoryOffsetInInput = 0x100;
constexpr size_t  kInputEntryStride          = 0x80;
constexpr size_t  kInputHistoryCount         = 32;
constexpr int32_t kEntryViewAnglesOffset     = 0x18;
constexpr int32_t kEntryButtonStateOffset    = 0x40;
constexpr int32_t kEntryTickOffset           = 0x8;

uintptr_t g_input_singleton = 0;

uintptr_t resolve_lea(uintptr_t sig, size_t disp_off, size_t end_off) {
    if (!sig) return 0;
    const int32_t rel = *reinterpret_cast<int32_t*>(sig + disp_off);
    return sig + end_off + rel;
}

uintptr_t find_singleton() {
    using cs2tools::mem::scan_module;

    uintptr_t s = scan_module(L"client.dll",
        "48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 4C 8B 05 ?? ?? ?? ?? 48 8B D3");
    if (s) {
        const uintptr_t p = resolve_lea(s, 3, 7);
        if (p) return p;
    }

    s = scan_module(L"client.dll",
        "48 8B 1D ?? ?? ?? ?? 48 85 DB 74 ?? 48 8B 03 FF 90");
    if (s) {
        const uintptr_t p_addr = resolve_lea(s, 3, 7);
        if (p_addr) return *reinterpret_cast<uintptr_t*>(p_addr);
    }

    s = scan_module(L"client.dll",
        "48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8D 54");
    if (s) {
        const uintptr_t p = resolve_lea(s, 3, 7);
        if (p) return p;
    }

    return 0;
}

uint8_t* history_base() {
    if (!g_input_singleton) return nullptr;
    return *reinterpret_cast<uint8_t**>(g_input_singleton + kInputHistoryOffsetInInput);
}

int32_t latest_entry_index() {
    uint8_t* base = history_base();
    if (!base) return -1;

    int32_t best_idx = -1;
    int32_t best_tick = -1;
    for (size_t i = 0; i < kInputHistoryCount; ++i) {
        const auto* entry = base + i * kInputEntryStride;
        const int32_t tick = *reinterpret_cast<const int32_t*>(entry + kEntryTickOffset);
        if (tick > best_tick) {
            best_tick = tick;
            best_idx  = static_cast<int32_t>(i);
        }
    }
    return best_idx;
}

uint8_t* latest_entry() {
    const int32_t idx = latest_entry_index();
    if (idx < 0) return nullptr;
    return history_base() + idx * kInputEntryStride;
}

}

bool init() {
    g_input_singleton = find_singleton();

    char line[160];
    std::snprintf(line, sizeof(line), "CCSGOInput singleton=%p",
                  reinterpret_cast<void*>(g_input_singleton));
    core::log::ring().push(line);
    return g_input_singleton != 0;
}

bool ready() {
    return g_input_singleton != 0 && history_base() != nullptr;
}

CInButtonState* buttons() {
    uint8_t* e = latest_entry();
    if (!e) return nullptr;
    return reinterpret_cast<CInButtonState*>(e + kEntryButtonStateOffset);
}

QAngle* view_angles() {
    uint8_t* e = latest_entry();
    if (!e) return nullptr;
    return reinterpret_cast<QAngle*>(e + kEntryViewAnglesOffset);
}

}
