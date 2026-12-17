#pragma once
#include <windows.h>

namespace cs2tools::hooks {

bool install_wndproc();
void uninstall_wndproc();

LRESULT call_original_wndproc(HWND h, UINT msg, WPARAM w, LPARAM l);

}
