#include "BNMUtils.h"

// ======================================
// BNM Utility Functions Implementation
// ======================================

void PrintObjectInfo(void *obj, bool includeParent) {
    if (!obj) {
        LOGE("Object is null");
        return;
    }

    try {
        BNM::IL2CPP::Il2CppObject *il2cppObj = static_cast<BNM::IL2CPP::Il2CppObject *>(obj);
        BNM::Class bnmClass(il2cppObj);
        if (!bnmClass) {
            LOGE("Cannot get class from object");
            return;
        }

        LOGI("Image: %s", bnmClass.GetClass()->image->name);
        LOGI("Assembly: %s", bnmClass.GetClass()->image->assembly->aname.name);
        LOGI("Class: %s.%s", bnmClass.GetClass()->namespaze, bnmClass.GetClass()->name);

        LOGI("Methods:");
        auto methods = bnmClass.GetMethods(includeParent);
        for (const auto &method: methods) {
            LOGI(" - %s (%s)", method.GetInfo()->name, method.GetReturnType().GetClass()->name);
        }

        LOGI("Fields:");
        auto fields = bnmClass.GetFields(includeParent);
        for (const auto &field: fields) {
            LOGI(" - %s (%s) [offset: 0x%X]",
                 field.GetInfo()->name,
                 field.GetType().GetClass()->name,
                 field.GetOffset());
        }

    } catch (const std::exception &e) {
        LOGE("Error in PrintObjectInfo: %s", e.what());
    }
}
