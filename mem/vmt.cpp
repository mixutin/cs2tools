#include "vmt.hpp"
#include <windows.h>
#include <cstring>

namespace cs2tools::mem {

bool VmtHook::init(void* instance, size_t vtable_size_hint) {
    if (!instance) return false;
    std::lock_guard<std::mutex> lk(m_);
    instance_ = instance;
    original_vtable_ = *reinterpret_cast<void***>(instance);

    size_t count = 0;
    MEMORY_BASIC_INFORMATION mbi{};
    for (size_t i = 0; i < vtable_size_hint; ++i) {
        void* fn = original_vtable_[i];
        if (!fn || !VirtualQuery(fn, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) break;
        if (!(mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ |
                             PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) break;
        ++count;
    }
    if (!count) return false;

    vtable_size_ = count;
    shadow_ = static_cast<void**>(VirtualAlloc(nullptr, sizeof(void*) * count,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!shadow_) return false;
    std::memcpy(shadow_, original_vtable_, sizeof(void*) * count);

    DWORD old = 0;
    VirtualProtect(shadow_, sizeof(void*) * count, PAGE_READONLY, &old);

    DWORD old_table = 0;
    VirtualProtect(instance_, sizeof(void*), PAGE_READWRITE, &old_table);
    *reinterpret_cast<void***>(instance_) = shadow_;
    VirtualProtect(instance_, sizeof(void*), old_table, &old_table);
    return true;
}

bool VmtHook::hook(size_t index, void* hook_fn) {
    std::lock_guard<std::mutex> lk(m_);
    if (!shadow_ || index >= vtable_size_) return false;
    DWORD old = 0;
    VirtualProtect(&shadow_[index], sizeof(void*), PAGE_READWRITE, &old);
    hooked_[index] = original_vtable_[index];
    shadow_[index] = hook_fn;
    VirtualProtect(&shadow_[index], sizeof(void*), old, &old);
    return true;
}

void VmtHook::unhook(size_t index) {
    std::lock_guard<std::mutex> lk(m_);
    if (!shadow_ || index >= vtable_size_) return;
    auto it = hooked_.find(index);
    if (it == hooked_.end()) return;
    DWORD old = 0;
    VirtualProtect(&shadow_[index], sizeof(void*), PAGE_READWRITE, &old);
    shadow_[index] = it->second;
    VirtualProtect(&shadow_[index], sizeof(void*), old, &old);
    hooked_.erase(it);
}

void VmtHook::restore_all() {
    std::lock_guard<std::mutex> lk(m_);
    if (!instance_ || !original_vtable_) return;
    DWORD old = 0;
    VirtualProtect(instance_, sizeof(void*), PAGE_READWRITE, &old);
    *reinterpret_cast<void***>(instance_) = original_vtable_;
    VirtualProtect(instance_, sizeof(void*), old, &old);
    if (shadow_) {
        VirtualFree(shadow_, 0, MEM_RELEASE);
        shadow_ = nullptr;
    }
    hooked_.clear();
    vtable_size_ = 0;
    instance_ = nullptr;
    original_vtable_ = nullptr;
}

void* VmtHook::original(size_t index) const {
    std::lock_guard<std::mutex> lk(m_);
    auto it = hooked_.find(index);
    if (it != hooked_.end()) return it->second;
    if (index < vtable_size_ && original_vtable_) return original_vtable_[index];
    return nullptr;
}

}
