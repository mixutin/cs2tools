#include "usercmd_commit.hpp"
#include "sdk/usercmd.hpp"
#include "features/misc.hpp"
#include "features/trigger.hpp"

namespace cs2tools::hooks::usercmd_commit {

void on_create_move() {
    if (!sdk::usercmd::ready()) return;

    auto* b = sdk::usercmd::buttons();
    if (!b) return;

    auto& misc_s    = features::misc::state();
    auto& trigger_s = features::trigger::state();

    if (misc_s.want_jump.load(std::memory_order_acquire)) {
        b->value         |= sdk::button::kJump;
        b->value_changed |= sdk::button::kJump;
    }

    if (trigger_s.want_fire.load(std::memory_order_acquire)) {
        b->value         |= sdk::button::kAttack;
        b->value_changed |= sdk::button::kAttack;
    }

    const float side = misc_s.strafe_side.load(std::memory_order_acquire);
    if (side < -0.5f) {
        b->value         |= sdk::button::kMoveLeft;
        b->value_changed |= sdk::button::kMoveLeft;
    } else if (side > 0.5f) {
        b->value         |= sdk::button::kMoveRight;
        b->value_changed |= sdk::button::kMoveRight;
    }
}

}
