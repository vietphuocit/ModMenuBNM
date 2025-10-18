#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <algorithm>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include <chrono>
#include "dobby.h"
#include "UtilsByThunder.h"
// BNM
#include "ByNameModding/include/BNM/Loading.hpp"
#include "ByNameModding/include/BNM/Class.hpp"
#include "ByNameModding/include/BNM/Method.hpp"
#include "ByNameModding/include/BNM/Field.hpp"
#include "ByNameModding/include/BNM/UnityStructures.hpp"
#include "ByNameModding/include/BNM/ComplexMonoStructures.hpp"

#define targetLibName OBFUSCATE("libil2cpp.so")
#define Object BNM::IL2CPP::Il2CppObject
#define Vector3 BNM::Structures::Unity::Vector3
#define Vector2 BNM::Structures::Unity::Vector2

// ======================================
// Global variables
// ======================================
uintptr_t il2cppBase;
const int UPDATE_INTERVAL_MS = 1000;
const float JOYSTICK_MIN_MAGNITUDE = 0.001f;
auto lastTimeUpdate = std::chrono::steady_clock::now();
bool isAutoFarm = false;
Vector3 currentPosition;
bool isAutoHealing = false;
bool isAutoPickUp = false;
int healHPPercent = 50;
int healMPPercent = 50;
void *UIMenuPlayer = nullptr;

struct JoystickDirection {
    float horizontal;
    float vertical;
};

// NetworkClient Class
static BNM::Field<Object> g_serverEnemy_Field;
// Charactor Class
static BNM::Field<bool> g_IsEnemy_Field;
static BNM::Field<int32_t> g_status_Field;
static BNM::Field<void *> g_objBongDuoiChan_Field;
static BNM::Field<void *> g_charactor_IDSocket_Field;
// Controls Class
static BNM::Field<Vector3> g_positionMove_Field;
static BNM::Field<void *> g_joystick_Field;
static BNM::Field<void *> g_player_Field;
// PlayerMonoBehaviour Class
static BNM::Field<void *> g_player_IDSocket_Field;
// Joystick Class
static BNM::Field<Vector2> g_input_Field;
// Transform Class
static BNM::Method<Vector3> g_getPosition_Method;
// Dictionary`2 Class
static BNM::Method<int> g_get_Count_Method;
static BNM::Method<void *> g_get_Keys_Method;
static BNM::Method<void *> g_get_Item_Method;
// KeyCollection Class
static BNM::Method<void> g_CopyTo_Method;
// System::String Class
static BNM::Method<bool> g_Equals_Method;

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
    Vector2 input = g_input_Field[joystick]();
    JoystickDirection direction = calculateJoystickDirection(pos1, pos2);
    input.x = direction.horizontal;
    input.y = direction.vertical;
    g_input_Field[joystick].Set(input);
}

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("ButtonOnOff_Auto Farm"),
            OBFUSCATE("Collapse_Auto Settings_True"),
            OBFUSCATE("CollapseAdd_Toggle_Auto Nhặt"),
            OBFUSCATE("CollapseAdd_Toggle_Auto Hồi máu"),
            OBFUSCATE("CollapseAdd_SeekBar_% hồi HP_1_100_50"),
            OBFUSCATE("CollapseAdd_SeekBar_% hồi MP_1_100_50"),
