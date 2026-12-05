// identity & hardware pinmap (Bagian A)
#pragma once

#if __has_include("unified_config.h")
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
#define DEFAULT_ROOM "room-1" // default room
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
#define MQTT_HOST "SET_MQTT_HOST" // ganti ke IP LAN laptop broker Mosquitto
#endif

#ifdef UNIFIED_MQTT_PORT
#define MQTT_PORT UNIFIED_MQTT_PORT
#else
#define MQTT_PORT 1883
#endif

#ifdef UNIFIED_MQTT_USER
#define MQTT_USER UNIFIED_MQTT_USER
#else
#define MQTT_USER "deskmate_root"
#endif

#ifdef UNIFIED_MQTT_PASS
#define MQTT_PASS UNIFIED_MQTT_PASS
#else
#define MQTT_PASS "SET_MQTT_PASSWORD"
#endif

// pomodoro
// Durasi fase dalam detik (build debug *_debug menimpa UNIFIED_*_SEC)
#ifdef UNIFIED_FOCUS_SEC
#define FOCUS_SEC UNIFIED_FOCUS_SEC
#else
#define FOCUS_SEC (25 * 60)
#endif

#ifdef UNIFIED_SHORT_BREAK_SEC
#define SHORT_BREAK_SEC UNIFIED_SHORT_BREAK_SEC
#else
#define SHORT_BREAK_SEC (5 * 60)
#endif

#ifdef UNIFIED_LONG_BREAK_SEC
#define LONG_BREAK_SEC UNIFIED_LONG_BREAK_SEC
#else
#define LONG_BREAK_SEC (15 * 60)
#endif

#ifdef UNIFIED_SESSIONS_PER_LONG
#define SESSIONS_PER_LONG UNIFIED_SESSIONS_PER_LONG
#else
#define SESSIONS_PER_LONG 4
#endif

#ifdef UNIFIED_ABSENT_TIMEOUT_S
#define ABSENT_TIMEOUT_S UNIFIED_ABSENT_TIMEOUT_S
#else
#define ABSENT_TIMEOUT_S 60 // pause otomatis 60s
#endif

#ifdef UNIFIED_HEARTBEAT_MS
#define HEARTBEAT_MS UNIFIED_HEARTBEAT_MS
#else
#define HEARTBEAT_MS 5000
#endif

// pinmap (ESP32 DevKit V1, semua tombol memakai INPUT_PULLUP internal)
#define PIN_BTN_1 25 // tombol 1: start / pause / resume (tekan singkat)
#define PIN_BTN_2 26 // tombol 2: reset (tekan lama 2 detik)
#define PIN_BTN_3 27 // tombol 3: pilih/pratinjau room berikutnya (singkat: pratinjau, tahan 2s: konfirmasi)
#define PIN_BTN_4 33 // tombol 4: set room / konfirmasi pindah room (tekan singkat saat pratinjau)
#define PIN_LD2410_RX 16
#define PIN_LD2410_TX 17
#define PIN_BUZZER 18
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
