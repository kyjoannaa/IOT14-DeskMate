#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#if __has_include("net_config.h")
#include "net_config.h"
#else
#include "net_config.example.h"
#endif
#include "events.h"
#include <cstdlib>

namespace MeshNotify{
    inline constexpr uint32_t kSweepTick   = (1u << 0);
    inline constexpr uint32_t kTopoChanged = (1u << 1);
}

// ============================================================================
// Kontrak Format Protokol Baku (Bagian C <-> Bagian D)
// ----------------------------------------------------------------------------
// 1. Mesh (Buddy <-> Root): JSON ringkas untuk menghemat airtime & SRAM
// 2. MQTT (Root <-> Broker <-> Node-RED): JSON eksplisit sesuai README & D
// ============================================================================
namespace WireProto{
    namespace Mesh{
        // Field keys
        inline constexpr const char* kType    = "t";
        inline constexpr const char* kId      = "id";
        inline constexpr const char* kName    = "nm";
        inline constexpr const char* kRoom    = "rm";
        inline constexpr const char* kState   = "st";
        inline constexpr const char* kRem     = "rem";
        inline constexpr const char* kPresent = "prs";
        inline constexpr const char* kSeq     = "seq";
        inline constexpr const char* kEvent   = "ev";
        inline constexpr const char* kDst     = "dst";
        inline constexpr const char* kCmd     = "cmd";
        inline constexpr const char* kArg     = "arg";
        inline constexpr const char* kSec     = "sec";

        // Nilai "t" (packet type)
        inline constexpr const char* kTypeHb  = "hb";
        inline constexpr const char* kTypeEvt = "evt";
        inline constexpr const char* kTypeCmd = "cmd";
    }

    namespace Mqtt{
        // Field keys (sinkron dengan deskmate-nodered/flow-deskmate.json)
        inline constexpr const char* kId           = "id";
        inline constexpr const char* kName         = "name";
        inline constexpr const char* kRoom         = "room";
        inline constexpr const char* kOnline       = "online";
        inline constexpr const char* kState        = "state";
        inline constexpr const char* kRemainingSec = "remaining_sec";
        inline constexpr const char* kPresent      = "present";
        inline constexpr const char* kType         = "type";
        inline constexpr const char* kCmd          = "cmd";
        inline constexpr const char* kArg          = "arg";
        inline constexpr const char* kSec          = "sec";
        inline constexpr const char* kDst          = "dst";

        // Nilai standar status & event (sinkron dengan README.md & Node-RED)
        inline constexpr const char* kStateOnline  = "ONLINE";
        inline constexpr const char* kStateOffline = "OFFLINE";

        inline constexpr const char* kEvPomodoroDone = "pomodoro_done";
        inline constexpr const char* kEvPaused       = "paused";
        inline constexpr const char* kEvResumed      = "resumed";
        inline constexpr const char* kEvAbsent       = "absent";
        inline constexpr const char* kEvOffline      = "offline";

        // Target wildcard
        inline constexpr const char* kTargetAll = "all";
    }
}

// Entri peer Deskmate (dipakai Root untuk timeout/retained MQTT & Buddy untuk hitung teman seroom)
struct PeerEntry{
    uint32_t nodeId = 0;
    char idStr[16]  = {};
    char name[24]   = {};
    char room[16]   = {};
    char state[16]  = {};
    uint32_t lastSeen = 0;
    uint32_t lastSeq  = 0;
    bool online = false;
};

struct TimedOutPeer{
    uint32_t nodeId = 0;
    char idStr[16]  = {};
    char name[24]   = {};
    char room[16]   = {};
};

struct PeerTable{
    static constexpr size_t kMaxPeers = 8;

    PeerEntry entries[kMaxPeers]{};
    SemaphoreHandle_t mutex = nullptr;
    StaticSemaphore_t mutexBuf{}; // static allocation (tanpa pvPortMalloc)

    void init();

    // Jika peer sudah ada dan berpindah room, prevRoomOut diisi nama room lama
    // agar Root bisa menghapus retained message lama di Mosquitto.
    bool upsert(uint32_t id,
                const char* idStr,
                const char* name,
                const char* room,
                const char* state,
                uint32_t seq,
                uint32_t nowMs,
                char* prevRoomOut = nullptr,
                size_t prevRoomSize = 0);

    size_t sweepTimeouts(uint32_t nowMs,
                         uint32_t timeoutMs,
                         TimedOutPeer* outList,
                         size_t maxOut);

    uint8_t countOnline();
    uint8_t countOnlineInRoom(const char* room);
};

using MsgQueue = QueueHandle_t;

// Port queue yang menghubungkan Bagian C dengan Bagian A & B.
// Pada Root headless, semua queue boleh nullptr.
struct NetPorts{
    MsgQueue qNetOut = nullptr;
    MsgQueue qCmdIn = nullptr;
    MsgQueue qDisplay = nullptr;
    const char* displayName = nullptr;
    const char* initialRoom = nullptr;
};

bool netModuleStart(const NetPorts &ports);
