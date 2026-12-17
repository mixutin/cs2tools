#include "process.hpp"
#include <tlhelp32.h>
#include <psapi.h>
#include <fstream>
#include <cwchar>

namespace cs2tools::loader {

DWORD find_pid(std::wstring_view image_name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, image_name.data()) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

Target open_target(std::wstring_view image_name) {
    Target t{};
    t.pid = find_pid(image_name);
    if (!t.pid) return t;
    t.handle = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION |
        PROCESS_VM_READ | PROCESS_VM_WRITE |
        PROCESS_QUERY_INFORMATION | PROCESS_SUSPEND_RESUME,
        FALSE, t.pid);
    return t;
}

std::vector<uint8_t> read_file(std::wstring_view path) {
    std::ifstream f(std::wstring(path), std::ios::binary | std::ios::ate);
    if (!f) return {};
    const auto size = static_cast<size_t>(f.tellg());
    f.seekg(0);
    std::vector<uint8_t> buf(size);
    f.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(size));
    return buf;
}

HMODULE remote_module(HANDLE process, std::wstring_view name) {
    HMODULE mods[1024];
    DWORD needed = 0;
    if (!EnumProcessModulesEx(process, mods, sizeof(mods), &needed, LIST_MODULES_ALL)) return nullptr;
    const size_t count = needed / sizeof(HMODULE);
    for (size_t i = 0; i < count; ++i) {
        wchar_t base[MAX_PATH]{};
        if (GetModuleBaseNameW(process, mods[i], base, MAX_PATH)) {
            if (_wcsicmp(base, name.data()) == 0) return mods[i];
        }
    }
    return nullptr;
}

uintptr_t remote_proc(HANDLE process, HMODULE remote_mod,
                      std::wstring_view local_name, const char* export_name) {
    HMODULE local = GetModuleHandleW(local_name.data());
    bool free_local = false;
    if (!local) { local = LoadLibraryW(local_name.data()); free_local = (local != nullptr); }
    if (!local) return 0;
    FARPROC p = GetProcAddress(local, export_name);
    uintptr_t result = 0;
    if (p) {
        const uintptr_t off = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(local);
        result = reinterpret_cast<uintptr_t>(remote_mod) + off;
    }
    if (free_local) FreeLibrary(local);
    return result;
}

}
