#pragma once
#include <atomic>
#include <cstdint>

namespace cs2tools::features::misc {

struct State {
    std::atomic<bool>  want_jump{false};
    std::atomic<float> strafe_side{0.0f};
    std::atomic<float> strafe_forward{0.0f};
    std::atomic<float> last_yaw{0.0f};
};

State& state();

void on_create_move();
void on_frame_stage(int stage);

}
