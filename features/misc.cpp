#include "misc.hpp"
#include "ui/config.hpp"
#include "sdk/entity.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/interfaces.hpp"
#include "core/log.hpp"

#include <windows.h>
#include <cmath>

namespace cs2tools::features::misc {

namespace {

State g_state{};

constexpr float kPi      = 3.14159265358979323846f;
constexpr float kRad2Deg = 180.0f / kPi;

float norm_yaw(float v) {
    while (v >  180.0f) v -= 360.0f;
    while (v < -180.0f) v += 360.0f;
    return v;
}

bool space_held() {
    return (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
}

HWND find_cs2_window() {
    static HWND cached = nullptr;
    if (cached && IsWindow(cached)) return cached;
    cached = FindWindowW(L"SDL_app", L"Counter-Strike 2");
    if (!cached) cached = FindWindowW(nullptr, L"Counter-Strike 2");
    return cached;
}

void click_at_screen(int x, int y) {
    HWND h = find_cs2_window();
    if (!h) return;
    LPARAM lp = static_cast<LPARAM>((y << 16) | (x & 0xFFFF));
    PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    PostMessageW(h, WM_LBUTTONUP,   0,          lp);
}

bool g_accept_fired = false;
uint64_t g_accept_cooldown = 0;

uint64_t now_ms() {
    static LARGE_INTEGER freq = []{ LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<uint64_t>((t.QuadPart * 1000) / freq.QuadPart);
}

}

State& state() { return g_state; }

void on_create_move() {
    auto& c = ui::cfg();
    auto* local = sdk::local_pawn();

    if (c.misc.bhop && local && space_held() && local->on_ground()) {
        g_state.want_jump.store(true, std::memory_order_release);
    } else {
        g_state.want_jump.store(false, std::memory_order_release);
    }

    if (c.misc.autostrafe && local) {
        const float yaw = local->view_angles().yaw;
        const float prev = g_state.last_yaw.load(std::memory_order_acquire);
        const float dyaw = norm_yaw(yaw - prev);
        g_state.last_yaw.store(yaw, std::memory_order_release);

        float side = 0.0f;
        if (!local->on_ground()) {
            if      (dyaw >  0.05f) side = -1.0f;
            else if (dyaw < -0.05f) side =  1.0f;
        }
        g_state.strafe_side.store(side, std::memory_order_release);
        g_state.strafe_forward.store(0.0f, std::memory_order_release);
    } else {
        g_state.strafe_side.store(0.0f, std::memory_order_release);
        g_state.strafe_forward.store(0.0f, std::memory_order_release);
    }
}

void on_frame_stage(int stage) {
    constexpr int kFrameRenderStart = 5;
    if (stage != kFrameRenderStart) return;

    auto& c = ui::cfg();
    if (!c.misc.autoaccept) {
        g_accept_fired = false;
        return;
    }

    const uint64_t t = now_ms();
    if (t < g_accept_cooldown) return;

    HWND h = find_cs2_window();
    if (!h || !IsWindow(h)) return;

    RECT r{};
    GetClientRect(h, &r);
    const int w = r.right  - r.left;
    const int ht = r.bottom - r.top;
    if (w <= 0 || ht <= 0) return;

    const int cx = w / 2;
    const int cy = static_cast<int>(ht * 0.55f);

    if (!g_accept_fired) {
        click_at_screen(cx, cy);
        g_accept_fired   = true;
        g_accept_cooldown = t + 2500;
    }
}

}