//            OBFUSCATE("Toggle_No death"),
//            OBFUSCATE("Button_Start Invcibility (30 sec duration)"),
//            OBFUSCATE("SeekBar_Score multiplier_1_100"),
//            OBFUSCATE("SeekBar_Coins multiplier_1_1000"),
//            OBFUSCATE("Category_Examples"), //Not counted
//            OBFUSCATE("Toggle_The toggle"),
//            OBFUSCATE(
//                    "100_Toggle_True_The toggle 2"), //This one have feature number assigned, and switched on by default
//            OBFUSCATE("110_Toggle_The toggle 3"), //This one too
//            OBFUSCATE("SeekBar_The slider_1_100"),
//            OBFUSCATE("SeekBar_Kittymemory slider example_1_5"),
//            OBFUSCATE("Spinner_The spinner_Items 1,Items 2,Items 3"),
//            OBFUSCATE("Button_The button"),
//            OBFUSCATE("ButtonLink_The button with link_https://www.youtube.com/"), //Not counted
//            OBFUSCATE("ButtonOnOff_The On/Off button"),
//            OBFUSCATE("CheckBox_The Check Box"),
//            OBFUSCATE("InputValue_Input number"),
//            OBFUSCATE("InputValue_1000_Input number 2"), //Max value
//			OBFUSCATE("1111_InputLValue_Input long number"),
//            OBFUSCATE("InputLValue_1000000000000_Input long number 2"), //Max value
//            OBFUSCATE("InputText_Input text"),
//            OBFUSCATE("RadioButton_Radio buttons_OFF,Mod 1,Mod 2,Mod 3"),
//
//            //Create new collapse
//            OBFUSCATE("Collapse_Collapse 1"),
//            OBFUSCATE("CollapseAdd_Toggle_The toggle"),
//            OBFUSCATE("CollapseAdd_Toggle_The toggle"),
//            OBFUSCATE("123_CollapseAdd_Toggle_The toggle"),
//            OBFUSCATE("122_CollapseAdd_CheckBox_Check box"),
//            OBFUSCATE("CollapseAdd_Button_The button"),
//
//            //Create new collapse again
//            OBFUSCATE("Collapse_Collapse 2_True"),
//            OBFUSCATE("CollapseAdd_SeekBar_The slider_1_100"),
//            OBFUSCATE("CollapseAdd_InputValue_Input number"),
//
//            OBFUSCATE("RichTextView_This is text view, not fully HTML."
//                      "<b>Bold</b> <i>italic</i> <u>underline</u>"
//                      "<br />New line <font color='red'>Support colors</font>"
//                      "<br/><big>bigger Text</big>"),
//            OBFUSCATE("RichWebView_<html><head><style>body{color: white;}</style></head><body>"
//                      "This is WebView, with REAL HTML support!"
//                      "<div style=\"background-color: darkblue; text-align: center;\">Support CSS</div>"
//                      "<marquee style=\"color: green; font-weight:bold;\" direction=\"left\" scrollamount=\"5\" behavior=\"scroll\">This is <u>scrollable</u> text</marquee>"
//                      "</body></html>")
    };

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value,
             jlong Lvalue, jboolean boolean, jstring text) {

    switch (featNum) {
        case 0: {
            isAutoFarm = boolean;
            break;
        }
        case 1: {
            isAutoPickUp = boolean;
            break;
        }
        case 2: {
            isAutoHealing = boolean;
            break;
        }
        case 3: {
            healHPPercent = value;
            break;
        }
        case 4: {
            healMPPercent = value;
            break;
        }
    }
}

ElfScanner g_il2cppELF;

static void *(*old_CreateMenuPlayer_BNM)(void *, void *);

static void *CreateMenuPlayer_BNM(void *instance, void *aniT) {
    LOGI("CreateMenuPlayer_BNM called");
    UIMenuPlayer = old_CreateMenuPlayer_BNM(instance, aniT);
    return UIMenuPlayer;
}

static void (*old_FixedUpdate_BNM)(Object *);

