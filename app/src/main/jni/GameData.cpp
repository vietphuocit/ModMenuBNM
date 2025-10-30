#include "GameData.h"
#include "BNMUtils.h"

// ======================================
// Global Variables Implementation
// ======================================

uintptr_t il2cppBase;
const int UPDATE_INTERVAL_MS = 100;
const int MAX_TIME_HEAL_MS = 60000;
const float JOYSTICK_MIN_MAGNITUDE = 0.5f;
const float JOYSTICK_MIN_DISTANCE_MOVE = 0.5f;

auto lastTimeUpdate = std::chrono::steady_clock::now();
auto lastTimeHeal = std::chrono::steady_clock::now();
Vector3 currentPosition;
bool isAutoFarm = false;
bool isAutoHealing = true;
bool isHealing = false;
bool isAutoPickUp = false;
bool isAutoSkill = false;
int healHPPercent = 50;
int healMPPercent = 50;
int mapTrainIndex = 2;
std::vector<std::string> listMap = {
        "Tp.Linh Thú,MapMain,MapMain,MapMain,-14,2,-14,2",
        "Khu Ngoại Ô,KhuNgoaiO,KhuNgoaiO,KhuNgoaiO,4.96,2.61,11,-10",
        "Làng Tân Thủ 0,LangTanThu0,LangTanThu0,LangTanThu0,0,8,0,8",
        "Linh lâm,LinhLam0,Linh lâm,LangTanThu1,1.5,-15.0,-12.8,-6.5",
        "Thảo nguyên,ThaoNguyen,Thảo nguyên,LangTanThu2,1.55,6.47,-12.88,5.09",
        "Đường lên núi,DuongLenNui,Đường lên núi,LangTanThu0,0.71,1.49,1.11,-8.67",
};

// ======================================
// BNM Fields and Methods Implementation
// ======================================

// NetworkClient Class
BNM::Field<void *> g_serverEnemy_Field;
BNM::Field<void *> g_serverVatPhamRois_Field;

// Component Class
BNM::Method<void *> g_getTransform_Method;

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

// UIPlayerMenuAttack Class
BNM::Field<void *> g_UIPlayerMenuAttackInstance_Field;

// ItemUISkillAttack Class
BNM::Method<void> g_ClickItemSkill_Method;

// MapScenesManager Class
BNM::Method<void> g_LoadScene5_Method;
BNM::Method<void *> g_GetMapCurrent_Method;
BNM::Field<void *> g_mapScenesManagerInstance_Field;

// Object Class
BNM::Method<BNM::Structures::Mono::String *> g_get_name_Method;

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

std::vector<void *> convertDictionaryToVector(void *dictionary) {
    std::vector<void *> result;
    int count = g_get_Count_Method[dictionary]();
    void *keys = g_get_Keys_Method[dictionary]();
    BNM::Structures::Mono::Array<void *> *array =
            BNM::Structures::Mono::Array<void *>::Create(count);
    g_CopyTo_Method[keys](array, 0);
    std::vector<void *> keyList = array->ToVector();
    for (int i = 0; i < count; i++) {
        void *key = keyList.at(i);
        result.push_back(g_get_Item_Method[dictionary](key));
    }
    return result;
}

void *getMyPetAndFilterEnemy(void *IDSocket, std::vector<void *> *charactorVector) {
    void *myPet = nullptr;
    for (int i = 0; i < charactorVector->size(); ++i) {
        void *charactor = charactorVector->at(i);
        void *idSocket = GetFieldValue<void *>(charactor, "IDSocket", nullptr);
        bool isMe = g_Equals_Method[IDSocket](idSocket);
        if (isMe) {
            myPet = charactor;
        }
        bool isEnemy = GetFieldValue<bool>(charactor, "IsEnemy", false);
        if (!isEnemy) {
            charactorVector->erase(charactorVector->begin() + i);
            --i;
        }
    }
    return myPet;
}

std::vector<std::string> splitString(const std::string &s, const std::string &delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = s.find(delimiter);

    while (end != std::string::npos) {
        tokens.push_back(s.substr(start, end - start));
        start = end + delimiter.length();
        end = s.find(delimiter, start);
    }
    tokens.push_back(s.substr(start, end - start)); // Add the last token
    return tokens;
}

