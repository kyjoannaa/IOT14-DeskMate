#include "net_module.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <painlessMesh.h>
#include <string.h>
#include <WiFi.h>

#ifdef ROLE_ROOT
#include <PubSubClient.h>
#include <freertos/timers.h>
#endif

namespace{

//pake RAII oop
class MutexGuard{
public:
    //constructor
    MutexGuard(SemaphoreHandle_t mtx, TickType_t wait)
        : mtx_(mtx), locked_(mtx && xSemaphoreTake(mtx, wait)) {}
    //destruct
    ~MutexGuard() {
        if (locked_) xSemaphoreGive(mtx_);
    }
    bool locked() const { return locked_; }
    //cegah rule of five.
    MutexGuard(const MutexGuard&) = delete;
    MutexGuard& operator=(const MutexGuard&) = delete;

private:
    SemaphoreHandle_t mtx_;
    bool locked_;
};

//helper copy string, pake  implemen tradisional
void copyStr(char* dst, size_t dstSize, const char* src){
    if (!dst || dstSize == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, dstSize - 1);
    dst[dstSize - 1] = '\0'; //nullterminator
}

//statis
struct MeshRxPacket{
    uint32_t from = 0; //default nomor Buddy
    char     json[192]{};
};

//DISINI VARIABEL GLOBAL yang akan dipakai bersama, jadi hatihati 
NetPorts      gPorts{};
painlessMesh  gMesh;
QueueHandle_t gMeshRxQueue    = nullptr;
TaskHandle_t  gMeshTaskHandle = nullptr;
uint32_t      gSeqCounter     = 0;
char          gNodeName[24]   = NODE_NAME;

//strategi penghematan SRAM pada Buddy, disini adalah KHUSUS ROOT saja.......
#ifdef ROLE_ROOT
struct MeshTxPacket{
    char json[192]{};
};

struct MqttMsg{
    char topic[48]{};
    char payload[192]{};
    bool retained = false; //LWT 
};

//disini mekanismenya dropoldest, ntar dipake sama Mesh task
class MqttRingBuffer{
public:
    void push(const MqttMsg& msg){
        if (count_ == NetCfg::kRingBufferCap) { //guard
            tail_ = (tail_ + 1) % NetCfg::kRingBufferCap; //operasi index yang circular buffer
            --count_;
        }
        buf_[head_] = msg; //ganti terus menerus 
        head_ = (head_ + 1) % NetCfg::kRingBufferCap;
        ++count_;
    }

