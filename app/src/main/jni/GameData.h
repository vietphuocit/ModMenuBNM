#pragma once

#include <vector>
#include <chrono>
#include <unistd.h>
#include "Includes/Logger.h"
#include "ByNameModding/include/BNM/Class.hpp"
#include "ByNameModding/include/BNM/Method.hpp"
#include "ByNameModding/include/BNM/Field.hpp"
#include "ByNameModding/include/BNM/UnityStructures.hpp"
#include "ByNameModding/src/private/Internals.hpp"

// ======================================
// Type Definitions
// ======================================
#define Vector3 BNM::Structures::Unity::Vector3
#define Vector2 BNM::Structures::Unity::Vector2

// ======================================
// Game Structures
// ======================================

struct JoystickDirection {
    float horizontal;
    float vertical;
};

// ======================================
// Global Variables
// ======================================

// Game State
extern uintptr_t il2cppBase;
extern const int UPDATE_INTERVAL_MS;
extern const float JOYSTICK_MIN_MAGNITUDE;
extern Vector3 currentPosition;
extern bool isAutoFarm;
extern bool isAutoHealing;
extern bool isHealing;
extern bool isAutoPickUp;
extern bool isAutoSkill;
extern int healHPPercent;
extern int healMPPercent;
extern std::vector<std::string> listMap;
extern int mapTrainIndex;

// ======================================
// BNM Fields and Methods
// ======================================

// NetworkClient Class
extern BNM::Field<void *> g_serverEnemy_Field;
extern BNM::Field<void *> g_serverVatPhamRois_Field;

// Component Class
extern BNM::Method<void *> g_getTransform_Method;

// Transform Class
extern BNM::Method<Vector3> g_getPosition_Method;

// Dictionary`2 Class
extern BNM::Method<int> g_get_Count_Method;
extern BNM::Method<void *> g_get_Keys_Method;
extern BNM::Method<void *> g_get_Item_Method;

// KeyCollection Class
extern BNM::Method<void> g_CopyTo_Method;

// System::String Class
extern BNM::Method<bool> g_Equals_Method;

// PoolObjectManager Class
extern BNM::Field<void *> g_poolObjectManagerInstance_Field;
extern BNM::Method<void *> g_CreateMenuPlayer_Method;

// UIMenuPlayer Class
extern BNM::Method<void> g_SetInfo_Method;
extern BNM::Method<void> g_ClickHoiMau_Method;

// UIPlayerMenuAttack Class
extern BNM::Field<void *> g_UIPlayerMenuAttackInstance_Field;

// ItemUISkillAttack Class
extern BNM::Method<void> g_ClickItemSkill_Method;

// MapScenesManager Class
extern BNM::Method<void> g_LoadScene5_Method;
extern BNM::Method<void *> g_GetMapCurrent_Method;
extern BNM::Field<void *> g_mapScenesManagerInstance_Field;

// Object Class
extern BNM::Method<BNM::Structures::Mono::String *> g_get_name_Method;

// ======================================
// Function Declarations
// ======================================

// Game Logic Functions
float calculateDistance(const Vector3 pos1, const Vector3 pos2);

JoystickDirection calculateJoystickDirection(const Vector3 pos1, const Vector3 pos2);

void moveTo(void *joystick, Vector3 pos1, Vector3 pos2);

std::vector<void *> convertDictionaryToVector(void *dictionary);

std::vector<std::string> splitString(const std::string &s, const std::string &delimiter);

void changeMap(int mapIndex);

std::string getCurrentNameMap();

// Hook Functions
void FixedUpdate_BNM(void *instance);

extern void (*old_FixedUpdate_BNM)(void *);

// BNM Initialization
void OnBNMLoaded();
