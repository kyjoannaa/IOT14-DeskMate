// identity
#pragma once

#if __has_include("../../include/unified_config.h")
#include "../../include/unified_config.h"
#elif __has_include("unified_config.h")
#include "unified_config.h"
#endif

// identitas deskmate
#ifdef UNIFIED_DEVICE_NAME
#define DEVICE_NAME UNIFIED_DEVICE_NAME
#else
#define DEVICE_NAME "finpro"  // default name, max 6 char
#endif

#ifdef UNIFIED_DEFAULT_ROOM
#define DEFAULT_ROOM UNIFIED_DEFAULT_ROOM
#else
#define DEFAULT_ROOM "room-1" // default room, max 7 char
#endif

#ifdef UNIFIED_ROOM_LIST
#define ROOM_LIST UNIFIED_ROOM_LIST
#else
#define ROOM_LIST {"room-1", "room-2", "room-3"}
#endif

// mesh
#ifdef UNIFIED_MESH_PREFIX
#define MESH_PREFIX UNIFIED_MESH_PREFIX
#else
#define MESH_PREFIX "DeskmateMesh"
#endif

#ifdef UNIFIED_MESH_PASSWORD
#define MESH_PASSWORD UNIFIED_MESH_PASSWORD
#else
#define MESH_PASSWORD "SET_MESH_PASSWORD"
#endif

#ifdef UNIFIED_MESH_PORT
#define MESH_PORT UNIFIED_MESH_PORT
#else
#define MESH_PORT 5555
#endif

// mqtt
#ifdef UNIFIED_MQTT_HOST
#define MQTT_HOST UNIFIED_MQTT_HOST
#else
#define MQTT_HOST "SET_MQTT_HOST" // need to be changed ke ip laptop
#endif

#ifdef UNIFIED_MQTT_PORT
#define MQTT_PORT UNIFIED_MQTT_PORT
#else
#define MQTT_PORT 1883
#endif

#ifdef UNIFIED_MQTT_USER
#define MQTT_USER UNIFIED_MQTT_USER
#else
#define MQTT_USER "SET_MQTT_USER"
#endif

#ifdef UNIFIED_MQTT_PASS
#define MQTT_PASS UNIFIED_MQTT_PASS
#else
#define MQTT_PASS "SET_MQTT_PASSWORD"
#endif

// pomodoro
#define FOCUS_MIN 25
#define SHORT_BREAK_MIN 5
#define LONG_BREAK_MIN 15
#define SESSIONS_PER_LONG 4
#define ABSENT_TIMEOUT_S 60 // pause otomatis 60s
#ifdef UNIFIED_HEARTBEAT_MS
#define HEARTBEAT_MS UNIFIED_HEARTBEAT_MS
#else
#define HEARTBEAT_MS 5000
#endif

// pinmap
#define PIN_BTN_1 25 // u start, pause, cont
#define PIN_BTN_2 26 // u reset
#define PIN_BTN_3 27 // u pindah room
#define PIN_LD2410_RX 16
#define PIN_LD2410_TX 17
#define PIN_BUZZER 18
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
