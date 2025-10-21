#include <thread>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"

#include "BNMUtils.h"
#include "GameData.h"

#include "ByNameModding/include/BNM/Loading.hpp"

#define targetLibName OBFUSCATE("libil2cpp.so")

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("ButtonOnOff_Auto Farm"),
            OBFUSCATE("Collapse_Auto Settings_False"),
            OBFUSCATE("CollapseAdd_Toggle_Auto Nhặt"),
            OBFUSCATE("CollapseAdd_Toggle_Auto Hồi máu"),
            OBFUSCATE("CollapseAdd_SeekBar_% hồi HP_1_100_50"),
            OBFUSCATE("CollapseAdd_SeekBar_% hồi MP_1_100_50"),
            OBFUSCATE("99_Button_Debug"),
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
        case 99: {
            break;
        }
    }
}

ElfScanner g_il2cppELF;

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