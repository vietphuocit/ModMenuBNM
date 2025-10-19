#pragma once

#include "Includes/Logger.h"
#include "ByNameModding/include/BNM/Class.hpp"
#include "ByNameModding/include/BNM/Method.hpp"
#include "ByNameModding/include/BNM/Field.hpp"
#include "ByNameModding/include/BNM/UnityStructures.hpp"

// ======================================
// Type Definitions
// ======================================
#define Object BNM::IL2CPP::Il2CppObject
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
extern bool isAutoPickUp;
extern int healHPPercent;
extern int healMPPercent;
extern void *UIMenuPlayer;

// ======================================
// BNM Fields and Methods
// ======================================

// NetworkClient Class
extern BNM::Field<Object> g_serverEnemy_Field;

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

// ======================================
// Function Declarations
// ======================================

// Game Logic Functions
float calculateDistance(const Vector3 pos1, const Vector3 pos2);

JoystickDirection calculateJoystickDirection(const Vector3 pos1, const Vector3 pos2);

void moveTo(void *joystick, Vector3 pos1, Vector3 pos2);

// Hook Functions
void FixedUpdate_BNM(Object *instance);

extern void (*old_FixedUpdate_BNM)(Object *);

// BNM Initialization
void OnBNMLoaded();
