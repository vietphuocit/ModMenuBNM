#include <dlfcn.h>
#include "Includes/Logger.h"
#include "ByNameModding/include/BNM/Class.hpp"
#include "ByNameModding/include/BNM/Method.hpp"
#include "ByNameModding/include/BNM/Field.hpp"

extern "C" {
typedef void *(*il2cpp_object_get_class_t)(void *);
typedef const char *(*il2cpp_class_get_name_t)(void *);
typedef const char *(*il2cpp_class_get_namespace_t)(void *);
typedef void *(*il2cpp_class_get_methods_t)(void *, void **);
typedef void *(*il2cpp_class_get_fields_t)(void *, void **);
typedef const char *(*il2cpp_field_get_name_t)(void *);
typedef const char *(*il2cpp_method_get_name_t)(void *);
typedef size_t (*il2cpp_field_get_offset_t)(void *);
}

struct Il2CppAPI {
    bool initialized = false;
    void *handle = nullptr;
    il2cpp_object_get_class_t il2cpp_object_get_class = nullptr;
    il2cpp_class_get_name_t il2cpp_class_get_name = nullptr;
    il2cpp_class_get_namespace_t il2cpp_class_get_namespace = nullptr;
    il2cpp_class_get_methods_t il2cpp_class_get_methods = nullptr;
    il2cpp_class_get_fields_t il2cpp_class_get_fields = nullptr;
    il2cpp_field_get_name_t il2cpp_field_get_name = nullptr;
    il2cpp_method_get_name_t il2cpp_method_get_name = nullptr;
    il2cpp_field_get_offset_t il2cpp_field_get_offset = nullptr;
};

static Il2CppAPI IL2CPP;

static bool ResolveIl2CppFunctions(void *handle) {
    if (IL2CPP.initialized) return true;

    IL2CPP.handle = handle;
    if (!IL2CPP.handle) {
        LOGE("dlopen libil2cpp.so failed");
        return false;
    }

#define RESOLVE(sym) \
        IL2CPP.sym = (decltype(IL2CPP.sym))dlsym(IL2CPP.handle, #sym); \
        if (!IL2CPP.sym) { LOGE("Missing symbol: %s", #sym); }

    RESOLVE(il2cpp_object_get_class);
    RESOLVE(il2cpp_class_get_name);
    RESOLVE(il2cpp_class_get_namespace);
    RESOLVE(il2cpp_class_get_methods);
    RESOLVE(il2cpp_class_get_fields);
    RESOLVE(il2cpp_field_get_name);
    RESOLVE(il2cpp_method_get_name);
    RESOLVE(il2cpp_field_get_offset);

#undef RESOLVE

    if (!IL2CPP.il2cpp_object_get_class ||
        !IL2CPP.il2cpp_class_get_name ||
        !IL2CPP.il2cpp_class_get_namespace ||
        !IL2CPP.il2cpp_class_get_methods ||
        !IL2CPP.il2cpp_class_get_fields ||
        !IL2CPP.il2cpp_field_get_name ||
        !IL2CPP.il2cpp_method_get_name ||
        !IL2CPP.il2cpp_field_get_offset) {
        LOGE("Không thể resolve đủ symbol cần thiết");
        return false;
    }

    IL2CPP.initialized = true;
    LOGI("ResolveIl2CppFunctions: OK");
    return true;
}

static void PrintObjectInfo(void *obj) {
    if (!obj) {
        LOGE("Object is null");
        return;
    }

    void *klass = IL2CPP.il2cpp_object_get_class(obj);
    if (!klass) {
        LOGE("Cannot get class from object");
        return;
    }

    const char *className = IL2CPP.il2cpp_class_get_name(klass);
    const char *ns = IL2CPP.il2cpp_class_get_namespace(klass);

    LOGI("Class: %s.%s", ns, className);

    // === In methods ===
    void *iter = nullptr;
    void *method = nullptr;
    LOGI("Methods:");
    while ((method = IL2CPP.il2cpp_class_get_methods(klass, &iter))) {
        const char *name = IL2CPP.il2cpp_method_get_name(method);
        LOGI(" - %s", name);
    }

    // === In fields ===
    iter = nullptr;
    void *field = nullptr;
    LOGI("Fields:");
    while ((field = IL2CPP.il2cpp_class_get_fields(klass, &iter))) {
        const char *fname = IL2CPP.il2cpp_field_get_name(field);
        size_t offset = IL2CPP.il2cpp_field_get_offset(field);
        LOGI(" - %s (offset: 0x%X)", fname, offset);
    }
}

static BNM::MethodBase getMethodByName(BNM::Class &klass, const char *methodName, int paramCount, bool printMethod = false) {
    std::vector<BNM::MethodBase> methods = klass.GetMethods(false);
    for (BNM::MethodBase method: methods) {
        if (!method.IsValid()) {
            continue;
        }
        if (printMethod) {
            LOGI("Method: %s, param count: %d", method.GetInfo()->name, method.GetInfo()->parameters_count);
        }
        if (strcmp(method.GetInfo()->name, methodName) == 0 &&
            method.GetInfo()->parameters_count == paramCount) {
            return method;
        }
    }
    return {};
}

static BNM::FieldBase getFieldByName(BNM::Class &klass, const char *fieldName) {
    std::vector<BNM::FieldBase> fields = klass.GetFields(false);
    for (BNM::FieldBase field: fields) {
        if (!field.IsValid()) {
            continue;
        }
        if (strcmp(field.GetInfo()->name, fieldName) == 0) {
            return field;
        }
    }
    return {};
}