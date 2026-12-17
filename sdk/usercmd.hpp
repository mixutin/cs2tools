#pragma once
#include "entity.hpp"
#include <cstdint>

namespace cs2tools::sdk {

namespace button {
    constexpr uint64_t kAttack    = 1ull << 0;
    constexpr uint64_t kJump      = 1ull << 1;
    constexpr uint64_t kDuck      = 1ull << 2;
    constexpr uint64_t kForward   = 1ull << 3;
    constexpr uint64_t kBack      = 1ull << 4;
    constexpr uint64_t kUse       = 1ull << 5;
    constexpr uint64_t kTurnLeft  = 1ull << 6;
    constexpr uint64_t kTurnRight = 1ull << 7;
    constexpr uint64_t kMoveLeft  = 1ull << 8;
    constexpr uint64_t kMoveRight = 1ull << 9;
    constexpr uint64_t kAttack2   = 1ull << 10;
}

struct CInButtonState {
    uint64_t value;
    uint64_t value_changed;
    uint64_t value_scroll;
};

namespace usercmd {

bool init();
bool ready();

CInButtonState* buttons();
QAngle*         view_angles();

}

}
