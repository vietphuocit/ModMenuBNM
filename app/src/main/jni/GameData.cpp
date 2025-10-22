#include "GameData.h"
#include "BNMUtils.h"

// ======================================
// Global Variables Implementation
// ======================================

uintptr_t il2cppBase;
const int UPDATE_INTERVAL_MS = 200;
const float JOYSTICK_MIN_MAGNITUDE = 0.001f;
auto lastTimeUpdate = std::chrono::steady_clock::now();
Vector3 currentPosition;
bool isAutoFarm = false;
bool isAutoHealing = false;
bool isHealing = false;
bool isAutoPickUp = false;
bool isAutoSkill = false;
int healHPPercent = 50;
int healMPPercent = 50;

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

// PoolObjectManager Class
BNM::Field<void *> g_poolObjectManagerInstance_Field;
BNM::Method<void *> g_CreateMenuPlayer_Method;

// UIMenuPlayer Class
BNM::Method<void> g_SetInfo_Method;
BNM::Method<void> g_ClickHoiMau_Method;

// UIPlayerMenuAttack Class
BNM::Field<void *> g_UIPlayerMenuAttackInstance_Field;

// ItemUISkillAttack Class
BNM::Method<void> g_ClickItemSkill_Method;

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

// ======================================
// Hook Functions Implementation
// ======================================

void (*old_FixedUpdate_BNM)(void *);

void FixedUpdate_BNM(void *instance) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(now - lastTimeUpdate).count();

    void *serverEnemy = nullptr;
    BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverEnemy_Field.GetInfo(), &serverEnemy);
    std::vector<void *> enemyVector = convertDictionaryToVector(serverEnemy);

    currentPosition = GetFieldValue<Vector3>(instance, "PositionMove", Vector3(0.0f, 0.0f, 0.0f));
    void *myPlayer = GetFieldValue<void *>(instance, "player", nullptr);
    void *myIdSocket = GetFieldValue<void *>(myPlayer, "IDSocket", nullptr);
    void *myPet = getMyPetAndFilterEnemy(myIdSocket, &enemyVector);
    int32_t myStatus = GetFieldValue<int>(myPet, "status", 0);

    if (isAutoPickUp && elapsed > UPDATE_INTERVAL_MS) {
        lastTimeUpdate = now;
        void *serverVatPhamRois = nullptr;
        BNM::PRIVATE_FieldUtils::GetStaticValue(g_serverVatPhamRois_Field.GetInfo(),
                                                &serverVatPhamRois);

        if (serverVatPhamRois != nullptr) {
            std::vector<void *> vatPhamRoiVector = convertDictionaryToVector(serverVatPhamRois);
            for (const auto &vatPhamRoi: vatPhamRoiVector) {
                void *transform = g_getTransform_Method[vatPhamRoi]();
                Vector3 position = g_getPosition_Method[transform]();
                LOGI("Picking up item at position: x=%f, y=%f", position.x, position.y);
            }
        }
    }

    if (isAutoFarm && elapsed > UPDATE_INTERVAL_MS) {
        lastTimeUpdate = now;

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
                if (!isHealing && (hpPercent <= healHPPercent || mpPercent <= healMPPercent)) {
                    isHealing = true;
                    void *poolObjectManagerInstance = nullptr;
                    BNM::PRIVATE_FieldUtils::GetStaticValue(g_poolObjectManagerInstance_Field.GetInfo(), &poolObjectManagerInstance);
                    void *aniT = GetFieldValue<void *>(myPlayer, "aniT", nullptr);
                    void *UIMenuPlayerInstance = g_CreateMenuPlayer_Method[poolObjectManagerInstance](aniT);
                    g_SetInfo_Method[UIMenuPlayerInstance](true, myPlayer);
                    g_ClickHoiMau_Method[UIMenuPlayerInstance]();
                }
                if (isHealing && hpPercent == 100 && mpPercent == 100) {
                    isHealing = false;
                }
            }

            // Move to nearest enemy
            if (!isHealing) {
                float minDistance = FLT_MAX;
                Vector3 nearestEnemy = {0.0f, 0.0f, 0.0f};
                for (const auto &charactor: enemyVector) {
                    int32_t status = GetFieldValue<int32_t>(charactor, "status", 0);
                    void *objBongDuoiChan = GetFieldValue<void *>(charactor, "objBongDuoiChan", nullptr);
                    Vector3 position = g_getPosition_Method[objBongDuoiChan]();

                    if (status == 0) {
                        float distance = calculateDistance(currentPosition, position);
                        if (distance < minDistance && distance > 0.5f) {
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
        } else if (myStatus == 1 && isAutoSkill) {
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

    BNM::Class poolObjectManagerClass("", "PoolObjectManager", assembly);
    g_poolObjectManagerInstance_Field = GetField<void *>(poolObjectManagerClass, "instance");
    g_CreateMenuPlayer_Method =
            GetMethodByName<void *>(poolObjectManagerClass, "CreateMenuPlayer", 1);

    BNM::Class UIMenuPlayerClass("", "UIMenuPlayer", assembly);
    g_SetInfo_Method = GetMethodByName<void>(UIMenuPlayerClass, "SetInfo", 2);
    g_ClickHoiMau_Method = GetMethodByName<void>(UIMenuPlayerClass, "ClickHoiMau", 0);

    BNM::Class transformClass("UnityEngine", "Transform", unityEngineCore);
    g_getPosition_Method = GetMethodByName<Vector3>(transformClass, "get_position", 0);

    BNM::Class UIPlayerMenuAttackClass("", "UIPlayerMenuAttack", assembly);
    g_UIPlayerMenuAttackInstance_Field = GetField<void *>(UIPlayerMenuAttackClass, "instance");

    BNM::Class itemUISkillAttackClass("", "ItemUISkillAttack", assembly);
    g_ClickItemSkill_Method = GetMethodByName<void>(itemUISkillAttackClass, "ClickItemSkill", 0);

    BNM::Class controlsClass("", "Controls", assembly);
    auto fixedUpdate_Method = controlsClass.GetMethod("FixedUpdate", 0);
    if (InvokeHook(fixedUpdate_Method, FixedUpdate_BNM, old_FixedUpdate_BNM)) {
        LOGI(OBFUSCATE("BNM InvokeHook FixedUpdate success"));
    } else {
        LOGE(OBFUSCATE("BNM InvokeHook FixedUpdate failed"));
    }
}
