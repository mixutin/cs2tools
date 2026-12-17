#include "view.hpp"
#include "mem/pattern.hpp"
#include "core/log.hpp"
#include <cstring>
#include <cstdio>

namespace cs2tools::sdk {

namespace {

ViewMatrix g_matrix{};
float      g_w = 0.0f;
float      g_h = 0.0f;
uintptr_t  g_view_matrix_ptr = 0;

uintptr_t resolve_from_lea(uintptr_t sig_addr, size_t lea_offset, size_t lea_total) {
    if (!sig_addr) return 0;
    const int32_t disp = *reinterpret_cast<int32_t*>(sig_addr + lea_offset);
    return sig_addr + lea_total + disp;
}

}

bool init_view() {
    using cs2tools::mem::scan_module;

    uintptr_t sig = scan_module(L"client.dll",
        "48 8D 0D ?? ?? ?? ?? 48 C1 E0 06 48 03 C1 F3 0F 10 48 ??");
    if (sig) {
        g_view_matrix_ptr = resolve_from_lea(sig, 3, 7);
    }
    if (!g_view_matrix_ptr) {
        sig = scan_module(L"client.dll",
            "48 8D 15 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 0F 28 05");
        if (sig) g_view_matrix_ptr = resolve_from_lea(sig, 3, 7);
    }
    if (!g_view_matrix_ptr) {
        sig = scan_module(L"client.dll",
            "4C 8D 25 ?? ?? ?? ?? 48 8B ?? ?? 48 8D 54 24 ??");
        if (sig) g_view_matrix_ptr = resolve_from_lea(sig, 3, 7);
    }

    char line[128];
    std::snprintf(line, sizeof(line), "view matrix ptr=%p",
                  reinterpret_cast<void*>(g_view_matrix_ptr));
    core::log::ring().push(line);
    return g_view_matrix_ptr != 0;
}

void refresh_view_matrix() {
    if (!g_view_matrix_ptr) return;
    std::memcpy(g_matrix.data(),
                reinterpret_cast<const void*>(g_view_matrix_ptr),
                sizeof(ViewMatrix));
}

const ViewMatrix& view_matrix() { return g_matrix; }

void set_screen_size(float w, float h) { g_w = w; g_h = h; }
void screen_size(float& w, float& h)   { w = g_w; h = g_h; }

bool world_to_screen(const Vec3& p, float& sx, float& sy) {
    if (!g_view_matrix_ptr || g_w <= 0.0f || g_h <= 0.0f) return false;
    const auto& m = g_matrix;

    const float w = m[12] * p.x + m[13] * p.y + m[14] * p.z + m[15];
    if (w < 0.001f) return false;

    const float x = m[0] * p.x + m[1] * p.y + m[2]  * p.z + m[3];
    const float y = m[4] * p.x + m[5] * p.y + m[6]  * p.z + m[7];

    const float inv = 1.0f / w;
    sx = (g_w * 0.5f) + (x * inv) * (g_w * 0.5f);
    sy = (g_h * 0.5f) - (y * inv) * (g_h * 0.5f);
    return true;
}

}
