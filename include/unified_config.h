#pragma once

// ============================================================================
// Deskmate Unified Configuration (Single Source of Truth - Non-Destructive)
// ----------------------------------------------------------------------------
// Semua bagian (Bagian A: config.h, Bagian B: config_b.h,
// Bagian C: net_config.h / net_config.example.h, serta Bagian D: Node-RED)
// mengambil nilai key-value dari header ini TANPA mengubah nama variabel/macro
// lokal di masing-masing modul.
//
// Untuk mengisi kredensial Wi-Fi / Mesh / MQTT secara lokal tanpa commit ke Git:
//   salin `include/unified_secrets.example.h` -> `include/unified_secrets.h`
// ============================================================================

#if __has_include("unified_secrets.h")
#include "unified_secrets.h"
#endif

// --- Role Flag Bridge (Non-Destructive Alias: NODE_ROOT <-> ROLE_ROOT) ------
#if defined(NODE_ROOT) && !defined(ROLE_ROOT)
#define ROLE_ROOT 1
#elif defined(ROLE_ROOT) && !defined(NODE_ROOT)
#define NODE_ROOT 1
#endif

// --- Identity & Room (Bagian A & C) -----------------------------------------
#ifndef UNIFIED_DEVICE_NAME
#define UNIFIED_DEVICE_NAME "finpro"
#endif

#ifndef UNIFIED_DEFAULT_ROOM
#define UNIFIED_DEFAULT_ROOM "room-1"
#endif

#ifndef UNIFIED_ROOM_LIST
#define UNIFIED_ROOM_LIST {"room-1", "room-2", "room-3"}
#endif

// --- Mesh Configuration (Bagian C) ------------------------------------------
#ifndef UNIFIED_MESH_PREFIX
#define UNIFIED_MESH_PREFIX "DeskmateMesh"
#endif

#ifndef UNIFIED_MESH_PASSWORD
#define UNIFIED_MESH_PASSWORD "SET_MESH_PASSWORD"
#endif

#ifndef UNIFIED_MESH_PORT
#define UNIFIED_MESH_PORT 5555
#endif

#ifndef UNIFIED_MESH_CHANNEL
#define UNIFIED_MESH_CHANNEL 1
#endif

// --- Wi-Fi Uplink (Root Only, 2.4 GHz; SSID juga dibaca Buddy utk scan ch) --
#ifndef UNIFIED_WIFI_SSID
#define UNIFIED_WIFI_SSID "SET_WIFI_SSID"
#endif

#ifndef UNIFIED_WIFI_PASS
#define UNIFIED_WIFI_PASS "SET_WIFI_PASSWORD"
#endif

// --- MQTT Broker (Root Only, sinkron dengan Bagian D mosquitto.conf) --------
#ifndef UNIFIED_MQTT_HOST
#define UNIFIED_MQTT_HOST "SET_MQTT_HOST"
#endif

#ifndef UNIFIED_MQTT_PORT
#define UNIFIED_MQTT_PORT 1883
#endif

#ifndef UNIFIED_MQTT_USER
#define UNIFIED_MQTT_USER "deskmate_root"
#endif

#ifndef UNIFIED_MQTT_PASS
#define UNIFIED_MQTT_PASS "SET_MQTT_PASSWORD"
#endif

// --- MQTT Topics (Sesuai README.md & Bagian D flow-deskmate.json) -----------
#ifndef UNIFIED_TOPIC_PREFIX
#define UNIFIED_TOPIC_PREFIX "deskmate"
#endif

// Subscribe wildcard agar menangkap deskmate/<room>/<id>/cmd dari Node-RED
#ifndef UNIFIED_TOPIC_CMD_SUB
#define UNIFIED_TOPIC_CMD_SUB "deskmate/+/+/cmd"
#endif

// Topik LWT & status hidup Root (memicu cascade offline di Node-RED Bagian D)
#ifndef UNIFIED_TOPIC_ROOT_STATUS
#define UNIFIED_TOPIC_ROOT_STATUS "deskmate/system/root/status"
#endif

// --- Pomodoro (Bagian A) ----------------------------------------------------
// Durasi fase dalam detik. Build debug (env *_debug) menimpa nilai ini lewat
// build_flags: fokus 30 s, istirahat pendek 5 s, istirahat panjang 10 s.
#ifndef UNIFIED_FOCUS_SEC
#define UNIFIED_FOCUS_SEC (25 * 60)
#endif

#ifndef UNIFIED_SHORT_BREAK_SEC
#define UNIFIED_SHORT_BREAK_SEC (5 * 60)
#endif

#ifndef UNIFIED_LONG_BREAK_SEC
#define UNIFIED_LONG_BREAK_SEC (15 * 60)
#endif

#ifndef UNIFIED_SESSIONS_PER_LONG
#define UNIFIED_SESSIONS_PER_LONG 4
#endif

// Jeda otomatis setelah tidak hadir selama ini (detik)
#ifndef UNIFIED_ABSENT_TIMEOUT_S
#define UNIFIED_ABSENT_TIMEOUT_S 60
#endif

// --- Timing & Buffers (Sesuai README.md) ------------------------------------
#ifndef UNIFIED_HEARTBEAT_MS
#define UNIFIED_HEARTBEAT_MS 5000
#endif

#ifndef UNIFIED_SWEEP_INTERVAL_MS
#define UNIFIED_SWEEP_INTERVAL_MS 1000
#endif

#ifndef UNIFIED_PEER_TIMEOUT_MS
#define UNIFIED_PEER_TIMEOUT_MS 15000
#endif

#ifndef UNIFIED_MQTT_RETRY_MS
#define UNIFIED_MQTT_RETRY_MS 3000
#endif

#ifndef UNIFIED_RING_BUFFER_CAP
#define UNIFIED_RING_BUFFER_CAP 32
#endif

// --- Sensor, Buzzer & Power Management (Bagian B) ---------------------------
// Modul buzzer 3-pin low-level trigger (PNP), VCC modul WAJIB ke 3V3 (bukan 5V).
// Ganti ke HIGH jika memakai buzzer mentah + transistor NPN.
#ifndef UNIFIED_BUZZER_ON_LEVEL
#define UNIFIED_BUZZER_ON_LEVEL LOW
#endif

#ifndef UNIFIED_PRESENCE_MAX_CM
#define UNIFIED_PRESENCE_MAX_CM 120
#endif

#ifndef UNIFIED_PRESENCE_ON_MS
#define UNIFIED_PRESENCE_ON_MS 1000
#endif

#ifndef UNIFIED_PRESENCE_OFF_MS
#define UNIFIED_PRESENCE_OFF_MS 3000
#endif

// 5 menit tidak hadir -> mode hemat daya (CPU 80 MHz, OLED off, polling 1s)
#ifndef UNIFIED_POWER_IDLE_MS
#define UNIFIED_POWER_IDLE_MS (5UL * 60UL * 1000UL)
#endif

#ifndef UNIFIED_POWER_SCALE_CPU
#ifdef ROLE_ROOT
#define UNIFIED_POWER_SCALE_CPU 0
#else
#define UNIFIED_POWER_SCALE_CPU 1
#endif
#endif

#ifndef UNIFIED_SENSOR_DEBUG
#define UNIFIED_SENSOR_DEBUG 0
#endif

#ifndef UNIFIED_DEBUG_STACK
#define UNIFIED_DEBUG_STACK 0
#endif
