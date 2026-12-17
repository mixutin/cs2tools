#include "module.hpp"

namespace cs2tools::mem {

HMODULE get_module(std::wstring_view name) {
    return GetModuleHandleW(name.data());
}

ModuleInfo module_info(std::wstring_view name) {
    ModuleInfo info{};
    info.base = GetModuleHandleW(name.data());
    if (!info.base) return info;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(info.base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(
        reinterpret_cast<const uint8_t*>(info.base) + dos->e_lfanew);
    info.size = nt->OptionalHeader.SizeOfImage;
    return info;
}

uintptr_t module_export(HMODULE mod, const char* name) {
    return reinterpret_cast<uintptr_t>(GetProcAddress(mod, name));
}

}
