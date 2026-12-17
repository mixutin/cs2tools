#include "dx11.hpp"
#include "mem/vmt.hpp"
#include "core/log.hpp"
#include "ui/menu.hpp"
#include <atomic>
#include <d3d11.h>
#include <dxgi.h>
#include <cstdio>

namespace cs2tools::hooks {

namespace {

constexpr size_t kPresentIdx       = 8;
constexpr size_t kResizeBuffersIdx = 13;

using PresentFn       = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using ResizeBuffersFn = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

void**        g_dxgi_vtable   = nullptr;
void*         g_live          = nullptr;
HWND          g_hwnd          = nullptr;
PresentFn     g_orig_present  = nullptr;
ResizeBuffersFn g_orig_resize = nullptr;
mem::VmtHook  g_sc_hook;
std::atomic<bool> g_ui_inited{ false };

HRESULT STDMETHODCALLTYPE hk_present(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!g_ui_inited.load(std::memory_order_acquire)) {
        DXGI_SWAP_CHAIN_DESC d{};
        if (SUCCEEDED(sc->GetDesc(&d))) g_hwnd = d.OutputWindow;
        if (ui::init(sc)) {
            g_ui_inited.store(true, std::memory_order_release);
            core::log::ring().push("ui ready on first Present");
        }
    }
    ui::render();
    return g_orig_present(sc, sync, flags);
}

HRESULT STDMETHODCALLTYPE hk_resize(IDXGISwapChain* sc, UINT c, UINT w, UINT h,
                                    DXGI_FORMAT fmt, UINT flags) {
    ui::on_resize();
    return g_orig_resize(sc, c, w, h, fmt, flags);
}

bool capture_vtable() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"cs2t_dummy_wc";
    RegisterClassExW(&wc);
    HWND w = CreateWindowExW(0, wc.lpszClassName, L"d", 0, 0, 0, 2, 2,
                             nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount = 1;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = w;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
    IDXGISwapChain* sc = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        &fl, 1, D3D11_SDK_VERSION, &scd, &sc, &dev, nullptr, &ctx);
    if (SUCCEEDED(hr)) {
        g_dxgi_vtable = *reinterpret_cast<void***>(sc);
        if (sc) sc->Release();
        if (dev) dev->Release();
        if (ctx) ctx->Release();
    }
    DestroyWindow(w);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return g_dxgi_vtable != nullptr;
}

bool region_usable(const MEMORY_BASIC_INFORMATION& mbi) {
    if (mbi.State != MEM_COMMIT) return false;
    if (mbi.RegionSize > 0x08000000) return false;
    const DWORD pr = mbi.Protect & 0xFF;
    return pr == PAGE_READONLY || pr == PAGE_READWRITE || pr == PAGE_WRITECOPY;
}

bool looks_like_swapchain(uintptr_t candidate_obj) {
    __try {
        auto* sc = reinterpret_cast<IDXGISwapChain*>(candidate_obj);
        DXGI_SWAP_CHAIN_DESC d{};
        HRESULT hr = sc->GetDesc(&d);
        if (FAILED(hr)) return false;
        if (!d.OutputWindow) return false;
        if (!IsWindow(d.OutputWindow)) return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void* scan_for_live() {
    if (!g_dxgi_vtable) return nullptr;
    const uintptr_t needle = reinterpret_cast<uintptr_t>(g_dxgi_vtable);
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    uint8_t* addr = reinterpret_cast<uint8_t*>(si.lpMinimumApplicationAddress);
    uint8_t* end  = reinterpret_cast<uint8_t*>(si.lpMaximumApplicationAddress);

    MEMORY_BASIC_INFORMATION mbi{};
    while (addr < end && VirtualQuery(addr, &mbi, sizeof(mbi)) == sizeof(mbi)) {
        uint8_t* next = reinterpret_cast<uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
        if (region_usable(mbi)) {
            auto* p = reinterpret_cast<uintptr_t*>(mbi.BaseAddress);
            const size_t count = mbi.RegionSize / sizeof(uintptr_t);
            for (size_t i = 0; i < count; ++i) {
                if (p[i] == needle) {
                    const uintptr_t obj = reinterpret_cast<uintptr_t>(&p[i]);
                    if (looks_like_swapchain(obj)) return reinterpret_cast<void*>(obj);
                }
            }
        }
        addr = next;
    }
    return nullptr;
}

}

bool install_dx11() {
    if (!capture_vtable()) return false;

    for (int i = 0; i < 200 && !g_live; ++i) {
        g_live = scan_for_live();
        if (!g_live) Sleep(100);
    }
    if (!g_live) return false;

    char buf[96];
    std::snprintf(buf, sizeof(buf), "swapchain=%p vtable=%p", g_live, (void*)g_dxgi_vtable);
    core::log::ring().push(buf);

    if (!g_sc_hook.init(g_live, 32)) return false;
    g_orig_present = reinterpret_cast<PresentFn>(g_sc_hook.original(kPresentIdx));
    g_orig_resize  = reinterpret_cast<ResizeBuffersFn>(g_sc_hook.original(kResizeBuffersIdx));
    if (!g_orig_present || !g_orig_resize) return false;
    if (!g_sc_hook.hook(kPresentIdx,       reinterpret_cast<void*>(&hk_present))) return false;
    if (!g_sc_hook.hook(kResizeBuffersIdx, reinterpret_cast<void*>(&hk_resize)))  return false;
    return true;
}

void uninstall_dx11() {
    g_sc_hook.restore_all();
    if (g_ui_inited.exchange(false, std::memory_order_acq_rel)) {
        ui::shutdown();
    }
    g_orig_present = nullptr;
    g_orig_resize  = nullptr;
    g_live = nullptr;
}

HWND  game_hwnd()       { return g_hwnd; }
void* live_swapchain()  { return g_live; }

}
