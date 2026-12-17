#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <mutex>

namespace cs2tools::sdk {

struct SchemaClassFieldData_t {
    const char* name;
    void* type;
    int32_t single_inheritance_offset;
    int32_t metadata_count;
    void* metadata;
};

class CSchemaClassBinding;

class Schema {
public:
    static Schema& get();

    bool init();

    int32_t netvar(const char* module, const char* klass, const char* field);

    CSchemaClassBinding* find_class(const char* module, const char* klass);

private:
    int32_t query_field(CSchemaClassBinding* binding, const char* field);

    std::unordered_map<std::string, int32_t> field_cache_;
    std::unordered_map<std::string, CSchemaClassBinding*> class_cache_;
    std::mutex m_;
    bool ready_ = false;
};

}
