#pragma once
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

// event type ke qNetOut
enum class NetEventType : uint8_t
{
    Heartbeat = 0,
    StateChange,
    PresenceChange,
    SessionDone
};

enum class CmdType : uint8_t
{
    None = 0,
    Start,
    Pause,
    Resume,
    Reset,
    SetRoom,
    Toggle,
    RoomNext
};


constexpr uint8_t kNameLen = 12; 
constexpr uint8_t kRoomLen = 8;
constexpr uint8_t kMaxPeers = 4;

// name state in json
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

// qSensor
struct SensorEvent
{
    bool present = false;
};

// qNetOut
struct NetOutEvent
{
    NetEventType type = NetEventType::Heartbeat;
    PomodoroState state = PomodoroState::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kNameLen] = {0};
    char room[kRoomLen] = {0};
};

// qCmd
struct CmdEvent
{
    CmdType cmd = CmdType::None;
    uint16_t argSec = 0;       // custom duration
    char room[kRoomLen] = {0}; // u set room
};

// qUi
// self status
struct DisplayPomodoro
{
    PomodoroState state = PomodoroState::Idle;
    uint16_t remSec = 0;
    bool present = false;
    char name[kNameLen] = {0};
    char room[kRoomLen] = {0};
};

// qNetStatus
// other deskmate status
struct PeerLite
{
    char name[kNameLen] = {0};
    PomodoroState state = PomodoroState::Idle;
    bool online = false;
};

struct DisplayNetStatus
{
    bool meshConnected = false;
    bool mqttConnected = false;
    uint8_t peerCount = 0; 
    PeerLite peers[kMaxPeers];
};