void changeMap(int mapIndex) {
    auto domain = BNM::Internal::il2cppMethods.il2cpp_domain_get();
    auto currentThread = BNM::Internal::il2cppMethods.il2cpp_thread_current(domain);

    bool needDetach = false;
    if (currentThread == nullptr) {
        currentThread = BNM::Internal::il2cppMethods.il2cpp_thread_attach(domain);
        needDetach = true;
    }

    void *mapScenesManagerInstance = nullptr;
    BNM::PRIVATE_FieldUtils::GetStaticValue(g_mapScenesManagerInstance_Field.GetInfo(), &mapScenesManagerInstance);
    if (mapScenesManagerInstance == nullptr) return;

    std::vector<std::string> mapInfo = splitString(listMap[mapIndex], ",");

    g_LoadScene5_Method[mapScenesManagerInstance](
            BNM::CreateMonoString(mapInfo.at(1)),
            BNM::CreateMonoString(mapInfo.at(2)),
            BNM::CreateMonoString(mapInfo.at(3)),
            Vector3(std::stof(mapInfo.at(4)), std::stof(mapInfo.at(5)), 0.0f),
            Vector3(std::stof(mapInfo.at(6)), std::stof(mapInfo.at(7)), 0.0f)
    );

    if (needDetach)
        BNM::Internal::il2cppMethods.il2cpp_thread_detach(currentThread);
}

std::string getCurrentNameMap() {
    void *mapScenesManagerInstance = nullptr;
    BNM::PRIVATE_FieldUtils::GetStaticValue(g_mapScenesManagerInstance_Field.GetInfo(), &mapScenesManagerInstance);
    if (mapScenesManagerInstance == nullptr) return "";
    void *currentMap = g_GetMapCurrent_Method[mapScenesManagerInstance]();
    auto nameMap = g_get_name_Method[currentMap]();
    return nameMap->str();
}

// ======================================
// Hook Functions Implementation
// ======================================

void (*old_Chat_BNM)(void *, BNM::Structures::Mono::String *);

void Chat_BNM(void *instance, BNM::Structures::Mono::String *message) {
    LOGI("Chat_BNM called: %s", message->str().c_str());

    old_Chat_BNM(instance, message);
}

void (*old_FixedUpdate_BNM)(void *);