static void FixedUpdate_BNM(Object *instance) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(now - lastTimeUpdate).count();

    if (isAutoFarm && elapsed > UPDATE_INTERVAL_MS) {
        lastTimeUpdate = now;
        Object *serverEnemy = nullptr;
        BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverEnemy_Field.GetInfo(), &serverEnemy);
        currentPosition = g_positionMove_Field[instance]();
        if (serverEnemy != nullptr) {
            int count = g_get_Count_Method[serverEnemy]();
            void *keys = g_get_Keys_Method[serverEnemy]();
            BNM::Structures::Mono::Array<void *> *array =
                    BNM::Structures::Mono::Array<void *>::Create(count);
            g_CopyTo_Method[keys](array, 0);
            std::vector<void *> keyList = array->ToVector();

            float minDistance = FLT_MAX;
            Vector3 nearestEnemy = {0.0f, 0.0f, 0.0f};

            void *player = g_player_Field[instance]();
            void *myIdSocket = g_player_IDSocket_Field[player]();

            for (int i = 0; i < count; i++) {
                void *key = keyList.at(i);
                void *charactor = g_get_Item_Method[serverEnemy](key);
                bool isEnemy = g_IsEnemy_Field[charactor]();
                int32_t status = g_status_Field[charactor]();
                void *objBongDuoiChan = g_objBongDuoiChan_Field[charactor]();
                Vector3 position = g_getPosition_Method[objBongDuoiChan]();
                void *idSocket = g_charactor_IDSocket_Field[charactor]();
                bool isMe = g_Equals_Method[myIdSocket](idSocket);

                if (isMe && status != 0) {
                    break;
                }

                if (isEnemy && status == 0) {
                    float distance = calculateDistance(currentPosition, position);
                    if (distance < minDistance && minDistance > 2) {
                        minDistance = distance;
                        nearestEnemy = position;
                    }
                }
            }
            if (minDistance != FLT_MAX) {
                void *joystick = g_joystick_Field[instance]();
                moveTo(joystick, currentPosition, nearestEnemy);
            }
        }
    }

    old_FixedUpdate_BNM(instance);
}

