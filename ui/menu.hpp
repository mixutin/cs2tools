#pragma once
#include <windows.h>

struct IDXGISwapChain;

namespace cs2tools::ui {

bool init(IDXGISwapChain* swapchain);
void shutdown();
void on_resize();
void render();
LRESULT wndproc_pre(HWND h, UINT msg, WPARAM w, LPARAM l, bool* consumed);

}
