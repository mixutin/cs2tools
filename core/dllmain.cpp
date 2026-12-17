#include <windows.h>
#include "entry.hpp"

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        HANDLE th = CreateThread(nullptr, 0,
            reinterpret_cast<LPTHREAD_START_ROUTINE>(cs2tools::core::entry),
            inst, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
