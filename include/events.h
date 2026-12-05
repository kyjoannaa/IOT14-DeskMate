#pragma once
// Kontrak data terpadu antar-bagian: A (FSM/Tombol), B (Sensor/OLED/Buzzer), C (Mesh/MQTT)
#include <stdint.h>

enum class PomodoroState : uint8_t
{
    Idle = 0,
    Focus,
    ShortBreak,
    LongBreak,
    PausedManual,
    PausedAbsent
};

// Event keluar ke jaringan (Bagian A -> Bagian C via qNetOut)
enum class NetEventType : uint8_t
{
    Heartbeat = 0,
    StateChange,
    PresenceChange,
    SessionDone
};

// Sumber kontrol tunggal (Tombol fisik Bagian A & MQTT Bagian C -> qCmd)
enum class CmdType : uint8_t
{
    None = 0,
    Start,
    Pause,
    Resume,
    Reset,
    SetRoom,
    Toggle,
    RoomNext,    // Tombol 3 singkat: pratinjau room berikutnya
    RoomPrev,    // Tombol 4 singkat: pratinjau room sebelumnya
    RoomConfirm  // Tombol 3/4 tahan 2 detik: konfirmasi room yang dipratinjau
};

constexpr uint8_t kNameLen = 16; // cukup untuk "<6-char>#<4-hex>" (11 char + NUL)
constexpr uint8_t kRoomLen = 16; // cukup untuk "room-1" dst.

inline const char *stateName(PomodoroState s)
{
    switch (s)
    {
    case PomodoroState::Idle:
        return "IDLE";
    case PomodoroState::Focus:
        return "FOCUS";
    case PomodoroState::ShortBreak:
        return "SHORT_BREAK";
    case PomodoroState::LongBreak:
        return "LONG_BREAK";
    case PomodoroState::PausedManual:
        return "PAUSED_MANUAL";
    case PomodoroState::PausedAbsent:
        return "PAUSED_ABSENT";
    }
    return "UNKNOWN";
}

// qSensor (Bagian B -> Bagian A)
struct SensorEvent
{
    bool present = false;
};

// qNetOut (Bagian A -> Bagian C)
struct NetOutEvent
{
    NetEventType type = NetEventType::Heartbeat;
    PomodoroState state = PomodoroState::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kNameLen] = {0};
    char room[kRoomLen] = {0};
};

// qCmd (Bagian A buttonTask & Bagian C meshTask -> Bagian A pomodoroTask)
struct CmdEvent
{
    CmdType cmd = CmdType::None;
    uint16_t argSec = 0;       // durasi custom (opsional)
    char room[kRoomLen] = {0}; // argumen nama room untuk SetRoom
};

// qUi (Bagian A -> Bagian B outputTask)
struct DisplayPomodoro
{
    PomodoroState state = PomodoroState::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kNameLen] = {0};
    char room[kRoomLen] = {0};
    char previewRoom[kRoomLen] = {0}; // terisi saat pratinjau ganti room aktif
};

// qNetStatus (Bagian C -> Bagian B outputTask): jumlah teman online di room yang sama
struct DisplayNetStatus
{
    bool meshConnected = false;
    bool mqttConnected = false;
    uint8_t onlinePeers = 0;
    DisplayNetStatus() = default;
    DisplayNetStatus(bool mesh, bool mqtt, uint8_t peers)
        : meshConnected(mesh), mqttConnected(mqtt), onlinePeers(peers) {}
};
