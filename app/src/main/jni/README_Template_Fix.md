# Template Functions Fix - Giải quyết lỗi undefined symbol

## 🐛 Vấn đề

Lỗi `undefined symbol` xảy ra khi sử dụng template functions:
```
ld.lld: error: undefined symbol: BNM::Structures::Unity::Vector3 GetFieldValue<BNM::Structures::Unity::Vector3>(void*, char const*, BNM::Structures::Unity::Vector3)
```

## 🔍 Nguyên nhân

Template functions cần được **định nghĩa hoàn chỉnh** trong header file, không thể chỉ có declaration trong header và implementation trong .cpp file.

## ✅ Giải pháp

### **1. Di chuyển template functions vào header file**

**❌ Cách cũ (Gây lỗi):**
```cpp
// BNMUtils.h
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue = {});

// BNMUtils.cpp
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue) {
    // Implementation
}
```

**✅ Cách mới (Đúng):**
```cpp
// BNMUtils.h
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue) {
    if (!instance) return defaultValue;
    // Implementation hoàn chỉnh
}
```

### **2. Chỉ giữ non-template functions trong .cpp**

**BNMUtils.h:**
```cpp
// Template functions - định nghĩa hoàn chỉnh
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue) {
    // Implementation
}

// Non-template functions - chỉ declaration
void PrintObjectInfo(void *obj, bool includeParent = false);
```

**BNMUtils.cpp:**
```cpp
// Chỉ implementation của non-template functions
void PrintObjectInfo(void *obj, bool includeParent) {
    // Implementation
}
```

## 🎯 Lý do tại sao cần làm như vậy

### **Template Instantiation:**
- Template functions được **instantiate** tại compile time
- Compiler cần thấy **định nghĩa hoàn chỉnh** để tạo code
- Nếu chỉ có declaration, linker sẽ không tìm thấy implementation

### **Header-only Templates:**
- Template functions phải được định nghĩa trong header
- Hoặc sử dụng explicit instantiation (phức tạp hơn)

## 📋 Cấu trúc file sau khi sửa

### **BNMUtils.h:**
```cpp
#pragma once
#include "Includes/Logger.h"
#include "ByNameModding/include/BNM/Class.hpp"
// ... other includes

// Non-template function - chỉ declaration
void PrintObjectInfo(void *obj, bool includeParent = false);

// Template functions - định nghĩa hoàn chỉnh
template<typename T>
T GetFieldValue(void *instance, const char *fieldName, T defaultValue) {
    if (!instance) return defaultValue;
    // ... implementation
}

template<typename T>
void SetFieldValue(void *instance, const char *fieldName, T value) {
    if (!instance) return;
    // ... implementation
}
```

### **BNMUtils.cpp:**
```cpp
#include "BNMUtils.h"

// Chỉ implementation của non-template functions
void PrintObjectInfo(void *obj, bool includeParent) {
    // ... implementation
}
```

## 🚀 Lợi ích của cách làm mới

### **1. Compile thành công:**
- Không còn lỗi undefined symbol
- Template functions hoạt động bình thường

### **2. Performance tốt:**
- Template functions được inline
- Không có overhead của function calls

### **3. Dễ sử dụng:**
- Chỉ cần include header file
- Không cần link thêm .cpp file

## 🎉 Kết luận

**Template functions phải được định nghĩa hoàn chỉnh trong header file!**

Đây là quy tắc cơ bản của C++ templates. Bây giờ project sẽ build thành công! 🚀
