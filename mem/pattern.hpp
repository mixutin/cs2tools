#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace cs2tools::mem {

uintptr_t scan(std::span<const uint8_t> region, std::string_view ida_pattern);
uintptr_t scan_module(const wchar_t* module_name, std::string_view ida_pattern);

}
