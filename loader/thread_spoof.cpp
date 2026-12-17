#include "thread_spoof.hpp"
#include <cstring>

namespace cs2tools::loader {

namespace {

constexpr uint8_t kShell[] = {
    0x53,                                           // push rbx
    0x48, 0x89, 0xCB,                               // mov rbx, rcx
    0x48, 0x83, 0xEC, 0x28,                         // sub rsp, 0x28
    0x48, 0x8B, 0x0B,                               // mov rcx, [rbx+0]
    0xBA, 0x01, 0x00, 0x00, 0x00,                   // mov edx, 1
    0x45, 0x33, 0xC0,                               // xor r8d, r8d
    0xFF, 0x53, 0x08,                               // call [rbx+8]
    0x33, 0xC0,                                     // xor eax, eax
    0x48, 0x83, 0xC4, 0x28,                         // add rsp, 0x28
    0x5B,                                           // pop rbx
    0xC3                                            // ret
};

#pragma pack(push, 1)
struct ShellArgs {
    uintptr_t image_base;
    uintptr_t entry;
};
#pragma pack(pop)

}

bool launch_entry(HANDLE process, uintptr_t remote_base, uintptr_t remote_entry) {
    void* shell_mem = VirtualAllocEx(process, nullptr, sizeof(kShell) + sizeof(ShellArgs),
                                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!shell_mem) return false;

    SIZE_T wrote = 0;
    if (!WriteProcessMemory(process, shell_mem, kShell, sizeof(kShell), &wrote)) return false;

    ShellArgs args{ remote_base, remote_entry };
    void* args_ptr = reinterpret_cast<uint8_t*>(shell_mem) + sizeof(kShell);
    if (!WriteProcessMemory(process, args_ptr, &args, sizeof(args), &wrote)) return false;

    DWORD old = 0;
    if (!VirtualProtectEx(process, shell_mem, sizeof(kShell), PAGE_EXECUTE_READ, &old)) return false;

    HANDLE th = CreateRemoteThread(process, nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(shell_mem),
        args_ptr, 0, nullptr);
    if (!th) return false;

    WaitForSingleObject(th, 10000);
    CloseHandle(th);

    VirtualFreeEx(process, shell_mem, 0, MEM_RELEASE);
    return true;
}

}