void FixedUpdate_BNM(void *instance) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(now - lastTimeUpdate).count();
    auto elapsedHeal = duration_cast<std::chrono::milliseconds>(now - lastTimeHeal).count();

    if (elapsedHeal > MAX_TIME_HEAL_MS && isHealing) {
        isHealing = false;
    }

    void *serverVatPhamRois = nullptr;
    BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverVatPhamRois_Field.GetInfo(), &serverVatPhamRois);
    void *serverEnemy = nullptr;
    BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverEnemy_Field.GetInfo(), &serverEnemy);
    std::vector<void *> enemyVector = convertDictionaryToVector(serverEnemy);

    currentPosition = GetFieldValue<Vector3>(instance, "PositionMove", Vector3(0.0f, 0.0f, 0.0f));
    void *myPlayer = GetFieldValue<void *>(instance, "player", nullptr);
    void *myIdSocket = GetFieldValue<void *>(myPlayer, "IDSocket", nullptr);
    void *myPet = getMyPetAndFilterEnemy(myIdSocket, &enemyVector);
    int32_t myStatus = GetFieldValue<int>(myPet, "status", 0);

    if (isAutoFarm && elapsed > UPDATE_INTERVAL_MS) {
        lastTimeUpdate = now;

        std::string currentMapName = getCurrentNameMap();
        std::vector<std::string> mapInfo = splitString(listMap[mapTrainIndex], ",");

        if (myStatus == 0) {
            // Auto Healing
            if (isAutoHealing) {
                void *poke = GetFieldValue<void *>(myPet, "poke", nullptr);
                int currentHP = GetFieldValue<int>(poke, "CurHP", 0);
                int maxHP = GetFieldValue<int>(poke, "HP", 0);
                int currentMP = GetFieldValue<int>(poke, "CurMP", 0);
                int maxMP = GetFieldValue<int>(poke, "MP", 0);
                int hpPercent = (currentHP * 100) / maxHP;
                int mpPercent = (currentMP * 100) / maxMP;
                if (!isHealing && currentMapName != "MapMain" && poke != nullptr && (hpPercent <= healHPPercent || mpPercent <= healMPPercent)) {
                    isHealing = true;
                    changeMap(0);
                    lastTimeHeal = now;
                }
                if (isHealing && hpPercent == 100 && mpPercent == 100) {
                    isHealing = false;
                }
            }

            // Move to nearest enemy
            if (!isHealing) {
                if (currentMapName != mapInfo.at(1) && mapTrainIndex != 0) {
                    changeMap(mapTrainIndex);
                } else {
                    float minDistance = FLT_MAX;
                    Vector3 nearestEnemy = {0.0f, 0.0f, 0.0f};
                    for (const auto &charactor: enemyVector) {
                        int32_t status = GetFieldValue<int32_t>(charactor, "status", 0);
                        void *objBongDuoiChan = GetFieldValue<void *>(charactor, "objBongDuoiChan", nullptr);
                        Vector3 position = g_getPosition_Method[objBongDuoiChan]();

                        if (status == 0) {
                            float distance = calculateDistance(currentPosition, position);
                            if (distance < minDistance && distance > JOYSTICK_MIN_DISTANCE_MOVE) {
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
        } else if (myStatus == 1) {
            if (isAutoSkill) {
                // Use skill attack
                void *instanceUIPlayerMenuAttack = nullptr;
                BNM::PRIVATE_FieldUtils::GetStaticValue(g_UIPlayerMenuAttackInstance_Field.GetInfo(), &instanceUIPlayerMenuAttack);
                void *skillAttacks = GetFieldValue<void *>(instanceUIPlayerMenuAttack, "skillAttacks", nullptr);
                std::vector<void *> skillAttackVector = convertDictionaryToVector(skillAttacks);
                for (const auto &skillAttack: skillAttackVector) {
                    int turn = GetFieldValue<int>(skillAttack, "turn", 0);
                    if (turn <= 0) {
                        g_ClickItemSkill_Method[skillAttack]();
                        break;
                    }
                }
            }
            if (isAutoPickUp) {
                if (serverVatPhamRois != nullptr) {
                    std::vector<void *> vatPhamRoiVector = convertDictionaryToVector(serverVatPhamRois);
                    float minDistance = FLT_MAX;
                    Vector3 nearestItem = {0.0f, 0.0f, 0.0f};
                    for (const auto &vatPhamRoi: vatPhamRoiVector) {
                        void *transform = g_getTransform_Method[vatPhamRoi]();
                        Vector3 position = g_getPosition_Method[transform]();
                        LOGI("vatPhamRoi id: %s", GetFieldValue<BNM::Structures::Mono::String *>(vatPhamRoi, "ID", nullptr)->str().c_str());
                        float distance = calculateDistance(currentPosition, position);
                        if (distance < minDistance) {
                            minDistance = distance;
                            nearestItem = position;
                        }
                    }
                    if (minDistance != FLT_MAX) {
                        void *joystick = GetFieldValue<void *>(instance, "joystick", nullptr);
//                        moveTo(joystick, currentPosition, nearestItem);
                    }
                }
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
    g_serverEnemy_Field = GetField<void *>(networkClientClass, "serverEnemy");
    g_serverVatPhamRois_Field = GetField<void *>(networkClientClass, "serverVatPhamRois");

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

    BNM::Class componentClass("UnityEngine", "Component", unityEngineCore);
    g_getTransform_Method = GetMethodByName<void *>(componentClass, "get_transform", 0);

    BNM::Class transformClass("UnityEngine", "Transform", unityEngineCore);
    g_getPosition_Method = GetMethodByName<Vector3>(transformClass, "get_position", 0);

    BNM::Class UIPlayerMenuAttackClass("", "UIPlayerMenuAttack", assembly);
    g_UIPlayerMenuAttackInstance_Field = GetField<void *>(UIPlayerMenuAttackClass, "instance");

    BNM::Class itemUISkillAttackClass("", "ItemUISkillAttack", assembly);
    g_ClickItemSkill_Method = GetMethodByName<void>(itemUISkillAttackClass, "ClickItemSkill", 0);

    BNM::Class mapScenesManagerClass("", "MapScenesManager", assembly);
    g_mapScenesManagerInstance_Field = GetField<void *>(mapScenesManagerClass, "instance");
    g_LoadScene5_Method = GetMethodByName<void>(mapScenesManagerClass, "LoadScene", 5);
    g_GetMapCurrent_Method = GetMethodByName<void *>(mapScenesManagerClass, "GetMapCurrent", 0);

    BNM::Class objectClass("UnityEngine", "Object", unityEngineCore);
    g_get_name_Method = GetMethodByName<BNM::Structures::Mono::String *>(objectClass, "get_name", 0);

    BNM::Class localChat("", "LocalChat", assembly);
    auto chat_Method = localChat.GetMethod("Chat", 1);
    if (InvokeHook(chat_Method, Chat_BNM, old_Chat_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate success"));
    } else {
        LOGE(OBFUSCATE("BNM InvokeHook FixedUpdate failed"));
    }

    BNM::Class controlsClass("", "Controls", assembly);
    auto fixedUpdate_Method = controlsClass.GetMethod("FixedUpdate", 0);
    if (InvokeHook(fixedUpdate_Method, FixedUpdate_BNM, old_FixedUpdate_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate success"));
    } else {
        LOGE(OBFUSCATE("BNM InvokeHook FixedUpdate failed"));
    }
}
