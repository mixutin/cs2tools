#pragma once
#include <windows.h>

namespace cs2tools::hooks {

bool install_dx11();
void uninstall_dx11();

HWND game_hwnd();
void* live_swapchain();

}
