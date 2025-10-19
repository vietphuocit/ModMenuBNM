#pragma once

#include "Includes/Logger.h"
#include "ByNameModding/include/BNM/Class.hpp"
#include "ByNameModding/include/BNM/Method.hpp"
#include "ByNameModding/include/BNM/Field.hpp"
#include "ByNameModding/include/BNM/UnityStructures.hpp"

// ======================================
// BNM Utility Functions
// ======================================

/**
 * In thông tin chi tiết của object
 * @param obj Object cần in thông tin
 * @param includeParent Có bao gồm parent class không
 */
void PrintObjectInfo(void *obj, bool includeParent = false);

/**
 * Tìm method theo tên và số lượng tham số
 * @param klass Class cần tìm
 * @param methodName Tên method
 * @param paramCount Số lượng tham số
 * @return Method với kiểu T
 */
template<typename T>
BNM::Method<T> GetMethodByName(BNM::Class &klass, const char *methodName, int paramCount) {
    std::vector<BNM::MethodBase> methods = klass.GetMethods(false);
    BNM::MethodBase methodBase;
    for (BNM::MethodBase method: methods) {
        if (!method.IsValid()) {
            continue;
        }
        if (strcmp(method.GetInfo()->name, methodName) == 0 &&
            method.GetInfo()->parameters_count == paramCount) {
            methodBase = method;
        }
    }
    BNM::Method<T> result(methodBase);
    if (!result.IsValid()) {
        LOGE("Method '%s' with %d params not found in class %s.%s",
             methodName,
             paramCount,
             klass.GetClass()->namespaze,
             klass.GetClass()->name);
    }
    return result;
}

/**
 * Tìm field theo tên
 * @param klass Class cần tìm
 * @param fieldName Tên field
 * @return Field với kiểu T
 */
template<typename T>
BNM::Field<T> GetField(BNM::Class &klass, const char *fieldName) {
    std::vector<BNM::FieldBase> fields = klass.GetFields();
    BNM::FieldBase fieldBase = nullptr;
    for (BNM::FieldBase field: fields) {
        if (!field.IsValid()) {
            continue;
        }
        if (strcmp(field.GetInfo()->name, fieldName) == 0) {
            fieldBase = field;
        }
    }
    BNM::Field<T> result(fieldBase);
    if (!result.IsValid()) {
        LOGE("Field '%s' not found in class %s.%s",
             fieldName,
             klass.GetClass()->namespaze,
             klass.GetClass()->name);
    }
    return result;
}

/**
 * Lấy giá trị field từ object
 * @param instance Instance của object
 * @param fieldName Tên field
 * @param defaultValue Giá trị mặc định
 * @return Giá trị field
 */
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue) {
    if (!instance) return defaultValue;

    try {
        BNM::IL2CPP::Il2CppObject *il2cppObj = static_cast<BNM::IL2CPP::Il2CppObject *>(instance);
        BNM::Class objectClass(il2cppObj);
        if (!objectClass.IsValid()) {
            LOGE("Cannot get class from object");
            return defaultValue;
        }

        BNM::Field<T> field = GetField<T>(objectClass, fieldName);
        if (!field.IsValid()) {
            LOGE("Field '%s' not found in object", fieldName);
            return defaultValue;
        }

        return field[instance]();
    } catch (const std::exception &e) {
        LOGE("Error getting field value: %s", e.what());
        return defaultValue;
    }
}

/**
 * Gán giá trị field cho object
 * @param instance Instance của object
 * @param fieldName Tên field
 * @param value Giá trị cần gán
 */
template<typename T>
void SetFieldValue(void *instance, const char *fieldName, T value) {
    if (!instance) return;

    try {
        BNM::IL2CPP::Il2CppObject *il2cppObj = static_cast<BNM::IL2CPP::Il2CppObject *>(instance);
        BNM::Class objectClass(il2cppObj);
        if (!objectClass.IsValid()) {
            LOGE("Cannot get class from object");
            return;
        }

        BNM::Field<T> field = GetField<T>(objectClass, fieldName);
        if (!field.IsValid()) {
            LOGE("Field '%s' not found in object", fieldName);
            return;
        }

        field[instance].Set(value);
    } catch (const std::exception &e) {
        LOGE("Error setting field value: %s", e.what());
    }
}
