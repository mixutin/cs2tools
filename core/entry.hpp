#pragma once
#include <windows.h>

namespace cs2tools::core {

DWORD WINAPI entry(LPVOID module_base);
HINSTANCE self_module();

}
