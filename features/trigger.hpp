#pragma once
#include <atomic>

namespace cs2tools::features::trigger {

struct State {
    std::atomic<bool> want_fire{false};
};

State& state();

void on_create_move();

}
