#include "client_hooks.hpp"
#include "mem/vmt.hpp"
#include "sdk/interfaces.hpp"
#include "core/log.hpp"
#include "features/aim.hpp"
#include "features/misc.hpp"
#include "features/trigger.hpp"
#include "features/visuals.hpp"
#include "hooks/usercmd_commit.hpp"
#include <atomic>
#include <cstdio>

namespace cs2tools::hooks {

namespace {

constexpr size_t kCreateMoveIdx       = 22;
constexpr size_t kFrameStageNotifyIdx = 37;

using CreateMoveFn       = bool (__fastcall*)(void* self, int slot, bool active);
using FrameStageNotifyFn = void (__fastcall*)(void* self, int stage);

CreateMoveFn       g_orig_cm  = nullptr;
FrameStageNotifyFn g_orig_fsn = nullptr;
mem::VmtHook       g_hook;

std::atomic<uint64_t> g_cm_tick{0};
std::atomic<uint64_t> g_fsn_tick{0};

bool __fastcall hk_create_move(void* self, int slot, bool active) {
    const bool ret = g_orig_cm(self, slot, active);
    features::aim::on_create_move();
    features::misc::on_create_move();
    features::trigger::on_create_move();
    hooks::usercmd_commit::on_create_move();
    g_cm_tick.fetch_add(1, std::memory_order_acq_rel);
    return ret;
}

void __fastcall hk_frame_stage_notify(void* self, int stage) {
    g_orig_fsn(self, stage);
    features::aim::on_frame_stage(stage);
    features::misc::on_frame_stage(stage);
    features::visuals::on_frame_stage(stage);
    g_fsn_tick.fetch_add(1, std::memory_order_acq_rel);
}

}

bool install_client_hooks() {
    void* client = sdk::ifaces().source2_client;
    if (!client) return false;
    if (!g_hook.init(client, 128)) return false;
    g_orig_cm  = reinterpret_cast<CreateMoveFn>(g_hook.original(kCreateMoveIdx));
    g_orig_fsn = reinterpret_cast<FrameStageNotifyFn>(g_hook.original(kFrameStageNotifyIdx));
    if (!g_orig_cm || !g_orig_fsn) return false;
    if (!g_hook.hook(kCreateMoveIdx,       reinterpret_cast<void*>(&hk_create_move)))        return false;
    if (!g_hook.hook(kFrameStageNotifyIdx, reinterpret_cast<void*>(&hk_frame_stage_notify))) return false;
    return true;
}

void uninstall_client_hooks() {
    g_hook.restore_all();
    g_orig_cm  = nullptr;
    g_orig_fsn = nullptr;
}

}
