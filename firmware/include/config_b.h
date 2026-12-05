#pragma once
// Konfigurasi Bagian B: sensor, tampilan, buzzer, dan mode hemat daya.
// Semua nilai memakai #ifndef supaya bisa ditimpa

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
// Banyak modul buzzer 3 pin justru aktif LOW, ganti ke LOW kalau begitu.
#ifndef BUZZER_ON_LEVEL
#define BUZZER_ON_LEVEL HIGH
#endif

// ---------- LD2410C ----------
#ifndef LD2410_BAUD
#define LD2410_BAUD 256000 // baud bawaan
#endif
// Buffer RX UART. Sensor mengirim sekitar 10 frame/detik x 23 byte.
// Saat mode hemat kita baru membaca tiap 2 detik, jadi butuh > 460 byte.
#ifndef LD2410_RX_BUF
#define LD2410_RX_BUF 1024
#endif

// Distance gate: target lebih jauh dari ini dianggap "tidak di meja".
// Atur setelah melihat log SENSOR_DEBUG saat duduk dan saat pergi.
#ifndef PRESENCE_MAX_CM
#define PRESENCE_MAX_CM 120
#endif

// Debounce kehadiran berbasis waktu.
#ifndef PRESENCE_ON_MS
#define PRESENCE_ON_MS 1000 // harus terdeteksi terus 1 detik baru dianggap hadir
#endif
#ifndef PRESENCE_OFF_MS
#define PRESENCE_OFF_MS 3000 // harus hilang terus 3 detik baru dianggap pergi
#endif

// Periode sampling sensorTask.
#ifndef SENSOR_PERIOD_MS
#define SENSOR_PERIOD_MS 500
#endif
#ifndef SENSOR_PERIOD_LOW_MS
#define SENSOR_PERIOD_LOW_MS 2000
#endif

// ---------- Mode hemat daya ----------
// Masuk mode hemat setelah tidak hadir dan tidak ada aktivitas selama ini.
#ifndef POWER_IDLE_MS
#define POWER_IDLE_MS (5UL * 60UL * 1000UL)
#endif
// Turunkan frekuensi CPU saat mode hemat. Set 0 kalau mesh jadi tidak stabil.
#ifndef POWER_SCALE_CPU
#define POWER_SCALE_CPU 1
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
#define SENSOR_DEBUG 0 // 1 = cetak jarak & energi tiap sampel ke Serial
#endif
#ifndef DEBUG_STACK
#define DEBUG_STACK 0 // 1 = cetak stack high-water mark tiap 30 detik
#endif
