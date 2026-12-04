#pragma once
// HANYA UNTUK DEMO BAGIAN B.
// Isinya gabungan struct yang dipakai b_bridge.cpp:
//   - PomodoroState, SensorEvent, DisplayPomodoro: dari events.h Bagian A
//   - DisplayNetStatus: dari events.h Bagian C (yang benar-benar dikirim meshTask)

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

constexpr uint8_t kNameLen = 12;
constexpr uint8_t kRoomLen = 8;

// qSensor: sensorTask -> pomodoroTask
struct SensorEvent
{
    bool present = false;
};

// qUi: pomodoroTask -> outputTask
struct DisplayPomodoro
{
    PomodoroState state = PomodoroState::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kNameLen] = {0};
    char room[kRoomLen] = {0};
};

// qDisplay: meshTask -> outputTask
struct DisplayNetStatus
{
    bool meshConnected = false;
    bool mqttConnected = false;
    uint8_t onlinePeers = 0;
    DisplayNetStatus() = default;
    DisplayNetStatus(bool mesh, bool mqtt, uint8_t peers)
        : meshConnected(mesh), mqttConnected(mqtt), onlinePeers(peers) {}
};
