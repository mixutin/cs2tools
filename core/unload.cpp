#include "unload.hpp"
#include "entry.hpp"
#include <windows.h>
#include <thread>
#include <chrono>

namespace cs2tools::core {

static DWORD WINAPI reaper(LPVOID base) {
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(500ms);
    VirtualFree(base, 0, MEM_RELEASE);
    ExitThread(0);
}

void unload_now() {
    HINSTANCE self = self_module();
    if (!self) return;
    HANDLE th = CreateThread(nullptr, 0, reaper, self, 0, nullptr);
    if (th) CloseHandle(th);
}

}
