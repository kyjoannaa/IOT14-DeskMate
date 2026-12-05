#include "net_module.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <painlessMesh.h>
#include <string.h>
#include <strings.h>
#include <WiFi.h>
#include <freertos/timers.h>

#ifdef ROLE_ROOT
#include <PubSubClient.h>
#endif

namespace{

namespace WM = WireProto::Mesh;
namespace WQ = WireProto::Mqtt;

// RAII lock guard untuk FreeRTOS mutex (satu mutex pada satu waktu)
class MutexGuard{
public:
    MutexGuard(SemaphoreHandle_t mtx, TickType_t wait)
        : mtx_(mtx), locked_(mtx && xSemaphoreTake(mtx, wait)) {}
    ~MutexGuard() {
        if (locked_) xSemaphoreGive(mtx_);
    }
    bool locked() const { return locked_; }
    MutexGuard(const MutexGuard&) = delete;
    MutexGuard& operator=(const MutexGuard&) = delete;

private:
    SemaphoreHandle_t mtx_;
    bool locked_;
};

void copyStr(char* dst, size_t dstSize, const char* src){
    if (!dst || dstSize == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

bool isAllDigits(const char* s){
    if (!s || s[0] == '\0') return false;
    for (const char* p = s; *p; ++p) {
        if (*p < '0' || *p > '9') return false;
    }
    return true;
}

#ifdef ROLE_ROOT
// Sanitasi segmen topik MQTT agar bebas wildcard/separator ilegal ('#', '+', '/', spasi)
void sanitizeTopicSeg(char* dst, size_t dstSize, const char* src, const char* fallback){
    if (!dst || dstSize == 0) return;
    const char* in = (src && src[0] != '\0') ? src : fallback;
    size_t outIdx = 0;
    if (in) {
        for (size_t i = 0; in[i] != '\0' && outIdx + 1 < dstSize; ++i) {
            const char c = in[i];
            if (c == '#' || c == '+' || c == '/' || c <= ' ') {
                dst[outIdx++] = '_';
            } else {
                dst[outIdx++] = c;
            }
        }
    }
    if (outIdx == 0 && fallback) {
        copyStr(dst, dstSize, fallback);
        return;
    }
    dst[outIdx] = '\0';
}
#endif

struct MeshRxPacket{
    uint32_t from = 0;
    char     json[256]{};
};

// Variabel global internal modul jaringan
NetPorts      gPorts{};
painlessMesh  gMesh;
PeerTable     gPeerTable{};
QueueHandle_t gMeshRxQueue    = nullptr;
TimerHandle_t gSweepTimer     = nullptr;
TaskHandle_t  gMeshTaskHandle = nullptr;
uint32_t      gSeqCounter     = 0;
char          gNodeIdStr[16]  = "0";
char          gNodeName[24]   = NODE_NAME;
volatile bool gMeshReady      = false;

#ifndef ROLE_ROOT
char          gLocalRoom[kRoomLen] = UNIFIED_DEFAULT_ROOM;
bool          gDisplayInit    = false;
bool          gLastMeshOk     = false;
uint8_t       gLastPeerCount  = 0;
#endif

// Strategi penghematan SRAM pada Buddy: buffer & client MQTT hanya di-compile untuk ROOT
#ifdef ROLE_ROOT
struct MeshTxPacket{
    uint32_t targetNodeId = 0; // 0 = broadcast, selain 0 = sendSingle ke node tujuan
    char     json[256]{};
};

struct MqttMsg{
    char topic[64]{};
    char payload[256]{};
    bool retained = false;
};

// Ring buffer drop-oldest untuk menampung event saat broker MQTT terputus
class MqttRingBuffer{
public:
    void push(const MqttMsg& msg){
        if (count_ == NetCfg::kRingBufferCap) {
            tail_ = (tail_ + 1) % NetCfg::kRingBufferCap;
            --count_;
        }
        buf_[head_] = msg;
        head_ = (head_ + 1) % NetCfg::kRingBufferCap;
        ++count_;
    }

    bool pop(MqttMsg& out){
        if (count_ == 0) return false;
        out = buf_[tail_];
        tail_ = (tail_ + 1) % NetCfg::kRingBufferCap;
        --count_;
        return true;
    }

    void pushFront(const MqttMsg& msg){
        if (count_ == NetCfg::kRingBufferCap) return;
        tail_ = (tail_ + NetCfg::kRingBufferCap - 1) % NetCfg::kRingBufferCap;
        buf_[tail_] = msg;
        ++count_;
    }

    size_t size() const{ return count_; }

private:
    MqttMsg buf_[NetCfg::kRingBufferCap]{};
    size_t  head_  = 0;
    size_t  tail_  = 0;
    size_t  count_ = 0;
};

MqttRingBuffer gRingBuf{};
WiFiClient     gWifiClient{};
PubSubClient   gMqttClient(gWifiClient);
QueueHandle_t  gMeshTxQueue    = nullptr;
QueueHandle_t  gQMqttOut       = nullptr;
TaskHandle_t   gMqttTaskHandle = nullptr;
volatile bool  gMqttConnected  = false;
#endif

// Konversi string perintah (mendukung lowercase baku dari Node-RED maupun uppercase)
CmdType strToCmd(const char* s){
    if (!s || s[0] == '\0') return CmdType::None;
    if (strcasecmp(s, "start")    == 0) return CmdType::Start;
    if (strcasecmp(s, "pause")    == 0) return CmdType::Pause;
    if (strcasecmp(s, "resume")   == 0) return CmdType::Resume;
    if (strcasecmp(s, "reset")    == 0) return CmdType::Reset;
    if (strcasecmp(s, "set_room") == 0) return CmdType::SetRoom;
    if (strcasecmp(s, "toggle")   == 0) return CmdType::Toggle;
    return CmdType::None;
}

#ifndef ROLE_ROOT
void pushDisplayStatus(bool meshOk, bool mqttOk, uint8_t peers, bool force = false){
    if (!gPorts.qDisplay) return;
    if (!force && gDisplayInit && meshOk == gLastMeshOk && peers == gLastPeerCount) {
        return;
    }
    gDisplayInit   = true;
    gLastMeshOk    = meshOk;
    gLastPeerCount = peers;

    DisplayNetStatus st{meshOk, mqttOk, peers};
    if (uxQueueMessagesWaiting(gPorts.qDisplay) + uxQueueSpacesAvailable(gPorts.qDisplay) == 1) {
        xQueueOverwrite(gPorts.qDisplay, &st);
    } else {
        xQueueReset(gPorts.qDisplay);
        xQueueSend(gPorts.qDisplay, &st, 0);
    }
}

void dispatchLocalCmd(const char* target, const char* cmdStr, const char* argStr, uint16_t argSec){
    if (!gPorts.qCmdIn || !target || !cmdStr) return;

    const bool addressed =
        strcasecmp(target, WQ::kTargetAll) == 0 ||
        strcmp(target, gNodeIdStr) == 0 ||
        strcmp(target, gNodeName) == 0 ||
        strcmp(target, NODE_NAME) == 0;
    if (!addressed) return;

    const CmdType cmd = strToCmd(cmdStr);
    if (cmd == CmdType::None) return;

    CmdEvent ev{};
    ev.cmd    = cmd;
    ev.argSec = argSec;
    if (cmd == CmdType::SetRoom && argStr && argStr[0] != '\0') {
        copyStr(ev.room, sizeof(ev.room), argStr);
    }

    if (xQueueSend(gPorts.qCmdIn, &ev, pdMS_TO_TICKS(10)) != pdTRUE) {
        Serial.println("[CMD] qCmd full; command dropped");
    }
}
#endif

// Callback painlessMesh (berjalan di AsyncTCP task — non-blocking!)
void onMeshReceive(uint32_t from, String& msg){
    if (!gMeshRxQueue) return;
    MeshRxPacket pkt{};
    pkt.from = from;
    copyStr(pkt.json, sizeof(pkt.json), msg.c_str());
    xQueueSend(gMeshRxQueue, &pkt, 0);
}

void onMeshTopologyChanged(){
    if (gMeshTaskHandle) {
        xTaskNotify(gMeshTaskHandle, MeshNotify::kTopoChanged, eSetBits);
    }
}

// Callback sweepTimer (Timer Service Task — never blocks)
void onSweepTimer(TimerHandle_t){
    if (gMeshTaskHandle){
        xTaskNotify(gMeshTaskHandle, MeshNotify::kSweepTick, eSetBits);
    }
}

#ifdef ROLE_ROOT
void enqueueMqtt(const char* topic, const char* payload, bool retained){
    if (!gQMqttOut) return;
    MqttMsg msg{};
    copyStr(msg.topic, sizeof(msg.topic), topic);
    copyStr(msg.payload, sizeof(msg.payload), payload);
    msg.retained = retained;
    xQueueSend(gQMqttOut, &msg, 0);
}

// Ekstrak <id> dari topik baku: <UNIFIED_TOPIC_PREFIX>/<room>/<id>/cmd
bool extractTargetIdFromTopic(const char* topic, char* outId, size_t outSize){
    if (!topic || !outId || outSize == 0) return false;
    const size_t prefixLen = strlen(UNIFIED_TOPIC_PREFIX);
    if (strncmp(topic, UNIFIED_TOPIC_PREFIX, prefixLen) != 0 || topic[prefixLen] != '/') {
        return false;
    }

    const char* s1 = topic + prefixLen;
    const char* s2 = strchr(s1 + 1, '/');
    if (!s2) return false;
    const char* s3 = strchr(s2 + 1, '/');
    if (!s3 || strcmp(s3 + 1, "cmd") != 0) return false;

    const size_t len = static_cast<size_t>(s3 - (s2 + 1));
    if (len == 0 || len >= outSize) return false;
    memcpy(outId, s2 + 1, len);
    outId[len] = '\0';
    return true;
}

// Callback MQTT masuk (berjalan di mqttTask lewat gMqttClient.loop())
void onMqttMessage(char* topic, byte* payload, unsigned int length){
    if (!gMeshTxQueue || length == 0) return;

    char rawBuf[256];
    if (length >= sizeof(rawBuf)) return;
    memcpy(rawBuf, payload, length);
    rawBuf[length] = '\0';

    StaticJsonDocument<256> inDoc;
    if (deserializeJson(inDoc, rawBuf) != DeserializationError::Ok) {
        Serial.println("[MQTT] Invalid command JSON");
        return;
    }

    const char* cmdStr = inDoc[WQ::kCmd] | "";
    if (cmdStr[0] == '\0' || strToCmd(cmdStr) == CmdType::None) {
        Serial.println("[MQTT] Unknown/empty cmd ignored");
        return;
    }
    const char* argStr    = inDoc[WQ::kArg] | "";
    const uint16_t argSec = inDoc[WQ::kSec] | 0;

    char targetId[24];
    copyStr(targetId, sizeof(targetId), WQ::kTargetAll);
    if (!extractTargetIdFromTopic(topic, targetId, sizeof(targetId))) {
        copyStr(targetId, sizeof(targetId), inDoc[WQ::kDst] | WQ::kTargetAll);
    }

    StaticJsonDocument<256> outDoc;
    outDoc[WM::kType] = WM::kTypeCmd;
    outDoc[WM::kDst]  = targetId;
    outDoc[WM::kCmd]  = cmdStr;
    if (argStr[0] != '\0') {
        outDoc[WM::kArg] = argStr;
    }
    if (argSec > 0) {
        outDoc[WM::kSec] = argSec;
    }

    MeshTxPacket tx{};
    if (isAllDigits(targetId)) {
        tx.targetNodeId = static_cast<uint32_t>(strtoul(targetId, nullptr, 10));
    } else {
        tx.targetNodeId = 0; // broadcast ("all" atau nama)
    }
    const size_t written = serializeJson(outDoc, tx.json, sizeof(tx.json));
    if (written == 0 || written >= sizeof(tx.json)) return;

    if (xQueueSend(gMeshTxQueue, &tx, pdMS_TO_TICKS(10)) != pdTRUE) {
        Serial.println("[MQTT] mesh command queue full");
    }
}

void clearStaleRoomStatusMqtt(const char* oldRoom, const char* idStr){
    char safeRoom[kRoomLen];
    char safeId[16];
    sanitizeTopicSeg(safeRoom, sizeof(safeRoom), oldRoom, UNIFIED_DEFAULT_ROOM);
    sanitizeTopicSeg(safeId, sizeof(safeId), idStr, "0");

    char topic[64];
    snprintf(topic, sizeof(topic), "%s/%s/%s/status", UNIFIED_TOPIC_PREFIX, safeRoom, safeId);
    // Payload kosong + retained=true menghapus retained message lama di Mosquitto
    enqueueMqtt(topic, "", true);
}

void publishPeerStatusMqtt(const char* idStr, const char* name, const char* room,
                           bool online, const char* state, uint16_t remSec, bool present){
    char safeRoom[kRoomLen];
    char safeId[16];
    sanitizeTopicSeg(safeRoom, sizeof(safeRoom), room, UNIFIED_DEFAULT_ROOM);
    sanitizeTopicSeg(safeId, sizeof(safeId), idStr, "0");

    char topic[64];
    snprintf(topic, sizeof(topic), "%s/%s/%s/status", UNIFIED_TOPIC_PREFIX, safeRoom, safeId);

    StaticJsonDocument<256> doc;
    doc[WQ::kId]           = safeId;
    doc[WQ::kName]         = name;
    doc[WQ::kRoom]         = safeRoom;
    doc[WQ::kOnline]       = online;
    doc[WQ::kState]        = state;
    doc[WQ::kRemainingSec] = remSec;
    doc[WQ::kPresent]      = present;

    char payload[256];
    if (serializeJson(doc, payload, sizeof(payload)) > 0) {
        enqueueMqtt(topic, payload, true);
    }
}

void publishPeerEventMqtt(const char* idStr, const char* name, const char* room,
                          const char* evType, const char* state, uint16_t remSec, bool present){
    char safeRoom[kRoomLen];
    char safeId[16];
    sanitizeTopicSeg(safeRoom, sizeof(safeRoom), room, UNIFIED_DEFAULT_ROOM);
    sanitizeTopicSeg(safeId, sizeof(safeId), idStr, "0");

    char topic[64];
    snprintf(topic, sizeof(topic), "%s/%s/%s/event", UNIFIED_TOPIC_PREFIX, safeRoom, safeId);

    StaticJsonDocument<256> doc;
    doc[WQ::kType]         = evType;
    doc[WQ::kId]           = safeId;
    doc[WQ::kName]         = name;
    doc[WQ::kRoom]         = safeRoom;
    doc[WQ::kState]        = state;
    doc[WQ::kRemainingSec] = remSec;
    doc[WQ::kPresent]      = present;

    char payload[256];
    if (serializeJson(doc, payload, sizeof(payload)) > 0) {
        enqueueMqtt(topic, payload, false);
    }
}
#endif

// Pemrosesan paket masuk di meshTask
void handleMeshRx(const MeshRxPacket& pkt){
    StaticJsonDocument<384> doc;
    if (deserializeJson(doc, pkt.json) != DeserializationError::Ok){
        return;
    }

    const char* type = doc[WM::kType] | "";

#ifndef ROLE_ROOT
    if (strcmp(type, WM::kTypeCmd) == 0){
        const char* target    = doc[WM::kDst] | WQ::kTargetAll;
        const char* cmdStr    = doc[WM::kCmd] | "";
        const char* argStr    = doc[WM::kArg] | "";
        const uint16_t argSec = doc[WM::kSec] | 0;
        dispatchLocalCmd(target, cmdStr, argStr, argSec);
        return;
    }
#endif

    if (strcmp(type, WM::kTypeHb) == 0 || strcmp(type, WM::kTypeEvt) == 0){
        char fallbackId[16];
        snprintf(fallbackId, sizeof(fallbackId), "%lu", static_cast<unsigned long>(pkt.from));

        const char* idStr     = doc[WM::kId]   | fallbackId;
        const char* name      = doc[WM::kName] | idStr;
        const char* room      = doc[WM::kRoom] | UNIFIED_DEFAULT_ROOM;
        const char* state     = doc[WM::kState]| "IDLE";
        const uint16_t remSec = doc[WM::kRem]  | 0;
        const bool present    = (doc[WM::kPresent] | 0) != 0;
        const uint32_t seq    = doc[WM::kSeq]  | 0;

        char prevRoom[kRoomLen] = {0};
        gPeerTable.upsert(pkt.from, idStr, name, room, state, seq, millis(),
                          prevRoom, sizeof(prevRoom));

#ifdef ROLE_ROOT
        if (prevRoom[0] != '\0') {
            clearStaleRoomStatusMqtt(prevRoom, idStr);
        }
        if (strcmp(type, WM::kTypeHb) == 0) {
            publishPeerStatusMqtt(idStr, name, room, true, state, remSec, present);
        } else {
            const char* evType = doc[WM::kEvent] | "";
            if (evType[0] != '\0') {
                publishPeerEventMqtt(idStr, name, room, evType, state, remSec, present);
            }
        }
#else
        const bool meshOk = !gMesh.getNodeList().empty();
        pushDisplayStatus(meshOk, false, gPeerTable.countOnlineInRoom(gLocalRoom));
#endif
    }
}

uint8_t discoverMeshChannel(){
    WiFi.mode(WIFI_STA);
    uint8_t channel = NetCfg::kMeshChannel;
    bool foundChannel = false;

    for (uint8_t attempt = 0; attempt < 5 && !foundChannel; ++attempt) {
        int networkCount = WiFi.scanNetworks(false, true);
        if (networkCount >= 0) {
            for (int i = 0; i < networkCount; ++i) {
                String ssid = WiFi.SSID(i);
                if (ssid == NetCfg::kWifiSsid || ssid.startsWith(NetCfg::kMeshPrefix)) {
                    channel = static_cast<uint8_t>(WiFi.channel(i));
                    foundChannel = channel != 0;
                    if (foundChannel) break;
                }
            }
        }
        WiFi.scanDelete();
        if (!foundChannel && attempt < 4) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    WiFi.mode(WIFI_OFF);
    return channel;
}

#ifndef ROLE_ROOT
bool broadcastBuddyPacket(const char* type, const char* evType, const NetOutEvent& ev){
    StaticJsonDocument<256> doc;
    doc[WM::kType]    = type;
    doc[WM::kId]      = gNodeIdStr;
    doc[WM::kName]    = (ev.name[0] != '\0') ? ev.name : gNodeName;
    doc[WM::kRoom]    = (ev.room[0] != '\0') ? ev.room : gLocalRoom;
    doc[WM::kState]   = stateName(ev.state);
    doc[WM::kRem]     = ev.remSec;
    doc[WM::kPresent] = ev.present ? 1u : 0u;
    doc[WM::kSeq]     = ++gSeqCounter;
    if (evType && evType[0] != '\0') {
        doc[WM::kEvent] = evType;
    }

    char jsonBuf[256];
    if (serializeJson(doc, jsonBuf, sizeof(jsonBuf)) == 0) return false;
    String outStr(jsonBuf);
    return gMesh.sendBroadcast(outStr);
}
#endif

// Satu-satunya task yang memanggil API painlessMesh (Core 0, prioritas 2)
void meshTaskFn(void*){
    gMesh.setDebugMsgTypes(ERROR | STARTUP);
    uint8_t meshChannel = discoverMeshChannel();
    gMesh.init(NetCfg::kMeshPrefix, NetCfg::kMeshPassword, NetCfg::kMeshPort, WIFI_AP_STA, meshChannel);
    gMesh.onReceive(&onMeshReceive);
    gMesh.onChangedConnections(&onMeshTopologyChanged);

    snprintf(gNodeIdStr, sizeof(gNodeIdStr), "%lu",
             static_cast<unsigned long>(gMesh.getNodeId()));

    char hostName[32];
    snprintf(hostName, sizeof(hostName), "deskmate-%08lX",
             static_cast<unsigned long>(gMesh.getNodeId()));
    gMesh.setHostname(hostName);

#ifdef ROLE_ROOT
    gMesh.stationManual(NetCfg::kWifiSsid, NetCfg::kWifiPass);
    gMesh.setRoot(true);
    Serial.printf("[MESH] Root ID=%s (%s) on ch=%u\n", gNodeIdStr, gNodeName, meshChannel);
#else
    Serial.printf("[MESH] Buddy ID=%s (%s, room=%s) on ch=%u\n",
                  gNodeIdStr, gNodeName, gLocalRoom, meshChannel);
#endif
    gMesh.setContainsRoot(true);
    gMeshReady = true;

    MeshRxPacket rxPkt{};
#ifdef ROLE_ROOT
    MeshTxPacket txPkt{};
#else
    NetOutEvent   localEv{};
    PomodoroState prevState    = PomodoroState::Idle;
    bool          hasPrevState = false;
#endif

    for (;;){
        gMesh.update();

        // 1. Proses paket masuk dari mesh
        while (xQueueReceive(gMeshRxQueue, &rxPkt, 0)){
            handleMeshRx(rxPkt);
        }

#ifdef ROLE_ROOT
        // 2. Teruskan perintah dari MQTT ke node tujuan (unicast bila ID valid, atau broadcast)
        while (xQueueReceive(gMeshTxQueue, &txPkt, 0)){
            String outStr(txPkt.json);
            bool sent = false;
            if (txPkt.targetNodeId != 0) {
                sent = gMesh.sendSingle(txPkt.targetNodeId, outStr);
            }
            if (!sent) {
                sent = gMesh.sendBroadcast(outStr);
            }
            if (!sent && !gMesh.getNodeList().empty()) {
                xQueueSendToFront(gMeshTxQueue, &txPkt, 0);
                vTaskDelay(pdMS_TO_TICKS(50));
                break;
            }
        }
#else
        // 2. Proses event lokal dari Bagian A (qNetOut) -> broadcast ke mesh
        if (gPorts.qNetOut){
            while (xQueueReceive(gPorts.qNetOut, &localEv, 0)){
                if (localEv.name[0] != '\0') {
                    copyStr(gNodeName, sizeof(gNodeName), localEv.name);
                }
                if (localEv.room[0] != '\0' && strcmp(gLocalRoom, localEv.room) != 0) {
                    copyStr(gLocalRoom, sizeof(gLocalRoom), localEv.room);
                    pushDisplayStatus(!gMesh.getNodeList().empty(), false,
                                      gPeerTable.countOnlineInRoom(gLocalRoom), true);
                }

                const bool meshHasNodes = !gMesh.getNodeList().empty();
                if (!meshHasNodes) {
                    prevState    = localEv.state;
                    hasPrevState = true;
                    continue;
                }

                // Tentukan jenis event baku README: pomodoro_done, paused, resumed, absent
                const char* evType = nullptr;
                if (localEv.type == NetEventType::SessionDone) {
                    evType = WQ::kEvPomodoroDone;
                } else if (localEv.type == NetEventType::StateChange) {
                    if (localEv.state == PomodoroState::PausedManual) {
                        evType = WQ::kEvPaused;
                    } else if (localEv.state == PomodoroState::PausedAbsent) {
                        evType = WQ::kEvAbsent;
                    } else if (hasPrevState &&
                               (prevState == PomodoroState::PausedManual ||
                                prevState == PomodoroState::PausedAbsent) &&
                               localEv.state == PomodoroState::Focus) {
                        evType = WQ::kEvResumed;
                    }
                }

                // Kirim status terbaru terlebih dulu (agar jika perlu retry tidak menduplikasi evt)
                if (localEv.type != NetEventType::SessionDone) {
                    if (!broadcastBuddyPacket(WM::kTypeHb, nullptr, localEv)) {
                        if (localEv.type != NetEventType::Heartbeat) {
                            xQueueSendToFront(gPorts.qNetOut, &localEv, 0);
                            vTaskDelay(pdMS_TO_TICKS(50));
                            break;
                        }
                    }
                }

                if (evType != nullptr) {
                    if (!broadcastBuddyPacket(WM::kTypeEvt, evType, localEv) &&
                        localEv.type == NetEventType::SessionDone) {
                        xQueueSendToFront(gPorts.qNetOut, &localEv, 0);
                        vTaskDelay(pdMS_TO_TICKS(50));
                        break;
                    }
                }

                prevState    = localEv.state;
                hasPrevState = true;
            }
        }
#endif

        // 3. Tunggu notify (sweepTimer 1s / perubahan topologi) + yield 10 ms untuk WDT
        uint32_t flags = 0;
        if (xTaskNotifyWait(0, 0xFFFFFFFFu, &flags, pdMS_TO_TICKS(10))){
            if (flags & MeshNotify::kSweepTick){
                TimedOutPeer expired[PeerTable::kMaxPeers]{};
                size_t n = gPeerTable.sweepTimeouts(
                    millis(), NetCfg::kPeerTimeoutMs, expired, PeerTable::kMaxPeers);

#ifdef ROLE_ROOT
                for (size_t i = 0; i < n; ++i){
                    publishPeerStatusMqtt(expired[i].idStr, expired[i].name, expired[i].room,
                                          false, WQ::kStateOffline, 0, false);
                    publishPeerEventMqtt(expired[i].idStr, expired[i].name, expired[i].room,
                                         WQ::kEvOffline, WQ::kStateOffline, 0, false);
                }
#else
                (void)n;
                const bool meshOk = !gMesh.getNodeList().empty();
                pushDisplayStatus(meshOk, false, gPeerTable.countOnlineInRoom(gLocalRoom));
#endif
            }

            if (flags & MeshNotify::kTopoChanged){
                const size_t nodeCount = gMesh.getNodeList().size();
                Serial.printf("[MESH] Nodes connected: %u\n", static_cast<unsigned>(nodeCount));
#ifndef ROLE_ROOT
                pushDisplayStatus(nodeCount > 0, false,
                                  gPeerTable.countOnlineInRoom(gLocalRoom), true);
#endif
            }
        }
    }
}

#ifdef ROLE_ROOT
// mqttTask khusus di Root (Core 0, prioritas 2 sesuai README)
void mqttTaskFn(void*){
    gMqttClient.setServer(NetCfg::kMqttHost, NetCfg::kMqttPort);
    gMqttClient.setBufferSize(384);
    gMqttClient.setCallback(&onMqttMessage);

    uint32_t lastRetryMs = 0;
    MqttMsg  msg{};
    char rootWillPayload[128];
    char rootOnlinePayload[128];

    for (;;){
        bool wifiUp = gMeshReady &&
                      (WiFi.status() == WL_CONNECTED) &&
                      (WiFi.localIP()[0] != 0);

        if (wifiUp && !gMqttClient.connected()){
            gMqttConnected = false;
            uint32_t now = millis();
            if (now - lastRetryMs >= NetCfg::kMqttRetryMs){
                lastRetryMs = now;

                StaticJsonDocument<128> willDoc;
                willDoc[WQ::kId]     = gNodeIdStr;
                willDoc[WQ::kName]   = gNodeName;
                willDoc[WQ::kOnline] = false;
                willDoc[WQ::kState]  = WQ::kStateOffline;
                serializeJson(willDoc, rootWillPayload, sizeof(rootWillPayload));

                StaticJsonDocument<128> onlineDoc;
                onlineDoc[WQ::kId]     = gNodeIdStr;
                onlineDoc[WQ::kName]   = gNodeName;
                onlineDoc[WQ::kOnline] = true;
                onlineDoc[WQ::kState]  = WQ::kStateOnline;
                serializeJson(onlineDoc, rootOnlinePayload, sizeof(rootOnlinePayload));

                Serial.printf("[MQTT] Connecting to %s:%u...\n", NetCfg::kMqttHost, NetCfg::kMqttPort);
                bool ok = gMqttClient.connect(
                    gNodeName,
                    NetCfg::kMqttUser,
                    NetCfg::kMqttPass,
                    UNIFIED_TOPIC_ROOT_STATUS, // LWT topic (sinkron dengan Node-RED cascade offline)
                    1,                         // LWT QoS
                    true,                      // LWT retained
                    rootWillPayload
                );

                if (ok){
                    gMqttConnected = true;
                    gMqttClient.publish(UNIFIED_TOPIC_ROOT_STATUS, rootOnlinePayload, true);
                    gMqttClient.subscribe(NetCfg::kTopicCmdSub);
                    Serial.printf("[MQTT] Connected & subscribed to %s\n", NetCfg::kTopicCmdSub);

                    // Flush seluruh pesan tertahan di ring buffer
                    MqttMsg buffered{};
                    while (gMqttClient.connected() && gRingBuf.pop(buffered)){
                        if (!gMqttClient.publish(buffered.topic, buffered.payload, buffered.retained)) {
                            gRingBuf.pushFront(buffered);
                            break;
                        }
                        gMqttClient.loop();
                    }
                }
            }
        } else if (!wifiUp){
            gMqttConnected = false;
        }

        if (gMqttClient.connected()){
            gMqttClient.loop();
        }

        if (xQueueReceive(gQMqttOut, &msg, pdMS_TO_TICKS(50))){
            if (gMqttClient.connected()) {
                if (!gMqttClient.publish(msg.topic, msg.payload, msg.retained)){
                    gRingBuf.push(msg);
                }
            } else {
                gRingBuf.push(msg);
                Serial.printf("[MQTT] Offline, buffered (%u/%u)\n",
                              static_cast<unsigned>(gRingBuf.size()),
                              static_cast<unsigned>(NetCfg::kRingBufferCap));
            }
        }
    }
}
#endif

} // namespace

// Implementasi PeerTable (dilindungi PeerTable::mutex static)
void PeerTable::init(){
    mutex = xSemaphoreCreateMutexStatic(&mutexBuf);
}

bool PeerTable::upsert(uint32_t id,
                       const char* idStr,
                       const char* name,
                       const char* room,
                       const char* state,
                       uint32_t seq,
                       uint32_t nowMs,
                       char* prevRoomOut,
                       size_t prevRoomSize){
    if (prevRoomOut && prevRoomSize > 0) prevRoomOut[0] = '\0';

    MutexGuard lock(mutex, pdMS_TO_TICKS(20));
    if (!lock.locked()) return false;

    int targetIdx = -1;
    bool existing = false;
    for (size_t i = 0; i < kMaxPeers; ++i) {
        if (entries[i].nodeId == id) {
            targetIdx = static_cast<int>(i);
            existing = true;
            break;
        }
        if (targetIdx < 0 && (entries[i].nodeId == 0 || !entries[i].online)) {
            targetIdx = static_cast<int>(i);
        }
    }
    if (targetIdx < 0) return false;

    PeerEntry& p = entries[targetIdx];
    if (existing && prevRoomOut && prevRoomSize > 0 &&
        p.room[0] != '\0' && room && strcmp(p.room, room) != 0) {
        copyStr(prevRoomOut, prevRoomSize, p.room);
    }

    p.nodeId   = id;
    p.lastSeen = nowMs;
    p.lastSeq  = seq;
    p.online   = true;
    copyStr(p.idStr, sizeof(p.idStr), idStr);
    copyStr(p.name,  sizeof(p.name),  name);
    copyStr(p.room,  sizeof(p.room),  room);
    copyStr(p.state, sizeof(p.state), state);
    return true;
}

size_t PeerTable::sweepTimeouts(uint32_t nowMs,
                                uint32_t timeoutMs,
                                TimedOutPeer* outList,
                                size_t maxOut){
    MutexGuard lock(mutex, pdMS_TO_TICKS(20));
    if (!lock.locked()) return 0;

    size_t expiredCount = 0;
    for (auto& p : entries){
        if (p.online && (nowMs - p.lastSeen > timeoutMs)) {
            p.online = false;
            if (expiredCount < maxOut){
                outList[expiredCount].nodeId = p.nodeId;
                copyStr(outList[expiredCount].idStr, sizeof(outList[expiredCount].idStr), p.idStr);
                copyStr(outList[expiredCount].name,  sizeof(outList[expiredCount].name),  p.name);
                copyStr(outList[expiredCount].room,  sizeof(outList[expiredCount].room),  p.room);
                ++expiredCount;
            }
        }
    }
    return expiredCount;
}

uint8_t PeerTable::countOnline(){
    MutexGuard lock(mutex, pdMS_TO_TICKS(20));
    if (!lock.locked()) return 0;
    uint8_t n = 0;
    for (const auto& p : entries) {
        if (p.online) ++n;
    }
    return n;
}

uint8_t PeerTable::countOnlineInRoom(const char* room){
    MutexGuard lock(mutex, pdMS_TO_TICKS(20));
    if (!lock.locked()) return 0;
    uint8_t n = 0;
    for (const auto& p : entries) {
        if (p.online && (!room || room[0] == '\0' || strcmp(p.room, room) == 0)) {
            ++n;
        }
    }
    return n;
}

// Entry point modul jaringan (Bagian C)
bool netModuleStart(const NetPorts& ports){
#ifndef ROLE_ROOT
    if (!ports.qNetOut || !ports.qCmdIn) return false;
#endif
    gPorts = ports;

    if (ports.displayName && ports.displayName[0] != '\0') {
        copyStr(gNodeName, sizeof(gNodeName), ports.displayName);
    }
#ifndef ROLE_ROOT
    if (ports.initialRoom && ports.initialRoom[0] != '\0') {
        copyStr(gLocalRoom, sizeof(gLocalRoom), ports.initialRoom);
    }
#endif

    gPeerTable.init();

    gMeshRxQueue = xQueueCreate(16, sizeof(MeshRxPacket));
    if (!gMeshRxQueue) return false;

    gSweepTimer = xTimerCreate(
        "sweepTimer",
        pdMS_TO_TICKS(NetCfg::kSweepIntervalMs),
        pdTRUE,
        nullptr,
        &onSweepTimer
    );
    if (!gSweepTimer) return false;
    if (xTimerStart(gSweepTimer, 0) != pdPASS) return false;

#ifdef ROLE_ROOT
    gMeshTxQueue = xQueueCreate(8,  sizeof(MeshTxPacket));
    gQMqttOut    = xQueueCreate(16, sizeof(MqttMsg));
    if (!gMeshTxQueue || !gQMqttOut) return false;

    if (xTaskCreatePinnedToCore(
            mqttTaskFn,
            "mqttTask",
            4096,
            nullptr,
            2, // prioritas 2 sesuai README
            &gMqttTaskHandle,
            0) != pdPASS){
        return false;
    }
#endif

    const uint32_t meshStack = (kNodeRole == NodeRole::Root) ? 8192 : 6144;
    if (xTaskCreatePinnedToCore(
            meshTaskFn,
            "meshTask",
            meshStack,
            nullptr,
            2,
            &gMeshTaskHandle,
            0) != pdPASS){
        return false;
    }
    return true;
}
