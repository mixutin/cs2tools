#include "log.hpp"
#include <cstring>
#include <algorithm>

namespace cs2tools::core::log {

void Ring::push(std::string_view s) {
    const uint32_t slot = head_.fetch_add(1, std::memory_order_acq_rel) % kLines;
    const size_t n = std::min(s.size(), kLineLen - 1);
    std::memcpy(buf_[slot], s.data(), n);
    buf_[slot][n] = '\0';
}

size_t Ring::snapshot(char out[kLines][kLineLen]) const {
    const uint32_t h = head_.load(std::memory_order_acquire);
    const uint32_t count = h < kLines ? h : kLines;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t idx = (h - count + i) % kLines;
        std::memcpy(out[i], buf_[idx], kLineLen);
    }
    return count;
}

Ring& ring() {
    static Ring r;
    return r;
}

}
