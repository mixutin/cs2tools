#include "trigger.hpp"
#include "ui/config.hpp"
#include "sdk/entity.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/offsets.hpp"
#include "sdk/interfaces.hpp"

#include <windows.h>
#include <cmath>
#include <cstdint>

namespace cs2tools::features::trigger {

namespace {

constexpr float kPi      = 3.14159265358979323846f;
constexpr float kRad2Deg = 180.0f / kPi;
constexpr float kFovDeg  = 1.0f;

State g_state{};
uint64_t g_last_fire_ms = 0;

uint64_t now_ms() {
    static LARGE_INTEGER freq = []{ LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<uint64_t>((t.QuadPart * 1000) / freq.QuadPart);
}

bool key_held(int vk) {
    if (vk == 0) return true;
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

bool bone_pos(sdk::CGameSceneNode* node, int bone, sdk::Vec3& out) {
    if (!node) return false;
    auto* arr = node->bone_array();
    if (!arr || bone < 0 || bone >= 128) return false;
    const auto* base = reinterpret_cast<const uint8_t*>(arr) + static_cast<size_t>(bone) * 0x20;
    out = *reinterpret_cast<const sdk::Vec3*>(base);
    return !(std::isnan(out.x) || std::isnan(out.y) || std::isnan(out.z));
}

sdk::QAngle angle_to(const sdk::Vec3& src, const sdk::Vec3& dst) {
    const float dx = dst.x - src.x;
    const float dy = dst.y - src.y;
    const float dz = dst.z - src.z;
    const float flat = std::sqrt(dx * dx + dy * dy);
    sdk::QAngle a{};
    a.pitch = -std::atan2(dz, flat) * kRad2Deg;
    a.yaw   =  std::atan2(dy, dx)   * kRad2Deg;
    a.roll  =  0.0f;
    return a;
}

float ang_norm(float v) {
    while (v >  180.0f) v -= 360.0f;
    while (v < -180.0f) v += 360.0f;
    return v;
}

float ang_distance(const sdk::QAngle& a, const sdk::QAngle& b) {
    const float dp = ang_norm(a.pitch - b.pitch);
    const float dy = ang_norm(a.yaw   - b.yaw);
    return std::sqrt(dp * dp + dy * dy);
}

}

State& state() { return g_state; }

void on_create_move() {
    auto& c = ui::cfg();
    if (!c.trigger.trigger) {
        g_state.want_fire.store(false, std::memory_order_release);
        return;
    }
    if (!key_held(c.trigger.trigger_key)) {
        g_state.want_fire.store(false, std::memory_order_release);
        return;
    }

    const uint64_t t = now_ms();
    if (t < g_last_fire_ms + static_cast<uint64_t>(c.trigger.trigger_delay_ms)) {
        return;
    }

    auto* local = sdk::local_pawn();
    if (!local || !local->alive()) {
        g_state.want_fire.store(false, std::memory_order_release);
        return;
    }
    auto* sys = sdk::ifaces().entities;
    if (!sys) return;

    const sdk::Vec3   eye  = local->eye_pos();
    const sdk::QAngle view = local->view_angles();
    const uint8_t team     = local->team();

    for (uint16_t i = 1; i <= 64; ++i) {
        auto* ctrl = reinterpret_cast<sdk::CCSPlayerController*>(sys->get(i));
        if (!ctrl) continue;
        const auto h = ctrl->pawn_handle();
        if (!h.valid()) continue;
        auto* pawn = reinterpret_cast<sdk::CCSPlayerPawn*>(sdk::entity_from_handle(h));
        if (!pawn || pawn == local) continue;
        if (!pawn->alive()) continue;
        if (pawn->team() == team) continue;
        auto* node = pawn->scene_node();
        if (!node || node->dormant()) continue;

        sdk::Vec3 bone{};
        if (!bone_pos(node, 6, bone)) continue;
        const sdk::QAngle target = angle_to(eye, bone);
        if (ang_distance(view, target) < kFovDeg) {
            g_state.want_fire.store(true, std::memory_order_release);
            g_last_fire_ms = t;
            return;
        }
    }

    g_state.want_fire.store(false, std::memory_order_release);
}

}
