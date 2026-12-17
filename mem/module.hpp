#pragma once
#include <windows.h>
#include <cstdint>
#include <span>
#include <string_view>

namespace cs2tools::mem {

struct ModuleInfo {
    HMODULE base = nullptr;
    size_t size = 0;
    std::span<const uint8_t> view() const {
        return { reinterpret_cast<const uint8_t*>(base), size };
    }
};

HMODULE get_module(std::wstring_view name);
ModuleInfo module_info(std::wstring_view name);
uintptr_t module_export(HMODULE mod, const char* name);

}
