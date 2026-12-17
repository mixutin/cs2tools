#pragma once
#include <windows.h>
#include <cstdint>

namespace cs2tools::loader {

bool launch_entry(HANDLE process, uintptr_t remote_base, uintptr_t remote_entry);

}
