#include "menu.hpp"
#include "config.hpp"
#include "core/log.hpp"
#include "features/esp.hpp"
#include "sdk/view.hpp"

#include <d3d11.h>
#include <dxgi.h>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace cs2tools::ui {

namespace {

IDXGISwapChain*         g_sc     = nullptr;
ID3D11Device*           g_dev    = nullptr;
ID3D11DeviceContext*    g_ctx    = nullptr;
ID3D11RenderTargetView* g_rtv    = nullptr;
HWND                    g_hwnd   = nullptr;
bool                    g_ready  = false;

bool create_rtv() {
    if (!g_sc || !g_dev) return false;
    ID3D11Texture2D* back = nullptr;
    if (FAILED(g_sc->GetBuffer(0, IID_PPV_ARGS(&back))) || !back) return false;
    const HRESULT hr = g_dev->CreateRenderTargetView(back, nullptr, &g_rtv);
    back->Release();
    return SUCCEEDED(hr);
}

void release_rtv() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
}

void draw_menu() {
    auto& c = cfg();
    if (!c.menu_open.load(std::memory_order_acquire)) return;

    ImGui::SetNextWindowSize(ImVec2(560, 460), ImGuiCond_FirstUseEver);
    ImGui::Begin("cs2tools.lol");

    if (ImGui::BeginTabBar("##tabs")) {
        if (ImGui::BeginTabItem("Aim")) {
            ImGui::Checkbox("Enable",           &c.aim.enable);
            ImGui::Checkbox("Visible only",     &c.aim.visible_only);
            ImGui::Checkbox("Draw FOV circle",  &c.aim.draw_fov);
            ImGui::InputInt("Key (VK code)",    &c.aim.key_bind);
            ImGui::SliderFloat("FOV",           &c.aim.fov,    0.0f, 180.0f, "%.1f");
            ImGui::SliderFloat("Smooth",        &c.aim.smooth, 1.0f, 30.0f,  "%.1f");
            const char* bones[] = { "Head", "Neck", "Chest", "Pelvis" };
            ImGui::Combo("Target bone",         &c.aim.bone, bones, IM_ARRAYSIZE(bones));
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("ESP")) {
            ImGui::Checkbox("Enable",     &c.esp.enable);
            ImGui::Checkbox("Box",        &c.esp.box);
            ImGui::Checkbox("Name",       &c.esp.name);
            ImGui::Checkbox("HP bar",     &c.esp.hp);
            ImGui::Checkbox("Weapon",     &c.esp.weapon);
            ImGui::Checkbox("Skeleton",   &c.esp.skeleton);
            ImGui::Checkbox("Team",       &c.esp.team);
            ImGui::Checkbox("Snaplines",  &c.esp.snaplines);
            ImGui::SliderFloat("Max distance (0 = off)", &c.esp.max_distance, 0.0f, 5000.0f, "%.0f");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Trigger")) {
            ImGui::Checkbox("Enable",              &c.trigger.trigger);
            ImGui::InputInt("Key (VK code)",       &c.trigger.trigger_key);
            ImGui::SliderInt("Delay (ms)",         &c.trigger.trigger_delay_ms, 0, 500);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Visuals")) {
            ImGui::Checkbox("Chams", &c.visuals.chams);
            ImGui::Checkbox("Glow",  &c.visuals.glow);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Misc")) {
            ImGui::Checkbox("Bhop",           &c.misc.bhop);
            ImGui::Checkbox("Autostrafe",     &c.misc.autostrafe);
            ImGui::Checkbox("Auto accept",    &c.misc.autoaccept);
            ImGui::Separator();
            ImGui::Checkbox("RCS",            &c.misc.rcs);
            ImGui::SliderFloat("RCS X",       &c.misc.rcs_scale_x, 0.0f, 2.0f, "%.2f");
            ImGui::SliderFloat("RCS Y",       &c.misc.rcs_scale_y, 0.0f, 2.0f, "%.2f");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::TextDisabled("Insert: toggle menu   END: unload");
    ImGui::End();
}

}

bool init(IDXGISwapChain* swapchain) {
    if (g_ready) return true;
    if (!swapchain) return false;
    g_sc = swapchain;

    if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(&g_dev))) || !g_dev) return false;
    g_dev->GetImmediateContext(&g_ctx);
    if (!g_ctx) { g_dev->Release(); g_dev = nullptr; return false; }

    DXGI_SWAP_CHAIN_DESC d{};
    swapchain->GetDesc(&d);
    g_hwnd = d.OutputWindow;

    if (!create_rtv()) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    if (!ImGui_ImplWin32_Init(g_hwnd)) return false;
    if (!ImGui_ImplDX11_Init(g_dev, g_ctx)) {
        ImGui_ImplWin32_Shutdown();
        return false;
    }

    g_ready = true;
    core::log::ring().push("imgui init ok");
    return true;
}

void shutdown() {
    if (!g_ready) return;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    release_rtv();
    if (g_ctx) { g_ctx->Release(); g_ctx = nullptr; }
    if (g_dev) { g_dev->Release(); g_dev = nullptr; }
    g_ready = false;
}

void on_resize() {
    release_rtv();
}

void render() {
    if (!g_ready) return;
    if (!g_rtv && !create_rtv()) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    const ImGuiIO& io = ImGui::GetIO();
    sdk::set_screen_size(io.DisplaySize.x, io.DisplaySize.y);

    features::esp::render();
    draw_menu();

    ImGui::Render();
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

LRESULT wndproc_pre(HWND h, UINT msg, WPARAM w, LPARAM l, bool* consumed) {
    *consumed = false;
    if (!g_ready) return 0;

    const LRESULT r = ImGui_ImplWin32_WndProcHandler(h, msg, w, l);
    if (r) { *consumed = true; return r; }

    if (!cfg().menu_open.load(std::memory_order_acquire)) return 0;

    switch (msg) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_MOUSEWHEEL:  case WM_MOUSEHWHEEL:
        case WM_KEYDOWN:     case WM_KEYUP:
        case WM_SYSKEYDOWN:  case WM_SYSKEYUP:
        case WM_CHAR:        case WM_SETCURSOR:
            *consumed = true;
            return 0;
        default: break;
    }
    return 0;
}

}
