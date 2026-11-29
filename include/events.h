//struktur buat jaga jaga ke bagian nirmala 
#pragma once 
#include <stdint.h>


//kita disini pake enum class aj biar lebih aman.
enum class PomodoroState : uint8_t{
    Idle = 0, 
    Work,
    Paused,
    Break
};

enum class NetEventType : uint8_t{
    Heartbeat = 0, 
    StateChange, 
    PresenceChange
};

enum class CmdType : uint8_t{
    None = 0, 
    Start, 
    Pause, 
    Resume, 
    Reset
};

//disini kode  bagian a dan b pada pembagian, bakal lewat queueNet Out
struct NetOutEvent{
    NetEventType type = NetEventType::Heartbeat; 
    PomodoroState state = PomodoroState::Idle; 
    uint16_t remSec = 0; 
    bool present = true; 
    char room[16] = "roomA";
};
//dari gw kode C, bakal masuk ke A, lewat queue CmdIn
struct RemoteCmdEvent{
    CmdType cmd = CmdType::None; 
    uint16_t argSec =  0; //durasi custom
    RemoteCmdEvent() = default;
    RemoteCmdEvent(CmdType command, uint16_t seconds)
        : cmd(command), argSec(seconds) {}
}; 

//dari kode rei ke kode soraya
struct DisplayNetStatus{
    bool meshConnected = false; 
    bool mqttConnected = false; 
    uint8_t onlinePeers = 0; //deafult
    DisplayNetStatus() = default;
    DisplayNetStatus(bool mesh, bool mqtt, uint8_t peers)
        : meshConnected(mesh), mqttConnected(mqtt), onlinePeers(peers) {}
}; 


