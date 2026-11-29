#pragma once 
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#if __has_include("net_config.h")
#include "net_config.h"
#else
#include "net_config.example.h"
#endif
#include <events.h>
#include  <cstdlib>

namespace MeshNotify{
    inline constexpr uint32_t kSweepTick =  (1u << 0); //mask 0
    inline constexpr uint32_t kTopoChanged =  (1u << 1);
}

//sesama Buddy
struct PeerEntry{
    uint32_t nodeId = 0; 
    char name[24] = {}; 
    char room[16] = {}; 
    char state[12] = {}; 
    uint32_t lastSeen = 0; 
    uint32_t lastSeq = 0; 
    bool online = false; 
}; 

struct TimedOutPeer{
    uint32_t nodeId = 0; //default 
    char name[24] = {};
}; 

struct PeerTable{
    static constexpr size_t kMaxPeers = 8;

    PeerEntry entries[kMaxPeers]{}; 
    SemaphoreHandle_t mutex = nullptr; 
    StaticSemaphore_t mutexBuf{};  //PENTING static disini biar ga pake pvPortMalloc.

    void init(); 
    //crud
    bool upsert(uint32_t id, 
                const char* name, 
                const char* room,
                const char* state, 
                uint32_t seq, 
                uint32_t nowMs); 
    //sweeper func
    size_t sweepTimeouts(uint32_t nowMs, 
                         uint32_t timeoutMs,
                         TimedOutPeer* outList,
                         size_t maxOut);

    uint8_t countOnline();
};

using MsgQueue = QueueHandle_t; //using dari c++ agar aman aj

//ini struct krusial, buat nentuin yang didefinisikan di events.h
struct NetPorts{
    MsgQueue qNetOut = nullptr; 
    MsgQueue qCmdIn = nullptr; 
    MsgQueue qDisplay = nullptr; 
}; 

bool netModuleStart(const NetPorts &ports); //validator


