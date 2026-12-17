#pragma once
#include <cstdint>
#include <unordered_map>
#include <mutex>

namespace cs2tools::mem {

class VmtHook {
public:
    bool init(void* instance, size_t vtable_size_hint = 256);
    bool hook(size_t index, void* hook_fn);
    void unhook(size_t index);
    void restore_all();
    void* original(size_t index) const;

private:
    void* instance_ = nullptr;
    void** original_vtable_ = nullptr;
    void** shadow_ = nullptr;
    size_t vtable_size_ = 0;
    std::unordered_map<size_t, void*> hooked_;
    mutable std::mutex m_;
};

}
