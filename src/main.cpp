#include <Arduino.h>
#include "unified_config.h"
#include "events.h"
#include "net_module.h"

#ifndef ROLE_ROOT
#include "config.h"
#include "nvs_store.h"
#include "queues.h"
#include "button_task.h"
#include "pomodoro_task.h"
#include "sensor_task.h"
#include "output_task.h"
#endif

namespace
{
#ifndef ROLE_ROOT
    // Konfigurasi identitas NVS lewat Serial Monitor:
    //   name <maks 6 karakter>
    //   room <nama room>
    //   pins            -> level GPIO tombol
    //   radar           -> satu baris status LD2410C
    //   radar on / off  -> status LD2410C terus-menerus (tiap 500 ms)
    void handleSerial()
    {
        if (!Serial.available())
            return;
        String line = Serial.readStringUntil('\n');
        line.trim();

        if (line.startsWith("name "))
        {
            String n = line.substring(5);
            n.trim();
            n = n.substring(0, 6);
            if (n.length() > 0)
            {
                nvsSaveName(n.c_str());
                Serial.printf("[NVS] Nama disimpan: %s. Tekan reset.\n", n.c_str());
            }
        }
        else if (line == "pins")
        {
            // Diagnostik tombol: 1 = lepas (pull-up), 0 = ditekan / terhubung ke GND
            const uint8_t pins[] = {PIN_BTN_1, PIN_BTN_2, PIN_BTN_3, PIN_BTN_4};
            for (uint8_t i = 0; i < 4; i++)
                Serial.printf("[pins] Tombol %u GPIO %u = %d\n", i + 1, pins[i], digitalRead(pins[i]));
        }
        else if (line == "radar")
        {
            sensorRequestDiag();
        }
        else if (line == "radar on")
        {
            sensorSetStream(true);
        }
        else if (line == "radar off")
        {
            sensorSetStream(false);
        }
        else if (line.startsWith("room "))
        {
            String r = line.substring(5);
            r.trim();
            r = r.substring(0, kRoomLen - 1);
            if (r.length() > 0)
            {
                nvsSaveRoom(r.c_str());
                Serial.printf("[NVS] Room disimpan: %s. Tekan reset.\n", r.c_str());
            }
        }
    }
#endif
}

void setup()
{
    Serial.begin(115200);
    delay(300);

#ifdef ROLE_ROOT
    Serial.printf("\n=== Booting Deskmate %s (Role: ROOT - Headless Gateway) ===\n", NODE_NAME);

    NetPorts netPorts{};
    netPorts.displayName = NODE_NAME;
    if (!netModuleStart(netPorts))
    {
        Serial.println("[FATAL] netModuleStart (ROOT) gagal!");
        while (true)
            delay(1000);
    }
#else
    Serial.printf("\n=== Booting Deskmate %s (Role: BUDDY) ===\n", NODE_NAME);
    nvsInit();

    if (!createQueues())
    {
        Serial.println("[FATAL] GAGAL membuat queue");
        while (true)
            delay(1000);
    }

    // Bagian A: Pomodoro FSM, timer, dan 4 tombol fisik
    if (!pomodoroInit() || !buttonStart() || !pomodoroStart())
    {
        Serial.println("[FATAL] GAGAL memulai task Bagian A");
        while (true)
            delay(1000);
    }
    Serial.printf("[BOOT] Identitas NVS: %s (room: %s)\n",
                  pomodoroDisplayName(), pomodoroCurrentRoom());

    // Bagian B: OLED + Buzzer + Hemat Daya & Sensor LD2410C
    OutputPorts outPorts{};
    outPorts.qUi  = qUi;
    outPorts.qNet = qNetStatus;
    if (!outputStart(outPorts))
    {
        Serial.println("[WARN] outputStart gagal (cek kabel OLED I2C 21/22)");
    }
    if (!sensorStart(qSensor))
    {
        Serial.println("[WARN] sensorStart gagal (cek UART2 LD2410C 16/17)");
    }

    // Bagian C: Mesh painlessMesh (meneruskan qNetOut -> Root, qCmd <- Root, qNetStatus -> OLED)
    NetPorts netPorts{};
    netPorts.qNetOut     = qNetOut;
    netPorts.qCmdIn      = qCmd;
    netPorts.qDisplay    = qNetStatus;
    netPorts.displayName = pomodoroDisplayName();
    netPorts.initialRoom = pomodoroCurrentRoom();
    if (!netModuleStart(netPorts))
    {
        Serial.println("[FATAL] netModuleStart (BUDDY) gagal!");
        while (true)
            delay(1000);
    }
#endif
}

void loop()
{
#ifdef ROLE_ROOT
    vTaskDelay(pdMS_TO_TICKS(1000));
#else
    handleSerial();
    vTaskDelay(pdMS_TO_TICKS(100));
#endif
}