static void OnBNMLoaded() {
    BNM::Image assembly("Assembly-CSharp");
    BNM::Image unityEngineCore("UnityEngine.CoreModule");
    BNM::Image mscorlib("mscorlib");

    BNM::Class stringClass("System", "String", mscorlib);
    g_Equals_Method = getMethodByName(stringClass, "Equals", 1);
    if (!g_Equals_Method.IsValid()) {
        LOGI(OBFUSCATE("Method Equals not found"));
    }

    BNM::Class networkClientClass("", "NetworkClient", assembly);
    g_serverEnemy_Field = getFieldByName(networkClientClass, "serverEnemy");
    if (!g_serverEnemy_Field.IsValid()) {
        LOGI(OBFUSCATE("Field serverEnemy not found"));
    }

    BNM::Class playerMonoBehaviourClass("", "PlayerMonoBehaviour", assembly);
    g_player_IDSocket_Field = getFieldByName(playerMonoBehaviourClass, "IDSocket");
    if (!g_player_IDSocket_Field.IsValid()) {
        LOGI(OBFUSCATE("Field IDSocket not found"));
    }

    BNM::Class charactorClass("", "Charactor", assembly);
    g_IsEnemy_Field = getFieldByName(charactorClass, "IsEnemy");
    if (!g_IsEnemy_Field.IsValid()) {
        LOGI(OBFUSCATE("Field IsEnemy not found"));
    }
    g_status_Field = getFieldByName(charactorClass, "status");
    if (!g_status_Field.IsValid()) {
        LOGI(OBFUSCATE("Field status not found"));
    }
    g_objBongDuoiChan_Field = getFieldByName(charactorClass, "objBongDuoiChan");
    if (!g_objBongDuoiChan_Field.IsValid()) {
        LOGI(OBFUSCATE("Field objBongDuoiChan not found"));
    }
    g_charactor_IDSocket_Field = getFieldByName(charactorClass, "IDSocket");
    if (!g_charactor_IDSocket_Field.IsValid()) {
        LOGI(OBFUSCATE("Field IDSocket not found"));
    }

    BNM::Class dictionaryClass("System.Collections.Generic", "Dictionary`2", mscorlib);
    BNM::Class dictionary_String_Charactor_Class =
            dictionaryClass.GetGeneric({stringClass, charactorClass});
    g_get_Count_Method = getMethodByName(dictionary_String_Charactor_Class, "get_Count", 0);
    if (!g_get_Count_Method.IsValid()) {
        LOGI(OBFUSCATE("Method get_Count not found"));
    }
    g_get_Keys_Method = getMethodByName(dictionary_String_Charactor_Class, "get_Keys", 0);
    if (!g_get_Keys_Method.IsValid()) {
        LOGI(OBFUSCATE("Method get_Keys not found"));
    }
    g_get_Item_Method = getMethodByName(dictionary_String_Charactor_Class, "get_Item", 1);
    if (!g_get_Item_Method.IsValid()) {
        LOGI(OBFUSCATE("Method get_Item not found"));
    }

    BNM::Class keyCollectionClass = dictionaryClass.GetInnerClass("KeyCollection");
    BNM::Class keyCollection_String_Charactor_Class =
            keyCollectionClass.GetGeneric({stringClass, charactorClass});
    g_CopyTo_Method = getMethodByName(keyCollection_String_Charactor_Class, "CopyTo", 2);
    if (!g_CopyTo_Method.IsValid()) {
        LOGI(OBFUSCATE("Method CopyTo not found"));
    }

    BNM::Class joystickClass("", "Joystick", assembly);
    g_input_Field = getFieldByName(joystickClass, "input");
    if (!g_input_Field.IsValid()) {
        LOGI(OBFUSCATE("Field input not found"));
    }

    BNM::Class transformClass("UnityEngine", "Transform", unityEngineCore);
    g_getPosition_Method = getMethodByName(transformClass, "get_position", 0);
    if (!g_getPosition_Method.IsValid()) {
        LOGI(OBFUSCATE("Method get_position not found"));
    }

    BNM::Class poolObjectManager("", "PoolObjectManager", assembly);
    auto createMenuPlayer_Method = poolObjectManager.GetMethod("CreateMenuPlayer", 1);
    if (InvokeHook(createMenuPlayer_Method, CreateMenuPlayer_BNM, old_CreateMenuPlayer_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook CreateMenuPlayer success"));
    } else {
        LOGI(OBFUSCATE("BNM InvokeHook CreateMenuPlayer failed"));
    }

    BNM::Class controlsClass("", "Controls", assembly);
    g_positionMove_Field = getFieldByName(controlsClass, "PositionMove");
    if (!g_positionMove_Field.IsValid()) {
        LOGI(OBFUSCATE("Field PositionMove not found"));
    }
    g_joystick_Field = getFieldByName(controlsClass, "joystick");
    if (!g_joystick_Field.IsValid()) {
        LOGI(OBFUSCATE("Field joystick not found"));
    }
    g_player_Field = getFieldByName(controlsClass, "player");
    if (!g_player_Field.IsValid()) {
        LOGI(OBFUSCATE("Field player not found"));
    }
    auto fixedUpdate_Method = controlsClass.GetMethod("FixedUpdate", 0);
    if (InvokeHook(fixedUpdate_Method, FixedUpdate_BNM, old_FixedUpdate_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate success"));
    } else {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate failed"));
    }
}

void hack_thread() {
    LOGI(OBFUSCATE("pthread created"));

    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }

    do {
        sleep(1);
        g_il2cppELF = ElfScanner::createWithPath(targetLibName);
    } while (!g_il2cppELF.isValid());

    LOGI(OBFUSCATE("%s has been loaded"), (const char *) targetLibName);
#if defined(__aarch64__)
    il2cppBase = g_il2cppELF.base();

    // HOOK(targetLibName, str2Offset(OBFUSCATE("0x1F38F38")), ControlsFixedUpdate, old_ControlsFixedUpdate);
#elif defined(__arm__)
    // Put your code here if you want the code to be compiled for armv7 only
#endif

    // Initialize BNM using dlfcn handle và đăng ký hook khi BNM sẵn sàng
    BNM::Loading::AllowLateInitHook();
    void *handle = dlopen("libil2cpp.so", RTLD_NOW);
    ResolveIl2CppFunctions(handle);
    if (BNM::Loading::TryLoadByDlfcnHandle(handle)) {
        BNM::Loading::AddOnLoadedEvent(OnBNMLoaded);
        LOGI(OBFUSCATE("BNM loading scheduled"));
    } else {
        LOGI(OBFUSCATE("BNM loading failed to schedule"));
    }
    LOGI(OBFUSCATE("Done"));
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread).detach();
}