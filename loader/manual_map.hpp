#pragma once
#include <windows.h>
#include <cstdint>
#include <span>

namespace cs2tools::loader {

struct MapResult {
    uintptr_t remote_base = 0;
    uintptr_t remote_entry = 0;
    bool ok = false;
    const char* err = nullptr;
};

MapResult manual_map(HANDLE process, std::span<const uint8_t> image);

}
