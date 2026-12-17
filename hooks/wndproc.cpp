#include "wndproc.hpp"
#include "dx11.hpp"
#include "core/log.hpp"
#include "ui/config.hpp"
#include "ui/menu.hpp"

namespace cs2tools::hooks {

namespace {

HWND     g_hwnd      = nullptr;
WNDPROC  g_orig_proc = nullptr;

LRESULT CALLBACK hk_wndproc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_KEYDOWN && w == VK_INSERT) {
        auto& m = ui::cfg().menu_open;
        const bool now = !m.load(std::memory_order_acquire);
        m.store(now, std::memory_order_release);
        core::log::ring().push(now ? "menu open" : "menu close");
        return 0;
    }

    bool consumed = false;
    const LRESULT r = ui::wndproc_pre(h, msg, w, l, &consumed);
    if (consumed) return r ? r : 0;

    return CallWindowProcW(g_orig_proc, h, msg, w, l);
}

}

bool install_wndproc() {
    for (int i = 0; i < 300 && !game_hwnd(); ++i) Sleep(50);
    g_hwnd = game_hwnd();
    if (!g_hwnd) return false;
    g_orig_proc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hk_wndproc)));
    return g_orig_proc != nullptr;
}

void uninstall_wndproc() {
    if (g_hwnd && g_orig_proc) {
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_orig_proc));
        g_orig_proc = nullptr;
    }
    g_hwnd = nullptr;
}

LRESULT call_original_wndproc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (!g_orig_proc) return DefWindowProcW(h, msg, w, l);
    return CallWindowProcW(g_orig_proc, h, msg, w, l);
}

}
