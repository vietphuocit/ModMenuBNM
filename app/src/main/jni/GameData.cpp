#include "GameData.h"
#include "BNMUtils.h"
#include <chrono>

// ======================================
// Global Variables Implementation
// ======================================

uintptr_t il2cppBase;
const int UPDATE_INTERVAL_MS = 100;
const float JOYSTICK_MIN_MAGNITUDE = 0.001f;
auto lastTimeUpdate = std::chrono::steady_clock::now();
Vector3 currentPosition;
bool isAutoFarm = false;
bool isAutoHealing = false;
bool isAutoPickUp = false;
int healHPPercent = 50;
int healMPPercent = 50;
void *UIMenuPlayer = nullptr;

// ======================================
// BNM Fields and Methods Implementation
// ======================================

// NetworkClient Class
BNM::Field<Object> g_serverEnemy_Field;

// Transform Class
BNM::Method<Vector3> g_getPosition_Method;

// Dictionary`2 Class
BNM::Method<int> g_get_Count_Method;
BNM::Method<void *> g_get_Keys_Method;
BNM::Method<void *> g_get_Item_Method;

// KeyCollection Class
BNM::Method<void> g_CopyTo_Method;

// System::String Class
BNM::Method<bool> g_Equals_Method;

// ======================================
// Game Logic Functions Implementation
// ======================================

float calculateDistance(const Vector3 pos1, const Vector3 pos2) {
    float dx = pos1.x - pos2.x;
    float dy = pos1.y - pos2.y;
    return hypotf(dx, dy);
}

JoystickDirection calculateJoystickDirection(const Vector3 pos1, const Vector3 pos2) {
    float vx = pos2.x - pos1.x;
    float vy = pos2.y - pos1.y;
    float magnitude = sqrtf(vx * vx + vy * vy);
    if (magnitude < JOYSTICK_MIN_MAGNITUDE) {
        return {0.0f, 0.0f};
    }
    return {vx / magnitude, vy / magnitude};
}

void moveTo(void *joystick, Vector3 pos1, Vector3 pos2) {
    Vector2 input = GetFieldValue(joystick, "input", Vector2(0.0f, 0.0f));
    JoystickDirection direction = calculateJoystickDirection(pos1, pos2);
    input.x = direction.horizontal;
    input.y = direction.vertical;
    SetFieldValue<Vector2>(joystick, "input", input);
}

// ======================================
// Hook Functions Implementation
// ======================================

void (*old_FixedUpdate_BNM)(Object *);

void FixedUpdate_BNM(Object *instance) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(now - lastTimeUpdate).count();

    if (isAutoFarm && elapsed > UPDATE_INTERVAL_MS) {
        Object *serverEnemy = nullptr;
        BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverEnemy_Field.GetInfo(), &serverEnemy);
        currentPosition =
                GetFieldValue<Vector3>(instance, "PositionMove", Vector3(0.0f, 0.0f, 0.0f));
        if (serverEnemy != nullptr) {
            int count = g_get_Count_Method[serverEnemy]();
            void *keys = g_get_Keys_Method[serverEnemy]();
            BNM::Structures::Mono::Array<void *> *array =
                    BNM::Structures::Mono::Array<void *>::Create(count);
            g_CopyTo_Method[keys](array, 0);
            std::vector<void *> keyList = array->ToVector();

            float minDistance = FLT_MAX;
            Vector3 nearestEnemy = {0.0f, 0.0f, 0.0f};

            void *player = GetFieldValue<void *>(instance, "player", nullptr);
            void *myIdSocket = GetFieldValue<void *>(player, "IDSocket", nullptr);

            for (int i = 0; i < count; i++) {
                void *key = keyList.at(i);
                void *charactor = g_get_Item_Method[serverEnemy](key);
                bool isEnemy = GetFieldValue<bool>(charactor, "IsEnemy", false);
                int32_t status = GetFieldValue<int32_t>(charactor, "status", 0);
                void *objBongDuoiChan =
                        GetFieldValue<void *>(charactor, "objBongDuoiChan", nullptr);
                Vector3 position = g_getPosition_Method[objBongDuoiChan]();
                void *idSocket = GetFieldValue<void *>(charactor, "IDSocket", nullptr);
                bool isMe = g_Equals_Method[myIdSocket](idSocket);

                if (isMe && status != 0) {
                    break;
                }

                if (isEnemy && status == 0) {
                    float distance = calculateDistance(currentPosition, position);
                    if (distance < minDistance && minDistance > 2.0f) {
                        minDistance = distance;
                        nearestEnemy = position;
                    }
                }
            }
            if (minDistance != FLT_MAX) {
                void *joystick = GetFieldValue<void *>(instance, "joystick", nullptr);
                moveTo(joystick, currentPosition, nearestEnemy);
            }
        }
    }

    old_FixedUpdate_BNM(instance);
}

// ======================================
// BNM Initialization Implementation
// ======================================

void OnBNMLoaded() {
    BNM::Image assembly("Assembly-CSharp");
    BNM::Image unityEngineCore("UnityEngine.CoreModule");
    BNM::Image mscorlib("mscorlib");

    BNM::Class stringClass("System", "String", mscorlib);
    g_Equals_Method = GetMethodByName<bool>(stringClass, "Equals", 1);

    BNM::Class networkClientClass("", "NetworkClient", assembly);
    g_serverEnemy_Field = GetField<Object>(networkClientClass, "serverEnemy");

    BNM::Class charactorClass("", "Charactor", assembly);

    BNM::Class dictionaryClass("System.Collections.Generic", "Dictionary`2", mscorlib);
    BNM::Class dictionary_String_Charactor_Class =
            dictionaryClass.GetGeneric({stringClass, charactorClass});
    g_get_Count_Method = GetMethodByName<int>(dictionary_String_Charactor_Class, "get_Count", 0);
    g_get_Keys_Method = GetMethodByName<void *>(dictionary_String_Charactor_Class, "get_Keys", 0);
    g_get_Item_Method = GetMethodByName<void *>(dictionary_String_Charactor_Class, "get_Item", 1);

    BNM::Class keyCollectionClass = dictionaryClass.GetInnerClass("KeyCollection");
    BNM::Class keyCollection_String_Charactor_Class =
            keyCollectionClass.GetGeneric({stringClass, charactorClass});
    g_CopyTo_Method = GetMethodByName<void>(keyCollection_String_Charactor_Class, "CopyTo", 2);

    BNM::Class transformClass("UnityEngine", "Transform", unityEngineCore);
    g_getPosition_Method = GetMethodByName<Vector3>(transformClass, "get_position", 0);

    BNM::Class controlsClass("", "Controls", assembly);
    auto fixedUpdate_Method = controlsClass.GetMethod("FixedUpdate", 0);
    if (InvokeHook(fixedUpdate_Method, FixedUpdate_BNM, old_FixedUpdate_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate success"));
    } else {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate failed"));
    }
}
