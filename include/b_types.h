#pragma once
// Tipe data internal Bagian B. Sengaja TIDAK memakai struct dari events.h tim,
// supaya logika B (tracker, tampilan, test) tidak ikut rusak kalau kontrak tim
// berubah. Konversi dari struct tim ada di satu tempat: b_bridge.cpp.

#include <stdint.h>

// Fase yang dikenal tampilan. Lebih rinci dari enum tim mana pun, jadi enum
// versi A (6 state) maupun versi C (4 state) sama-sama bisa dipetakan ke sini.
enum class UiPhase : uint8_t
{
    Idle = 0,
    Focus,
    ShortBreak,
    LongBreak,
    PausedManual,
    PausedAbsent
};

// Ukuran dibuat cukup besar untuk kedua versi kontrak (A: 12/8, C: 24/16).
constexpr uint8_t kUiNameLen = 24;
constexpr uint8_t kUiRoomLen = 16;

// Status diri sendiri (asal: snapshot pomodoroTask milik Bagian A).
struct SelfView
{
    UiPhase phase = UiPhase::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kUiNameLen] = {0};
    char room[kUiRoomLen] = {0};
    char previewRoom[kUiRoomLen] = {0};
};

// Status jaringan (asal: meshTask milik Bagian C).
struct NetView
{
    bool meshOk = false;
    bool mqttOk = false;
    uint8_t onlinePeers = 0;
};

// Pesan singkat yang muncul beberapa detik di atas layar utama.
enum class UiToast : uint8_t
{
    None = 0,
    FocusDone,   // "Sesi selesai, istirahat"
    BreakDone,   // "Istirahat selesai, fokus lagi"
    RoomChanged  // "Pindah ke room-2"
};
