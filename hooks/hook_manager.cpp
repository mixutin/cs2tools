#include "hook_manager.hpp"
#include "dx11.hpp"
#include "wndproc.hpp"
#include "client_hooks.hpp"
#include "core/log.hpp"

namespace cs2tools::hooks {

static bool g_dx11 = false;
static bool g_wndproc = false;
static bool g_client = false;

bool init_all() {
    using core::log::ring;
    g_dx11 = install_dx11();
    if (!g_dx11) { ring().push("dx11 hook failed"); return false; }
    ring().push("dx11 hooked");

    g_wndproc = install_wndproc();
    if (!g_wndproc) { ring().push("wndproc hook failed"); return false; }
    ring().push("wndproc hooked");

    g_client = install_client_hooks();
    if (!g_client) { ring().push("client vmt failed"); return false; }
    ring().push("client vmt hooked");
    return true;
}

void shutdown_all() {
    if (g_client)  { uninstall_client_hooks(); g_client = false; }
    if (g_wndproc) { uninstall_wndproc();      g_wndproc = false; }
    if (g_dx11)    { uninstall_dx11();         g_dx11 = false; }
}

}
