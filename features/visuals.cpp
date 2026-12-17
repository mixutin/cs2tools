#include "visuals.hpp"
#include "ui/config.hpp"
#include "sdk/entity.hpp"
#include "sdk/entity_system.hpp"
#include "sdk/offsets.hpp"
#include "sdk/interfaces.hpp"
#include "core/log.hpp"

#include <cstdint>

namespace cs2tools::features::visuals {

namespace {

constexpr int32_t kGlowType        = 0x28;
constexpr int32_t kGlowTeam        = 0x2C;
constexpr int32_t kGlowColorOvr    = 0x38;
constexpr int32_t kGlowRangeMin    = 0x34;
constexpr int32_t kGlowFlashing    = 0x3C;
constexpr int32_t kGlowIsGlowing   = 0x49;

uint32_t team_color_rgba(uint8_t team) {
    if (team == 2) return 0xFF3CB4FF;
    if (team == 3) return 0xFFFFB464;
    return 0xFFFFFFFF;
}

void apply_glow(sdk::CCSPlayerPawn* pawn) {
    const int32_t off = sdk::offs().pawn.glow_property;
    if (off <= 0) return;
    auto* glow = reinterpret_cast<uint8_t*>(pawn) + off;

    *reinterpret_cast<int32_t*>(glow + kGlowType)       = 3;
    *reinterpret_cast<int32_t*>(glow + kGlowTeam)       = 0;
    *reinterpret_cast<uint32_t*>(glow + kGlowColorOvr)  = team_color_rgba(pawn->team());
    *reinterpret_cast<int32_t*>(glow + kGlowRangeMin)   = 0;
    *reinterpret_cast<bool*>(glow + kGlowFlashing)      = false;
    *reinterpret_cast<bool*>(glow + kGlowIsGlowing)     = true;
}

void clear_glow(sdk::CCSPlayerPawn* pawn) {
    const int32_t off = sdk::offs().pawn.glow_property;
    if (off <= 0) return;
    auto* glow = reinterpret_cast<uint8_t*>(pawn) + off;
    *reinterpret_cast<int32_t*>(glow + kGlowType)   = 0;
    *reinterpret_cast<bool*>(glow + kGlowIsGlowing) = false;
}

}

void on_frame_stage(int stage) {
    constexpr int kFrameRenderStart = 5;
    if (stage != kFrameRenderStart) return;

    auto& c = ui::cfg();
    auto* sys = sdk::ifaces().entities;
    if (!sys) return;

    auto* local = sdk::local_pawn();
    const uint8_t local_team = local ? local->team() : 0;

    for (uint16_t i = 1; i <= 64; ++i) {
        auto* ctrl = reinterpret_cast<sdk::CCSPlayerController*>(sys->get(i));
        if (!ctrl) continue;
        const auto h = ctrl->pawn_handle();
        if (!h.valid()) continue;
        auto* pawn = reinterpret_cast<sdk::CCSPlayerPawn*>(sdk::entity_from_handle(h));
        if (!pawn || pawn == local) continue;
        if (!pawn->alive()) continue;
        if (pawn->team() == local_team) continue;

        if (c.visuals.glow) apply_glow(pawn);
        else                clear_glow(pawn);
    }
}

}
