#include "pattern.hpp"
#include "module.hpp"
#include <vector>
#include <cctype>

namespace cs2tools::mem {

namespace {

struct Byte {
    uint8_t value;
    bool wildcard;
};

std::vector<Byte> parse_pattern(std::string_view s) {
    std::vector<Byte> out;
    out.reserve(s.size() / 3 + 1);
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i >= s.size()) break;
        if (s[i] == '?') {
            out.push_back({0, true});
            ++i;
            if (i < s.size() && s[i] == '?') ++i;
        } else {
            auto hex = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int h = hex(s[i]);
            const int l = (i + 1 < s.size()) ? hex(s[i + 1]) : -1;
            if (h < 0 || l < 0) { ++i; continue; }
            out.push_back({ static_cast<uint8_t>((h << 4) | l), false });
            i += 2;
        }
    }
    return out;
}

}

uintptr_t scan(std::span<const uint8_t> region, std::string_view ida_pattern) {
    const auto pat = parse_pattern(ida_pattern);
    if (pat.empty() || region.size() < pat.size()) return 0;
    const size_t end = region.size() - pat.size();
    for (size_t i = 0; i <= end; ++i) {
        bool ok = true;
        for (size_t j = 0; j < pat.size(); ++j) {
            if (!pat[j].wildcard && region[i + j] != pat[j].value) { ok = false; break; }
        }
        if (ok) return reinterpret_cast<uintptr_t>(region.data() + i);
    }
    return 0;
}

uintptr_t scan_module(const wchar_t* module_name, std::string_view ida_pattern) {
    auto info = module_info(module_name);
    if (!info.base) return 0;
    return scan(info.view(), ida_pattern);
}

}
