#include "esp.hpp"
#include "ui/config.hpp"
#include "sdk/entity.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/interfaces.hpp"
#include "sdk/view.hpp"
#include "sdk/offsets.hpp"
#include "imgui.h"
#include <cmath>
#include <cstdio>

namespace cs2tools::features::esp {

namespace {

constexpr size_t kBoneStride = 0x20;
constexpr int    kMaxBones   = 128;
constexpr float  kStandHeadZ = 72.0f;

struct DrawCtx {
    ImDrawList* dl;
    float       w;
    float       h;
    ui::Config& cfg;
    sdk::CCSPlayerPawn* local_pawn;
    uint8_t     local_team;
};

ImU32 team_color(uint8_t team, bool enemy_only) {
    if (team == 2) return IM_COL32(255, 180, 60, 255);
    if (team == 3) return IM_COL32(100, 180, 255, 255);
    if (enemy_only) return IM_COL32(220, 220, 220, 255);
    return IM_COL32(200, 200, 200, 255);
}

bool bone_pos(sdk::CGameSceneNode* node, int bone, sdk::Vec3& out) {
    if (!node) return false;
    auto* arr = node->bone_array();
    if (!arr || bone < 0 || bone >= kMaxBones) return false;
    const auto* base = reinterpret_cast<const uint8_t*>(arr) + static_cast<size_t>(bone) * kBoneStride;
    out = *reinterpret_cast<const sdk::Vec3*>(base);
    return !(std::isnan(out.x) || std::isnan(out.y) || std::isnan(out.z));
}

void draw_box(ImDrawList* dl, float x0, float y0, float x1, float y1, ImU32 col) {
    dl->AddRect(ImVec2(x0 - 1, y0 - 1), ImVec2(x1 + 1, y1 + 1), IM_COL32(0, 0, 0, 220), 0.0f, 0, 1.0f);
    dl->AddRect(ImVec2(x0,     y0),     ImVec2(x1,     y1),     col,                     0.0f, 0, 1.0f);
}

void draw_outlined_text(ImDrawList* dl, float x, float y, ImU32 col, const char* text) {
    dl->AddText(ImVec2(x + 1, y + 1), IM_COL32(0, 0, 0, 220), text);
    dl->AddText(ImVec2(x - 1, y + 1), IM_COL32(0, 0, 0, 220), text);
    dl->AddText(ImVec2(x + 1, y - 1), IM_COL32(0, 0, 0, 220), text);
    dl->AddText(ImVec2(x - 1, y - 1), IM_COL32(0, 0, 0, 220), text);
    dl->AddText(ImVec2(x,     y),     col, text);
}

void draw_player(const DrawCtx& ctx, sdk::CCSPlayerController* ctrl, sdk::CCSPlayerPawn* pawn) {
    const uint8_t team = pawn->team();
    if (!ctx.cfg.esp.team && team == ctx.local_team) return;
    if (!pawn->alive()) return;

    auto* node = pawn->scene_node();
    if (!node) return;
    if (node->dormant()) return;

    const sdk::Vec3 origin = node->abs_origin();
    const sdk::Vec3 head   = { origin.x, origin.y, origin.z + kStandHeadZ };

    if (ctx.cfg.esp.max_distance > 0.0f) {
        const sdk::Vec3 lo = ctx.local_pawn ? ctx.local_pawn->scene_node()->abs_origin()
                                             : sdk::Vec3{0, 0, 0};
        const float dx = origin.x - lo.x;
        const float dy = origin.y - lo.y;
        const float dz = origin.z - lo.z;
        const float d  = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d > ctx.cfg.esp.max_distance) return;
    }

    float feet_x, feet_y, head_x, head_y;
    if (!sdk::world_to_screen(origin, feet_x, feet_y)) return;
    if (!sdk::world_to_screen(head,   head_x, head_y)) return;

    const float h    = feet_y - head_y;
    if (h <= 1.0f) return;
    const float half = h * 0.25f;
    const float x0   = feet_x - half;
    const float x1   = feet_x + half;
    const float y0   = head_y;
    const float y1   = feet_y;
    const ImU32 col  = team_color(team, true);

    if (ctx.cfg.esp.box) draw_box(ctx.dl, x0, y0, x1, y1, col);

