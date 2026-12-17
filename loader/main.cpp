#include "process.hpp"
#include "manual_map.hpp"
#include "thread_spoof.hpp"
#include <cstdio>
#include <string>

using namespace cs2tools::loader;

static constexpr wchar_t kTargetImage[] = L"cs2.exe";
static constexpr wchar_t kDefaultPayload[] = L"cs2tools.dll";

static std::wstring choose_payload(int argc, wchar_t** argv) {
    if (argc >= 2) return argv[1];
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring path(exe);
    const size_t slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos) path.resize(slash + 1);
    path += kDefaultPayload;
    return path;
}

int wmain(int argc, wchar_t** argv) {
    const std::wstring payload = choose_payload(argc, argv);
    std::wprintf(L"[cs2tools] payload: %s\n", payload.c_str());

    auto bytes = read_file(payload);
    if (bytes.empty()) {
        std::wprintf(L"[cs2tools] payload not readable\n");
        return 1;
    }

    Target t = open_target(kTargetImage);
    if (!t.pid) { std::wprintf(L"[cs2tools] cs2.exe not running\n"); return 2; }
    if (!t.handle) { std::wprintf(L"[cs2tools] open_process failed: %lu\n", GetLastError()); return 3; }
    std::wprintf(L"[cs2tools] pid=%lu handle=%p\n", t.pid, t.handle);

    MapResult m = manual_map(t.handle, bytes);
    if (!m.ok) {
        std::wprintf(L"[cs2tools] map failed: %hs (le=%lu)\n", m.err ? m.err : "?", GetLastError());
        CloseHandle(t.handle);
        return 4;
    }
    std::wprintf(L"[cs2tools] mapped base=%p entry=%p\n",
                 reinterpret_cast<void*>(m.remote_base),
                 reinterpret_cast<void*>(m.remote_entry));

    if (!launch_entry(t.handle, m.remote_base, m.remote_entry)) {
        std::wprintf(L"[cs2tools] entry launch failed: %lu\n", GetLastError());
        CloseHandle(t.handle);
        return 5;
    }

    std::wprintf(L"[cs2tools] injected\n");
    CloseHandle(t.handle);
    return 0;
}
