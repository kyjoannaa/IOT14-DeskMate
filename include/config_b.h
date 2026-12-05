#pragma once
// Konfigurasi Bagian B: sensor, tampilan, buzzer, dan mode hemat daya.
// Menarik nilai default dari unified_config.h dan config.h (Single Source of Truth),
// namun tetap memakai #ifndef supaya bisa ditimpa via build_flags saat debug.

#if __has_include("unified_config.h")
#include "unified_config.h"
#endif
#if __has_include("config.h")
#include "config.h"
#endif

// ---------- Pin ----------
#ifndef PIN_LD2410_RX
#define PIN_LD2410_RX 16 // RX2 ESP32, disambung ke pin TX LD2410C
#endif
#ifndef PIN_LD2410_TX
#define PIN_LD2410_TX 17 // TX2 ESP32, disambung ke pin RX LD2410C
#endif
#ifndef PIN_BUZZER
#define PIN_BUZZER 18
#endif
#ifndef PIN_I2C_SDA
#define PIN_I2C_SDA 21
#endif
#ifndef PIN_I2C_SCL
#define PIN_I2C_SCL 22
#endif

// Level pin saat buzzer bunyi. HIGH untuk rangkaian transistor NPN.
// Banyak modul buzzer 3 pin justru aktif LOW, ganti UNIFIED_BUZZER_ON_LEVEL ke LOW kalau begitu.
#ifndef BUZZER_ON_LEVEL
#ifdef UNIFIED_BUZZER_ON_LEVEL
#define BUZZER_ON_LEVEL UNIFIED_BUZZER_ON_LEVEL
#else
#define BUZZER_ON_LEVEL HIGH
#endif
#endif

// Unit tanpa buzzer: build dengan -DNO_BUZZER (env *_nobuzzer).
// Pin buzzer tidak disentuh sama sekali; notifikasi sesi selesai tetap muncul sebagai toast di OLED.
#ifndef HAS_BUZZER
#ifdef NO_BUZZER
#define HAS_BUZZER 0
#else
#define HAS_BUZZER 1
#endif
#endif

// ---------- LD2410C ----------
#ifndef LD2410_BAUD
#define LD2410_BAUD 256000 // baud bawaan
#endif
// Buffer RX UART. Sensor mengirim sekitar 10 frame/detik x 23 byte.
// Saat mode hemat kita membaca tiap 1 detik, jadi butuh > 230-460 byte (aman di 1024).
#ifndef LD2410_RX_BUF
#define LD2410_RX_BUF 1024
#endif

// Distance gate: target lebih jauh dari ini dianggap "tidak di meja".
#ifndef PRESENCE_MAX_CM
#ifdef UNIFIED_PRESENCE_MAX_CM
#define PRESENCE_MAX_CM UNIFIED_PRESENCE_MAX_CM
#else
#define PRESENCE_MAX_CM 120
#endif
#endif

// Debounce kehadiran berbasis waktu.
#ifndef PRESENCE_ON_MS
#ifdef UNIFIED_PRESENCE_ON_MS
#define PRESENCE_ON_MS UNIFIED_PRESENCE_ON_MS
#else
#define PRESENCE_ON_MS 1000 // harus terdeteksi terus 1 detik baru dianggap hadir
#endif
#endif
#ifndef PRESENCE_OFF_MS
#ifdef UNIFIED_PRESENCE_OFF_MS
#define PRESENCE_OFF_MS UNIFIED_PRESENCE_OFF_MS
#else
#define PRESENCE_OFF_MS 3000 // harus hilang terus 3 detik baru dianggap pergi
#endif
#endif

// Periode sampling sensorTask.
#ifndef SENSOR_PERIOD_MS
#define SENSOR_PERIOD_MS 500
#endif
#ifndef SENSOR_PERIOD_LOW_MS
#define SENSOR_PERIOD_LOW_MS 1000
#endif

// ---------- Mode hemat daya ----------
// Masuk mode hemat setelah tidak hadir dan tidak ada aktivitas selama ini.
#ifndef POWER_IDLE_MS
#ifdef UNIFIED_POWER_IDLE_MS
#define POWER_IDLE_MS UNIFIED_POWER_IDLE_MS
#else
#define POWER_IDLE_MS (5UL * 60UL * 1000UL)
#endif
#endif
// Turunkan frekuensi CPU saat mode hemat. Set 0 kalau mesh jadi tidak stabil.
#ifndef POWER_SCALE_CPU
#ifdef UNIFIED_POWER_SCALE_CPU
#define POWER_SCALE_CPU UNIFIED_POWER_SCALE_CPU
#else
#define POWER_SCALE_CPU 1
#endif
#endif
#ifndef POWER_CPU_NORMAL_MHZ
#define POWER_CPU_NORMAL_MHZ 240
#endif
#ifndef POWER_CPU_LOW_MHZ
#define POWER_CPU_LOW_MHZ 80 // batas bawah yang masih aman untuk Wi-Fi/mesh
#endif

// ---------- Tampilan ----------
// Durasi tiap fase, untuk progress bar. Ikut config.h tim kalau ada.
#ifndef UI_SESSIONS_PER_LONG
#ifdef SESSIONS_PER_LONG
#define UI_SESSIONS_PER_LONG SESSIONS_PER_LONG
#else
#define UI_SESSIONS_PER_LONG 4
#endif
#endif
#ifndef UI_FOCUS_SEC
#ifdef FOCUS_MIN
#define UI_FOCUS_SEC (FOCUS_MIN * 60)
#else
#define UI_FOCUS_SEC (25 * 60)
#endif
#endif
#ifndef UI_SHORT_SEC
#ifdef SHORT_BREAK_MIN
#define UI_SHORT_SEC (SHORT_BREAK_MIN * 60)
#else
#define UI_SHORT_SEC (5 * 60)
#endif
#endif
#ifndef UI_LONG_SEC
#ifdef LONG_BREAK_MIN
#define UI_LONG_SEC (LONG_BREAK_MIN * 60)
#else
#define UI_LONG_SEC (15 * 60)
#endif
#endif

// ---------- Debug ----------
#ifndef SENSOR_DEBUG
#ifdef UNIFIED_SENSOR_DEBUG
#define SENSOR_DEBUG UNIFIED_SENSOR_DEBUG
#else
#define SENSOR_DEBUG 0 // 1 = cetak jarak & energi tiap sampel ke Serial
#endif
#endif
#ifndef DEBUG_STACK
#ifdef UNIFIED_DEBUG_STACK
#define DEBUG_STACK UNIFIED_DEBUG_STACK
#else
#define DEBUG_STACK 0 // 1 = cetak stack high-water mark tiap 30 detik
#endif
#endif