    if (ctx.cfg.esp.hp) {
        const int hp   = pawn->health();
        const int clamped = hp < 0 ? 0 : (hp > 100 ? 100 : hp);
        const float bar_h  = h * (clamped / 100.0f);
        const float bx = x0 - 6.0f;
        ctx.dl->AddRectFilled(ImVec2(bx - 1, y0 - 1), ImVec2(bx + 4, y1 + 1), IM_COL32(0, 0, 0, 220));
        const ImU32 hc = (clamped > 50) ? IM_COL32(60,  220, 60, 255)
                          : (clamped > 25) ? IM_COL32(220, 200, 60, 255)
                                            : IM_COL32(220, 60, 60, 255);
        ctx.dl->AddRectFilled(ImVec2(bx, y1 - bar_h), ImVec2(bx + 3, y1), hc);
    }

    if (ctx.cfg.esp.name && ctrl) {
        const char* nm = ctrl->name();
        if (nm && *nm) {
            const ImVec2 sz = ImGui::CalcTextSize(nm);
            draw_outlined_text(ctx.dl, feet_x - sz.x * 0.5f, y0 - sz.y - 2.0f, col, nm);
        }
    }

    if (ctx.cfg.esp.hp) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d", pawn->health());
        const ImVec2 sz = ImGui::CalcTextSize(buf);
        draw_outlined_text(ctx.dl, x1 + 4.0f, y0, col, buf);
    }

    if (ctx.cfg.esp.weapon) {
    }

    if (ctx.cfg.esp.skeleton) {
        static const int kChain[][2] = {
            {6, 5}, {5, 4}, {4, 2}, {2, 0},
            {4, 8}, {8, 9}, {9, 10},
            {4, 13}, {13, 14}, {14, 15},
            {0, 22}, {22, 23}, {23, 24},
            {0, 25}, {25, 26}, {26, 27},
        };
        for (const auto& link : kChain) {
            sdk::Vec3 a{}, b{};
            if (!bone_pos(node, link[0], a)) continue;
            if (!bone_pos(node, link[1], b)) continue;
            float ax, ay, bx, by;
            if (!sdk::world_to_screen(a, ax, ay)) continue;
            if (!sdk::world_to_screen(b, bx, by)) continue;
            ctx.dl->AddLine(ImVec2(ax, ay), ImVec2(bx, by), col, 1.0f);
        }
    }

    if (ctx.cfg.esp.snaplines) {
        ctx.dl->AddLine(ImVec2(ctx.w * 0.5f, 0.0f), ImVec2(feet_x, feet_y), col, 1.0f);
    }
}

void draw_fov_circle(ImDrawList* dl, float w, float h, float fov_deg) {
    if (fov_deg <= 0.0f) return;
    const float r = (fov_deg / 90.0f) * (w * 0.25f);
    dl->AddCircle(ImVec2(w * 0.5f, h * 0.5f), r, IM_COL32(255, 255, 255, 180), 0, 1.0f);
}

}

void render() {
    auto& c = ui::cfg();

    sdk::refresh_view_matrix();

    float w, h;
    sdk::screen_size(w, h);
    if (w <= 0.0f || h <= 0.0f) {
        ImGuiIO& io = ImGui::GetIO();
        w = io.DisplaySize.x;
        h = io.DisplaySize.y;
        sdk::set_screen_size(w, h);
    }

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    if (c.aim.enable && c.aim.draw_fov) {
        draw_fov_circle(dl, w, h, c.aim.fov);
    }

    if (!c.esp.enable) return;

    auto* local_pawn = sdk::local_pawn();
    uint8_t local_team = local_pawn ? local_pawn->team() : 0;

    auto* sys = sdk::ifaces().entities;
    if (!sys) return;

    DrawCtx ctx{ dl, w, h, c, local_pawn, local_team };

    for (uint16_t i = 1; i <= 64; ++i) {
        auto* ctrl = reinterpret_cast<sdk::CCSPlayerController*>(sys->get(i));
        if (!ctrl) continue;
        const auto handle = ctrl->pawn_handle();
        if (!handle.valid()) continue;
        auto* pawn = reinterpret_cast<sdk::CCSPlayerPawn*>(sdk::entity_from_handle(handle));
        if (!pawn) continue;
        if (pawn == local_pawn) continue;
        draw_player(ctx, ctrl, pawn);
    }
}

}
