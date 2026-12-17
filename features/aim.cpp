#include "aim.hpp"
#include "ui/config.hpp"
#include "sdk/entity.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/offsets.hpp"
#include "sdk/interfaces.hpp"
#include "sdk/usercmd.hpp"
#include "core/log.hpp"

#include <windows.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>

namespace cs2tools::features::aim {

namespace {

constexpr float  kPi          = 3.14159265358979323846f;
constexpr float  kRad2Deg     = 180.0f / kPi;
constexpr int    kBacktrackLen = 16;
constexpr size_t kBoneStride   = 0x20;

constexpr int kBoneHead   = 6;
constexpr int kBoneNeck   = 5;
constexpr int kBoneChest  = 4;
constexpr int kBonePelvis = 0;

struct BtRecord {
    double    sim_time = 0.0;
    sdk::Vec3 bone_pos {};
    bool      valid    = false;
};

struct BtRing {
    std::array<BtRecord, kBacktrackLen> slots{};
    int head = 0;
    void push(const BtRecord& r) {
        slots[head] = r;
        head = (head + 1) % kBacktrackLen;
    }
    const BtRecord& latest() const {
        return slots[(head - 1 + kBacktrackLen) % kBacktrackLen];
    }
};

std::array<BtRing, 64> g_bt{};
double g_sim_clock = 0.0;

int bone_for_config(int cfg) {
    switch (cfg) {
        case 0: return kBoneHead;
        case 1: return kBoneNeck;
        case 2: return kBoneChest;
        case 3: return kBonePelvis;
        default: return kBoneHead;
    }
}

bool read_bone(sdk::CGameSceneNode* node, int bone, sdk::Vec3& out) {
    if (!node) return false;
    auto* arr = node->bone_array();
    if (!arr || bone < 0 || bone >= 128) return false;
    const auto* base = reinterpret_cast<const uint8_t*>(arr) + static_cast<size_t>(bone) * kBoneStride;
    out = *reinterpret_cast<const sdk::Vec3*>(base);
    return !(std::isnan(out.x) || std::isnan(out.y) || std::isnan(out.z));
}

void normalize(sdk::QAngle& a) {
    if (!std::isfinite(a.pitch) || !std::isfinite(a.yaw)) { a.pitch = a.yaw = a.roll = 0.0f; return; }
    while (a.yaw > 180.0f)  a.yaw -= 360.0f;
    while (a.yaw < -180.0f) a.yaw += 360.0f;
    if (a.pitch >  89.0f) a.pitch =  89.0f;
    if (a.pitch < -89.0f) a.pitch = -89.0f;
    a.roll = 0.0f;
}

sdk::QAngle calc_angle(const sdk::Vec3& src, const sdk::Vec3& dst) {
    const float dx = dst.x - src.x;
    const float dy = dst.y - src.y;
    const float dz = dst.z - src.z;
    const float flat = std::sqrt(dx * dx + dy * dy);

    sdk::QAngle a{};
    a.pitch = -std::atan2(dz, flat) * kRad2Deg;
    a.yaw   =  std::atan2(dy, dx)   * kRad2Deg;
    a.roll  =  0.0f;
    normalize(a);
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

bool is_key_held(int vk) {
    if (vk == 0) return true;
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

void write_view_angles(sdk::CCSPlayerPawn* pawn, const sdk::QAngle& ang) {
    const int32_t off = sdk::offs().pawn.view_angles;
    if (off > 0 && pawn) {
        auto* dst = reinterpret_cast<sdk::QAngle*>(reinterpret_cast<uint8_t*>(pawn) + off);
        *dst = ang;
    }
    if (auto* uv = sdk::usercmd::view_angles()) {
        *uv = ang;
    }
}

struct Target {
    sdk::CCSPlayerPawn* pawn;
    sdk::Vec3           bone_pos;
    float               ang_dist;
    uint16_t            index;
};

std::optional<Target> pick_target(sdk::CCSPlayerPawn* local,
                                  const sdk::Vec3& eye,
                                  const sdk::QAngle& view,
                                  int bone,
                                  float fov,
                                  uint8_t local_team,
                                  bool use_backtrack) {
    auto* sys = sdk::ifaces().entities;
    if (!sys) return std::nullopt;

    std::optional<Target> best;
    float best_dist = fov;

    for (uint16_t i = 1; i <= 64; ++i) {
        auto* ctrl = reinterpret_cast<sdk::CCSPlayerController*>(sys->get(i));
        if (!ctrl) continue;
        const auto h = ctrl->pawn_handle();
        if (!h.valid()) continue;
        auto* pawn = reinterpret_cast<sdk::CCSPlayerPawn*>(sdk::entity_from_handle(h));
        if (!pawn || pawn == local) continue;
        if (!pawn->alive()) continue;
        if (pawn->team() == local_team) continue;
        auto* node = pawn->scene_node();
        if (!node || node->dormant()) continue;

        sdk::Vec3 target_pos{};
        if (use_backtrack) {
            const auto& rec = g_bt[i].latest();
            if (rec.valid) target_pos = rec.bone_pos;
            else if (!read_bone(node, bone, target_pos)) continue;
        } else if (!read_bone(node, bone, target_pos)) {
            continue;
        }

        const sdk::QAngle target_ang = calc_angle(eye, target_pos);
        const float d = ang_distance(view, target_ang);
        if (d < best_dist) {
            best_dist = d;
            best = Target{ pawn, target_pos, d, i };
        }
    }
    return best;
}

}

void on_create_move() {
    auto& c = ui::cfg();
    if (!c.aim.enable) return;
    if (!is_key_held(c.aim.key_bind)) return;

    auto* local = sdk::local_pawn();
    if (!local || !local->alive()) return;

    const int32_t va_off = sdk::offs().pawn.view_angles;
    if (va_off <= 0) return;

    const sdk::Vec3   eye   = local->eye_pos();
    const sdk::QAngle view  = local->view_angles();
    const uint8_t     team  = local->team();
    const int         bone  = bone_for_config(c.aim.bone);
    const float       fov   = c.aim.fov;

    auto hit = pick_target(local, eye, view, bone, fov, team, /*use_backtrack=*/true);
    if (!hit) return;

    sdk::QAngle desired = calc_angle(eye, hit->bone_pos);

    if (c.misc.rcs) {
        const sdk::QAngle punch = local->aim_punch();
        desired.pitch -= punch.pitch * c.misc.rcs_scale_y * 2.0f;
        desired.yaw   -= punch.yaw   * c.misc.rcs_scale_x * 2.0f;
        normalize(desired);
    }

    const float smooth = c.aim.smooth < 1.0f ? 1.0f : c.aim.smooth;
    sdk::QAngle out{};
    out.pitch = view.pitch + ang_norm(desired.pitch - view.pitch) / smooth;
    out.yaw   = view.yaw   + ang_norm(desired.yaw   - view.yaw)   / smooth;
    out.roll  = 0.0f;
    normalize(out);

    write_view_angles(local, out);
}

void on_frame_stage(int stage) {
    constexpr int kFrameRenderStart = 5;
    if (stage != kFrameRenderStart) return;

    g_sim_clock += 1.0 / 64.0;

    auto* sys = sdk::ifaces().entities;
    if (!sys) return;

    for (uint16_t i = 1; i <= 64; ++i) {
        auto* ctrl = reinterpret_cast<sdk::CCSPlayerController*>(sys->get(i));
        if (!ctrl) continue;
        const auto h = ctrl->pawn_handle();
        if (!h.valid()) continue;
        auto* pawn = reinterpret_cast<sdk::CCSPlayerPawn*>(sdk::entity_from_handle(h));
        if (!pawn || !pawn->alive()) continue;
        auto* node = pawn->scene_node();
        if (!node || node->dormant()) continue;

        BtRecord r{};
        if (!read_bone(node, kBoneHead, r.bone_pos)) continue;
        r.sim_time = g_sim_clock;
        r.valid    = true;
        g_bt[i].push(r);
    }
}

}
