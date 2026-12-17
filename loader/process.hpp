#pragma once
#include <windows.h>
#include <cstdint>
#include <string_view>
#include <vector>

namespace cs2tools::loader {

struct Target {
    DWORD pid = 0;
    HANDLE handle = nullptr;
};

DWORD find_pid(std::wstring_view image_name);
Target open_target(std::wstring_view image_name);
std::vector<uint8_t> read_file(std::wstring_view path);
HMODULE remote_module(HANDLE process, std::wstring_view name);
uintptr_t remote_proc(HANDLE process, HMODULE remote_mod,
                      std::wstring_view local_name, const char* export_name);

}
