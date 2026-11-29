#include <Arduino.h>
#include <string.h>
#include "events.h"
#include "net_module.h"

static QueueHandle_t gQNetOut = nullptr;
static QueueHandle_t gQCmdIn  = nullptr;

//BUAT TESTING LOKAL REINATHAN
//Dummy generator heartbeat tiap 5 detik + monitor command masuk (pengganti sementara Bagian A)
static void dummyHarnessTask(void*){
    uint16_t fakeRem = 1500;
    RemoteCmdEvent cmd{};

    for (;;){
        while (xQueueReceive(gQCmdIn, &cmd, 0)){
            Serial.printf("[TEST-A] Received RemoteCmd: %u (arg=%u)\n",
                          static_cast<unsigned>(cmd.cmd),
                          static_cast<unsigned>(cmd.argSec));
        }
        NetOutEvent ev{};
        ev.type    = NetEventType::Heartbeat;
        ev.state   = PomodoroState::Work;
        ev.remSec  = fakeRem;
        ev.present = true;
        strncpy(ev.room, "roomA", sizeof(ev.room) - 1);
        ev.room[sizeof(ev.room) - 1] = '\0';

        xQueueSend(gQNetOut, &ev, 0);
        fakeRem = (fakeRem >= 5) ? (fakeRem - 5) : 1500;

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void setup(){
    Serial.begin(115200);
    delay(500);
    Serial.printf("\n=== Booting %s (Role: %s) ===\n",
                  NODE_NAME,
                  (kNodeRole == NodeRole::Root) ? "ROOT" : "BUDDY");

    gQNetOut = xQueueCreate(8, sizeof(NetOutEvent));
    gQCmdIn  = xQueueCreate(8, sizeof(RemoteCmdEvent));
    if (!gQNetOut || !gQCmdIn) {
        Serial.println("[FATAL] Queue allocation failed!");
        while (true) delay(1000);
    }

    NetPorts ports{};
    ports.qNetOut  = gQNetOut;
    ports.qCmdIn   = gQCmdIn;
    ports.qDisplay = nullptr; // Bagian B belum terpasang

    if (!netModuleStart(ports)){
        Serial.println("[FATAL] netModuleStart failed!");
        while (true) delay(1000);
    }

    if (xTaskCreatePinnedToCore(dummyHarnessTask, "dummyTask", 3072, nullptr, 1, nullptr, 1) != pdPASS) {
        Serial.println("[FATAL] dummyHarnessTask creation failed!");
        while (true) delay(1000);
    }
}

void loop() {
    vTaskDelete(nullptr);
}
