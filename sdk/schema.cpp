#include "schema.hpp"
#include "interfaces.hpp"
#include "core/log.hpp"
#include <cstring>

namespace cs2tools::sdk {

namespace {

struct ISchemaSystemVTable {
    uintptr_t fns[256];
};

using FindTypeScopeForModule_t = void* (*)(void* self, const char* module);
using FindDeclaredClass_t      = CSchemaClassBinding* (*)(void* self, const char* name);

constexpr size_t kSchemaSystemFindTypeScope = 13;
constexpr size_t kSchemaTypeScopeFindClass  = 2;

constexpr size_t kBindingFieldsOff      = 0x28;
constexpr size_t kBindingFieldCountOff  = 0x3C;
constexpr size_t kBindingNameOff        = 0x08;
constexpr size_t kBindingParentOff      = 0x38;

void* vcall(void* iface, size_t idx) {
    auto** vt = *reinterpret_cast<void***>(iface);
    return vt[idx];
}

void* find_type_scope(void* schema_sys, const char* mod) {
    if (!schema_sys) return nullptr;
    auto fn = reinterpret_cast<FindTypeScopeForModule_t>(vcall(schema_sys, kSchemaSystemFindTypeScope));
    if (!fn) return nullptr;
    return fn(schema_sys, mod);
}

CSchemaClassBinding* find_class_in_scope(void* scope, const char* klass) {
    if (!scope) return nullptr;
    auto fn = reinterpret_cast<FindDeclaredClass_t>(vcall(scope, kSchemaTypeScopeFindClass));
    if (!fn) return nullptr;
    return fn(scope, klass);
}

SchemaClassFieldData_t* binding_fields(CSchemaClassBinding* b) {
    return *reinterpret_cast<SchemaClassFieldData_t**>(reinterpret_cast<uint8_t*>(b) + kBindingFieldsOff);
}

int16_t binding_field_count(CSchemaClassBinding* b) {
    return *reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(b) + kBindingFieldCountOff);
}

CSchemaClassBinding* binding_parent(CSchemaClassBinding* b) {
    return *reinterpret_cast<CSchemaClassBinding**>(reinterpret_cast<uint8_t*>(b) + kBindingParentOff);
}

const char* binding_name(CSchemaClassBinding* b) {
    return *reinterpret_cast<const char**>(reinterpret_cast<uint8_t*>(b) + kBindingNameOff);
}

std::string key_of(const char* a, const char* b, const char* c) {
    std::string k;
    k.reserve(std::strlen(a) + std::strlen(b) + std::strlen(c) + 2);
    k.append(a); k.push_back('|');
    k.append(b); k.push_back('|');
    k.append(c);
    return k;
}

}

Schema& Schema::get() {
    static Schema s;
    return s;
}

bool Schema::init() {
    std::lock_guard<std::mutex> lk(m_);
    ready_ = ifaces().schema != nullptr;
    return ready_;
}

CSchemaClassBinding* Schema::find_class(const char* module, const char* klass) {
    std::lock_guard<std::mutex> lk(m_);
    const std::string key = std::string(module) + "|" + klass;
    if (auto it = class_cache_.find(key); it != class_cache_.end()) return it->second;

    void* sys = ifaces().schema;
    if (!sys) return nullptr;
    void* scope = find_type_scope(sys, module);
    if (!scope) return nullptr;
    auto* b = find_class_in_scope(scope, klass);
    class_cache_.emplace(key, b);
    return b;
}

int32_t Schema::query_field(CSchemaClassBinding* binding, const char* field) {
    for (CSchemaClassBinding* cur = binding; cur; cur = binding_parent(cur)) {
        auto* fields = binding_fields(cur);
        const auto count = binding_field_count(cur);
        if (!fields || count <= 0) continue;
        for (int16_t i = 0; i < count; ++i) {
            const auto& f = fields[i];
            if (f.name && std::strcmp(f.name, field) == 0) {
                return f.single_inheritance_offset;
            }
        }
    }
    return -1;
}

int32_t Schema::netvar(const char* module, const char* klass, const char* field) {
    const auto key = key_of(module, klass, field);
    {
        std::lock_guard<std::mutex> lk(m_);
        if (auto it = field_cache_.find(key); it != field_cache_.end()) return it->second;
    }
    auto* binding = find_class(module, klass);
    int32_t off = -1;
    if (binding) {
        std::lock_guard<std::mutex> lk(m_);
        off = query_field(binding, field);
        field_cache_.emplace(key, off);
    }
    char line[160];
    std::snprintf(line, sizeof(line), "netvar %s::%s = 0x%X", klass, field, off);
    core::log::ring().push(line);
    return off;
}

}
