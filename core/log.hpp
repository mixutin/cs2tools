#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <string_view>

namespace cs2tools::core::log {

class Ring {
public:
    static constexpr size_t kLines = 256;
    static constexpr size_t kLineLen = 160;

    void push(std::string_view s);
    size_t snapshot(char out[kLines][kLineLen]) const;

private:
    mutable std::atomic<uint32_t> head_{0};
    char buf_[kLines][kLineLen]{};
};

Ring& ring();

}
