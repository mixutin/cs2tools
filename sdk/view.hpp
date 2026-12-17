#pragma once
#include "entity.hpp"
#include <array>
#include <cstdint>

namespace cs2tools::sdk {

using ViewMatrix = std::array<float, 16>;

bool init_view();

const ViewMatrix& view_matrix();
void refresh_view_matrix();

void set_screen_size(float w, float h);
void screen_size(float& w, float& h);

bool world_to_screen(const Vec3& world, float& sx, float& sy);

}