    bool pop(MqttMsg& out){
        if (count_ == 0) return false;
        out = buf_[tail_]; //ditimpa 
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
    size_t  head_  = 0; //ini default semua. 
    size_t  tail_  = 0;
    size_t  count_ = 0;
};


//ini global semua jugaaaaaaaaaaaaaa
PeerTable      gPeerTable{};
MqttRingBuffer gRingBuf{};
WiFiClient     gWifiClient{};
PubSubClient   gMqttClient(gWifiClient);
QueueHandle_t  gMeshTxQueue    = nullptr;
QueueHandle_t  gQMqttOut       = nullptr;
TimerHandle_t  gSweepTimer     = nullptr;
TaskHandle_t   gMqttTaskHandle = nullptr;
volatile bool  gMqttConnected  = false;
#endif

//enum ke String, konversi helpernya
const char* stateToStr(PomodoroState st){
    switch (st) {
        case PomodoroState::Work:   return "WORK";
        case PomodoroState::Paused: return "PAUSED";
        case PomodoroState::Break:  return "BREAK";
        default:                    return "IDLE";
    }
}

//kebalikan dari yang atas, karena ini bersifat input untuk diteruskan ke quqwue
CmdType strToCmd(const char* s){
    if (!s) return CmdType::None;
    if (strcmp(s, "START")  == 0) return CmdType::Start;
    if (strcmp(s, "PAUSE")  == 0) return CmdType::Pause;
    if (strcmp(s, "RESUME") == 0) return CmdType::Resume;
    if (strcmp(s, "RESET")  == 0) return CmdType::Reset;
    return CmdType::None;
}
//fungsi helper buat ke  queue status
void pushDisplayStatus(bool meshOk, bool mqttOk, uint8_t peers){
    if (!gPorts.qDisplay) return;
    DisplayNetStatus st{meshOk, mqttOk, peers};
    if (uxQueueMessagesWaiting(gPorts.qDisplay) + uxQueueSpacesAvailable(gPorts.qDisplay) == 1) {
        xQueueOverwrite(gPorts.qDisplay, &st); //INI FLEKSIBEL--------> ganti ke xQueueSend kl panjang qDisplay > 1
    } else {
        xQueueReset(gPorts.qDisplay);
        xQueueSend(gPorts.qDisplay, &st, 0);
    }
}

void dispatchLocalCmd(const char* target, const char* cmdStr, uint16_t argSec){
    if (!gPorts.qCmdIn || !target || !cmdStr) return; //guard
    bool addressed = strcmp(target, "all") == 0 || strcmp(target, gNodeName) == 0;
#ifndef ROLE_ROOT
    addressed = addressed || strcmp(target, NODE_NAME) == 0;
#endif
    if (!addressed) return; //guard command ke buddy buddy

    CmdType cmd = strToCmd(cmdStr); //convert
    if (cmd == CmdType::None) return; //guard  command ngasal

    RemoteCmdEvent ev{cmd, argSec};
    if (xQueueSend(gPorts.qCmdIn, &ev, pdMS_TO_TICKS(10)) != pdTRUE) {
        Serial.println("[CMD] qCmdIn full; command dropped");
    }
}

//Callback painlessMesh, jalannya di AsyncTCP task, gbole berat
void onMeshReceive(uint32_t from, String& msg){
    if (!gMeshRxQueue) return;
    MeshRxPacket pkt{};
    pkt.from = from; //isi nomor Buddy
    copyStr(pkt.json, sizeof(pkt.json), msg.c_str());
    xQueueSend(gMeshRxQueue, &pkt, 0);
}

void onMeshTopologyChanged(){
    if (gMeshTaskHandle) {
        xTaskNotify(gMeshTaskHandle, MeshNotify::kTopoChanged, eSetBits); //esetbits ini buat notify KHUSUS
    }
}

#ifdef ROLE_ROOT

//disini masuk ranah buddy
//Callback sweepTimer jalan di Timer Service Task, cuman buat ngirim notify
void onSweepTimer(TimerHandle_t){
    if (gMeshTaskHandle){
        xTaskNotify(gMeshTaskHandle, MeshNotify::kSweepTick, eSetBits);
    }
}

//Callback MQTT masuk ,jalan di dalam gMqttClient.loop() pada mqttTask
void onMqttMessage(char* topic, byte* payload, unsigned int length){
    (void)topic;
    if (!gMeshTxQueue || length == 0) return;

    MeshTxPacket tx{};
    if (length >= sizeof(tx.json)) return;
    memcpy(tx.json, payload, length);
    tx.json[length] = '\0';
    if (xQueueSend(gMeshTxQueue, &tx, pdMS_TO_TICKS(10)) != pdTRUE) {
        Serial.println("[MQTT] mesh command queue full");
    }
}

void enqueueMqtt(const char* topic, const char* payload, bool retained){
    if (!gQMqttOut) return;
    MqttMsg msg{};
    copyStr(msg.topic, sizeof(msg.topic), topic);
    copyStr(msg.payload, sizeof(msg.payload), payload);
    msg.retained = retained; //LWT aktif.
    xQueueSend(gQMqttOut, &msg, 0);
}
#endif

//pemrosesan paket pada meshTask.
void handleMeshRx(const MeshRxPacket& pkt){
    StaticJsonDocument<256> doc; //pake std::array pada c++, jadi copy nya ga luruh jadi pointer.
    if (deserializeJson(doc, pkt.json)){
        return;
    }

    const char* type = doc["t"] | ""; //ambil key t yang berisis command, ato overload value dgn string kosong.

    if (strcmp(type, "cmd") == 0){
        //terapin mekanisme overlaoding value disini. 
        const char* target = doc["dst"] | "all";
        const char* cmdStr = doc["cmd"] | "";
        uint16_t    argSec = doc["sec"] | 0;
        dispatchLocalCmd(target, cmdStr, argSec);
        return;
    }

#ifdef ROLE_ROOT
    if (strcmp(type, "hb") == 0 || strcmp(type, "evt") == 0){//hb untuk heartbeat, evt itu event yes
        //ini sngkatan kode aj buat json
        const char* id    = doc["id"] | "unknown";
        const char* room  = doc["rm"] | "roomA";
        const char* state = doc["st"] | "IDLE";
        uint32_t    seq   = doc["seq"] | 0;

        gPeerTable.upsert(pkt.from, id, room, state, seq, millis());

        char topic[48]; 
        const char* sub = (strcmp(type, "hb") == 0) ? "status" : "event";
        snprintf(topic, sizeof(topic), "deskmate/%s/%s", sub, id);
        //subscribe 
        enqueueMqtt(topic, pkt.json, strcmp(type, "hb") == 0);
    }
#endif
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

//Mesh Task, buat panggil API PainlessMesh
void meshTaskFn(void*){
    gMesh.setDebugMsgTypes(ERROR | STARTUP);
    uint8_t meshChannel = discoverMeshChannel();
    gMesh.init(NetCfg::kMeshPrefix, NetCfg::kMeshPassword, NetCfg::kMeshPort, WIFI_AP_STA, meshChannel);//pake header
    gMesh.onReceive(&onMeshReceive);
    gMesh.onChangedConnections(&onMeshTopologyChanged);//penting, jika ada node baru masuk.

#ifndef ROLE_ROOT
    snprintf(gNodeName, sizeof(gNodeName), "%.14s_%08lX", NODE_NAME,
             static_cast<unsigned long>(gMesh.getNodeId()));
#endif
    gMesh.setHostname(gNodeName);

#ifdef ROLE_ROOT
    gMesh.stationManual(NetCfg::kWifiSsid, NetCfg::kWifiPass);//gausa inisialisasi WIFI_CONNECTED(??) karena radio esp 32 cuman satu
    gMesh.setRoot(true);
#endif
    gMesh.setContainsRoot(true);

    MeshRxPacket rxPkt{};
    NetOutEvent  localEv{};
#ifdef ROLE_ROOT
    MeshTxPacket txPkt{}; //tetep pisah buat hemat SRAM
#endif

    for (;;){
        gMesh.update();
        //Proses paket masuk dari mesh, secara draining
        while (xQueueReceive(gMeshRxQueue, &rxPkt, 0)){
            handleMeshRx(rxPkt);
        }
#ifdef ROLE_ROOT
        while (xQueueReceive(gMeshTxQueue, &txPkt, 0)){
            String outStr(txPkt.json); //broadcast ke mesh
            if (!gMesh.sendBroadcast(outStr)) {
                xQueueSendToFront(gMeshTxQueue, &txPkt, 0);
                vTaskDelay(pdMS_TO_TICKS(50));
                break;
            }

            StaticJsonDocument<256> doc; //proses perintah dari MQTT
            if (deserializeJson(doc, txPkt.json) == DeserializationError::Ok) {
                if (strcmp(doc["t"] | "", "cmd") == 0) {
                    dispatchLocalCmd(doc["dst"] | "all", doc["cmd"] | "", doc["sec"] | 0);
                }
            }
        }
#endif

        //Proses event lokal dari kode A/B (qNetOut)
        if (gPorts.qNetOut){
            while (xQueueReceive(gPorts.qNetOut, &localEv, 0)){
                char jsonBuf[192];
                const char* tStr = (localEv.type == NetEventType::Heartbeat) ? "hb" : "evt";
                snprintf(jsonBuf, sizeof(jsonBuf),
                         "{\"t\":\"%s\",\"id\":\"%s\",\"rm\":\"%s\",\"st\":\"%s\","
                         "\"rem\":%u,\"prs\":%u,\"seq\":%lu}",
                         tStr, gNodeName, localEv.room, stateToStr(localEv.state),
                         static_cast<unsigned>(localEv.remSec),
                         localEv.present ? 1u : 0u,
                         static_cast<unsigned long>(++gSeqCounter)); //fungsi ringkas buat nulis ke  string, jsonBuf

#ifdef ROLE_ROOT
                char topic[48];
                const char* sub = (localEv.type == NetEventType::Heartbeat) ? "status" : "event";
                snprintf(topic, sizeof(topic), "deskmate/%s/%s", sub, gNodeName);
                enqueueMqtt(topic, jsonBuf, localEv.type == NetEventType::Heartbeat);
#else
                String outStr(jsonBuf); //karena si buddy ga punya akses ke MQTT, maka lempar dulu broadcast sampe keterima onreceive di ROOT
                if (!gMesh.sendBroadcast(outStr)) {
                    xQueueSendToFront(gPorts.qNetOut, &localEv, 0);
                    vTaskDelay(pdMS_TO_TICKS(50));
                    break;
                }
#endif
            }
        }

        //Tunggu notify (sweepTimer / topologi) sekaligus beri jeda 10 ms untuk WATCHDOG TIMER
        uint32_t flags = 0;
        if (xTaskNotifyWait(0, 0xFFFFFFFFu, &flags, pdMS_TO_TICKS(10))){
#ifdef ROLE_ROOT
            if (flags & MeshNotify::kSweepTick){ //cek apakah flag dan ksweeptick itu sama, jadi ga salah kira dengan TopoChanged/
                TimedOutPeer expired[PeerTable::kMaxPeers]{}; //kalau memang benar udh expired.
                size_t n = gPeerTable.sweepTimeouts(
                    millis(), NetCfg::kPeerTimeoutMs, expired, PeerTable::kMaxPeers);

                for (size_t i = 0; i < n; ++i){
                    char topic[48];
                    char payload[96];
                    snprintf(topic, sizeof(topic), "deskmate/status/%s", expired[i].name);
                    snprintf(payload, sizeof(payload),
                             "{\"t\":\"hb\",\"id\":\"%s\",\"st\":\"OFFLINE\"}", //fitur LWT cuman nembak ke root, ia gatau buddy masi nyolok ato ga
                             expired[i].name);
                    enqueueMqtt(topic, payload, true);
                }
                pushDisplayStatus(true, gMqttConnected, gPeerTable.countOnline()); //perubahan jummlah node
            }

            if (flags & MeshNotify::kTopoChanged){
                Serial.printf("[MESH] Nodes connected: %u\n",
                              static_cast<unsigned>(gMesh.getNodeList().size()));
            }
#else
            if (flags & MeshNotify::kTopoChanged){
                uint8_t count = static_cast<uint8_t>(gMesh.getNodeList().size());
                pushDisplayStatus(count > 0, false, count);
            }
#endif
        }
    }
}

#ifdef ROLE_ROOT
//mqttTask khusus di root.
void mqttTaskFn(void*){
    gMqttClient.setServer(NetCfg::kMqttHost, NetCfg::kMqttPort);
    gMqttClient.setBufferSize(256);
    gMqttClient.setCallback(&onMqttMessage);

    uint32_t lastRetryMs = 0; //default 
    MqttMsg  msg{}; //local buf
    char rootStatusTopic[48];
    char rootWillPayload[64];
    char rootOnlinePayload[64];
    snprintf(rootStatusTopic, sizeof(rootStatusTopic), "deskmate/status/%s", gNodeName);
    snprintf(rootWillPayload, sizeof(rootWillPayload),
             "{\"id\":\"%s\",\"st\":\"OFFLINE\"}", gNodeName);
    snprintf(rootOnlinePayload, sizeof(rootOnlinePayload),
             "{\"id\":\"%s\",\"st\":\"ONLINE\"}", gNodeName);

    for (;;){
        bool wifiUp = (WiFi.status() == WL_CONNECTED) && (WiFi.localIP()[0] != 0);

        if (wifiUp && !gMqttClient.connected()){
            gMqttConnected = false;
            uint32_t now = millis();
            if (now - lastRetryMs >= NetCfg::kMqttRetryMs){
                lastRetryMs = now;
                Serial.printf("[MQTT] Connecting to %s...\n", NetCfg::kMqttHost);
                bool ok = gMqttClient.connect(
                    gNodeName,
                    NetCfg::kMqttUser,
                    NetCfg::kMqttPass,
                    rootStatusTopic, // LWT topic
                    1,                        // LWT QoS
                    true,                     // LWT retained
                    rootWillPayload //getting to online again and again 
                    //till make it
                );

                if (ok){
                    gMqttConnected = true;
                    gMqttClient.publish(
                        rootStatusTopic,
                        rootOnlinePayload,
                        true
                    );
                    gMqttClient.subscribe(NetCfg::kTopicCmdSub);
                    Serial.println("[MQTT] Connected & subscribed.");

                    // Flush seluruh pesan tertahan di ring buffer
                    MqttMsg buffered{};
                    while (gMqttClient.connected() && gRingBuf.pop(buffered)){ //draining. 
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

}//namespace

//PeerTable implementasi riyal
void PeerTable::init(){
    mutex = xSemaphoreCreateMutexStatic(&mutexBuf); //pake space yang udh disediain disini
}

bool PeerTable::upsert(uint32_t id, 
                       const char* name, 
                       const char* room,
                       const char* state, 
                       uint32_t seq, 
                       uint32_t nowMs){
    MutexGuard lock(mutex, pdMS_TO_TICKS(20)); //kasi  jeda mninimal 20 kalo mo kustomisasi lebih lanjut ntar. 
    if (!lock.locked()) return false;

    int targetIdx = -1; //default
    for (size_t i = 0; i < kMaxPeers; ++i) {
        if (entries[i].nodeId == id) {
            targetIdx = static_cast<int>(i);
            break;
        }
        if (targetIdx < 0 && (entries[i].nodeId == 0 || !entries[i].online)) {
            targetIdx = static_cast<int>(i); //pengisian pertama.
        }
    }
    if (targetIdx < 0) return false;

    PeerEntry& p = entries[targetIdx];
    p.nodeId   = id;
    p.lastSeen = nowMs;
    p.lastSeq  = seq;
    p.online   = true;
    //copy operation, manual tapi agak rawansi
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
    //buddy yang offline, kalo ownership berhasil di lepas after sleep berarti benar. salin ke outList sehingga operasi dipangkas menjadi lebih cepat.

    size_t expiredCount = 0;
    for (auto& p : entries){ //auto jaga jaga biar ga out of bound aj //left value berarti memang ada memorinya, gak luruh 
        if (p.online && (nowMs - p.lastSeen > timeoutMs)) {
            p.online = false;
            if (expiredCount < maxOut){
                outList[expiredCount].nodeId = p.nodeId;
                copyStr(outList[expiredCount].name, sizeof(outList[expiredCount].name), p.name);
                ++expiredCount;
            }
        }
    }
    return expiredCount;
}

uint8_t PeerTable::countOnline(){
    MutexGuard lock(mutex, pdMS_TO_TICKS(20));
    if (!lock.locked()) return 0;
    uint8_t n = 0; //fungsi helper untuk counter online nya brp.
    for (const auto& p : entries) {
        if (p.online) ++n;
    }
    return n;
}

//Entry point, implementasi dari header, untuk kode bagian Rei
bool netModuleStart(const NetPorts& ports){
    if (!ports.qNetOut || !ports.qCmdIn) return false;
    gPorts = ports;

    gMeshRxQueue = xQueueCreate(16, sizeof(MeshRxPacket)); //fleksibel bisa diubah
    if (!gMeshRxQueue) return false; //nullptr abort prematur

#ifdef ROLE_ROOT
    gPeerTable.init();
    gMeshTxQueue = xQueueCreate(8,  sizeof(MeshTxPacket));
    gQMqttOut    = xQueueCreate(16, sizeof(MqttMsg));
    if (!gMeshTxQueue || !gQMqttOut) return false;

    gSweepTimer = xTimerCreate(
        "sweepTimer",
        pdMS_TO_TICKS(NetCfg::kSweepIntervalMs),
        pdTRUE,
        nullptr,
        &onSweepTimer //timer sweeper ini auto reload  ya
    );
    if (!gSweepTimer) return false;
    if (xTimerStart(gSweepTimer, 0) != pdPASS) return false;

    if (!xTaskCreatePinnedToCore(
            mqttTaskFn, 
            "mqttTask", 
            4096,
            nullptr, 
            1, 
            &gMqttTaskHandle, 0)){
        return false;
    } //inget mqtt LWT ngarahnya ke root, ia gatau menahu dnegna buddy buddy
#endif

    if (!xTaskCreatePinnedToCore(
            meshTaskFn, 
            "meshTask", 
            6144,
            nullptr, 
            2, 
            &gMeshTaskHandle, 
            0)){
        return false;
    }
    return true;
}
